/*
 * The golden sheet, drawn on the chip.
 *
 * Each page is rendered exactly as examples/gallery/main.c renders it for the manifest - the
 * scene's own page size, the theme, the scale pinned after it, the locale pinned to English, the
 * clock named rather than read, a second frame after a scene's settling time - and hashed the
 * same way, FNV-1a over the visible rows. The manifest is compiled in, so the board needs no
 * filesystem: it compares each page with its line as it goes and says which differ.
 */
#include "gallery.h"

#include "inkcell/i18n/strings.h"
#include "inkcell/ui/fb_capture.h"
#include "inkcell/ui/theme.h"
#include "inkwell/base/env.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <string.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

extern const char manifest_start[] asm("_binary_manifest_txt_start");

/* The scales the sheet is taken at, as examples/gallery/main.c's k_scales. */
static const int k_scales[] = {INKCELL_SCALE(3), INKCELL_SCALE(4)};

static uint64_t digest(const uint8_t *pixels, uint32_t width, uint32_t height, size_t stride) {
    uint64_t hash = 1469598103934665603ULL;
    for (uint32_t row = 0U; row < height; ++row) {
        const uint8_t *p = pixels + (size_t)row * stride;
        for (size_t i = 0U; i < (size_t)width * 4U; ++i) {
            hash ^= p[i];
            hash *= 1099511628211ULL;
        }
    }
    return hash;
}

static void render(struct inkcell_draw_state *state, const void *snapshot, void *ctx) {
    (void)ctx;
    ((const struct gallery_scene *)snapshot)->render(state);
    inkcell_fb_set_focus_map(state, NULL);
}

/* The next page line of the manifest, or NULL at its end: comments and blank lines skipped. */
static const char *next_line(const char **at, char *line, size_t size) {
    while (**at != '\0') {
        const char *end = strchr(*at, '\n');
        const size_t len = end != NULL ? (size_t)(end - *at) : strlen(*at);
        const char *start = *at;
        *at = end != NULL ? end + 1 : start + len;
        if (len == 0U || start[0] == '#') {
            continue;
        }
        const size_t n = len < size - 1U ? len : size - 1U;
        memcpy(line, start, n);
        line[n] = '\0';
        return line;
    }
    return NULL;
}

/* One page as a manifest line, or a negative errno. */
static int page(const struct gallery_scene *scene, const struct inkcell_theme *theme, int scale,
                char *line, size_t size) {
    const uint32_t w = scene->width != 0U ? scene->width : INKCELL_CAPTURE_WIDTH;
    const uint32_t h = scene->height != 0U ? scene->height : INKCELL_CAPTURE_HEIGHT;
    struct inkcell_capture *capture = NULL;
    const int rc = inkcell_capture_open(&capture, w, h, scale);
    if (rc < 0) {
        return rc;
    }
    inkcell_capture_set_theme(capture, theme);
    inkcell_capture_set_scale(capture, scale);
    struct inkcell_draw_state *state = inkcell_capture_state(capture);
    inkcell_fb_set_app(state, &(struct inkcell_fb_app){.render = render});
    inkcell_fb_state_set_now(state, GALLERY_CLOCK_MS);
    inkcell_capture_render(capture, scene);
    if (scene->settle_ms > 0U) {
        inkcell_capture_advance(capture, scene->settle_ms);
        inkcell_capture_render(capture, scene);
    }
    uint32_t width = 0U;
    uint32_t height = 0U;
    size_t stride = 0U;
    const uint8_t *pixels = inkcell_capture_pixels(capture, &width, &height, &stride);
    if (pixels != NULL) {
        snprintf(line, size, "%s %s %d %" PRIu32 "x%" PRIu32 " %016llx", scene->name, theme->id,
                 scale, width, height, (unsigned long long)digest(pixels, width, height, stride));
    }
    inkcell_capture_close(capture);
    return pixels != NULL ? 0 : -EIO;
}

void app_main(void) {
    inkwell_env_set_prefix("INKCELL_GALLERY");
    gallery_i18n_install();
    inkcell_i18n_init();
    (void)inkcell_i18n_set_locale("en");

    size_t scene_count = 0U;
    const struct gallery_scene *scenes = gallery_scenes(&scene_count);
    const char *at = manifest_start;
    unsigned pages = 0U;
    unsigned differ = 0U;
    unsigned skipped = 0U;
    const int64_t start = esp_timer_get_time();

    for (size_t s = 0U; s < scene_count; ++s) {
        for (size_t t = 0U; t < inkcell_theme_count(); ++t) {
            const struct inkcell_theme *theme = inkcell_theme_at(t);
            for (size_t k = 0U; k < sizeof k_scales / sizeof k_scales[0]; ++k) {
                const int scale = inkcell_theme_clamp_scale(theme, k_scales[k]);
                char got[160] = "";
                char want[160];
                const int rc = page(&scenes[s], theme, scale, got, sizeof got);
                const char *line = next_line(&at, want, sizeof want);
                ++pages;
                if (rc == -ENOMEM) {
                    /* A page larger than the board's PSRAM - the wide scenes are 6 and 11 MB -
                       is one this board cannot hold, not one that drew differently. */
                    ++skipped;
                    printf("SKIPPED %s@%s@%d: no memory for its page\n", scenes[s].name, theme->id,
                           scale);
                } else if (rc < 0 || line == NULL || strcmp(got, line) != 0) {
                    ++differ;
                    printf("DIFFERS %s@%s@%d (%d)\n  got  %s\n  want %s\n", scenes[s].name,
                           theme->id, scale, rc, got, line != NULL ? line : "(manifest ended)");
                }
                vTaskDelay(1); /* the idle task feeds the watchdog */
            }
        }
    }
    char spare[160];
    if (next_line(&at, spare, sizeof spare) != NULL) {
        ++differ;
        printf("DIFFERS the manifest has more pages than the gallery draws\n");
    }

    /* Said again every few seconds: the S3's USB console drops what is printed before a host
       has the port open. */
    for (;;) {
        printf("inkcell golden: %u pages, %u differ, %u skipped for memory (%lld s)\n", pages,
               differ, skipped, (long long)((esp_timer_get_time() - start) / 1000000));
        vTaskDelay(pdMS_TO_TICKS(3000));
    }
}
