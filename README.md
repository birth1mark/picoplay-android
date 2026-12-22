# PicoPlay Android | 8-Bit Fantasy Console Player & Pocket Arcade

<div align="center">

[![Google Play](https://img.shields.io/badge/Google%20Play-Get%20it%20Now-01875F?style=for-the-badge&logo=googleplay&logoColor=white)](https://play.google.com/store/apps/details?id=com.birth1mark.picoplay)
[![Website](https://img.shields.io/badge/Website-PicoPlay%20Online-29ADFF?style=for-the-badge&logo=googlechrome&logoColor=white)](https://birth1mark.github.io/picoplay/)
[![itch.io](https://img.shields.io/badge/itch.io-Available%20Now-FA5C5C?style=for-the-badge&logo=itchdotio&logoColor=white)](https://birth1mark.itch.io/picoplay)
[![Latest Release](https://img.shields.io/badge/Release-v1.0.3%20Live-00E436?style=for-the-badge&logo=github)](https://github.com/birth1mark/picoplay-android/releases/latest)
[![Platform](https://img.shields.io/badge/Platform-Android%207.0%2B%20%28API%2024--36%29-3DDC84?style=for-the-badge&logo=android&logoColor=white)](https://github.com/birth1mark/picoplay-android)
[![Memory Page Size](https://img.shields.io/badge/Memory%20Page%20Size-16KB%20Aligned-brightgreen?style=for-the-badge)](https://developer.android.com/guide/practices/page-sizes)
[![ABI](https://img.shields.io/badge/ABI-arm64--v8a%20%7C%20x86__64-00979D?style=for-the-badge)](https://github.com/birth1mark/picoplay-android)
[![License](https://img.shields.io/badge/License-MIT%20%2B%20Zlib-yellow?style=for-the-badge)](https://github.com/birth1mark/picoplay-android/blob/main/LICENSE.MD)
[![Buy me a coffee](https://img.shields.io/badge/☕_Buy_me_a_coffee-amber?style=for-the-badge)](https://donate.stripe.com/14AfZh8sC6bagMa0dte3e00)

<br/>

**PicoPlay Android** is an open-source, native C++17 PICO-8 cartridge player and arcade frontend built on Fake-08 and SDL2. It runs `.p8` and `.p8.png` cartridges at 128x128 and 60 FPS on Android 7.0 through Android 16 (API 24-36), with OpenSL ES audio, an anchored touch gamepad, Bluetooth/USB controller support, and 16KB ELF page alignment.

[**📲 Get on Google Play**](https://play.google.com/store/apps/details?id=com.birth1mark.picoplay) • [**🌐 Live Portal**](https://birth1mark.github.io/picoplay/) • [**👾 Get on itch.io**](https://birth1mark.itch.io/picoplay) • [**⬇️ Download APK (v1.0.3)**](https://github.com/birth1mark/picoplay-android/releases/latest/download/picoplay-full-v1.0.3.apk) • [**🎮 PS4 Edition**](https://github.com/birth1mark/picoplay-ps4) • [**☕ Buy me a coffee**](https://donate.stripe.com/14AfZh8sC6bagMa0dte3e00)

</div>

---

## 📸 Screenshots Showcase

<p align="center">
  <img src="docs/screenshots/slipways-gameplay.png" width="23%" alt="PicoPlay Android Slipways Gameplay (1080px MAX Mode)" />
  <img src="docs/screenshots/pocket-arcade.png" width="23%" alt="PicoPlay Pocket Arcade Carousel Menu" />
  <img src="docs/screenshots/pocket-bbs.png" width="23%" alt="PicoPlay In-App BBS Store" />
  <img src="docs/screenshots/pocket-menu.png" width="23%" alt="PicoPlay In-Game Pause and Settings Menu" />
</p>

---

## Key Features

- **Anchored Pocket Touch Gamepad**: Fixed-base virtual thumbstick with 8-way directional tracking and cardinal axis gating, paired with circular `[O]` (Red) and `[X]` (Blue) action buttons isolated from virtual mouse input in MAX mode.
- **Native Physical Controller Support**: Uses `SDL_GameController` for DualShock 4, DualSense, Xbox, 8BitDo, Retroid Pocket, Odin, and Anbernic controllers with per-device multi-controller isolation and raw joystick fallback; automatically hides the touch overlay on controller input and restores it on screen touch.
- **Touch-to-Mouse Input**: Maps direct screen touches to PICO-8 mouse coordinates for pointer-driven cartridges such as *Slipways* and *Dungeonmans*.
- **Three Display Scaling Modes**: Cycle via `[SCALE]` between **MAX** (edge-to-edge width), **FIT** (integer scaling with handheld bezel), and **1:1** (maximum pixel-perfect integer scaling).
- **In-App BBS Arcade Store (Full Edition)**: Browse and download community cartridges directly inside the app on the GitHub and itch.io Full edition.
- **SAF Cartridge Importer (`[+CART]`)**: Uses the Android Storage Access Framework to load local `.p8` and `.p8.png` files without requesting broad storage permissions.
- **Native C++17 Core & Android 16 Compliance**: Built on Fake-08, SDL2, and OpenSL ES with Android NDK `27.1.12297006`, targeting SDK 36 with 16KB ELF page alignment across `arm64-v8a` and `x86_64`.

---

## 📦 Downloads & Releases

| Edition | Package Name | Target Audience | Direct Download |
| :--- | :--- | :--- | :--- |
| **itch.io Edition** | `com.birth1mark.picoplay.full` | Community Gamers, Retro Handhelds | [**👾 Get on itch.io**](https://birth1mark.itch.io/picoplay) |
| **PicoPlay Full** *(Direct)* | `com.birth1mark.picoplay.full` | Smartphones, Tablets, Retroid Pocket, Odin, Handhelds | [**⬇️ Download Full APK (v1.0.3)**](https://github.com/birth1mark/picoplay-android/releases/latest/download/picoplay-full-v1.0.3.apk) |
| **PicoPlay Play Store** | `com.birth1mark.picoplay` | Google Play Store distribution (`.aab` / `.apk`) | [**⬇️ Download PlayStore APK**](https://github.com/birth1mark/picoplay-android/releases/latest/download/picoplay-playstore-v1.0.3.apk) • [**📦 Bundle (.aab)**](https://github.com/birth1mark/picoplay-android/releases/latest/download/picoplay-playstore-v1.0.3.aab) |

> 💡 *Looking for older versions or complete changelogs? Browse all [GitHub Releases](https://github.com/birth1mark/picoplay-android/releases).*

### Installation Instructions
1. Download `picoplay-full-v1.0.3.apk` on your Android device.
2. Open the file via your browser or Files manager (allow *"Install unknown apps"* if prompted).
3. Launch **PicoPlay** and start enjoying your favorite 8-bit cartridges!

---

## 🎯 Edition Comparison

| Feature | PicoPlay Full (Direct APK) | PicoPlay Play Store (Google Play) |
| :--- | :---: | :---: |
| **60 FPS Fantasy Console Emulation** | ✅ Full | ✅ Full |
| **Pocket Touch Gamepad (Stick + O/X)** | ✅ Full | ✅ Full |
| **External Bluetooth / USB Controllers** | ✅ Full | ✅ Full |
| **Local File Import (`.p8` / `.p8.png`)** | ✅ Full | ✅ Full |
| **Touch / Mouse Point-and-Click Emulation** | ✅ Full | ✅ Full |
| **In-App BBS Arcade Store & Downloader** | ✅ Included | ⏳ Clean SAF Importer (Policy Compliant) |
| **Target SDK 36 & 16KB Page Alignment** | ✅ Verified | ✅ Verified |
| **Google Play Safe (Zero Copyright Assets)** | Sideload Edition | ✅ [Live on Google Play](https://play.google.com/store/apps/details?id=com.birth1mark.picoplay) |

> **Note on Play Store Edition:** The Play Store flavor is specifically architected to adhere strictly to Google Play Developer policies, featuring open-source standalone starter carts and pure Storage Access Framework (SAF) loading. Available directly on [Google Play](https://play.google.com/store/apps/details?id=com.birth1mark.picoplay).

---

## 🎮 Controls & Button Mapping

### On-Screen Pocket Touch Gamepad
- **Virtual Thumbstick (Bottom Left)**: 8-way directional tracking.
- **`[O]` Button (Red, Bottom Right)**: Primary Action / Jump / Confirm (`Z` / `C` / PICO-8 Button 4).
- **`[X]` Button (Blue, Bottom Right)**: Secondary Action / Dash / Cancel (`X` / `V` / PICO-8 Button 5).
- **`[MENU]` (Top Left)**: In-Game Pause / Reset Cartridge / Exit to Arcade Menu.
- **`[+CART]` (Top Center)**: Open Android File Picker to load `.p8` or `.p8.png` cartridges.
- **`[SCALE]` (Top Right)**: Cycle viewport scale (`MAX` ➔ `FIT` ➔ `1:1`).

### Physical Controller Mapping
| Controller Button | DualShock 4 / DualSense | Xbox Controller | PICO-8 Function |
| :--- | :--- | :--- | :--- |
| **D-Pad / Left Stick** | D-Pad / Left Analog | D-Pad / Left Analog | Directional Up/Down/Left/Right |
| **Primary Button** | ✖️ Cross / ⏹️ Square | 🅰️ A / 🇽 X Button | Action 1 / Jump (`O` / Button 4) |
| **Secondary Button** | ⭕ Circle / 🔺 Triangle | 🅱️ B / 🇾 Y Button | Action 2 / Dash (`X` / Button 5) |
| **Pause Button** | Options / Start | Menu / Start | Pause Menu (`START` / Button 6) |
| **Auto-Hide** | Any physical press | Any physical press | Automatically hides on-screen overlay |

---

## 🛠️ Building from Source

### Prerequisites
- Android SDK with API 36 (Android 16)
- Android NDK `27.1.12297006` or newer (supporting 16KB page size alignment)
- JDK 17
- CMake 3.22+

### Compilation
```bash
# Clone the repository
git clone https://github.com/birth1mark/picoplay-android.git
cd picoplay-android

# Build all release artifacts (APKs and Play Store Bundle)
cd android
./gradlew assembleFullRelease assemblePlaystoreRelease bundlePlaystoreRelease
```

### Run C++ Doctest Unit Tests
```bash
cd test
make -j$(nproc)
./testrunner.a
# All 51 test suites and 1,070 assertions will run and report status
```

### Desktop Chassis Preview Harness
```bash
# Run local interactive SDL2 desktop window (supports mouse & gamepad testing)
tools/preview/preview_chassis --interactive
```

---

## ⚖️ Legal & Trademark Notice

- **PicoPlay** is an independent, open-source project based on Fake-08 and SDL2.
- PicoPlay is **not affiliated with, endorsed by, or sponsored by Lexaloffle Games LLP**.
- *"PICO-8"* is a registered trademark of Lexaloffle Games LLP.
- All game cartridges, artwork, and trademarks displayed belong to their respective creators and copyright owners.

---

<div align="center">
  Maintained by <a href="https://github.com/birth1mark">birth1mark</a> • <a href="https://birth1mark.com/">birth1mark.com</a> • <a href="https://donate.stripe.com/14AfZh8sC6bagMa0dte3e00">Buy me a coffee</a>
</div>
