<p align="center">
<picture>
  <source media="(prefers-color-scheme: dark)" srcset="program_info/org.prismlauncher.PrismLauncher.logo-darkmode.svg">
  <source media="(prefers-color-scheme: light)" srcset="program_info/org.prismlauncher.PrismLauncher.logo.svg">
  <img alt="Prism Launcher Fork Logo" src="program_info/org.prismlauncher.PrismLauncher.logo.svg" width="28%">
</picture>
</p>

<h1 align="center">Prism Launcher (Offline Edition)</h1>

<p align="center">
  <b>A lightweight, privacy-focused, high-performance Minecraft launcher with native offline skin management, unrestricted multiplayer freedom, and hardware-tailored CPU/GPU scheduling.</b>
</p>

<p align="center">
  <a href="https://github.com/duc-long/PrismLauncherOE/actions"><img src="https://img.shields.io/github/actions/workflow/status/duc-long/PrismLauncherOE/build.yml?branch=develop&label=Build&style=flat-square" alt="Build Status"></a>
  <a href="https://github.com/duc-long/PrismLauncherOE/actions"><img src="https://img.shields.io/github/actions/workflow/status/duc-long/PrismLauncherOE/nix.yml?branch=develop&label=Nix%20Checks&style=flat-square" alt="Nix Status"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/License-GPLv3-blue.svg?style=flat-square" alt="License: GPL-3.0"></a>
</p>

---

## 🌟 Why This Fork Exists

Standard launchers are increasingly burdened by mandatory cloud telemetry, restrictive Microsoft online account checks that impede offline play and local multiplayer, and generic JVM configurations that cause frame drops on modern hybrid processors and integrated graphics.

This fork was created to deliver an **autonomous, privacy-respecting, and hardware-optimized** Minecraft experience. It strips away cloud telemetry and login barriers while introducing a dedicated **Hardware Performance Architecture** engineered to eliminate micro-stutters and maximize framerates on modern hardware (especially Intel Alder Lake / Raptor Lake hybrid CPUs and Intel Iris Xe / AMD Radeon integrated GPUs).

---

## 🚀 Key Features & Architectural Enhancements

### 1. 🔓 Offline Freedom & Unrestricted Multiplayer
- **Offline Accounts as First-Class Citizens**: Add, switch, and rename offline accounts directly without intrusive prompts or forced Microsoft cloud authentications.
- **Multiplayer & LAN Protection**: Bypasses the Mojang privilege validation checks (`api.minecraftservices.com`) that disable the *Multiplayer* and *Minecraft Realms* buttons on offline profiles ("Multiplayer is disabled. Please check your Microsoft account settings").
- **Zero Telemetry**: Removed Microsoft tracking, account nag screens, and external auth dependency endpoints.

### 2. 🎨 Native Offline Custom Skin Manager
- **Built-in Skin Management Dialog**: Configure custom skins for any offline profile directly from the launcher (`Manage Skins (Offline)`).
- **Interactive 3D Preview**: Full real-time model preview with support for both **Classic (4px arms)** and **Slim / Alex (3px arms)** models.
- **Flexible Import Options**:
  - Import from local `.png` skin files.
  - Fetch skins directly via public URLs.
  - Fetch existing skins by player username.
- **Automated Client-Side Integration**: Automatically packages and injects skin assets into per-instance textures without needing third-party patching.

### 3. ⚡ Dedicated Hardware Performance Architecture (`PerformanceManager`)

Modern PCs often feature hybrid CPU architectures (Performance P-Cores + Efficiency E-Cores) and integrated GPUs (iGPUs) that share system memory. This fork introduces three native C++ performance modules:

#### 🧠 Adaptive Memory Management (`MemoryManager`)
- **Integrated GPU Awareness**: Detects shared UMA memory architecture (such as Intel Iris Xe and AMD Radeon Graphics).
- **VRAM Starvation Prevention**: Allocating excessive RAM to Java on systems with shared memory starves the GPU of texture buffer memory, forcing Windows to page out to disk and causing severe framerate stuttering.
- **Smart Heap Recommendations**: Automatically evaluates total physical RAM and active system memory pressure via `GlobalMemoryStatusEx`. For 16 GB systems with Iris Xe, it warns against excessive allocations (> 5 GB) and guides optimal settings (e.g., `-Xms1024M -Xmx4096M`).

#### ☕ Balanced JVM Garbage Collection (`JvmOptimizer`)
Fine-tuned default G1GC parameters designed to eliminate frame spikes while keeping CPU overhead minimal:
```text
-Xms1024M
-Xmx4096M
-XX:+UnlockExperimentalVMOptions
-XX:+UseG1GC
-XX:MaxGCPauseMillis=100
-XX:+ParallelRefProcEnabled
```
- **100ms Target Pause Time**: Relaxes overly aggressive 25ms GC cycles, preventing continuous CPU thread contention and allowing GPU render threads to maintain steady frametimes.
- **Eliminated Detrimental Flags**: Removed memory pre-touch (`AlwaysPreTouch`) to preserve dynamic shared VRAM, removed oversized region sizes (`G1HeapRegionSize=32M`), and disabled string deduplication CPU overhead.

#### 🔀 Hybrid CPU Scheduling & Power Throttling (`CpuScheduler`)
- **Game Acceleration (P-Core Focus)**:
  - Dynamically elevates the Minecraft process (`javaw.exe`) to **`Above Normal`** priority on Windows, preventing background applications from causing micro-stutters.
  - **Disables Windows 11 EcoQoS (Power Throttling)** for Minecraft: Ensures the game logic and render threads remain on high-performance P-Cores at peak clock frequencies.
  - Preserves full 16-thread affinity so background worker threads (chunk generation) can still utilize E-Cores in parallel.
- **Launcher Deprioritization (E-Core Offloading)**:
  - When Minecraft launches, the launcher process is automatically demoted to **`Below Normal`** priority and assigned **`EcoQoS = ON`**, allowing Windows to route the launcher to low-power E-Cores.
  - Trims the launcher's physical working set memory down to **~15 MB** during gameplay, freeing memory for game textures and iGPU buffers.
  - Fully restores launcher priority and QoS states when the game closes.

---

## 📦 Downloads & Installation

Automated builds for all supported platforms are generated continuously via GitHub Actions:

| Platform | Build Type | Status | Download Link |
| :--- | :--- | :--- | :--- |
| **Windows x64** | MSVC Release | [![Build](https://img.shields.io/github/actions/workflow/status/duc-long/PrismLauncherOE/build.yml?branch=develop&label=MSVC&style=flat-square)](https://github.com/duc-long/PrismLauncherOE/actions) | [Latest Windows Build](https://github.com/duc-long/PrismLauncherOE/actions?query=branch%3Adevelop+is%3Asuccess) |
| **Windows ARM64** | MSVC ARM64 Release | [![Build](https://img.shields.io/github/actions/workflow/status/duc-long/PrismLauncherOE/build.yml?branch=develop&label=ARM64&style=flat-square)](https://github.com/duc-long/PrismLauncherOE/actions) | [Latest ARM64 Build](https://github.com/duc-long/PrismLauncherOE/actions?query=branch%3Adevelop+is%3Asuccess) |
| **Linux x86_64** | Portable Tarball | [![Build](https://img.shields.io/github/actions/workflow/status/duc-long/PrismLauncherOE/build.yml?branch=develop&label=Linux&style=flat-square)](https://github.com/duc-long/PrismLauncherOE/actions) | [Latest Linux Build](https://github.com/duc-long/PrismLauncherOE/actions?query=branch%3Adevelop+is%3Asuccess) |
| **macOS** | Universal Bundle | [![Build](https://img.shields.io/github/actions/workflow/status/duc-long/PrismLauncherOE/build.yml?branch=develop&label=macOS&style=flat-square)](https://github.com/duc-long/PrismLauncherOE/actions) | [Latest macOS Build](https://github.com/duc-long/PrismLauncherOE/actions?query=branch%3Adevelop+is%3Asuccess) |

1. Go to the [GitHub Actions tab](https://github.com/duc-long/PrismLauncherOE/actions).
2. Select the latest successful workflow run on the `develop` branch.
3. Scroll down to the **Artifacts** section and download the package for your operating system.

---

## 🛠️ Building from Source

### Prerequisites
- **CMake** 3.16 or newer
- **Qt 6** (recommended) or **Qt 5** (5.12+)
- Modern C++ compiler supporting C++17:
  - Windows: Visual Studio 2022 (MSVC) or MinGW-w64
  - Linux: GCC 9+ or Clang 10+
  - macOS: Xcode 12+
- **JDK 8+** (for building entrypoint wrapper components)
- **zlib**

### Build Commands (Windows / Linux / macOS)

```bash
# Clone the repository
git clone https://github.com/duc-long/PrismLauncherOE.git
cd PrismLauncherOE

# Configure CMake build directory
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release

# Build the binary
cmake --build build --config Release -j
```

---

## 📄 License & Attribution

- This software is distributed under the terms of the **GNU General Public License v3 (GPL-3.0)**. See the [LICENSE](LICENSE) file for details.
- Inherits core architectural components from MultiMC and Prism Launcher upstream projects.
- This repository is an independent, community-driven fork and is not affiliated with or endorsed by Mojang Studios, Microsoft, or upstream organizations.
