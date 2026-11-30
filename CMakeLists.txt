# inkcell is built two ways and has to be right in both: on its own, where it owns the warning
# flags and builds its tests, and as an add_subdirectory() of an application, where it must not
# reach into the parent's targets or install anything. INKCELL_IS_TOP_LEVEL is what tells them
# apart - CMAKE_SOURCE_DIR equals this directory only in the first case.
# A third way: as an ESP-IDF component, when ESP-IDF's build includes this file. That build owns
# the project, the toolchain and the flags, so nothing below applies; cmake/esp-idf.cmake says
# what the component holds.
if(ESP_PLATFORM)
    include(${CMAKE_CURRENT_LIST_DIR}/cmake/esp-idf.cmake)
    return()
endif()

cmake_minimum_required(VERSION 3.18)
project(inkcell VERSION 0.1.0 LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(INKCELL_IS_TOP_LEVEL ON)
else()
    set(INKCELL_IS_TOP_LEVEL OFF)
endif()

# inkwell is the layer below: the loop, the clock, the log, the codecs. A parent that has
# already brought its own copy in wins, so an application pins one inkwell for the whole tree
# rather than building this submodule's as a second target with the same name.
if(NOT TARGET inkwell)
    add_subdirectory(third_party/inkwell)
endif()

option(INKCELL_BUILD_TESTS "Build inkcell's own test binary" ${INKCELL_IS_TOP_LEVEL})
option(INKCELL_BUILD_EXAMPLES "Build the component gallery" ${INKCELL_IS_TOP_LEVEL})
option(INKCELL_ENABLE_ASAN "Enable AddressSanitizer" OFF)
option(INKCELL_ENABLE_UBSAN "Enable UndefinedBehaviorSanitizer" OFF)
# The emoji pack is about a megabyte of outlines. ON compiles it in; OFF compiles in nothing,
# and a program that wants emoji hands a pack over at run time (inkcell_emoji_load_file()) -
# for a target whose flash is short, or that keeps the pack in a partition of its own. Either
# way the header and every symbol are the same; see include/inkcell/ui/emoji.h.
option(INKCELL_EMOJI "Compile the emoji pack into the library" ON)

# The same INTERFACE-target trick mesh-client uses, for the same reason: -fsanitize=address has
# to reach the compile *and* the link, and a variable holding one of them can be applied to a
# new target without the other. Always linked PRIVATE - this is how inkcell compiles, not
# something a consumer inherits.
add_library(inkcell_options INTERFACE)
target_compile_options(inkcell_options INTERFACE
    -Wall
    -Wextra
    -Wpedantic
    -Wconversion
    -Wshadow
    -Wcast-align
    -Wstrict-prototypes
    -Wmissing-prototypes
    -Wformat=2
)

if(INKCELL_ENABLE_ASAN)
    target_compile_options(inkcell_options INTERFACE -fsanitize=address)
    target_link_options(inkcell_options INTERFACE -fsanitize=address)
endif()

# -fno-sanitize-recover because UBSan otherwise prints a diagnostic and carries on, so the test
# that found the undefined behaviour still passes and CI still goes green.
if(INKCELL_ENABLE_UBSAN)
    target_compile_options(inkcell_options INTERFACE
                           -fsanitize=undefined -fno-sanitize-recover=undefined)
    target_link_options(inkcell_options INTERFACE -fsanitize=undefined)
endif()

include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/sources.cmake)
add_library(inkcell STATIC ${INKCELL_SOURCES})

target_include_directories(inkcell PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
# Private, so a consumer does not inherit a search path into src/: the one header down there
# that several files share (src/fb/list_internal.h) is included by its neighbours and is not
# part of the surface.
target_include_directories(inkcell PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/fb)
# And src/theme, for the one seam the generated emoji pack is compiled against.
target_include_directories(inkcell PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/src/theme)

# Text-sized emoji kept drawn, 4 KB a slot; 0 keeps none. See inkcell_fb_emoji_cached().
set(INKCELL_EMOJI_CACHE_SLOTS 64 CACHE STRING "Text-sized emoji the fb backend keeps drawn")
target_compile_definitions(inkcell PRIVATE INKCELL_EMOJI_CACHE_SLOTS=${INKCELL_EMOJI_CACHE_SLOTS})

if(INKCELL_EMOJI)
    target_sources(inkcell PRIVATE ${INKCELL_SOURCE_EMOJI_PACK})
else()
    target_sources(inkcell PRIVATE ${INKCELL_SOURCE_EMOJI_NONE})
endif()
# PRIVATE: no inkcell public header includes an inkwell one, so a consumer does not need
# inkwell's include path to use this. CMake still propagates the *link* requirement, which a
# static library does need.
target_link_libraries(inkcell PRIVATE inkcell_options inkwell::inkwell)

# SDL2, for the window backend - optional by *presence*, the same arrangement inkwell has for
# Mbed TLS. `INKCELL_HAVE_SDL` is what src/sdl/sdl.c switches on, and without the library that
# file compiles to a backend which reports itself unavailable and refuses to init, so a plain
# clone is still a complete, buildable, testable inkcell. INKCELL_WITH_SDL=OFF forces it off on
# a machine that has SDL2 but is building for one that does not.
#
# PUBLIC on the definition, not on the link: the definition reaches inkcell's own tests, which
# need to know whether there is a backend to exercise, while nothing in a *consumer's* include
# path names an SDL type - include/inkcell/ui/sdl.h is deliberately free of SDL.h, exactly as
# inkcell/ui/fb.h is of <linux/fb.h>. See scripts/check-platform.py.
option(INKCELL_WITH_SDL "Build the SDL window backend when SDL2 is present" ON)
if(INKCELL_WITH_SDL)
    find_package(SDL2 QUIET)
    if(NOT SDL2_FOUND)
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(SDL2 QUIET IMPORTED_TARGET sdl2)
            if(SDL2_FOUND)
                add_library(SDL2::SDL2 ALIAS PkgConfig::SDL2)
            endif()
        endif()
    endif()
endif()
if(INKCELL_WITH_SDL AND SDL2_FOUND)
    target_compile_definitions(inkcell PUBLIC INKCELL_HAVE_SDL)
    target_link_libraries(inkcell PUBLIC SDL2::SDL2)
    # On a Mac the window's title bar is painted to match the tab strip under it, which is
    # AppKit's to do and so the one Objective-C file here. See src/sdl/sdl_cocoa.h.
    if(APPLE)
        enable_language(OBJC)
        target_sources(inkcell PRIVATE src/sdl/sdl_cocoa.m)
        target_link_libraries(inkcell PUBLIC "-framework Cocoa")
    endif()
    message(STATUS "inkcell: SDL window backend enabled")
else()
    message(STATUS
        "inkcell: no SDL2, so inkcell/ui/sdl.h reports the window backend unavailable")
endif()

# DRM/KMS, for the kms backend - Linux's, and spoken through the kernel's own uapi headers
# rather than libdrm, so there is nothing to link. `INKCELL_HAVE_KMS` is what src/kms/kms.c
# switches on; without the headers it refuses, as the SDL backend does without SDL2. PUBLIC for
# the same reason INKCELL_HAVE_SDL is: inkcell's tests ask whether there is a backend to try.
if(CMAKE_SYSTEM_NAME STREQUAL "Linux")
    include(CheckIncludeFile)
    check_include_file("drm/drm_mode.h" INKCELL_HAVE_DRM_HEADERS)
endif()
if(INKCELL_HAVE_DRM_HEADERS)
    target_compile_definitions(inkcell PUBLIC INKCELL_HAVE_KMS)
    message(STATUS "inkcell: KMS backend enabled")
else()
    message(STATUS "inkcell: no DRM headers, so inkcell/ui/kms.h reports the KMS backend unavailable")
endif()

add_library(inkcell::inkcell ALIAS inkcell)

if(INKCELL_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()

if(INKCELL_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
