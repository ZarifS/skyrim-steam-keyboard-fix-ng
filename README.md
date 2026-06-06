# Steam Virtual Keyboard Fix NG

An SKSE plugin (CommonLibSSE-NG) that stops Skyrim SE/AE from **crashing when you close the Steam virtual/floating gamepad keyboard**. Built for runtime **1.6.1170** (works across 1.6.x via Address Library).

This is a from-source rebuild of **maniman303's SteamKeyboardFixNG** (originally [Nexus 121957](https://www.nexusmods.com/skyrimspecialedition/mods/121957/), since removed; original source: [github.com/maniman303/SteamKeyboardFixNG](https://github.com/maniman303/SteamKeyboardFixNG), MIT). All credit for the original fix goes to maniman303.

## The crash

`EXCEPTION_ACCESS_VIOLATION` — "tried to execute memory at `0x0`" — the moment the Steam floating gamepad keyboard is **dismissed**. The fault is a null function-pointer call in the per-frame `SteamAPI_RunCallbacks` dispatch of `FloatingGamepadTextInputDismissed_t` (relevant object `BSWin32SystemUtility`). It's a vanilla-engine bug, not a mod conflict, and it reproduces every time.

## How it works

MinHooks `SteamAPI_RunCallbacks` (the per-frame pump that dispatches the broken dismiss callback). Once a save is loaded (`kPostLoadGame`), the detour suppresses that pump and instead calls `SteamAPI_ReleaseCurrentThreadMemory()`, only letting the real callbacks through when the entered gamepad-text length actually changes. The broken dismiss callback therefore never fires. It can't cover the **main menu** (Steam login happens there).

## Variants

| Build | Behaviour | For |
|---|---|---|
| **Always-On** (default) | Installs the hook regardless of Steam mode | Desktop **and** Big Picture / Steam Deck — fixes the crash everywhere |
| **Big Picture only** | Installs only when `IsSteamInBigPictureMode()` is true (upstream behaviour) | Steam Deck / Big Picture purists who want callbacks untouched on desktop |

Trade-off (both): while a save is loaded, Steam's callback pump is suppressed, so Steam achievement *confirmations* may lag slightly. The overlay, screenshots and Shift-Tab are unaffected (they hook Present directly).

## Requirements

- SKSE64 (for 1.6.1170)
- Address Library for SKSE Plugins (AE)

## Build from source

```bash
git clone --recurse-submodules https://github.com/ZarifS/skyrim-steam-keyboard-fix-ng.git
cd skyrim-steam-keyboard-fix-ng
bash build.sh --deploy                 # Always-On build (default)
bash build.sh                          # Big Picture-gated build
bash build.sh --no-bigpicture-gate     # explicit Always-On
```

Toolchain: VS 2022+ Build Tools (VC++), CMake 3.21+, vcpkg bootstrapped at `$VCPKG_ROOT` (default `/c/dev/vcpkg`). `build.sh` applies the bundled `patches/commonlibsse-std-literals.patch` to the CommonLibSSE-NG submodule automatically.

## Layout

```
steam-keyboard-fix-ng/
├── PCH.h                  precompiled header
├── src/plugin.cpp         SKSE entry + messaging listener
├── src/SteamUtils.h       the MinHook workaround
├── extern/steam/          vendored Steamworks SDK public headers (ISteamUtils vtable)
├── extern/CommonLibSSE-NG  git submodule (CharmedBaryon, pinned b93280e)
├── patches/               CommonLibSSE-NG std-literals patch
├── CMakeLists.txt · vcpkg.json · build.sh
```

## Credits & licence

- **maniman303** — original SteamKeyboardFixNG and the fix itself.
- This rebuild packaged by **OriginalZee**.
- MIT (see `LICENSE`). The original additionally waived attribution (0BSD note); credit is given here regardless.
