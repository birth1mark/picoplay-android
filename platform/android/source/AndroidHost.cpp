#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <errno.h>
#include <math.h>
#include <algorithm>
#include <vector>
#include <string>
#include <map>

#include "../../../source/host.h"
#include "../../../source/hostVmShared.h"
#include "../../../source/filehelpers.h"
#include "../../../source/logger.h"
#include "AndroidInputState.h"

#include <SDL.h>
#include <jni.h>
#include <android/log.h>

static_assert(AndroidInput::CTRL_BTN_A == SDL_CONTROLLER_BUTTON_A, "CTRL_BTN_A mismatch");
static_assert(AndroidInput::CTRL_BTN_B == SDL_CONTROLLER_BUTTON_B, "CTRL_BTN_B mismatch");
static_assert(AndroidInput::CTRL_BTN_X == SDL_CONTROLLER_BUTTON_X, "CTRL_BTN_X mismatch");
static_assert(AndroidInput::CTRL_BTN_Y == SDL_CONTROLLER_BUTTON_Y, "CTRL_BTN_Y mismatch");
static_assert(AndroidInput::CTRL_BTN_BACK == SDL_CONTROLLER_BUTTON_BACK, "CTRL_BTN_BACK mismatch");
static_assert(AndroidInput::CTRL_BTN_GUIDE == SDL_CONTROLLER_BUTTON_GUIDE, "CTRL_BTN_GUIDE mismatch");
static_assert(AndroidInput::CTRL_BTN_START == SDL_CONTROLLER_BUTTON_START, "CTRL_BTN_START mismatch");
static_assert(AndroidInput::CTRL_BTN_DPAD_UP == SDL_CONTROLLER_BUTTON_DPAD_UP, "CTRL_BTN_DPAD_UP mismatch");
static_assert(AndroidInput::CTRL_BTN_DPAD_DOWN == SDL_CONTROLLER_BUTTON_DPAD_DOWN, "CTRL_BTN_DPAD_DOWN mismatch");
static_assert(AndroidInput::CTRL_BTN_DPAD_LEFT == SDL_CONTROLLER_BUTTON_DPAD_LEFT, "CTRL_BTN_DPAD_LEFT mismatch");
static_assert(AndroidInput::CTRL_BTN_DPAD_RIGHT == SDL_CONTROLLER_BUTTON_DPAD_RIGHT, "CTRL_BTN_DPAD_RIGHT mismatch");
static_assert(AndroidInput::CTRL_AXIS_LEFTX == SDL_CONTROLLER_AXIS_LEFTX, "CTRL_AXIS_LEFTX mismatch");
static_assert(AndroidInput::CTRL_AXIS_LEFTY == SDL_CONTROLLER_AXIS_LEFTY, "CTRL_AXIS_LEFTY mismatch");

extern int _windowWidth;
extern int _windowHeight;
extern uint8_t currKDown;
extern uint8_t currKHeld;
extern bool stretchKeyPressed;
extern SDL_Rect DestR;
extern SDL_Renderer *renderer;

extern bool g_androidShowTouchControls;
extern uint8_t g_androidTouchHeldMask;
extern int g_scaleMode;
extern void updateAndroidLayout();

extern int g_stickBaseX;
extern int g_stickBaseY;
extern int g_stickDefaultBaseX;
extern int g_stickDefaultBaseY;
extern int g_stickNubX;
extern int g_stickNubY;
extern int g_stickRadius;
extern int g_stickNubRadius;
extern bool g_stickActive;

extern int g_btnOCenterX, g_btnOCenterY, g_btnORadius;
extern int g_btnXCenterX, g_btnXCenterY, g_btnXRadius;

extern SDL_Rect g_btnMenuRect;
extern SDL_Rect g_btnImportRect;
extern SDL_Rect g_btnScaleRect;

static uint8_t s_prevCombinedHeld = 0;
static AndroidInput::GamepadState s_gamepadState;
static AndroidInput::TouchFrameState s_touchState;
static std::map<SDL_JoystickID, SDL_Joystick*> s_openJoysticks;
static std::map<SDL_JoystickID, SDL_GameController*> s_openControllers;
static std::map<int64_t, AndroidInput::TouchFinger> s_activeFingers;

static void triggerAndroidImportPicker() {
    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    if (!env) return;
    jobject activity = (jobject)SDL_AndroidGetActivity();
    if (!activity) return;
    jclass cls = env->GetObjectClass(activity);
    jmethodID mid = cls ? env->GetStaticMethodID(cls, "openImportCartridgePicker", "()V") : nullptr;
    if (mid) {
        env->CallStaticVoidMethod(cls, mid);
        if (env->ExceptionCheck()) env->ExceptionClear();
    } else {
        if (env->ExceptionCheck()) env->ExceptionClear();
    }
    if (cls) env->DeleteLocalRef(cls);
    env->DeleteLocalRef(activity);
}

static AndroidInput::Rect toInputRect(const SDL_Rect& r) {
    return {r.x, r.y, r.w, r.h};
}

Host::Host(int windowWidth, int windowHeight)
{
    const char* internalPath = SDL_AndroidGetInternalStoragePath();
    std::string baseDir = internalPath ? std::string(internalPath) : "/data/data/com.birth1mark.picoplay/files";
    mkdir(baseDir.c_str(), 0777);

    std::string cartsDir = baseDir + "/carts";
    mkdir(cartsDir.c_str(), 0777);

    std::string cdataDir = baseDir + "/cdata";
    mkdir(cdataDir.c_str(), 0777);

    std::string logPrefix = baseDir + "/";
    std::string customBiosLua =
        "cartpath = \"" + cartsDir + "/\"\n"
        "selectbtn = \"x / o\"\n"
        "pausebtn = \"menu / back\"\n"
        "exitbtn = \"home\"\n"
        "sizebtn = \"scale button\"\n";

    uint32_t sdlWindowFlags = SDL_WINDOW_SHOWN | SDL_WINDOW_FULLSCREEN | SDL_WINDOW_RESIZABLE;
    uint32_t sdlRendererFlags = SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC;
    uint32_t sdlPixelFormat = SDL_PIXELFORMAT_ARGB8888;

    if (windowWidth <= 0) windowWidth = 1080;
    if (windowHeight <= 0) windowHeight = 2400;

    setPlatformParams(
        windowWidth,
        windowHeight,
        sdlWindowFlags,
        sdlRendererFlags,
        sdlPixelFormat,
        logPrefix,
        customBiosLua,
        cartsDir
    );

    // Auto-detect if a physical controller (gamepad/joystick) or physical keyboard is present
    bool hasPhysical = false;
    JNIEnv* env = (JNIEnv*)SDL_AndroidGetJNIEnv();
    if (env) {
        jobject activity = (jobject)SDL_AndroidGetActivity();
        if (activity) {
            jclass cls = env->GetObjectClass(activity);
            jmethodID mid = env->GetStaticMethodID(cls, "hasPhysicalGamepadOrKeyboard", "()Z");
            if (mid) {
                hasPhysical = env->CallStaticBooleanMethod(cls, mid);
            }
            env->DeleteLocalRef(cls);
            env->DeleteLocalRef(activity);
        }
    }
    // If physical controller/keyboard is connected, start with touch overlay hidden
    g_androidShowTouchControls = !hasPhysical;
}

InputState_t Host::scanInput() {
    uint8_t kDown = 0;
    uint8_t mouseBtnState = 0;
    int mouseX = 0, mouseY = 0;
    stretchKeyPressed = false;
    SDL_Event event;

    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_QUIT:
                quit = 1;
                break;

            case SDL_WINDOWEVENT:
                if (event.window.event == SDL_WINDOWEVENT_RESIZED ||
                    event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
                    onWindowResized(event.window.data1, event.window.data2);
                }
                break;

            case SDL_FINGERDOWN: {
                g_androidShowTouchControls = true;
                s_gamepadState.clearAll();
                currKHeld = 0;

                int tx = (int)(event.tfinger.x * _windowWidth);
                int ty = (int)(event.tfinger.y * _windowHeight);
                s_activeFingers[event.tfinger.fingerId] = {tx, ty};

                // Immediate top bar action button hits
                if (AndroidInput::pointInExpandedRect(tx, ty, toInputRect(g_btnMenuRect), 28)) {
                    kDown |= P8_KEY_PAUSE;
                } else if (AndroidInput::pointInExpandedRect(tx, ty, toInputRect(g_btnImportRect), 28)) {
                    triggerAndroidImportPicker();
                } else if (AndroidInput::pointInExpandedRect(tx, ty, toInputRect(g_btnScaleRect), 28)) {
                    g_scaleMode = (g_scaleMode + 1) % 3;
                    updateAndroidLayout();
                }
                break;
            }

            case SDL_FINGERMOTION: {
                int tx = (int)(event.tfinger.x * _windowWidth);
                int ty = (int)(event.tfinger.y * _windowHeight);
                s_activeFingers[event.tfinger.fingerId] = {tx, ty};
                break;
            }

            case SDL_FINGERUP:
                s_activeFingers.erase(event.tfinger.fingerId);
                break;

            case SDL_KEYDOWN:
                if (event.key.keysym.sym == SDLK_AC_BACK || event.key.keysym.sym == SDLK_ESCAPE) {
                    kDown |= P8_KEY_PAUSE;
                } else {
                    g_androidShowTouchControls = false;
                    switch (event.key.keysym.sym) {
                        case SDLK_LEFT:  currKHeld |= P8_KEY_LEFT; break;
                        case SDLK_RIGHT: currKHeld |= P8_KEY_RIGHT; break;
                        case SDLK_UP:    currKHeld |= P8_KEY_UP; break;
                        case SDLK_DOWN:  currKHeld |= P8_KEY_DOWN; break;
                        case SDLK_z: case SDLK_c: case SDLK_n: currKHeld |= P8_KEY_O; break;
                        case SDLK_x: case SDLK_v: case SDLK_m: currKHeld |= P8_KEY_X; break;
                    }
                }
                break;

            case SDL_KEYUP:
                switch (event.key.keysym.sym) {
                    case SDLK_LEFT:  currKHeld &= ~P8_KEY_LEFT; break;
                    case SDLK_RIGHT: currKHeld &= ~P8_KEY_RIGHT; break;
                    case SDLK_UP:    currKHeld &= ~P8_KEY_UP; break;
                    case SDLK_DOWN:  currKHeld &= ~P8_KEY_DOWN; break;
                    case SDLK_z: case SDLK_c: case SDLK_n: currKHeld &= ~P8_KEY_O; break;
                    case SDLK_x: case SDLK_v: case SDLK_m: currKHeld &= ~P8_KEY_X; break;
                }
                break;

            case SDL_CONTROLLERDEVICEADDED: {
                SDL_GameController* pad = SDL_GameControllerOpen(event.cdevice.which);
                if (pad) {
                    SDL_JoystickID id = SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
                    s_openControllers[id] = pad;
                }
                break;
            }

            case SDL_CONTROLLERDEVICEREMOVED: {
                auto it = s_openControllers.find(event.cdevice.which);
                if (it != s_openControllers.end()) {
                    SDL_GameControllerClose(it->second);
                    s_openControllers.erase(it);
                }
                s_gamepadState.removeController(event.cdevice.which);
                break;
            }

            // Standard mapping (SDL gamecontrollerdb): A/X -> O, B/Y -> X, so the bottom
            // face button is the primary action on every layout (Cross, A, B on Switch-like pads).
            case SDL_CONTROLLERBUTTONDOWN:
            case SDL_CONTROLLERBUTTONUP: {
                bool down = (event.type == SDL_CONTROLLERBUTTONDOWN);
                bool pausePressed = false;
                if (s_gamepadState.onControllerButton(event.cbutton.which, event.cbutton.button, down, pausePressed)) {
                    g_androidShowTouchControls = false;
                }
                if (pausePressed) {
                    kDown |= P8_KEY_PAUSE;
                }
                break;
            }

            case SDL_CONTROLLERAXISMOTION: {
                if (s_gamepadState.onControllerAxis(event.caxis.which, event.caxis.axis, event.caxis.value)) {
                    g_androidShowTouchControls = false;
                }
                break;
            }

            // Raw joystick fallback: only for devices SDL has no controller mapping for.
            case SDL_JOYDEVICEADDED: {
                if (SDL_IsGameController(event.jdevice.which)) break;
                SDL_Joystick* joy = SDL_JoystickOpen(event.jdevice.which);
                if (joy) {
                    SDL_JoystickID id = SDL_JoystickInstanceID(joy);
                    s_openJoysticks[id] = joy;
                }
                break;
            }

            case SDL_JOYDEVICEREMOVED: {
                auto it = s_openJoysticks.find(event.jdevice.which);
                if (it != s_openJoysticks.end()) {
                    SDL_JoystickClose(it->second);
                    s_openJoysticks.erase(it);
                }
                s_gamepadState.removeRawJoystick(event.jdevice.which);
                break;
            }

            case SDL_JOYBUTTONDOWN:
            case SDL_JOYBUTTONUP: {
                if (SDL_GameControllerFromInstanceID(event.jbutton.which)) break;
                bool down = (event.type == SDL_JOYBUTTONDOWN);
                bool pausePressed = false;
                if (s_gamepadState.onRawButton(event.jbutton.which, event.jbutton.button, down, pausePressed)) {
                    g_androidShowTouchControls = false;
                }
                if (pausePressed) {
                    kDown |= P8_KEY_PAUSE;
                }
                break;
            }

            case SDL_JOYHATMOTION: {
                if (SDL_GameControllerFromInstanceID(event.jhat.which)) break;
                g_androidShowTouchControls = false;
                uint8_t hatMask = 0;
                if (event.jhat.value & SDL_HAT_LEFT)  hatMask |= P8_KEY_LEFT;
                if (event.jhat.value & SDL_HAT_RIGHT) hatMask |= P8_KEY_RIGHT;
                if (event.jhat.value & SDL_HAT_UP)    hatMask |= P8_KEY_UP;
                if (event.jhat.value & SDL_HAT_DOWN)  hatMask |= P8_KEY_DOWN;
                s_gamepadState.onRawHat(event.jhat.which, hatMask);
                break;
            }

            case SDL_JOYAXISMOTION: {
                if (SDL_GameControllerFromInstanceID(event.jaxis.which)) break;
                if (s_gamepadState.onRawAxis(event.jaxis.which, event.jaxis.axis, event.jaxis.value)) {
                    g_androidShowTouchControls = false;
                }
                break;
            }
        }
    }

    // Direct multi-touch evaluation from live active fingers map (zero ghost touches!)
    uint8_t touchMask = 0;

    if (g_androidShowTouchControls) {
        AndroidInput::TouchLayout layout{
            _windowWidth,
            toInputRect(g_btnMenuRect),
            toInputRect(g_btnImportRect),
            toInputRect(g_btnScaleRect),
            toInputRect(DestR),
            g_stickDefaultBaseX,
            g_stickDefaultBaseY,
            g_stickRadius,
            g_btnOCenterX,
            g_btnOCenterY,
            g_btnORadius,
            g_btnXCenterX,
            g_btnXCenterY,
            g_btnXRadius
        };
        s_touchState.stickBaseX = g_stickBaseX;
        s_touchState.stickBaseY = g_stickBaseY;
        s_touchState.stickNubX = g_stickNubX;
        s_touchState.stickNubY = g_stickNubY;
        s_touchState.stickActive = g_stickActive;

        AndroidInput::TouchFrameResult touchRes = AndroidInput::evaluateTouchFrame(s_activeFingers, layout, s_touchState);
        touchMask = touchRes.touchMask;
        mouseX = touchRes.mouseX;
        mouseY = touchRes.mouseY;
        mouseBtnState = touchRes.mouseBtnState;

        g_stickBaseX = s_touchState.stickBaseX;
        g_stickBaseY = s_touchState.stickBaseY;
        g_stickNubX = s_touchState.stickNubX;
        g_stickNubY = s_touchState.stickNubY;
        g_stickActive = s_touchState.stickActive;
    } else {
        g_stickActive = false;
        s_touchState.stickActive = false;
    }

    g_androidTouchHeldMask = touchMask;
    uint8_t joyHeldMask = s_gamepadState.computeHeldMask();
    uint8_t combinedHeld = g_androidShowTouchControls ? g_androidTouchHeldMask : (currKHeld | joyHeldMask);
    kDown |= (combinedHeld & ~s_prevCombinedHeld);
    s_prevCombinedHeld = combinedHeld;

    // NOTE: changeStretch() is handled in Vm::GameLoop() to avoid running layout twice per frame

    return InputState_t {
        kDown,
        combinedHeld,
        (int16_t)mouseX,
        (int16_t)mouseY,
        mouseBtnState,
        false,
        ""
    };
}

std::vector<std::string> Host::listcarts() {
    std::vector<std::string> carts;
    DIR *dir = opendir(_cartDirectory.c_str());
    if (dir != NULL) {
        struct dirent *ent;
        while ((ent = readdir(dir)) != NULL) {
            if (isCartFile(ent->d_name)) {
                carts.push_back(ent->d_name);
            }
        }
        closedir(dir);
    }
    std::sort(carts.begin(), carts.end());
    return carts;
}

std::vector<std::string> Host::listdirs() {
    return std::vector<std::string>();
}
