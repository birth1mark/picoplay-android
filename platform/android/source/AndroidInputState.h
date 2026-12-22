#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <map>

#include "hostVmShared.h"

namespace AndroidInput {

constexpr int CTRL_BTN_A = 0;
constexpr int CTRL_BTN_B = 1;
constexpr int CTRL_BTN_X = 2;
constexpr int CTRL_BTN_Y = 3;
constexpr int CTRL_BTN_BACK = 4;
constexpr int CTRL_BTN_GUIDE = 5;
constexpr int CTRL_BTN_START = 6;
constexpr int CTRL_BTN_DPAD_UP = 11;
constexpr int CTRL_BTN_DPAD_DOWN = 12;
constexpr int CTRL_BTN_DPAD_LEFT = 13;
constexpr int CTRL_BTN_DPAD_RIGHT = 14;

constexpr int CTRL_AXIS_LEFTX = 0;
constexpr int CTRL_AXIS_LEFTY = 1;

constexpr int AXIS_ACTIVATE_THRESHOLD = 20000;
constexpr int AXIS_RELEASE_THRESHOLD = 14000;

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
};

inline bool pointInExpandedRect(int px, int py, const Rect& r, int pad) {
    if (r.w <= 0 || r.h <= 0) return false;
    return (px >= r.x - pad && px <= r.x + r.w + pad &&
            py >= r.y - pad && py <= r.y + r.h + pad);
}

inline bool pointInCircle(int px, int py, int cx, int cy, int radius, int pad) {
    if (radius <= 0) return false;
    int dx = px - cx;
    int dy = py - cy;
    int maxR = radius + pad;
    return (dx * dx + dy * dy) <= (maxR * maxR);
}

struct DevicePadState {
    uint32_t btnBits = 0;
    uint8_t hatMask = 0;
    uint8_t axisMask = 0;
};

struct GamepadState {
    std::map<int32_t, DevicePadState> controllers;
    std::map<int32_t, DevicePadState> rawJoysticks;

    void clearAll() {
        controllers.clear();
        rawJoysticks.clear();
    }

    void removeController(int32_t id) {
        controllers.erase(id);
    }

    void removeRawJoystick(int32_t id) {
        rawJoysticks.erase(id);
    }

    bool onControllerButton(int32_t id, int button, bool down, bool& pausePressed) {
        bool mapped = false;
        switch (button) {
            case CTRL_BTN_A:
            case CTRL_BTN_X:
            case CTRL_BTN_B:
            case CTRL_BTN_Y:
            case CTRL_BTN_DPAD_LEFT:
            case CTRL_BTN_DPAD_RIGHT:
            case CTRL_BTN_DPAD_UP:
            case CTRL_BTN_DPAD_DOWN:
                mapped = true;
                break;
            case CTRL_BTN_START:
            case CTRL_BTN_BACK:
            case CTRL_BTN_GUIDE:
                if (down) {
                    pausePressed = true;
                    return true;
                }
                return false;
            default:
                return false;
        }

        if (mapped && button >= 0 && button < 32) {
            uint32_t bit = (1u << button);
            if (down) {
                controllers[id].btnBits |= bit;
                return true;
            }
            auto it = controllers.find(id);
            if (it != controllers.end()) {
                it->second.btnBits &= ~bit;
            }
        }
        return false;
    }

    bool onControllerAxis(int32_t id, int axis, int value) {
        return applyAxis(controllers, id, axis, value);
    }

    bool onRawButton(int32_t id, int button, bool down, bool& pausePressed) {
        if (button == 0 || button == 1 || button == 2 || button == 3) {
            uint32_t bit = (1u << button);
            if (down) {
                rawJoysticks[id].btnBits |= bit;
                return true;
            }
            auto it = rawJoysticks.find(id);
            if (it != rawJoysticks.end()) {
                it->second.btnBits &= ~bit;
            }
            return false;
        }
        if (down && (button == 6 || button == 7 || button == 9 || button == 10)) {
            pausePressed = true;
            return true;
        }
        return false;
    }

    bool onRawHat(int32_t id, uint8_t p8DirMask) {
        if (p8DirMask != 0) {
            rawJoysticks[id].hatMask = p8DirMask;
            return true;
        }
        auto it = rawJoysticks.find(id);
        if (it != rawJoysticks.end()) {
            it->second.hatMask = 0;
        }
        return false;
    }

    bool onRawAxis(int32_t id, int axis, int value) {
        return applyAxis(rawJoysticks, id, axis, value);
    }

    uint8_t computeHeldMask() const {
        uint8_t mask = 0;
        for (const auto& kv : controllers) {
            const DevicePadState& st = kv.second;
            mask |= st.axisMask;
            if (st.btnBits & ((1u << CTRL_BTN_A) | (1u << CTRL_BTN_X))) mask |= P8_KEY_O;
            if (st.btnBits & ((1u << CTRL_BTN_B) | (1u << CTRL_BTN_Y))) mask |= P8_KEY_X;
            if (st.btnBits & (1u << CTRL_BTN_DPAD_LEFT))  mask |= P8_KEY_LEFT;
            if (st.btnBits & (1u << CTRL_BTN_DPAD_RIGHT)) mask |= P8_KEY_RIGHT;
            if (st.btnBits & (1u << CTRL_BTN_DPAD_UP))    mask |= P8_KEY_UP;
            if (st.btnBits & (1u << CTRL_BTN_DPAD_DOWN))  mask |= P8_KEY_DOWN;
        }
        for (const auto& kv : rawJoysticks) {
            const DevicePadState& st = kv.second;
            mask |= (st.hatMask | st.axisMask);
            if (st.btnBits & ((1u << 0) | (1u << 2))) mask |= P8_KEY_O;
            if (st.btnBits & ((1u << 1) | (1u << 3))) mask |= P8_KEY_X;
        }
        return mask;
    }

private:
    static bool applyAxis(std::map<int32_t, DevicePadState>& devMap, int32_t id, int axis, int value) {
        if (axis == CTRL_AXIS_LEFTX) {
            if (value < -AXIS_ACTIVATE_THRESHOLD) {
                uint8_t& m = devMap[id].axisMask;
                m |= P8_KEY_LEFT;
                m &= ~P8_KEY_RIGHT;
                return true;
            }
            if (value > AXIS_ACTIVATE_THRESHOLD) {
                uint8_t& m = devMap[id].axisMask;
                m |= P8_KEY_RIGHT;
                m &= ~P8_KEY_LEFT;
                return true;
            }
            if (std::abs(value) < AXIS_RELEASE_THRESHOLD) {
                auto it = devMap.find(id);
                if (it != devMap.end()) {
                    it->second.axisMask &= ~(P8_KEY_LEFT | P8_KEY_RIGHT);
                }
            }
        } else if (axis == CTRL_AXIS_LEFTY) {
            if (value < -AXIS_ACTIVATE_THRESHOLD) {
                uint8_t& m = devMap[id].axisMask;
                m |= P8_KEY_UP;
                m &= ~P8_KEY_DOWN;
                return true;
            }
            if (value > AXIS_ACTIVATE_THRESHOLD) {
                uint8_t& m = devMap[id].axisMask;
                m |= P8_KEY_DOWN;
                m &= ~P8_KEY_UP;
                return true;
            }
            if (std::abs(value) < AXIS_RELEASE_THRESHOLD) {
                auto it = devMap.find(id);
                if (it != devMap.end()) {
                    it->second.axisMask &= ~(P8_KEY_UP | P8_KEY_DOWN);
                }
            }
        }
        return false;
    }
};

struct TouchFinger {
    int x = 0;
    int y = 0;
};

struct TouchLayout {
    int windowWidth = 0;
    Rect btnMenu;
    Rect btnImport;
    Rect btnScale;
    Rect destR;
    int stickDefaultBaseX = 0;
    int stickDefaultBaseY = 0;
    int stickRadius = 0;
    int btnOCenterX = 0;
    int btnOCenterY = 0;
    int btnORadius = 0;
    int btnXCenterX = 0;
    int btnXCenterY = 0;
    int btnXRadius = 0;
};

struct TouchFrameState {
    bool stickTracked = false;
    int64_t stickFingerId = -1;
    bool stickActive = false;
    int stickBaseX = 0;
    int stickBaseY = 0;
    int stickNubX = 0;
    int stickNubY = 0;
    int lastMouseX = 64;
    int lastMouseY = 64;
};

struct TouchFrameResult {
    uint8_t touchMask = 0;
    uint8_t mouseBtnState = 0;
    int mouseX = 64;
    int mouseY = 64;
};

inline TouchFrameResult evaluateTouchFrame(
    const std::map<int64_t, TouchFinger>& activeFingers,
    const TouchLayout& layout,
    TouchFrameState& state)
{
    TouchFrameResult res;
    bool stickTouchFound = false;

    // Permanently fix joystick base to its designated default position (never relocates on tap)
    if (layout.stickDefaultBaseX > 0 && layout.stickDefaultBaseY > 0) {
        state.stickBaseX = layout.stickDefaultBaseX;
        state.stickBaseY = layout.stickDefaultBaseY;
    }

    // If tracked finger was released, stop tracking
    if (state.stickTracked && activeFingers.find(state.stickFingerId) == activeFingers.end()) {
        state.stickTracked = false;
        state.stickFingerId = -1;
        state.stickActive = false;
        state.stickNubX = state.stickBaseX;
        state.stickNubY = state.stickBaseY;
    }

    for (const auto& kv : activeFingers) {
        int tx = kv.second.x;
        int ty = kv.second.y;

        // Skip touches on top menu pills
        if (pointInExpandedRect(tx, ty, layout.btnMenu, 28) ||
            pointInExpandedRect(tx, ty, layout.btnImport, 28) ||
            pointInExpandedRect(tx, ty, layout.btnScale, 28)) {
            continue;
        }

        // Fixed Virtual Thumb Joystick (Left Control Zone)
        // A touch starts tracking if touched on or near the joystick (radius * 1.45).
        // Once tracking, it follows the player's thumb deflection without ever moving the base.
        bool consumedByControl = false;
        bool isStickFinger = (state.stickTracked && kv.first == state.stickFingerId);
        bool canStartStick = (!state.stickTracked &&
            pointInCircle(tx, ty, state.stickBaseX, state.stickBaseY, layout.stickRadius, (int)(layout.stickRadius * 0.45f)));

        if (isStickFinger || canStartStick) {
            consumedByControl = true;
            if (!state.stickTracked) {
                state.stickTracked = true;
                state.stickFingerId = kv.first;
            }

            float dx = (float)(tx - state.stickBaseX);
            float dy = (float)(ty - state.stickBaseY);
            float dist = std::sqrt(dx * dx + dy * dy);
            stickTouchFound = true;
            state.stickActive = true;
            float maxNubDist = (float)layout.stickRadius;
            if (dist > maxNubDist && dist > 0.001f) {
                state.stickNubX = state.stickBaseX + (int)(dx / dist * maxNubDist);
                state.stickNubY = state.stickBaseY + (int)(dy / dist * maxNubDist);
            } else {
                state.stickNubX = tx;
                state.stickNubY = ty;
            }

            float deadzone = layout.stickRadius * 0.25f;
            if (dist > deadzone) {
                float absDx = std::fabs(dx);
                float absDy = std::fabs(dy);
                // Cardinal vs diagonal gating: ~22.5 degrees from axis
                if (absDx >= dist * 0.38f) {
                    if (dx < 0) res.touchMask |= P8_KEY_LEFT;
                    else        res.touchMask |= P8_KEY_RIGHT;
                }
                if (absDy >= dist * 0.38f) {
                    if (dy < 0) res.touchMask |= P8_KEY_UP;
                    else        res.touchMask |= P8_KEY_DOWN;
                }
            }
        }

        // Circular Action Buttons O (Red) and X (Blue) with 24px pad (Right Control Zone)
        if (!consumedByControl && tx > layout.windowWidth * 50 / 100) {
            if (pointInCircle(tx, ty, layout.btnOCenterX, layout.btnOCenterY, layout.btnORadius, 24)) {
                res.touchMask |= P8_KEY_O;
                consumedByControl = true;
            }
            if (pointInCircle(tx, ty, layout.btnXCenterX, layout.btnXCenterY, layout.btnXRadius, 24)) {
                res.touchMask |= P8_KEY_X;
                consumedByControl = true;
            }
        }

        // Virtual mouse inside PICO-8 screen (fingers driving the stick or O/X buttons
        // are not pointer input, otherwise playing in MAX mode would click the game)
        if (!consumedByControl && layout.destR.w > 0 && layout.destR.h > 0 &&
            tx >= layout.destR.x && tx < layout.destR.x + layout.destR.w &&
            ty >= layout.destR.y && ty < layout.destR.y + layout.destR.h) {
            float sx = layout.destR.w / 128.0f;
            float sy = layout.destR.h / 128.0f;
            state.lastMouseX = std::max(0, std::min(127, (int)((tx - layout.destR.x) / sx)));
            state.lastMouseY = std::max(0, std::min(127, (int)((ty - layout.destR.y) / sy)));
            res.mouseX = state.lastMouseX;
            res.mouseY = state.lastMouseY;
            res.mouseBtnState = 1;
        }
    }

    if (res.mouseBtnState == 0) {
        res.mouseX = state.lastMouseX;
        res.mouseY = state.lastMouseY;
    }

    if (!stickTouchFound) {
        state.stickTracked = false;
        state.stickFingerId = -1;
        state.stickActive = false;
        if (layout.stickDefaultBaseX > 0 && layout.stickDefaultBaseY > 0) {
            state.stickBaseX = layout.stickDefaultBaseX;
            state.stickBaseY = layout.stickDefaultBaseY;
            state.stickNubX = layout.stickDefaultBaseX;
            state.stickNubY = layout.stickDefaultBaseY;
        }
    }

    return res;
}

} // namespace AndroidInput
