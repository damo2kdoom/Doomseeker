# DOOM + DOOM II (KEX) Plugin for Doomseeker

> **Note:** This repository only provides the **KEX Engine plugin**—it does **not** distribute full builds of Doomseeker itself. You must already have an existing **Doomseeker 1.5.3** installation (from the [official Doomseeker website](https://drdteam.org)) and add this plugin to it.

This fork of [Doomseeker](https://github.com/DoomseekerTeam/Doomseeker/) adds server browser and multiplayer support for the **2024 DOOM + DOOM II (KEX Engine)** re-release via an add-on plugin.

* **Download the Plugin:** [DOOM + DOOM II (KEX) Plugin v1.0.0 for Doomseeker 1.5.3](https://github.com/damo2kdoom/Doomseeker/releases)
* **Full Plugin Documentation:** [src/plugins/kex/README.md](src/plugins/kex/README.md)

## Compatibility & Requirements

To use this plugin, you need an existing installation of **Doomseeker 1.5.3**. Download the plugin binary that matches your operating system and the Qt version your Doomseeker build uses:

* **Windows (x64):** Qt6 plugin build for current 64-bit Doomseeker 1.5.3
* **Windows (x86):** Qt 5.7.1 plugin build for legacy 32-bit Doomseeker 1.5.3
* **Linux (x64):** Qt5 or Qt6 plugin build (choose the one matching your Doomseeker installation)
* **macOS (x64):** Qt5 plugin build for Intel Macs or Apple Silicon via Rosetta (minimum macOS 10.13)

## Installation

1. Ensure you have **Doomseeker 1.5.3** installed on your system.
2. Download the matching KEX plugin archive for your OS and Qt version from the [Releases page](https://github.com/damo2kdoom/Doomseeker/releases).
3. Follow [src/plugins/kex/README.md](src/plugins/kex/README.md) for detailed configuration and usage instructions.

## Building the Plugin from Source

Doomseeker and its plugins use CMake and Qt (Qt5 or Qt6). Build files for all platforms can be generated via CMake—refer to `COMPILE.txt` and `COMPILE.Windows.txt` for full build instructions.

---

## About Upstream Doomseeker

Doomseeker is a cross-platform server browser for Doom supporting Chocolate Doom, Odamex, Q-Zandronum, and Zandronum via a modular plugin architecture. It also includes **Wadseeker**, a library for automatically fetching missing WADs and mods.

* **Official Website & Doomseeker Downloads:** [doomseeker.drdteam.org](https://drdteam.org)
* **Upstream Repository:** [DoomseekerTeam/Doomseeker](https://github.com/DoomseekerTeam/Doomseeker/)
* **License:** GNU LGPL v2.1 or later (Copyright © 2009–2026 The Doomseeker Team)
