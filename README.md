# Nymphs Logo

Shows the Nymphs emblem once on each new game: it fades in a little while after character creation, stays for a few seconds and fades out. No ESP.

## Requirements

- SKSE
- [SKSE Menu Framework](https://www.nexusmods.com/skyrimspecialedition/mods/120352)
- Address Library for SKSE Plugins

## Settings

In the SKSE Menu Framework menu (F1), **Nymphs Logo > Settings**:

- the delay after character creation, 5 to 600 seconds (shipped value: 30)
- how many seconds have counted in the current game
- **Show logo now**, to see it without starting a new game

The delay counts only during play: not in menus, dialogue, loading screens or a free camera. The logo also waits for combat to end. Fade times and size are in `SKSE/Plugins/NymphsLogo.ini`. To use another picture, replace `Interface/nymphs/nymphs_logo.png` with a square PNG with a transparent background.

## Which DLL

The installer offers two:

- **New**: Skyrim 1.6.1170 and 1.7.x (tested on 1.7.104).
- **Older**: Skyrim 1.6.1130 and older, and VR. Built, not tested in game.

## Building

- New DLL: include `ng.cmake` from a parent CMake project that builds [alandtse's CommonLibSSE-NG](https://github.com/alandtse/CommonLibVR) (branch `ng`) and defines `ng_plugin()`, a thin wrapper around `add_commonlibsse_plugin`.
- Older DLL: `build.cmd` (Visual Studio C++ tools and vcpkg).

## License

MIT for the files in this repository; the "new" DLL as a whole is GPL-3.0-or-later. See `LICENSE.txt`.
