
// wurm_platform.h

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

#ifndef WURM_PLATFORM_H
#define WURM_PLATFORM_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "PNO_ABI.h"
#include "rect.h"

enum
{
    WURM_POINTER_LEFT  = 1u,
    WURM_POINTER_RIGHT = 2u
};

typedef struct
{
    uint8_t *pixels;
    uint32_t width, height, pitch;

} WurmSurface;

typedef struct
{
    WurmSurface *target;

} WurmRenderer;

typedef struct
{
    bool keys[PNO_KEY_COUNT], key_pressed[PNO_KEY_COUNT], key_released[PNO_KEY_COUNT];
    int32_t mouse_x, mouse_y;
    bool mouse_left, mouse_right, mouse_left_pressed, mouse_left_released, mouse_right_pressed, mouse_right_released;
    bool quit_requested;

} WurmInputState;

extern WurmRenderer g_wurm_renderer;

bool wurm_platform_init(const KernelServices *services);
void wurm_platform_shutdown(void);
void wurm_platform_begin_frame(uint32_t delta_ticks);
void wurm_platform_end_frame(void);
uint32_t wurm_platform_ticks(void);
const WurmInputState *wurm_platform_input(void);
bool wurm_platform_key_down(uint32_t key);
bool wurm_platform_key_pressed(uint32_t key);
bool wurm_platform_key_released(uint32_t key);
bool wurm_platform_mouse_left(void);
bool wurm_platform_mouse_left_pressed(void);
bool wurm_platform_mouse_right(void);
bool wurm_platform_mouse_right_pressed(void);
int32_t wurm_platform_mouse_x(void);
int32_t wurm_platform_mouse_y(void);
bool wurm_platform_quit_requested(void);
void wurm_platform_handle_event(const PNO_Event *event);
WurmRenderer *wurm_platform_renderer(void);
void wurm_platform_clear(uint8_t color);
void wurm_platform_palette_set(uint8_t index, uint8_t red, uint8_t green, uint8_t blue);
void wurm_platform_putpixel(WurmSurface *surface, uint32_t x, uint32_t y, uint8_t color);
void wurm_platform_fill_scanline(uint8_t *destination, uint8_t color, size_t count);
void wurm_platform_draw_rect(WurmRenderer *renderer, const Rect *rect);
void wurm_platform_draw_char(WurmRenderer *renderer, uint32_t x, uint32_t y, char c, uint8_t color);
void wurm_platform_draw_text(WurmRenderer *renderer, uint32_t x, uint32_t y, const char *text, uint8_t color);
void wurm_platform_audio_enable(bool enabled);
bool wurm_platform_audio_enabled(void);
void wurm_platform_audio_play(uint32_t frequency, uint32_t duration_ticks);
void wurm_platform_audio_stop(void);
bool wurm_platform_audio_pcm_start(PNO_AudioPCMFillFn callback, void *user_data);
void wurm_platform_audio_pcm_stop(void);
void wurm_platform_audio_set_frequency(uint32_t frequency);

bool wurm_platform_request_exit(void);

#endif
