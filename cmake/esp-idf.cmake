# inkcell as an ESP-IDF component: what CMakeLists.txt does instead of the rest of itself when
# ESP-IDF's build includes it (ESP_PLATFORM is set). Put the repository under a project's
# components/ as inkcell, beside inkwell (whose base/ is a component the same way), and
# `REQUIRES inkcell`.
#
# Every source the host build compiles. The fb, KMS, evdev and SDL backends compile to the
# "unavailable" answers they give on any system without /dev/fb0, DRM or SDL, which an ESP32 is;
# a program draws through the capture page (inkcell/ui/fb_capture.h) and hands its pixels to
# its own panel. inkwell's component holds base/ alone, and the input and backend code that
# calls the loop is linked only by a program that calls it.
#
# The emoji pack is about 1.2 MB of flash, more than many boards' whole app partition, so it is
# off unless the project sets INKCELL_EMOJI. Without it an emoji draws as nothing, as on the
# host's -DINKCELL_EMOJI=OFF, and a pack can still be handed over at run time.
include(${CMAKE_CURRENT_LIST_DIR}/sources.cmake)
if(INKCELL_EMOJI)
    set(inkcell_emoji ${INKCELL_SOURCE_EMOJI_PACK})
else()
    set(inkcell_emoji ${INKCELL_SOURCE_EMOJI_NONE})
endif()
idf_component_register(
    SRCS ${INKCELL_SOURCES} ${inkcell_emoji}
    INCLUDE_DIRS ${INKCELL_ROOT}/include
    PRIV_INCLUDE_DIRS ${INKCELL_ROOT}/src/fb ${INKCELL_ROOT}/src/theme
    REQUIRES inkwell)
# The host's warnings but two: ESP-IDF's own headers use asm and #include_next, so this build is
# gnu17 without -Wpedantic. The host builds hold the code to strict C17.
target_compile_options(${COMPONENT_LIB} PRIVATE
    -std=gnu17 -Wall -Wextra -Wconversion -Wshadow -Wcast-align -Wstrict-prototypes
    -Wmissing-prototypes -Wformat=2)
