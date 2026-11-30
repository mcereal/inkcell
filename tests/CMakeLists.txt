# One binary built from many translation units: a framework and one file per subject area under
# suites/.
#
# Cases register themselves from constructors (see framework/inkcell_test.h), which is why the
# suite files are listed here directly instead of being collected into a static library first: a
# linker is free to drop library members nothing references, and it would take every test inside
# them with it, silently. Add a new suite file to INKCELL_TEST_SUITES and it runs.
set(INKCELL_TEST_SUITES
    suites/ui_anim.c
    suites/ui_app_bar.c
    suites/ui_bubble.c
    suites/ui_capture_surface.c
    suites/ui_damage.c
    suites/ui_density.c
    suites/ui_dashboard.c
    suites/ui_focus.c
    suites/ui_pointer.c
    suites/ui_touch.c
    suites/ui_focus_ring.c
    suites/ui_focus_widgets.c
    suites/ui_frame.c
    suites/ui_grid.c
    suites/ui_headless.c
    suites/ui_kms.c
    suites/ui_dial.c
    suites/ui_steps.c
    suites/ui_elevation.c
    suites/ui_emoji.c
    suites/ui_fab.c
    suites/ui_icon.c
    suites/ui_image.c
    suites/ui_haptic.c
    suites/ui_input_buttons.c
    suites/ui_input_profile.c
    suites/ui_input_repeat.c
    suites/ui_interaction.c
    suites/ui_keyboard.c
    suites/ui_layout.c
    suites/ui_list_glide.c
    suites/ui_list_style.c
    suites/ui_overlay.c
    suites/ui_pager.c
    suites/ui_scaffold.c
    suites/ui_scroll.c
    suites/ui_sdl.c
    suites/ui_shapes.c
    suites/ui_stack.c
    suites/ui_text.c
    suites/ui_touch_keyboard.c
    suites/ui_theme.c
    suites/ui_type.c
    suites/ui_vector.c
    suites/ui_view.c
)
if(WIN32)
    list(APPEND INKCELL_TEST_SUITES suites/ui_input_windows.c)
endif()

add_executable(inkcell_tests
    framework/inkcell_test.c
    support/emoji_support.c
    ${INKCELL_TEST_SUITES}
)

# Without a pack compiled into the library the suite hands the same one over at run time; see
# support/emoji_support.c. It needs the generated file and the seam it is compiled against.
if(NOT INKCELL_EMOJI)
    target_compile_definitions(inkcell_tests PRIVATE INKCELL_TEST_EMOJI_HANDED_OVER)
    target_include_directories(inkcell_tests PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../src/generated
        ${CMAKE_CURRENT_SOURCE_DIR}/../src/theme)
endif()

target_include_directories(inkcell_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(inkcell_tests PRIVATE inkcell inkwell::inkwell inkcell_options)

add_test(NAME inkcell_unit COMMAND inkcell_tests)
set_tests_properties(inkcell_unit PROPERTIES LABELS unit)

# The checks a compiler has no opinion about: a renderer that spells out a word is the thing the
# string catalog exists to prevent, and a public header that names a platform's types is the
# thing that stops this being a toolkit.
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME inkcell_hardcoded_strings
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/check-strings.py)
    set_tests_properties(inkcell_hardcoded_strings PROPERTIES LABELS unit)

    # And the third: a public header that includes <linux/fb.h> is a toolkit that has decided,
    # on behalf of every application, which platform it draws on.
    add_test(NAME inkcell_platform_headers
             COMMAND ${Python3_EXECUTABLE} ${CMAKE_CURRENT_SOURCE_DIR}/../scripts/check-platform.py)
    set_tests_properties(inkcell_platform_headers PROPERTIES LABELS unit)

    # What an editor's SVG becomes as inkvec (scripts/svg2inkvec.py).
    add_test(NAME inkcell_svg2inkvec
             COMMAND ${Python3_EXECUTABLE} -I ${CMAKE_CURRENT_SOURCE_DIR}/svg2inkvec_test.py)
    set_tests_properties(inkcell_svg2inkvec PROPERTIES LABELS unit)
endif()

# ---- the golden sheet -------------------------------------------------------------------------
#
# The gallery renders every component and this checks that what came out is what came out last
# time. It is the only test the widgets under src/fb/widgets_*.c have: "the button looks
# right" is not a unit test anybody can write, and "the button looks like it did, and here is
# the picture of what changed" is.
#
# A digest rather than committed images, because a page is 1024x768 and hundreds of them in git
# would be binary every clone pays for. When one differs, `make gallery`
# produces the pictures to look at; CI uploads them for the same reason.
#
# The manifest is of the default build, pack compiled in: with INKCELL_EMOJI OFF every emoji on
# every page is a replacement box, and a digest of that is a test of nothing.
if(TARGET inkcell_gallery AND INKCELL_EMOJI)
    add_test(NAME inkcell_golden
             COMMAND inkcell_gallery --check ${CMAKE_CURRENT_SOURCE_DIR}/golden/manifest.txt)
    set_tests_properties(inkcell_golden PROPERTIES LABELS golden)
endif()
