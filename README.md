# KiraCheats: The Next-Gen Native Cheat & Modding Engine for GTA San Andreas Android (ARM64)

[![Platform](https://img.shields.io/badge/Platform-Android%2010%2B%20%7C%20ARM64-brightgreen.svg?style=for-the-badge&logo=android)](https://github.com/kirawebdesigner/KiraCheats-GTA-SA)
[![Target Version](https://img.shields.io/badge/GTA%20SA-v2.11.311%20(ARM64)-orange.svg?style=for-the-badge&logo=rockstargames)](https://github.com/kirawebdesigner/KiraCheats-GTA-SA)
[![Architecture](https://img.shields.io/badge/Architecture-C%2B%2B20%20%7C%20JNI%20%7C%20DEX-blue.svg?style=for-the-badge&logo=c%2B%2B)](https://github.com/kirawebdesigner/KiraCheats-GTA-SA)
[![License](https://img.shields.io/badge/License-MIT-purple.svg?style=for-the-badge)](LICENSE)

> **KiraCheats** is a high-performance, standalone in-game overlay and native cheat engine built specifically for **Grand Theft Auto: San Andreas (v2.11.311 ARM64 Android)**. Designed with a non-intrusive floating **"K"** Action Button, real-time C++ memory injection, and zero-freeze teleportation with instant sector repositioning.

---

## 🌟 Key Highlights & Features

### 🚀 Real-Time In-Game Floating HUD
* **Touch & Drag "K" Button**: Sleek floating activator widget running over the native `GameActivity` decor hierarchy with zero input lag.
* **Modern Material UI**: Dark glassmorphic slide-out menu with categorized tabs (Player, Weapons, Vehicles, Teleportation, World & Time).
* **Safe-State Verification**: Built-in player ped & game readiness guards (`FindPlayerPed(-1)`) preventing any crashes when menu buttons are tapped outside the 3D world.

### ⚡ Complete Cheat Arsenal (Instant JNI Execution)
* **Player Cheats**: Infinite Health, Armor & $250k Max Money (`_ZN6CCheat22MoneyArmourHealthCheatEv`), Invincibility, Unlimited Stamina, Adrenaline, Suicide.
* **Weapon Sets**: Instant spawn for Weapon Set 1 (Thug Tools), Weapon Set 2 (Professional Tools), and Weapon Set 3 (Nutty Toys).
* **Wanted Level Control**: Clear Wanted Level (Never Wanted), Wanted Level Up (+2 Stars), Wanted Level Down.
* **Vehicle Spawner**: Instant spawner for Rhino Tank (`_ZN6CCheat9TankCheatEv`), Hydra Jet (`_ZN6CCheat11FlyboyCheatEv`), and Hunter/Apache Attack Helicopter (`_ZN6CCheat11ApacheCheatEv`).
* **World & Weather**: Extra Sunny, Sunny, Cloudy, Rainy, Foggy, Sandstorm.
* **Time & Game Speed**: Fast Motion, Slow Motion, and **Reset Game Speed (Normal 1.0x)** restore toggle.
* **Radar & Map**: Instant Full Map & Fog-of-War Unlocker (`CTheZones` memory synchronizer).

### 📍 Crash-Free Instant Teleportation System
* **Instant Matrix Coordinate Updates**: Teleports CJ directly to landmark coordinates across San Andreas (Grove Street, LS Airport, SF Airport, LV Airport, Mount Chiliad, Area 69, Santa Maria Beach, Vinewood Sign).
* **Sector Grid Synchronization**: Calls native `CWorld::RepositionOneObject(playerPed)` immediately upon teleport to ensure physics sectors and map chunk collision are loaded without game freezes.
* **Momentum & Fall Velocity Neutralizer**: Resets `m_vecMoveSpeed` to `(0, 0, 0)` to guarantee safe landings without impact damage.
* **Waypoint & Return Teleport**: Automatically saves your previous position before every jump for instant 1-tap return.

---

## 🏗️ Technical Architecture & Injection Pipeline

```mermaid
graph TD
    A[GameActivity Launch] -->|Android Runtime| B[classes2.dex: GameNative.<clinit>]
    B -->|System.loadLibrary| C[libKiraCheats.so]
    C -->|JNI_OnLoad| D[Base Address Resolution via /proc/self/maps]
    D -->|Symbol Dynamic Binding| E[GTA SA 2.11.311 libGame.so Symbols]
    C -->|Reflection JNI Callback| F[classes4.dex: KiraBridge.initAutoShow]
    F -->|ActivityLifecycleCallbacks| G[KiraMenu Floating 'K' Overlay]
    G -->|User Action Tap| H[Instant JNI Native Call]
    H -->|Direct C++ Pointer Call| I[GTA Engine CCheat / CWorld Execution]
```

### 1. Zero-Hook DEX Splitting (`classes4.dex`)
Rather than recompiling the monolithic 2.6GB base APK, `KiraCheats` compiles Java UI components (`KiraMenu.java`, `KiraBridge.java`) into a modular **`classes4.dex`** file using Android D8 desugaring, injected directly into the APK archive.

### 2. Multi-Tier Symbol Resolution
1. **Dynamic Linker Resolution**: `dlsym(pGameLib, mangledSymbol)`
2. **Global Default Scope**: `dlsym(RTLD_DEFAULT, mangledSymbol)`
3. **Exact ARM64 Base Offset Fallback**: Runtime base calculation via `/proc/self/maps` + verified symbol offsets.

---

## 📁 Repository Structure

```
├── .gitignore               # Clean repository filter
├── build_and_package.ps1    # Automated 1-click build, patch, sign & ADB deployment script
├── 100SAVE/                 # 100% Completed Game Save with all islands unlocked
│   └── file/
│       └── GTASAsf1.b       # Save Slot 1
├── src/
│   ├── kira/                # Core C++ Native Engine
│   │   ├── kira_main.cpp    # JNI entry point, module loader & bridge handlers
│   │   ├── kira_symbols.h   # Multi-tier dynamic & offset symbol resolver
│   │   ├── kira_state.h     # Player ped & world state validation guard
│   │   ├── kira_queue.h     # Real-time action dispatcher
│   │   └── kira_logging.h   # In-memory cyclic logcat buffer
│   ├── gta/                 # GTA SA Engine Interfaces
│   │   ├── gta_cheats.h     # Verified CCheat function wrappers
│   │   ├── gta_teleport.h   # CPlaceable matrix update & CWorld sector repositioner
│   │   └── gta_map.h        # CTheZones map reveal handler
│   └── ui/                  # Android Java UI Overlay
│       ├── KiraBridge.java  # Reflection lifecycle binder & JNI declarations
│       └── KiraMenu.java    # Draggable 'K' button and slide-out Glassmorphic UI
└── README.md                # Project documentation
```

---

## ⚡ Quick Start & Build Instructions

### Prerequisites
* **Android NDK** (r25c or newer with Clang toolchain)
* **Android SDK** (Build-tools with `d8`, `zipalign`, `apksigner`)
* **Java Development Kit** (JDK 17+)
* **7-Zip** on System PATH

### 1-Click Automated Build & Phone Deployment
Connect your Android phone with USB Debugging enabled, then execute:

```powershell
pwsh -ExecutionPolicy Bypass -File "build_and_package.ps1"
```

The script autonomously:
1. Compiles Java UI sources (`KiraMenu`, `KiraBridge`) with `javac`.
2. Converts bytecodes into optimized `classes4.dex` using Android `D8`.
3. Compiles the ARM64 C++ native engine (`libKiraCheats.so`) with NDK Clang (`-O3`, `-fPIC`).
4. Injects pre-patched Smali bootstraps (`classes2.dex`), UI dex (`classes4.dex`), and native binary into the target APK.
5. Performs 4-byte `zipalign` alignment and debug-signing via `apksigner` (v2/v3).
6. Installs and launches the modified game directly to your connected device via ADB.

---

## 🎮 How to Use In-Game

1. Launch GTA San Andreas and load a save (e.g. **Save Slot 1** for 100% completion).
2. Look for the floating red circular **"K"** button on the screen.
3. Drag the **"K"** button to any preferred location on your screen.
4. Tap the **"K"** button to toggle the Cheats Menu open or closed.
5. Tap any cheat, teleport destination, or time scale modifier for instant execution!

---

## 🔒 Safety & Anti-Crash Protection
* **Player Presence Check**: Commands requiring world context are automatically rejected if tapped during cutscenes, splash screens, or loading menus.
* **Zero-Velocity Teleport**: Prevents fall-damage death by clearing vertical velocities upon coordinate placement.
* **Sector Repositioning**: Synchronizes internal `CWorld` grid cells to eliminate endless streaming waits.

---

## 🤝 Contributing & License

Contributions, bug reports, and feature requests are welcome! Feel free to open issues or submit Pull Requests.

Distributed under the **MIT License**. See `LICENSE` for more information.

---

*Crafted with ❤️ by [Kirubel Daniel (Kira)](https://github.com/kirawebdesigner) • [kiraweb.pro.et](https://kiraweb.pro.et)*

