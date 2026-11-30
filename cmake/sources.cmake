# The library's sources, in one place for the two builds that compile them: CMakeLists.txt's
# add_library() and the ESP-IDF component (cmake/esp-idf.cmake). Absolute, so either can use
# them from wherever it is configured. The emoji pack is not here: whether it is compiled in is
# each build's setting (INKCELL_SOURCE_EMOJI_PACK or INKCELL_SOURCE_EMOJI_NONE).
set(INKCELL_ROOT ${CMAKE_CURRENT_LIST_DIR}/..)
set(INKCELL_SOURCES
    # the vocabulary: colours by role, shapes, metrics, fonts, icons, emoji
    ${INKCELL_ROOT}/src/theme/theme.c
    ${INKCELL_ROOT}/src/theme/tint.c
    ${INKCELL_ROOT}/src/theme/text.c
    ${INKCELL_ROOT}/src/theme/font.c
    ${INKCELL_ROOT}/src/theme/font5x7.c
    ${INKCELL_ROOT}/src/theme/font_ui.c
    ${INKCELL_ROOT}/src/theme/icon.c
    ${INKCELL_ROOT}/src/theme/emoji.c
    ${INKCELL_ROOT}/src/theme/emoji_raster.c
    # the glyph tables scripts/gen-{emoji,icons,font}.py write. 42k lines and none of it read
    # by a human, which is why it is its own directory: a count of this codebase should be a
    # count of what somebody wrote. The emoji pack is added by each build, when it asks.
    ${INKCELL_ROOT}/src/generated/font_ui_glyphs.c
    ${INKCELL_ROOT}/src/generated/font_ui_bold_glyphs.c
    ${INKCELL_ROOT}/src/generated/icon_glyphs.c
    # measuring in cells, easing curves, chart arithmetic, press-to-panel timing
    ${INKCELL_ROOT}/src/layout.c
    ${INKCELL_ROOT}/src/anim.c
    ${INKCELL_ROOT}/src/density.c
    ${INKCELL_ROOT}/src/pager.c
    ${INKCELL_ROOT}/src/vector.c
    # where a screen's parts go in the room it was given, and how much room that is as a class
    # rather than a pixel count. No backend in it, for src/layout.c's reason.
    ${INKCELL_ROOT}/src/stack.c
    # where a body has got to, in pixels rather than in rows - and the rubber band at its ends
    ${INKCELL_ROOT}/src/scroll.c
    ${INKCELL_ROOT}/src/trend.c
    ${INKCELL_ROOT}/src/latency.c
    # the on-screen keyboard's model: the grid, the panel ring, the edits. No drawing, which is
    # what lets the whole thing be tested without a panel.
    ${INKCELL_ROOT}/src/keyboard.c
    # the keyboard a finger types on: its rows, which key a point is on, what a press is.
    ${INKCELL_ROOT}/src/touch_keyboard.c
    # where the d-pad goes: the rectangles a frame drew, and which one lies in a given
    # direction. A model for the keyboard's reason - no panel in it, and a second backend
    # resolving a press wants the same answer.
    ${INKCELL_ROOT}/src/focus.c
    ${INKCELL_ROOT}/src/pointer.c
    # a finger: a tap or a drag, over the pointer rules
    ${INKCELL_ROOT}/src/touch.c
    # evdev to a key, and the button profile of the device under it
    ${INKCELL_ROOT}/src/input/input.c
    ${INKCELL_ROOT}/src/input/key.c
    ${INKCELL_ROOT}/src/input/input_profile.c
    # a force-feedback motor on an evdev node: a phone's actuator, a gamepad's rumble
    ${INKCELL_ROOT}/src/input/haptic.c
    # the framebuffer backend: the panel, the primitives, and the components above them
    ${INKCELL_ROOT}/src/fb/fb.c
    ${INKCELL_ROOT}/src/fb/fb_draw.c
    ${INKCELL_ROOT}/src/fb/fb_capture.c
    ${INKCELL_ROOT}/src/fb/headless.c
    # the panel through DRM/KMS: the same frame, copied into a dumb buffer and flipped. Always
    # compiled; without the kernel's DRM headers it is the refusing stub at the top of the file.
    ${INKCELL_ROOT}/src/kms/kms.c
    # what changed since the last frame. Not fb.c's, because a texture upload asks the same
    # question and must not have to link the file that includes <linux/fb.h> to ask it.
    ${INKCELL_ROOT}/src/fb/fb_damage.c
    # what is drawn over a frame rather than in it: the box, the travel, the scrim, the stack
    ${INKCELL_ROOT}/src/fb/overlay.c
    ${INKCELL_ROOT}/src/fb/widgets_bubble.c
    ${INKCELL_ROOT}/src/fb/widgets_button.c
    ${INKCELL_ROOT}/src/fb/widgets_card.c
    ${INKCELL_ROOT}/src/fb/widgets_stat.c
    ${INKCELL_ROOT}/src/fb/widgets_chrome.c
    ${INKCELL_ROOT}/src/fb/widgets_control.c
    ${INKCELL_ROOT}/src/fb/widgets_focus.c
    ${INKCELL_ROOT}/src/fb/widgets_grid.c
    ${INKCELL_ROOT}/src/fb/widgets_item.c
    ${INKCELL_ROOT}/src/fb/widgets_keyboard.c
    ${INKCELL_ROOT}/src/fb/widgets_touch_keyboard.c
    ${INKCELL_ROOT}/src/fb/widgets_list.c
    ${INKCELL_ROOT}/src/fb/widgets_meter.c
    ${INKCELL_ROOT}/src/fb/widgets_scaffold.c
    ${INKCELL_ROOT}/src/fb/widgets_scroll.c
    ${INKCELL_ROOT}/src/fb/widgets_overlay.c
    # the window backend: the same frame, uploaded to a texture instead of copied to a panel.
    # Always compiled; without SDL2 it is the refusing stub at the top of the file.
    ${INKCELL_ROOT}/src/sdl/sdl.c
    # the catalog mechanism and inkcell's own twenty-three strings
    ${INKCELL_ROOT}/src/i18n/strings.c
    # the one leaf left here: a QR matrix is bits to draw, so it is the toolkit's. The clock,
    # the log, the environment knobs, the whole-file read and the UTF-8 helpers went to inkwell,
    # which is where they always belonged - none of them was ever about drawing.
    ${INKCELL_ROOT}/src/utils/qr.c
    # a picture fitted into a box, and its pixels scaled to that size
    ${INKCELL_ROOT}/src/image.c
)
set(INKCELL_SOURCE_EMOJI_PACK ${INKCELL_ROOT}/src/generated/emoji_pack.c)
set(INKCELL_SOURCE_EMOJI_NONE ${INKCELL_ROOT}/src/theme/emoji_builtin_none.c)
