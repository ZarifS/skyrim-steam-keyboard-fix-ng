#!/bin/bash
# SteamKeyboardFixNG — DLL build (mirrors modern-haptics-skse's pipeline).
#
# Usage:
#   bash build.sh                      Release build to dist/
#   bash build.sh --deploy             also copy DLL into the MO2 mod folder
#   bash build.sh --clean --deploy     wipe + rebuild + deploy
#   bash build.sh --no-bigpicture-gate install the hook even outside Big Picture
#   bash build.sh --debug              Debug build
#
# Prereqs (same as the other SKSE projects here):
#   - VS 2022+/18 Build Tools with VC++ (CMake's VS generator finds cl.exe)
#   - CMake 3.21+, vcpkg bootstrapped at $VCPKG_ROOT (default /c/dev/vcpkg)
#   - sibling modern-haptics-skse/extern/CommonLibSSE-NG checked out (shared)
set -e

PROJ="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
VCPKG_ROOT="${VCPKG_ROOT:-/c/dev/vcpkg}"
DEPLOY_TO="${DEPLOY_TO:-/c/Games/Skyrim Essentials/mods/Steam Virtual Keyboard Fix NG}"

CONFIG="Release"; DO_DEPLOY=0; DO_CLEAN=0; EXTRA_CMAKE=()
for arg in "$@"; do
    case "$arg" in
        --debug)               CONFIG="Debug" ;;
        --deploy)              DO_DEPLOY=1 ;;
        --clean)               DO_CLEAN=1 ;;
        --no-bigpicture-gate)  EXTRA_CMAKE+=("-DSKFNG_SKIP_BIG_PICTURE_GATE=ON") ;;
        *) echo "Unknown arg: $arg" >&2; exit 1 ;;
    esac
done
fail() { echo "ERROR: $1" >&2; exit 1; }

[ -d "$VCPKG_ROOT" ]           || fail "vcpkg not found at $VCPKG_ROOT"
[ -f "$VCPKG_ROOT/vcpkg.exe" ] || fail "vcpkg not bootstrapped at $VCPKG_ROOT"
if command -v cmake >/dev/null 2>&1; then CMAKE="cmake"
elif [ -f "/c/Program Files/CMake/bin/cmake.exe" ]; then CMAKE="/c/Program Files/CMake/bin/cmake.exe"
else fail "cmake not found"; fi

[ $DO_CLEAN -eq 1 ] && { echo "==> cleaning build/ dist/"; rm -rf "$PROJ/build" "$PROJ/dist"; }

# --- CommonLibSSE-NG std-literals patch (idempotent). Upstream commit b93280e's
# generated plugin .cpp uses "..."sv literals without `using namespace
# std::literals` in scope; our PCH.h also injects it, but apply the patch too
# for belt-and-suspenders on a fresh submodule checkout.
CLIB="$PROJ/extern/CommonLibSSE-NG"
CLIB_PATCH="$PROJ/patches/commonlibsse-std-literals.patch"
[ -e "$CLIB/.git" ] || fail "extern/CommonLibSSE-NG missing — run: git submodule update --init --recursive"
if [ -f "$CLIB_PATCH" ]; then
    if git -C "$CLIB" apply --reverse --check "$CLIB_PATCH" 2>/dev/null; then
        echo "==> CommonLibSSE-NG patch already applied"
    elif git -C "$CLIB" apply --check "$CLIB_PATCH" 2>/dev/null; then
        echo "==> applying CommonLibSSE-NG patch"; git -C "$CLIB" apply "$CLIB_PATCH"
    else
        echo "    WARN: CommonLibSSE-NG patch neither applies cleanly nor is already applied"
    fi
fi

echo "==> Configuring ($CONFIG)"
"$CMAKE" -S "$PROJ" -B "$PROJ/build" \
    -DCMAKE_BUILD_TYPE="$CONFIG" \
    -DCMAKE_TOOLCHAIN_FILE="$VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" \
    -DVCPKG_TARGET_TRIPLET="x64-windows-static-md" \
    "${EXTRA_CMAKE[@]}"

echo "==> Building"
"$CMAKE" --build "$PROJ/build" --config "$CONFIG" --parallel

DLL="$PROJ/build/$CONFIG/SteamKeyboardFixNG.dll"
[ -f "$DLL" ] || DLL="$PROJ/build/SteamKeyboardFixNG.dll"
[ -f "$DLL" ] || fail "built DLL not found under $PROJ/build"

DIST="$PROJ/dist/Steam Virtual Keyboard Fix NG/SKSE/Plugins"
rm -rf "$PROJ/dist"; mkdir -p "$DIST"
cp "$DLL" "$DIST/"
echo "==> staged: $DIST/SteamKeyboardFixNG.dll ($(stat -c%s "$DLL") bytes)"

if [ $DO_DEPLOY -eq 1 ]; then
    echo "==> deploying to $DEPLOY_TO"
    mkdir -p "$DEPLOY_TO/SKSE/Plugins"
    if cp "$DLL" "$DEPLOY_TO/SKSE/Plugins/" 2>/dev/null; then
        echo "==> deployed. Enable 'Steam Virtual Keyboard Fix NG' in MO2 left pane + F5."
    else
        echo "WARN: copy failed (is Skyrim running and locking the DLL?). Staged copy is at $DIST"
    fi
fi
echo "==> done."
