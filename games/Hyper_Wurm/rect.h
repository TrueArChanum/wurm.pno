
// rect.h

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

#pragma once

#include <stdint.h>

typedef struct
{
    uint32_t x;
    uint32_t y;

    uint32_t width;
    uint32_t height;

    uint8_t color;

} Rect;

extern Rect test_rect;
