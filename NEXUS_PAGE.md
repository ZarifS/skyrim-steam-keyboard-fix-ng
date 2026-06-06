# Steam Virtual Keyboard Fix NG (Nexus page — readable preview)

> The paste-ready BBCode version is in `DESCRIPTION.bbcode.txt`.

**Stops Skyrim from crashing to desktop when you close the Steam on-screen / floating gamepad keyboard.**

## The problem
If you play with a controller through Steam (Big Picture, Game Mode, Steam Deck, or the desktop Steam overlay), opening a text field pops up Steam's floating keyboard. The instant you **close** it, the game hard-crashes. In a crash log: `EXCEPTION_ACCESS_VIOLATION` "tried to execute memory at 0x0", the Steam callback path on the stack, object `BSWin32SystemUtility` / `FloatingGamepadTextInputDismissed`. A vanilla-engine bug, not a mod conflict — reproduces every time.

## The fix
A lightweight SKSE plugin that intercepts the per-frame Steam callback pump and prevents the broken "keyboard dismissed" callback from firing.

## Which file?
- **Always-On (main)** — fixes it everywhere (desktop controller + Big Picture / Steam Deck). Pick this if unsure.
- **Big Picture Only** — engages only in Big Picture / Game Mode (original behaviour); for Steam Deck purists.

## Requirements
SKSE64 · [Address Library for SKSE Plugins](https://www.nexusmods.com/skyrimspecialedition/mods/32444)

## Compatibility
Skyrim SE/AE **1.6.1170** (CommonLibSSE-NG; works across 1.6.x). Safe to add/remove anytime — hooks a Steam function only; no saves/plugins/records touched. No mod conflicts.

## Known limitation
Arms after a save loads, so it does **not** cover the **main-menu** keyboard (Steam login). In-game you're covered.

## Behaviour note
While loaded it suppresses Steam's per-frame callback pump; only side effect is slightly delayed achievement confirmations. Overlay/screenshots/Shift-Tab unaffected.

## Credits
**maniman303** — original *SteamKeyboardFixNG* and the fix (removed from Nexus; rebuilt here under its MIT licence with full credit). Built on CommonLibSSE-NG + MinHook.
