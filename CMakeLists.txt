cmake_minimum_required(VERSION 3.21)

project(
    SteamKeyboardFixNG
    VERSION 1.0.0
    DESCRIPTION "Workaround for the Steam floating-gamepad-keyboard dismiss crash (Skyrim SE/AE)"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# --------------------------------------------------------------------
# CommonLibSSE-NG
# --------------------------------------------------------------------
# CommonLibSSE-NG is vendored as a git submodule at extern/. Clone with
# --recurse-submodules (or run `git submodule update --init --recursive`).
get_filename_component(CLIB_DIR
    "${CMAKE_CURRENT_SOURCE_DIR}/extern/CommonLibSSE-NG" ABSOLUTE)
if(NOT EXISTS "${CLIB_DIR}/cmake/CommonLibSSE.cmake")
    message(FATAL_ERROR "extern/CommonLibSSE-NG missing -- run: "
                        "git submodule update --init --recursive")
endif()

set(BUILD_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(${CLIB_DIR} ${CMAKE_BINARY_DIR}/CommonLibSSE-NG)
include(${CLIB_DIR}/cmake/CommonLibSSE.cmake)

# MinHook from vcpkg (the only direct external dep; spdlog comes transitively
# through CommonLibSSE).
find_package(minhook CONFIG REQUIRED)

# --------------------------------------------------------------------
# Target
# --------------------------------------------------------------------
file(GLOB PROJECT_SOURCES CONFIGURE_DEPENDS
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.cpp"
    "${CMAKE_CURRENT_SOURCE_DIR}/src/*.h"
)

add_commonlibsse_plugin(
    ${PROJECT_NAME}
    NAME      "SteamKeyboardFixNG"
    AUTHOR    "OriginalZee (port of maniman303's SteamKeyboardFixNG)"
    VERSION   ${PROJECT_VERSION}
    USE_ADDRESS_LIBRARY
    SOURCES   ${PROJECT_SOURCES}
)

target_precompile_headers(${PROJECT_NAME} PRIVATE "${CMAKE_CURRENT_SOURCE_DIR}/PCH.h")
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)

target_include_directories(${PROJECT_NAME}
    PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/src"
        "${CMAKE_CURRENT_SOURCE_DIR}/extern/steam"   # vendored Steamworks SDK public headers
)

target_link_libraries(${PROJECT_NAME}
    PRIVATE
        CommonLibSSE::CommonLibSSE
        minhook::minhook
)

# Set -DSKFNG_SKIP_BIG_PICTURE_GATE=ON to install the hook regardless of
# whether Steam reports Big Picture / Game Mode (desktop fallback).
option(SKFNG_SKIP_BIG_PICTURE_GATE "Install the RunCallbacks hook even outside Big Picture mode" OFF)
if(SKFNG_SKIP_BIG_PICTURE_GATE)
    target_compile_definitions(${PROJECT_NAME} PRIVATE SKFNG_SKIP_BIG_PICTURE_GATE)
endif()

target_compile_options(${PROJECT_NAME}
    PRIVATE
        /permissive-
        /Zc:__cplusplus
        /Zc:preprocessor
        /utf-8
        /MP
)

target_compile_definitions(${PROJECT_NAME}
    PRIVATE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        UNICODE
        _UNICODE
)
