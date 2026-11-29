
// camera.c

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

#include "camera.h"
#include "wurm_platform.h"

typedef struct
{
    int x;
    int y;

} Vector2i;

typedef struct
{
    int left;
    int right;

    int top;
    int bottom;

} CameraDeadzone;

static const CameraDeadzone deadzone =
{
    .left   = (SCREEN_WIDTH  - DEADZONE_W) / 2,
    .right  = (SCREEN_WIDTH  + DEADZONE_W) / 2,

    .top    = (SCREEN_HEIGHT - DEADZONE_H) / 2,
    .bottom = (SCREEN_HEIGHT + DEADZONE_H) / 2
};

Camera g_camera =
{
    0,
    0
};

static int clamp(int value, int min, int max)
{
    if (value < min)    return min;
    if (value > max)    return max;

    return value;
}

void camera_follow(
    int player_x,
    int player_y,
    int map_width,
    int map_height)
{
    int screen_x = player_x - g_camera.x;
    int screen_y = player_y - g_camera.y;

    int new_camera_x = g_camera.x;
    int new_camera_y = g_camera.y;

    if (screen_x > deadzone.right)      new_camera_x = player_x - deadzone.right;
    else if (screen_x < deadzone.left)  new_camera_x = player_x - deadzone.left;

    if (screen_y > deadzone.bottom)     new_camera_y = player_y - deadzone.bottom;
    else if (screen_y < deadzone.top)   new_camera_y = player_y - deadzone.top;

    new_camera_x = clamp(new_camera_x, 0, map_width - SCREEN_WIDTH);
    new_camera_y = clamp(new_camera_y, 0, map_height - SCREEN_HEIGHT);

    g_camera.x = new_camera_x;
    g_camera.y = new_camera_y;
}

void draw_rect_cam(WurmRenderer *renderer, const Rect *rect, const Camera *camera)
{
    if (renderer == NULL || renderer->target == NULL || rect == NULL || camera == NULL) return;

    WurmSurface *surface = renderer->target;

    int screen_x = (int)rect->x - camera->x;
    int screen_y = (int)rect->y - camera->y;
    int left = screen_x < 0 ? 0 : screen_x;
    int top = screen_y < 0 ? 0 : screen_y;
    int right = screen_x + (int)rect->width;
    int bottom = screen_y + (int)rect->height;
    int y;

    if (right > (int)surface->width) right = (int)surface->width;
    if (bottom > (int)surface->height) bottom = (int)surface->height;
    if (left >= right || top >= bottom) return;

    for (y = top; y < bottom; ++y)
    {
        uint8_t *dst = surface->pixels + (uint32_t)y * surface->pitch + (uint32_t)left;
        wurm_platform_fill_scanline(dst, rect->color, (size_t)(right - left));
    }
}

uint8_t shader_rainbow(int x, int y, uint32_t time)
{
    return (x + y + time) & 0xFF;
}

// unused?
void draw_world(WurmRenderer *renderer, const Camera *camera, PixelShader shader, uint32_t time)
{
    if (renderer == NULL || renderer->target == NULL || shader == NULL) return;

    WurmSurface *surface = renderer->target;

    for (int y = 0; y < SCREEN_HEIGHT; ++y)
    {
        uint8_t *dst = surface->pixels + y * surface->pitch;

        int world_y = y + camera->y;

        for (int x = 0; x < SCREEN_WIDTH; ++x)
        {
            dst[x] = shader(x + camera->x, world_y, time);
        }
    }
}

static void camera_center_on_player(const Rect *player, int map_width, int map_height)
{
    int target_x = player->x + ((int)player->width / 2) - (SCREEN_WIDTH / 2);
    int target_y = player->y + ((int)player->height / 2) - (SCREEN_HEIGHT / 2);

    g_camera.x = clamp(target_x, 0, map_width - SCREEN_WIDTH);
    g_camera.y = clamp(target_y, 0, map_height - SCREEN_HEIGHT);
}

void camera_init(Rect *player, int map_width, int map_height)
{
    g_camera.x = 0;
    g_camera.y = 0;

    if (player != NULL)
        camera_center_on_player(player, map_width, map_height);
}

void camera_center(
    int player_x,
    int player_y,
    int map_width,
    int map_height)
{
    int target_x = player_x - (SCREEN_WIDTH / 2);
    int target_y = player_y - (SCREEN_HEIGHT / 2);

    g_camera.x = clamp(target_x, 0, map_width - SCREEN_WIDTH);
    g_camera.y = clamp(target_y, 0, map_height - SCREEN_HEIGHT);
}

//BEGIN Starfield 🌟
typedef struct
{
    int16_t x;
    int16_t y;

    uint8_t depth;
    uint8_t color;
    uint8_t size;
    uint8_t twinkle;

} Star;

typedef struct
{
    int16_t x;
    int16_t y;

    uint8_t active;
    uint8_t depth;
    uint8_t length;
    uint8_t timer;

} ShootingStar;

#define STAR_COUNT 120
#define SHOOTING_STAR_COUNT 3

static Star stars[STAR_COUNT];
static ShootingStar shooting_stars[SHOOTING_STAR_COUNT];

#define STAR_DEPTH_FAR       0
#define STAR_DEPTH_MID       1
#define STAR_DEPTH_NEAR      2
#define STAR_DEPTH_SUPER     3


#define STAR_PALETTE_START 86       // 86..96   Starfield

#define COLOR_STAR_FAR       (STAR_PALETTE_START + 0)
#define COLOR_STAR_MID       (STAR_PALETTE_START + 1)
#define COLOR_STAR_NEAR      (STAR_PALETTE_START + 2)
#define COLOR_STAR_SUPER     (STAR_PALETTE_START + 3)

#define COLOR_NEBULA_0       (STAR_PALETTE_START + 4)
#define COLOR_NEBULA_1       (STAR_PALETTE_START + 5)
#define COLOR_NEBULA_2       (STAR_PALETTE_START + 6)
#define COLOR_NEBULA_3       (STAR_PALETTE_START + 7)

#define COLOR_SHOOTING_FAR   (STAR_PALETTE_START + 8)
#define COLOR_SHOOTING_NEAR  (STAR_PALETTE_START + 9)

#define COLOR_BACKGROUND     (STAR_PALETTE_START + 10)

#define STAR_PARALLAX_FAR    16
#define STAR_PARALLAX_MID    8
#define STAR_PARALLAX_NEAR   4
#define STAR_PARALLAX_SUPER  2

#define SHOOTING_STAR_DELAY  180u
#define SHOOTING_STAR_SPEED  3u

static uint32_t star_rng_state = 0xC0FFEE42u;

static uint32_t star_rand(void)
{
    uint32_t x = star_rng_state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    star_rng_state = x;

    return x;
}

static void starfield_init_palette(void)
{
    wurm_platform_palette_set(
        COLOR_STAR_FAR,
        7,
        9,
        16);

    wurm_platform_palette_set(
        COLOR_STAR_MID,
        12,
        16,
        30);

    wurm_platform_palette_set(
        COLOR_STAR_NEAR,
        32,
        36,
        52);

    wurm_platform_palette_set(
        COLOR_STAR_SUPER,
        63,
        63,
        63);

    wurm_platform_palette_set(
        COLOR_NEBULA_0,
        1,
        1,
        8);

    wurm_platform_palette_set(
        COLOR_NEBULA_1,
        2,
        2,
        12);

    wurm_platform_palette_set(
        COLOR_NEBULA_2,
        2,
        1,
        15);

    wurm_platform_palette_set(
        COLOR_NEBULA_3,
        4,
        2,
        18);

    wurm_platform_palette_set(
        COLOR_SHOOTING_FAR,
        20,
        24,
        42);

    wurm_platform_palette_set(
        COLOR_SHOOTING_NEAR,
        63,
        63,
        63);

    wurm_platform_palette_set(
        COLOR_BACKGROUND,
        0,
        0,
        2);
}

static uint8_t star_random_depth(void)
{
    uint32_t value = star_rand() % 100u;

    if (value < 38u)
        return STAR_DEPTH_FAR;

    if (value < 68u)
        return STAR_DEPTH_MID;

    if (value < 91u)
        return STAR_DEPTH_NEAR;

    return STAR_DEPTH_SUPER;
}

static void star_setup(Star *star)
{
    if (star == NULL)   return;

    star->x = (int16_t)(star_rand() % WORLD_WIDTH);
    star->y = (int16_t)(star_rand() % WORLD_HEIGHT);

    star->depth = star_random_depth();
    star->twinkle = (uint8_t)(1u + (star_rand() & 7u));

    if (star->depth == STAR_DEPTH_FAR)
    {
        star->color = COLOR_STAR_FAR;
        star->size = 1;
    }
    else if (star->depth == STAR_DEPTH_MID)
    {
        star->color = COLOR_STAR_MID;
        star->size = 1;
    }
    else if (star->depth == STAR_DEPTH_NEAR)
    {
        star->color = COLOR_STAR_NEAR;

        if ((star_rand() % 5u) == 0u)
            star->size = 2;
        else
            star->size = 1;
    }
    else
    {
        star->color = COLOR_STAR_SUPER;

        if ((star_rand() % 3u) == 0u)
            star->size = 2;
        else
            star->size = 1;
    }
}

void starfield_init(void)
{
    star_rng_state = 0xC0FFEE42u;

    starfield_init_palette();

    for (uint32_t i = 0; i < STAR_COUNT; i++)
        star_setup(&stars[i]);

    for (uint32_t i = 0; i < SHOOTING_STAR_COUNT; i++)
    {
        shooting_stars[i].x = 0;
        shooting_stars[i].y = 0;
        shooting_stars[i].active = 0;
        shooting_stars[i].depth = STAR_DEPTH_FAR;
        shooting_stars[i].length = 0;
        shooting_stars[i].timer =
        (uint8_t)(star_rand() % SHOOTING_STAR_DELAY);
    }
}

static void draw_star(WurmRenderer *renderer, int x, int y, uint8_t color, uint8_t size)
{
    WurmSurface *surface;

    if (renderer == NULL)           return;
    if (renderer->target == NULL)   return;

    surface = renderer->target;

    if (x < 0 || y < 0)
        return;

    if (x >= (int)surface->width)
        return;

    if (y >= (int)surface->height)
        return;

    if (size == 1)
    {
        wurm_platform_putpixel(surface, (uint32_t)x, (uint32_t)y, color);
        return;
    }

    Rect r;

    r.x = (uint32_t)x;
    r.y = (uint32_t)y;
    r.width = size;
    r.height = size;
    r.color = color;

    wurm_platform_draw_rect(renderer, &r);
}

static int star_wrap(int value, int size)
{
    value %= size;

    if (value < 0)
        value += size;

    return value;
}

static int star_parallax(uint8_t depth)
{
    if (depth == STAR_DEPTH_FAR)
        return STAR_PARALLAX_FAR;

    if (depth == STAR_DEPTH_MID)
        return STAR_PARALLAX_MID;

    if (depth == STAR_DEPTH_NEAR)
        return STAR_PARALLAX_NEAR;

    return STAR_PARALLAX_SUPER;
}

static void draw_nebula(WurmRenderer *renderer, uint32_t time)
{
    WurmSurface *surface;
    uint32_t y;

    if (renderer == NULL)           return;
    if (renderer->target == NULL)   return;

    surface = renderer->target;

    for (y = 0; y < SCREEN_HEIGHT; y++)
    {
        uint32_t wave;
        uint32_t band;
        uint8_t color;

        wave = (y * 3u + ((time >> 3) & 63u)) & 127u;

        band = wave;

        if (band < 12u)
            color = COLOR_NEBULA_1;
        else if (band < 24u)
            color = COLOR_NEBULA_2;
        else if (band < 36u)
            color = COLOR_NEBULA_1;
        else if (band < 48u)
            color = COLOR_NEBULA_0;
        else
            color = COLOR_BACKGROUND;

        if (y > 42u && y < 188u && ((y + (time >> 4)) % 23u) < 12u)
        {
            color = COLOR_NEBULA_0;
        }

        uint8_t *row = surface->pixels + y * surface->pitch;

        wurm_platform_fill_scanline(row, color, SCREEN_WIDTH);
    }
}

static void starfield_update_shooting_stars(uint32_t time)
{
    uint32_t spawn_seed;

    spawn_seed = time / SHOOTING_STAR_DELAY;

    for (uint32_t i = 0; i < SHOOTING_STAR_COUNT; i++)
    {
        ShootingStar *star = &shooting_stars[i];

        if (star->active)
        {
            uint32_t speed = SHOOTING_STAR_SPEED;

            if (star->depth == STAR_DEPTH_NEAR)
                speed++;

            if (star->depth == STAR_DEPTH_SUPER)
                speed += 2u;

            star->x += (int16_t)speed;
            star->y += 1;

            if (
                star->timer > 0u)
            {
                star->timer--;
            }
            else
            {
                star->active = 0;
            }

            continue;
        }

        if (((spawn_seed + i * 7u) % 19u) != 0u)
        {
            continue;
        }

        star->active = 1;
        star->depth = (uint8_t)(STAR_DEPTH_MID + (star_rand() & 1u));
        star->x = (int16_t)(star_rand() % (SCREEN_WIDTH + 40u));
        star->y = (int16_t)(12u + (star_rand() % 100u));
        star->length = (uint8_t)(4u + (star_rand() & 7u));
        star->timer = (uint8_t)(28u + (star_rand() & 15u));
    }
}

static void draw_shooting_stars(WurmRenderer *renderer, const Camera *camera)
{
    if (renderer == NULL)   return;
    if (camera == NULL)     return;

    for (uint32_t i = 0; i < SHOOTING_STAR_COUNT; i++)
    {
        const ShootingStar *star = &shooting_stars[i];

        if (!star->active)
            continue;

        int parallax = star_parallax(star->depth);

        int x = star->x - camera->x / parallax;
        int y = star->y - camera->y / parallax;

        uint8_t color = star->depth == STAR_DEPTH_SUPER ? COLOR_SHOOTING_NEAR : COLOR_SHOOTING_FAR;

        for (uint32_t j = 0; j < star->length; j++)
        {
            int px = x - (int)j * 2;
            int py = y - (int)j;

            uint8_t pixel_color = color;

            if (j > 2u)
                pixel_color = COLOR_STAR_MID;

            draw_star(renderer, px, py, pixel_color, 1);
        }
    }
}

void draw_starfield(WurmRenderer *renderer, const Camera *camera, uint32_t time)
{
    if (renderer == NULL)           return;
    if (renderer->target == NULL)   return;
    if (camera == NULL)             return;

    draw_nebula(renderer, time);

    for (uint32_t i = 0; i < STAR_COUNT; i++)
    {
        const Star *star = &stars[i];

        int parallax = star_parallax(star->depth);

        int x = star->x - camera->x / parallax;
        int y = star->y - camera->y / parallax;

        x = star_wrap(x, SCREEN_WIDTH);

        y = star_wrap(y, SCREEN_HEIGHT);

        if (star->depth >= STAR_DEPTH_NEAR && ((time >> (star->depth == STAR_DEPTH_SUPER ? 3u : 4u)) + i + star->twinkle) % 11u < 2u)
        {
            continue;
        }

        draw_star(renderer, x, y, star->color, star->size);
    }

    starfield_update_shooting_stars(time);

    draw_shooting_stars(renderer, camera);
}
//END Starfield 🌟
