# DOOM + DOOM II (KEX) plugin for Doomseeker

This plugin adds DOOM + DOOM II (KEX) server browsing and joining to Doomseeker.

## Compatibility

Targets Doomseeker 1.5.3 (plugin ABI 2).

- **Linux x64:** separate Qt5 and Qt6 builds; choose the one matching your Doomseeker installation.
- **Windows x64:** Qt6 build for current Doomseeker.
- **Windows x86:** Qt 5.7.1 build for legacy 32-bit Doomseeker.
- **macOS x64:** Qt5 build for Intel Macs or Apple Silicon running Doomseeker under Rosetta; minimum macOS 10.13.

## What it does

- Fetches live server listings from the KEX server API and displays them in Doomseeker.
- Joins a selected room by writing a small `menu/damo_config.js` file and a bundled
  `menu/index.html` wrapper into the game directory.
- The HTML/JS wrapper waits for PlayFab and Bethesda.net authentication, downloads any
  required mods automatically, and then joins the lobby and game while avoiding known
  race conditions.
- The configuration file is rewritten before every join with the current room settings.

## Requirements

To join a lobby and game, you need:

- A legitimate purchase of DOOM + DOOM II on one of the supported storefronts (GOG,
  Steam, or Epic Games).
- One of those storefronts must be open—or its background service running—and signed
  in with the account that owns DOOM + DOOM II while you play, so it can authenticate
  against PlayFab. This setup has only been tested with GOG; it likely works with Steam
  and Epic Games.
- A valid Bethesda.net account that you have already logged into in the game.

## Installation

1. Copy the kex plugin into Doomseeker's `engines` directory alongside the existing
   plugins. Do not copy any other files; `menu/index.html` is embedded in the plugin.

   Typical locations:

   - **Windows:** `<Doomseeker directory>\engines\`
   - **macOS:** `Doomseeker.app/Contents/MacOS/engines/`
   - **Linux:** `/usr/lib/<multiarch>/doomseeker/engines/`, or `engines/` next to a
     portable Doomseeker executable

2. Restart Doomseeker.

3. Open Doomseeker's configuration and select **DOOM + DOOM II** under **Games**.

4. Configure:

   - **Executable:** Path to the DOOM + DOOM II executable (`DOOM.exe`). If you
     launch the game through Wine or CrossOver, configure the executable accordingly.
   - **Game directory:** Path to the game installation directory. This is where
     Doomseeker writes `menu/damo_config.js` and, if missing, `menu/index.html`.
     Point this at the game's actual directory on disk.

   The remaining configuration options work the same way as for other Doomseeker
   engine plugins.

## Enable developer mode in the game

The menu wrapper requires the game's developer mode to be enabled. Edit the game's
`kexengine.cfg` file:

```text
X:\users\<user>\Saved Games\Nightdive Studios\DOOM\kexengine.cfg
```

where `X:` is the drive where the game/Saved Games directory is located.

Change:

```text
seta developer "0"
```

to:

```text
seta developer "1"
```

For a smoother join flow, also disable the intro movies:

```text
seta g_showintromovie "1"
```

to:

```text
seta g_showintromovie "0"
```

Close the game before editing the file.

## Joining a game

1. Select a KEX server in Doomseeker and join it normally.
2. Doomseeker writes the launch configuration to `menu/damo_config.js` and creates
   `menu/index.html` if it does not already exist.
3. The bundled wrapper waits for sign-in, installs/subscribes to any required mods,
   and joins the room.

`menu/index.html` is only created when missing. If you customize it, future joins keep
your changes. `menu/damo_config.js` is overwritten before each join.

## Launching DOOM normally after using the plugin

The generated menu wrapper and configuration remain in the game directory after you
leave the game. Starting the game normally will therefore try to rejoin the same
lobby.

To launch the game normally, do one of the following:

- Rename or delete the `menu` folder the plugin created in the game directory.
- Delete `menu/damo_config.js`.
- Change the `roomcode` value inside `menu/damo_config.js` to an empty string:

  ```js
  roomcode: ""
  ```

If you delete `menu/index.html`, the plugin will drop the bundled version there again
the next time you join from Doomseeker.
