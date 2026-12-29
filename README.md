# Runtime Menu Music Switcher (`menuloop` Replacer)

[![Download .geode](https://img.shields.io/badge/Download-.geode-2ea44f?style=for-the-badge)](https://github.com/astralytee/menu-loop-replacer/releases/latest/download/astralytee.menu_loop_replacer.geode)

> **One-click download:** [Download latest `.geode` (v1.2.0)](https://github.com/astralytee/menu-loop-replacer/releases/latest/download/astralytee.menu_loop_replacer.geode) â€” drop it into your Geometry Dash `geode/mods/` folder.

A native C++ Geode mod for **Geometry Dash 2.2091** that lets you replace the game's menu soundtrack (`menuloop.mp3`) with any custom audio track (`.mp3`, `.ogg`, `.wav`, `.flac`) at runtimeâ€”without ever having to restart the game.

---

## Features

- **Runtime Audio Switching**: Change tracks immediately from inside the game without restarting Geometry Dash.
- **Menu Loop Muting**: Mute the menu loop soundtrack at any time with a single click inside the music selection popup. Sound effects (clicks, coins, etc.) and gameplay level music remain completely unaffected!
- **Dual-Location Button Integration**:
  - **Main Menu**: An unobtrusive, native circular music button located in the upper-left area.
  - **Online Level Details (`LevelInfoLayer`)**: The same music button located in the upper-left area directly below the back button.
- **Clean Audio Lifecycle & Gameplay Isolation**:
  - Custom menu music plays continuously while navigating between menu screens (Main Menu, Online Level Details, Search, Creator, Settings).
  - Entering a level immediately plays normal level music.
  - Restarting a level or using Practice Mode never triggers menu music.
  - Exiting back to menu screens automatically resumes the selected custom menu music (or stays silent if menu loop is muted).
  - The original menu soundtrack is cleanly suppressed (never layered or overlapping).
- **Interactive Music Selection Popup**:
  - Scrollable track list with custom scrollbar.
  - Track preview feature: Preview any track on demand before applying it.
  - Clear visual indicator (green checkmark) for the currently active soundtrack.
  - Staged selection highlighting.
  - **"Mute Menu" / "Unmute Menu"** button: Toggle menu loop muting on and off instantly.
  - Speaker audio icon toggle in top tool bar (`GJ_audioOnBtn_001.png` / `GJ_audioOffBtn_001.png`).
  - "Apply" button to switch music on the fly.
  - "Restore Default" button to instantly restore Geometry Dash's original `menuLoop.mp3`.
  - "Open Folder" button to open your music directory in Windows Explorer.
  - "Rescan" button to refresh the track list after adding, renaming, or deleting files.
- **Folder Configuration & Safety**:
  - Configurable music directory via Geode Mod Settings.
  - Supports absolute and relative paths, paths with spaces, unicode characters, and standard Windows separators.
  - Falls back gracefully to original soundtrack if a file is deleted, missing, or corrupted.
  - Pre-validates audio decoding with FMOD streams before applying or previewing.
  - Never recursively scans the drive; no administrator privileges required; does not modify game files.
- **Settings Persistence**:
  - Preserves custom music enabled state, menu mute state, and selected track across game restarts using Geode's persistent saved values and mod settings.

---

## Installation

### Automatic (Built via Geode CLI)
When building the project with `cmake --build build --config RelWithDebInfo`, the Geode CLI automatically packages and installs `astralytee.menu_loop_replacer.geode` directly into your Geometry Dash `geode/mods/` directory.

### Manual Installation
Copy the compiled `.geode` file:
```
build/astralytee.menu_loop_replacer.geode
```
Into your Geometry Dash `geode/mods/` folder (typically `C:\Program Files (x86)\Steam\steamapps\common\Geometry Dash\geode\mods\`).

---

## Music Folder Setup & Configuration

1. **Default Music Directory**:
   If no custom folder is specified in settings, the mod automatically creates and uses:
   ```
   <Geometry Dash>/geode/config/astralytee.menu_loop_replacer/music/
   ```
   You can click **Open Folder** in the in-game popup to jump straight to this folder.

2. **Custom Directory (Anywhere on your PC)**:
   - Open Geometry Dash.
   - Go to the Geode menu (`Geode` button on main menu) -> **Mods** -> **Runtime Menu Music Switcher** -> **Settings** gear icon.
   - Set **Music Directory** to any folder on your computer (e.g. `D:\Music\GD Tracks` or `C:\Users\YourName\Music`).
   - Click **Save**.

3. **Supported Formats**:
   - `.mp3` (MPEG audio)
   - `.ogg` (Ogg Vorbis)
   - `.wav` (PCM audio)
   - `.flac` (Free Lossless Audio Codec)

---

## How to Use

1. Click the green musical note button in the upper-left corner of the **Main Menu** or on any **Online Level Details screen**.
2. Browse through the available tracks in the scrollable list.
3. Click the **Play button** next to any track to preview it.
4. Click on a track row to select it, then click **Apply** at the bottom:
   - The previously playing menu music stops cleanly.
   - The new track starts playing immediately.
   - The active checkmark moves to your newly applied track.
5. To **mute the menu loop**:
   - Click the **"Mute Menu"** button at the bottom (or the speaker icon button in the top toolbar).
   - The menu loop immediately stops playing.
   - The button switches to a green/blue **"Unmute Menu"** button, and the status bar displays `[MENU MUTED]`.
   - All sound effects and level gameplay soundtracks continue playing normally!
   - Click **"Unmute Menu"** at any time to resume the menu loop.
6. To restore Geometry Dash's original menu soundtrack (`menuLoop.mp3`), simply click **Restore Default**.

---

## Technical Architecture & Mechanism

### How `menuloop` is Replaced & Muted at Runtime
In Geometry Dash 2.2091 (x64 Windows):
1. The game centralizes menu music path resolution in `GameManager::getMenuMusicFile()`.
2. When the game enters a menu screen or requests menu music, `GameManager::playMenuMusic()` and `GameManager::fadeInMenuMusic()` call `getMenuMusicFile()`.
3. Our mod hooks `GameManager::getMenuMusicFile()`, `GameManager::playMenuMusic()`, and `GameManager::fadeInMenuMusic()` via Geode's `$modify` system.
4. **Custom Track Routing**: When custom menu music is enabled and unmuted, `getMenuMusicFile()` returns the UTF-8 absolute filesystem path of the user's custom track. FMOD streams the file directly through the game's native background music channel.
5. **Menu Loop Muting**:
   - When the menu loop is muted, our hooks on `playMenuMusic()` and `fadeInMenuMusic()` stop any active background music stream and return immediately without initiating playback.
   - `playMenuMusic()` and `fadeInMenuMusic()` are only invoked by menu and level-exit transitions (never during active gameplay), while live mod-setting toggles explicitly check `if (gm && gm->m_playLayer != nullptr)` before stopping or restarting music so gameplay audio is never interrupted.
   - Sound effects (`playEffect`) and level music (`PlayLayer::startMusic`) continue to play completely unaffected at full fidelity.
6. Exiting a level back to menus automatically respects the mute state.
7. Settings persist across game restarts via Geode saved values and `mod.json` settings (`mute-menu-loop`).

---

## Building from Source

### Prerequisites
- Windows 10/11 64-bit
- Visual Studio 2022 (MSVC 19.44+) with C++23 support
- CMake 3.25 or newer
- Geode SDK v6.1.0 (environment variable `GEODE_SDK` pointing to the SDK)
- Geode CLI 4.0.2 or newer

### Build Commands
```powershell
# In the project directory:
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config RelWithDebInfo
```
The output `.geode` package will be generated at `build/astralytee.menu_loop_replacer.geode` and automatically installed to your Steam Geometry Dash directory.
