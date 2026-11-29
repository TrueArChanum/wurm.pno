
// camera.h

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

#ifndef CAMERA_H
#define CAMERA_H

#include <stdint.h>

#include "rect.h"
#include "wurm_platform.h"

#define SCREEN_WIDTH   320
#define SCREEN_HEIGHT  240

#define WORLD_WIDTH    640
#define WORLD_HEIGHT   480

#define PLAYER_WIDTH     4
#define PLAYER_HEIGHT    4

#define DEADZONE_W      96
#define DEADZONE_H      64

typedef struct
{
    int x;
    int y;

} Camera;

extern Camera g_camera;

typedef uint8_t (*PixelShader)(int x, int y, uint32_t time);

void camera_follow(
    int player_x,
    int player_y,
    int map_width,
    int map_height);

void draw_rect_cam(WurmRenderer *renderer, const Rect *rect, const Camera *camera);

void draw_world(WurmRenderer *renderer, const Camera *camera, PixelShader shader, uint32_t time);

uint8_t shader_rainbow(int x, int y, uint32_t time);

void starfield_init(void);

void draw_starfield(WurmRenderer *renderer, const Camera *camera, uint32_t time);

void camera_init(
    Rect *player,
    int map_width,
    int map_height);

void camera_center(
    int player_x,
    int player_y,
    int map_width,
    int map_height);

#endif
