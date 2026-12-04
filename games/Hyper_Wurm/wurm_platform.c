
// wurm_platform.c

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

#include "wurm_platform.h"
#include "libc_compat.h"  // IWYU pragma: keep
#include "font.h"

#define WURM_SCREEN_WIDTH  320u
#define WURM_SCREEN_HEIGHT 240u


typedef struct
{
    const KernelServices *services;
    PNO_Surface pno_surface;
    WurmSurface surface;
    WurmInputState input;
    uint32_t ticks;
    bool initialized;
    bool audio_enabled;

} WurmPlatform;

static WurmPlatform platform;
WurmRenderer g_wurm_renderer;


bool wurm_platform_init(const KernelServices *services)
{
    if (services == NULL || PNO_ABI_ValidateServices(services) != PNO_ABI_OK) return false;
    if ((services->capabilities & PNO_CAP_VIDEO) == 0u || services->video_get_surface == NULL || services->video_clear == NULL) return false;

    memset(&platform, 0, sizeof(platform));
    memset(&g_wurm_renderer, 0, sizeof(g_wurm_renderer));

    platform.services = services;
    platform.pno_surface.struct_size = sizeof(platform.pno_surface);

    if (services->video_get_surface(services->context, &platform.pno_surface) != 0) goto fail;

    if (platform.pno_surface.struct_size < sizeof(PNO_Surface) || platform.pno_surface.pixel_format != PNO_PIXEL_INDEX8 || platform.pno_surface.pixels == NULL
        || platform.pno_surface.width != WURM_SCREEN_WIDTH || platform.pno_surface.height != WURM_SCREEN_HEIGHT || platform.pno_surface.pitch < platform.pno_surface.width) goto fail;

    platform.surface.pixels = platform.pno_surface.pixels;
    platform.surface.width = platform.pno_surface.width;
    platform.surface.height = platform.pno_surface.height;
    platform.surface.pitch = platform.pno_surface.pitch;
    g_wurm_renderer.target = &platform.surface;
    platform.audio_enabled = services->audio_get_enabled != NULL && services->audio_get_enabled(services->context) != 0;
    platform.initialized = true;

    return true;

fail:
    memset(&platform, 0, sizeof(platform));
    memset(&g_wurm_renderer, 0, sizeof(g_wurm_renderer));
    return false;
}

void wurm_platform_shutdown(void)
{
    memset(&platform, 0, sizeof(platform));
    memset(&g_wurm_renderer, 0, sizeof(g_wurm_renderer));
}

void wurm_platform_begin_frame(uint32_t delta_ticks)
{
    if (platform.initialized) platform.ticks += delta_ticks;
}

void wurm_platform_end_frame(void)
{
    uint32_t i;
    if (!platform.initialized) return;
    for (i = 0u; i < PNO_KEY_COUNT; ++i) { platform.input.key_pressed[i] = false; platform.input.key_released[i] = false; }
    platform.input.mouse_left_pressed = false; platform.input.mouse_left_released = false; platform.input.mouse_right_pressed = false; platform.input.mouse_right_released = false;
}

uint32_t wurm_platform_ticks(void)
{
    return platform.services != NULL && platform.services->get_ticks != NULL ? platform.services->get_ticks(platform.services->context) : platform.ticks;
}

void wurm_platform_handle_event(const PNO_Event *event)
{
    uint32_t code;
    bool down;

    if (!platform.initialized || event == NULL) return;

    switch (event->type)
    {
        case PNO_EVENT_KEY_DOWN:
            code = event->code;
            if (code == 0u || code >= PNO_KEY_COUNT) break;

            if (!platform.input.keys[code]) platform.input.key_pressed[code] = true;
            platform.input.keys[code] = true;
            break;

        case PNO_EVENT_KEY_UP:
            code = event->code;
            if (code == 0u || code >= PNO_KEY_COUNT) break;

            if (platform.input.keys[code]) platform.input.key_released[code] = true;
            platform.input.keys[code] = false;
            break;

        case PNO_EVENT_POINTER_MOVE:
            platform.input.mouse_x = event->x;
            platform.input.mouse_y = event->y;
            break;

        case PNO_EVENT_POINTER_BUTTON:
            down = event->value != 0;

            if (event->code == WURM_POINTER_LEFT)
            {
                if (down && !platform.input.mouse_left) platform.input.mouse_left_pressed = true;
                if (!down && platform.input.mouse_left) platform.input.mouse_left_released = true;
                platform.input.mouse_left = down;
            }
            else if (event->code == WURM_POINTER_RIGHT)
            {
                if (down && !platform.input.mouse_right) platform.input.mouse_right_pressed = true;
                if (!down && platform.input.mouse_right) platform.input.mouse_right_released = true;
                platform.input.mouse_right = down;
            }
            break;

        case PNO_EVENT_QUIT:
            platform.input.quit_requested = true;
            break;

        default:
            break;
    }
}

const WurmInputState *wurm_platform_input(void)
{
    return &platform.input;
}
bool wurm_platform_key_down(uint32_t key)
{
    return platform.initialized && key < PNO_KEY_COUNT && platform.input.keys[key];
}
bool wurm_platform_key_pressed(uint32_t key)
{
    return platform.initialized && key < PNO_KEY_COUNT && platform.input.key_pressed[key];
}
bool wurm_platform_key_released(uint32_t key)
{
    return platform.initialized && key < PNO_KEY_COUNT && platform.input.key_released[key];
}
bool wurm_platform_mouse_left(void)
{
    return platform.initialized && platform.input.mouse_left;
}
bool wurm_platform_mouse_left_pressed(void)
{
    return platform.initialized && platform.input.mouse_left_pressed;
}
bool wurm_platform_mouse_right(void)
{
    return platform.initialized && platform.input.mouse_right;
}
bool wurm_platform_mouse_right_pressed(void)
{
    return platform.initialized && platform.input.mouse_right_pressed;
}
int32_t wurm_platform_mouse_x(void)
{
    return platform.input.mouse_x;
}
int32_t wurm_platform_mouse_y(void)
{
    return platform.input.mouse_y;
}
bool wurm_platform_quit_requested(void)
{
    return platform.input.quit_requested;
}

WurmRenderer *wurm_platform_renderer(void)
{
    return platform.initialized ? &g_wurm_renderer : NULL;
}
void wurm_platform_clear(uint8_t color)
{
    if (platform.initialized && platform.services != NULL && platform.services->video_clear != NULL) platform.services->video_clear(platform.services->context, color);
}
void wurm_platform_palette_set(uint8_t index, uint8_t red, uint8_t green, uint8_t blue)
{
    if (platform.services != NULL && platform.services->video_set_palette != NULL) platform.services->video_set_palette(platform.services->context, index, red, green, blue);
}
void wurm_platform_putpixel(WurmSurface *surface, uint32_t x, uint32_t y, uint8_t color)
{
    if (surface != NULL && surface->pixels != NULL && x < surface->width && y < surface->height) surface->pixels[y * surface->pitch + x] = color;
}

void wurm_platform_fill_scanline(uint8_t *destination, uint8_t color, size_t count)
{
    size_t i;

    if (destination == NULL || count == 0u) return;

    if (platform.initialized && platform.services != NULL && (platform.services->capabilities & PNO_CAP_VIDEO_ACCEL) != 0u)
    {
        platform.services->video_fill8(platform.services->context, destination, color, (uint32_t)count);
        return;
    }
    for (i = 0u; i < count; ++i) destination[i] = color;
}

void wurm_platform_draw_rect(WurmRenderer *renderer, const Rect *rect)
{
    WurmSurface *s; uint32_t w, h, y;

    if (renderer == NULL || renderer->target == NULL || rect == NULL) return;

    s = renderer->target; if (s->pixels == NULL || rect->x >= s->width || rect->y >= s->height) return;
    w = rect->width < s->width - rect->x ? rect->width : s->width - rect->x;
    h = rect->height < s->height - rect->y ? rect->height : s->height - rect->y;

    for (y = 0u; y < h; ++y) wurm_platform_fill_scanline(s->pixels + (rect->y + y) * s->pitch + rect->x, rect->color, w);
}

void wurm_platform_draw_char(WurmRenderer *renderer, uint32_t x, uint32_t y, char c, uint8_t color)
{
    const uint8_t *glyph; uint32_t row, col;

    if (renderer == NULL || renderer->target == NULL || (uint8_t)c < FONT_FIRST_CHAR || (uint8_t)c > FONT_LAST_CHAR) return;

    glyph = &font_table[((uint8_t)c - FONT_FIRST_CHAR) * FONT_GLYPH_SIZE];

    for (row = 0u; row < 8u; ++row)
        for (col = 0u; col < 8u; ++col)
            if ((glyph[row] & (0x80u >> col)) != 0u)
                wurm_platform_putpixel(renderer->target, x + col, y + row, color);
}

void wurm_platform_draw_text(WurmRenderer *renderer, uint32_t x, uint32_t y, const char *text, uint8_t color)
{
    if (renderer == NULL || text == NULL) return;
    while (*text != '\0')
    {
        wurm_platform_draw_char(renderer, x, y, *text++, color);
        x += 8u;
    }
}

void wurm_platform_audio_enable(bool enabled)
{
    if (!platform.initialized || platform.services == NULL) return;
    platform.audio_enabled = enabled; if (platform.services->audio_set_enabled != NULL) platform.services->audio_set_enabled(platform.services->context, enabled);
    if (!enabled) wurm_platform_audio_stop();
}
bool wurm_platform_audio_enabled(void)
{
    return platform.services != NULL && platform.services->audio_get_enabled != NULL ? platform.services->audio_get_enabled(platform.services->context) != 0 : platform.audio_enabled;
}
void wurm_platform_audio_play(uint32_t frequency, uint32_t duration_ticks)
{
    if (platform.initialized && platform.audio_enabled && platform.services != NULL && frequency != 0u && duration_ticks != 0u && platform.services->audio_tone_play != NULL)
        platform.services->audio_tone_play(platform.services->context, frequency, duration_ticks);
}
void wurm_platform_audio_stop(void)
{
    if (platform.services != NULL && platform.services->audio_tone_stop != NULL)
        platform.services->audio_tone_stop(platform.services->context);
}
bool wurm_platform_audio_pcm_start(PNO_AudioPCMFillFn callback, void *user_data)
{
    return platform.initialized && platform.audio_enabled && platform.services != NULL && callback != NULL && platform.services->audio_pcm_start != NULL
    && platform.services->audio_pcm_start(platform.services->context, callback, user_data) == 0;
}
void wurm_platform_audio_pcm_stop(void)
{
    if (platform.services != NULL && platform.services->audio_pcm_stop != NULL)
        platform.services->audio_pcm_stop(platform.services->context);
}
void wurm_platform_audio_set_frequency(uint32_t frequency)
{
    if (platform.initialized && platform.audio_enabled && platform.services != NULL && frequency != 0u && platform.services->audio_tone_set_frequency != NULL)
        platform.services->audio_tone_set_frequency(platform.services->context, frequency);
}

bool wurm_platform_request_exit(void)
{
    const KernelServices *services = platform.services;

    if (services == NULL || services->request_exit == NULL)
        return false;

    return services->request_exit(services->context) == 0;
}
