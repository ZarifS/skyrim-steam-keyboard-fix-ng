#pragma once

// Steam floating-gamepad-keyboard dismiss-crash workaround.
//
// Root cause: Skyrim AE's BSWin32SystemUtility registers a Steam CCallback for
// FloatingGamepadTextInputDismissed_t. When the Steam virtual keyboard is
// dismissed, SteamAPI_RunCallbacks() (pumped every frame) dispatches that
// callback through a null function pointer -> "execute at 0x0" CTD.
//
// Workaround: MinHook SteamAPI_RunCallbacks. Once a save is loaded, suppress
// the per-frame callback pump (which is what dispatches the broken dismiss
// callback) and instead just release thread memory. Only let the original
// RunCallbacks through when the entered gamepad-text length actually changed
// (real keyboard input). The broken dismiss callback therefore never fires.
//
// Faithful port of maniman303's SteamKeyboardFixNG (removed from Nexus 121957),
// rebuilt against our CommonLibSSE-NG + vendored Steamworks SDK headers.

#include "PCH.h"
#include "isteamutils.h"
#include <MinHook.h>

template <typename T>
inline MH_STATUS MH_CreateHookEx(LPVOID pTarget, LPVOID pDetour, T** ppOriginal) {
    return MH_CreateHook(pTarget, pDetour, reinterpret_cast<LPVOID*>(ppOriginal));
}

template <typename T>
inline MH_STATUS MH_CreateHookApiEx(LPCWSTR pszModule, LPCSTR pszProcName, LPVOID pDetour, T** ppOriginal) {
    return MH_CreateHookApi(pszModule, pszProcName, pDetour, reinterpret_cast<LPVOID*>(ppOriginal));
}

namespace logger = SKSE::log;

namespace SteamWorkaround {
    inline ISteamUtils* steamUtils = NULL;

    inline bool isLoaded = false;

    inline bool initTextLengthSet = false;
    inline uint32 initTextLength = 0;

    typedef bool(WINAPI* SteamAPI_Init)();

    inline SteamAPI_Init SteamAPIInit = NULL;

    typedef ISteamUtils*(__stdcall* GetISteamUtils)(void);

    inline GetISteamUtils ISteamUtilsConstructor = NULL;

    typedef void(WINAPI* SteamAPI_ReleaseCurrentThreadMemory)();

    inline SteamAPI_ReleaseCurrentThreadMemory ReleaseMemory = NULL;

    typedef void(WINAPI* SteamAPI_RunCallbacks)(void);

    inline SteamAPI_RunCallbacks fpSteamAPI_RunCallbacks = NULL;

    inline void DetourSteamAPI_RunCallbacks()
    {
        if (fpSteamAPI_RunCallbacks == NULL) {
            return;
        }

        if (!isLoaded) {
            fpSteamAPI_RunCallbacks();
        }

        auto utils = ISteamUtilsConstructor();
        auto textLength = utils->GetEnteredGamepadTextLength();

        if (!initTextLengthSet) {
            logger::info("Using {0} as init text length.", textLength);
            initTextLength = textLength;
            initTextLengthSet = true;
        }

        if (textLength != initTextLength) {
            fpSteamAPI_RunCallbacks();
            return;
        }

        ReleaseMemory();
    }

    inline void Init() {
        logger::info("Init Steam Keyboard workaround.");

        auto handle = LoadLibrary(L"steam_api64.dll");

        if (handle == NULL) {
            logger::info("Steam Api is NULL.");
            return;
        }

        logger::info("Steam Api handle found.");

        SteamAPIInit = (SteamAPI_Init)GetProcAddress(handle, "SteamAPI_Init");

        if (SteamAPIInit == NULL) {
            logger::info("SteamAPI_Init is NULL.");
            return;
        }

        if (!SteamAPIInit()) {
            logger::info("SteamAPI_Init returned false.");
            return;
        }

        ReleaseMemory = (SteamAPI_ReleaseCurrentThreadMemory)GetProcAddress(handle, "SteamAPI_ReleaseCurrentThreadMemory");

        if (ReleaseMemory == NULL) {
            logger::info("SteamAPI_ReleaseCurrentThreadMemory is NULL.");
            return;
        }

        ISteamUtilsConstructor = (GetISteamUtils)GetProcAddress(handle, "SteamAPI_SteamUtils_v010");

        if (ISteamUtilsConstructor == NULL) {
            logger::info("GetISteamUtils is NULL.");
            return;
        }

        steamUtils = ISteamUtilsConstructor();

        if (steamUtils == NULL) {
            logger::info("SteamUtils not found.");
            return;
        }

        // The floating gamepad keyboard only appears in Big Picture / Game Mode.
        // Upstream gates the hook on this. If the in-game log shows the line
        // below and the crash still reproduces, this gate is the thing to relax
        // (see SKIP_BIG_PICTURE_GATE in CMakeLists / README).
        const bool bigPicture = steamUtils->IsSteamInBigPictureMode();
        logger::info("IsSteamInBigPictureMode() = {0}", bigPicture);
#ifndef SKFNG_SKIP_BIG_PICTURE_GATE
        if (!bigPicture) {
            logger::info("Game is not running in Big Picture / Game Mode. Hook not installed.");
            return;
        }
#else
        logger::info("SKFNG_SKIP_BIG_PICTURE_GATE set -- installing hook regardless of Big Picture state.");
#endif

        if (MH_Initialize() != MH_OK) {
            logger::info("Could not initialize MinHook.");
            return;
        }

        if (MH_CreateHookApiEx(L"steam_api64.dll", "SteamAPI_RunCallbacks", &DetourSteamAPI_RunCallbacks,
                               &fpSteamAPI_RunCallbacks) != MH_OK) {
            logger::info("Could not hook SteamAPI_RunCallbacks.");
            return;
        }

        if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
            logger::info("Could not enable hooks.");
            return;
        }

        logger::info("MinHook initialization finished. Workaround armed.");
    }

    inline void SetIsLoaded() {
        logger::info("Set workaround as loaded.");
        isLoaded = true;
    }
}
