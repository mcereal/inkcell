#define _POSIX_C_SOURCE 200809L

/*
 * A capture over a surface the caller describes: inkcell_capture_open_surface().
 *
 * Held here: that it refuses a page the drawing layer would not draw into correctly, and that a
 * 16-bit page comes out as the 32-bit one would, quantised. Not to the bit everywhere - an
 * anti-aliased edge blends against the 16-bit pixel already under it, so it rounds from coarser
 * numbers - but only at edges, and only by a few steps of a 5- or 6-bit channel. Rendered over
 * the whole gallery, that is a small share of pixels and never more than a handful of steps;
 * the bound below is that, with room.
 */
#define SURFACE_MAX_STEPS 6 /* summed over the three channels */
#define SURFACE_MAX_DIFFER_PCT 5U

#include "framework/inkcell_test.h"

#include "inkcell/ui/fb_capture.h"
#include "inkcell/ui/fb_draw.h"
#include "inkcell/ui/widgets.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>

#define PAGE_W 320U
#define PAGE_H 240U

INKCELL_TEST_CASE(capture_open_surface_refuses_what_it_cannot_draw, unit) {
    static uint8_t pixels[PAGE_W * PAGE_H * 2U];
    const struct inkcell_surface good = {.pixels = pixels,
                                         .size = sizeof pixels,
                                         .width = PAGE_W,
                                         .height = PAGE_H,
                                         .stride = PAGE_W * 2U,
                                         .bytes_per_pixel = 2U};
    struct inkcell_capture *capture = NULL;

    struct inkcell_surface s = good;
    s.bytes_per_pixel = 1U;
    INKCELL_TEST_FAIL_IF(inkcell_capture_open_surface(&capture, &s, 0) != -EINVAL,
                         "a depth the drawing layer does not write was taken");
    s = good;
    s.format.bits_per_pixel = 32U;
    INKCELL_TEST_FAIL_IF(inkcell_capture_open_surface(&capture, &s, 0) != -EINVAL,
                         "a format that disagrees with the pixel size was taken");
    s = good;
    s.stride = PAGE_W * 2U - 1U;
    INKCELL_TEST_FAIL_IF(inkcell_capture_open_surface(&capture, &s, 0) != -EINVAL,
                         "a stride shorter than a row was taken");
    s = good;
    s.size = sizeof pixels - 1U;
    INKCELL_TEST_FAIL_IF(inkcell_capture_open_surface(&capture, &s, 0) != -EINVAL,
                         "a geometry larger than the memory was taken");
    s = good;
    s.pixels = NULL;
    INKCELL_TEST_FAIL_IF(inkcell_capture_open_surface(&capture, &s, 0) != -EINVAL,
                         "no memory was taken");
    INKCELL_TEST_FAIL_IF(inkcell_capture_open_surface(&capture, NULL, 0) != -EINVAL,
                         "no surface was taken");

    INKCELL_TEST_FAIL_IF(inkcell_capture_open_surface(&capture, &good, 0) != 0,
                         "a 16-bit page was refused");
    const struct inkcell_draw_state *state = inkcell_capture_state(capture);
    INKCELL_TEST_FAIL_IF_CLEANUP(
        state->surface.bytes_per_pixel != 2U || state->surface.format.bits_per_pixel != 16U,
        inkcell_capture_close(capture), "the page is not the 16-bit one asked for");
    inkcell_capture_close(capture);
    /* The memory is the caller's: closing must not have freed it, which a sanitiser would see. */
    pixels[0] = 1U;
    record_success(test_name);
}

/* A screen of the commonest things: chrome, a list with icons, switches and text, a button. */
static void surface_render(struct inkcell_draw_state *state, const void *snapshot, void *ctx) {
    (void)snapshot;
    (void)ctx;
    inkcell_fb_clear(state, inkcell_fb_color(state, INKCELL_COLOR_BG));
    struct inkcell_fb_layout layout = inkcell_fb_layout_begin(state, false, true);
    const struct inkcell_fb_app_bar bar = {.title = "Surface"};
    inkcell_fb_draw_app_bar(state, &layout, &bar);
    static const char *const names[] = {"Alpha", "Bravo", "Charlie", "Delta", "Echo"};
    struct inkcell_fb_list list = inkcell_fb_list_begin(&layout, 5U, 2U);
    uint32_t i = 0U;
    while (inkcell_fb_list_next(&list, &i)) {
        struct inkcell_fb_switch sw = {
            .id = 0x5100U + i, .family = INKCELL_FAMILY_PRIMARY, .on = (i % 2U) == 0U};
        const struct inkcell_fb_list_item item = {
            .text = names[i],
            .value = "-71 dBm",
            .leading = {.kind = INKCELL_FB_LEADING_ICON, .icon = INKCELL_ICON_SETTINGS},
            .trailing = {.kind = INKCELL_FB_TRAILING_SWITCH, .sw = &sw},
        };
        inkcell_fb_list_item(state, &list, i, &item);
    }
}

static int channel_delta(unsigned a, unsigned b) {
    return a > b ? (int)(a - b) : (int)(b - a);
}

INKCELL_TEST_CASE(capture_open_surface_draws_rgb565_as_the_32_bit_page_quantised, unit) {
    struct inkcell_capture *wide = NULL;
    INKCELL_TEST_FAIL_IF(inkcell_capture_open(&wide, PAGE_W, PAGE_H, INKCELL_SCALE(2)) != 0,
                         "no 32-bit page");
    uint8_t *pixels = calloc(1U, (size_t)PAGE_W * PAGE_H * 2U);
    const struct inkcell_surface s = {.pixels = pixels,
                                      .size = (size_t)PAGE_W * PAGE_H * 2U,
                                      .width = PAGE_W,
                                      .height = PAGE_H,
                                      .stride = PAGE_W * 2U,
                                      .bytes_per_pixel = 2U};
    struct inkcell_capture *narrow = NULL;
    INKCELL_TEST_FAIL_IF_CLEANUP(
        pixels == NULL || inkcell_capture_open_surface(&narrow, &s, INKCELL_SCALE(2)) != 0,
        (inkcell_capture_close(wide), free(pixels)), "no 16-bit page");

    const struct inkcell_fb_app app = {.render = surface_render};
    struct inkcell_capture *pages[] = {wide, narrow};
    for (size_t p = 0U; p < 2U; ++p) {
        struct inkcell_draw_state *state = inkcell_capture_state(pages[p]);
        inkcell_capture_set_theme(pages[p], inkcell_theme_by_id("dark"));
        inkcell_capture_set_scale(pages[p], INKCELL_SCALE(2));
        inkcell_fb_set_app(state, &app);
        inkcell_fb_state_set_now(state, 1000U);
        inkcell_capture_render(pages[p], NULL);
    }

    uint32_t w = 0U;
    uint32_t h = 0U;
    size_t stride = 0U;
    const uint8_t *page32 = inkcell_capture_pixels(wide, &w, &h, &stride);
    size_t differ = 0U;
    int worst = 0;
    for (uint32_t y = 0U; y < PAGE_H; ++y) {
        for (uint32_t x = 0U; x < PAGE_W; ++x) {
            const uint8_t *px = page32 + (size_t)y * stride + (size_t)x * 4U;
            const unsigned r5 = px[2] >> 3, g6 = px[1] >> 2, b5 = px[0] >> 3;
            const uint8_t *q = pixels + ((size_t)y * PAGE_W + x) * 2U;
            const unsigned word = (unsigned)q[0] | ((unsigned)q[1] << 8);
            const int d = channel_delta(r5, (word >> 11) & 0x1FU) +
                          channel_delta(g6, (word >> 5) & 0x3FU) + channel_delta(b5, word & 0x1FU);
            if (d != 0) {
                ++differ;
                worst = d > worst ? d : worst;
            }
        }
    }
    inkcell_capture_close(narrow);
    inkcell_capture_close(wide);
    free(pixels);

    INKCELL_TEST_FAIL_IF(worst > SURFACE_MAX_STEPS,
                         "a 16-bit pixel is further from the 32-bit page than an edge's rounding");
    INKCELL_TEST_FAIL_IF(differ * 100U > (size_t)PAGE_W * PAGE_H * SURFACE_MAX_DIFFER_PCT,
                         "more of the 16-bit page differs than its edges");
    record_success(test_name);
}
