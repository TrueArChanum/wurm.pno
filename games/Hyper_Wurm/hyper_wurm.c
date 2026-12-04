
// hyper_wurm.c

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

// TODO add a EXTRA bonus @SPIELENDE, for every extra life "left"; e.g. +0 if u beat the Game with "only" one Heart left; +8000 Points [MEGA-BONUS], if u got two Hearts left; +32000 Points [GIGA-BONUS] if u still got ALL three hearts!

#include <stdint.h>

#include "hyper_wurm.h"
#include "camera.h"
#include "font.h"
#include "wurm_platform.h"

// for memset()
#include "libc_compat.h" // IWYU pragma: keep


// NOTE: 0..63 = clownmdemu; 64..73? = Console. 86..96   Starfield
#define WURM_PALETTE_BASE 74    // 74..85      Hyperwurm

#define COLOR_HEAD          (WURM_PALETTE_BASE + 0)
#define COLOR_BODY          (WURM_PALETTE_BASE + 1)
#define COLOR_FOOD          (WURM_PALETTE_BASE + 2)
#define COLOR_FOOD_MEGA     (WURM_PALETTE_BASE + 3)
#define COLOR_FOOD_GIGA     (WURM_PALETTE_BASE + 4)
#define COLOR_WALL          (WURM_PALETTE_BASE + 5)
#define COLOR_WALL_INNER    (WURM_PALETTE_BASE + 6)
#define COLOR_MINE          (WURM_PALETTE_BASE + 7)
#define COLOR_HUD           (WURM_PALETTE_BASE + 8)
#define COLOR_POPUP         (WURM_PALETTE_BASE + 9)
#define COLOR_DEAD          (WURM_PALETTE_BASE + 10)
#define COLOR_TEXT          (WURM_PALETTE_BASE + 11)


// Wurm stuff
#define SNAKE_INITIAL_X 160
#define SNAKE_INITIAL_Y 120

#define SNAKE_INITIAL_DIR_X 1
#define SNAKE_INITIAL_DIR_Y 0

#define SNAKE_INITIAL_LEN 256
#define MAX_SNAKE_LEN 4096

#define WURM_RECT_SIZE 4
#define FOOD_RECT_SIZE 8

#define WALL_THICKNESS 10

#define MAX_FOOD 16
#define MAX_MINES 8
#define MAX_LEVEL_WALLS 32
#define MAX_SCORE_POPUPS 4

#define FOOD_NORMAL_POINTS 30
#define FOOD_MEGA_POINTS 100
#define FOOD_GIGA_POINTS 300

#define FOOD_NORMAL_GROWTH 15
#define FOOD_MEGA_GROWTH 50
#define FOOD_GIGA_GROWTH 150

#define FOOD_NORMAL_CHANCE 70
#define FOOD_MEGA_CHANCE 25
#define FOOD_GIGA_CHANCE 5

#define WURM_SPAWN_TICKS 120
#define WURM_DEATH_TICKS 60
#define WURM_LEVEL_TICKS 240
#define WURM_POPUP_TICKS 30

#define WURM_LEVEL_COUNT 4

#define WURM_INTRO_TICKS 60
#define WURM_LEVEL_INTRO_TICKS 1    // dont need this.

#define WURM_HOF_LINE_TICKS 6

#define WURM_FOOD_FADE_TICKS 27

#define LEVEL_ONE_FOOD_TARGET    48
#define LEVEL_TWO_FOOD_TARGET    44
#define LEVEL_THREE_FOOD_TARGET  40
#define LEVEL_FOUR_FOOD_TARGET   36

#define WURM_FOOD_FIRST_SPAWN_TICKS 5
#define WURM_FOOD_RESPAWN_MIN_TICKS 10
#define WURM_FOOD_RESPAWN_MAX_TICKS 60

#define WURM_SPEED_BONUS_WINDOW  90
#define WURM_SPEED_BONUS_COUNT   3
#define WURM_SPEED_BONUS_POINTS  33

#define WURM_MINE_SPAWN_FADE_TICKS 20
#define WURM_MINE_EXPLOSION_TICKS 20
#define WURM_MINE_LIFETIME 240
#define WURM_MINE_FLASH_TICKS 40
#define WURM_MINE_RESPAWN_TICKS 60

#define WURM_MINE_FIRST_SPAWN_TICKS 120
#define WURM_MINE_RESPAWN_MIN_TICKS 60
#define WURM_MINE_RESPAWN_MAX_TICKS 180

#define INTRO_PARTICLE_COUNT 1024
#define WURM_INTRO_EXPLOSION_TICKS 60

#define WURM_PARTICLE_FP 8
#define WURM_PARTICLE_ONE (1 << WURM_PARTICLE_FP)
#define WURM_RED_TEXT_DELAY 12
#define WURM_CREDIT_PARTICLE_COUNT 128

//BEGIN audio
#define WURM_AUDIO_RATE          HDA_PCM_SAMPLE_RATE_48000  // 48000u
#define WURM_AUDIO_CHANNELS      HDA_PCM_CHANNELS_STEREO    // 2u

#define WURM_AUDIO_TICKS_HZ      FPS_TARGET_RATE            // 60u

#define WURM_AUDIO_AMPLITUDE     12000
#define WURM_AUDIO_MIN_FREQUENCY 20u
#define WURM_AUDIO_MAX_FREQUENCY 12000u

#define WURM_MAX_SCORE          99999u

typedef struct
{
    uint32_t daily_score;
    uint32_t total_score;
    char initials[4];

} WurmHallEntry;

// Setter&Getter for FAS data safe.
bool wurm_hof_get(WurmHallEntry *entries, uint32_t count);
bool wurm_hof_set(const WurmHallEntry *entries, uint32_t count);

typedef enum
{
    WURM_AUDIO_BACKEND_NONE,
    WURM_AUDIO_BACKEND_EARBLEEDER,
    WURM_AUDIO_BACKEND_HDA

} WurmAudioBackend;
//END audio

typedef struct
{
    int32_t x;
    int32_t y;

    int32_t dx;
    int32_t dy;

    uint32_t lifetime;

    uint8_t color;
    uint8_t size;
    uint8_t active;


} WurmIntroParticle;

typedef struct
{
    int32_t x[MAX_SNAKE_LEN];
    int32_t y[MAX_SNAKE_LEN];

} WurmSegments;

typedef struct
{
    int32_t x;
    int32_t y;

    int32_t dx;
    int32_t dy;

    uint32_t length;
    uint32_t segment_count;

    int32_t *segment_x;
    int32_t *segment_y;

} WurmSnake;

typedef enum
{
    WURM_FOOD_NORMAL = 0,
    WURM_FOOD_MEGA,
    WURM_FOOD_GIGA

} WurmFoodType;

typedef struct
{
    int32_t x;
    int32_t y;

    WurmFoodType type;

    uint32_t points;
    uint32_t growth;
    uint32_t lifetime;

    uint8_t active;

    uint32_t fade_timer;

} WurmFood;

typedef struct
{
    int32_t x;
    int32_t y;

    uint32_t lifetime;
    uint32_t spawn_timer;
    uint32_t explode_timer;

    uint8_t active;
    uint8_t exploding;

} WurmMine;

typedef struct
{
    int32_t x;
    int32_t y;

    uint32_t width;
    uint32_t height;


} WurmWall;

typedef struct
{
    uint32_t number;
    uint32_t score_multiplier;

    uint32_t food_target;

    WurmWall walls[MAX_LEVEL_WALLS];
    uint32_t wall_count;

    uint32_t max_food;
    uint32_t food_lifetime;

    uint32_t mine_count;


} WurmLevel;

typedef struct
{
    int32_t x;
    int32_t y;

    uint32_t value;
    uint32_t lifetime;

    const char *text;
    uint8_t color;
    uint8_t active;

} WurmScorePopup;

typedef enum
{
    WURM_RUNNING = 0,
    WURM_DEATH,
    WURM_RESPAWN,
    WURM_LEVEL_COMPLETE,
    WURM_GAME_OVER,
    WURM_HALL_OF_FAME,
    WURM_INITIALS,
    WURM_INTRO,
    WURM_INTRO_EXPLOSION,
    WURM_LEVEL_INTRO

} WurmState;

typedef struct
{
    WurmSnake snake;
    int32_t segment_x[MAX_SNAKE_LEN];
    int32_t segment_y[MAX_SNAKE_LEN];

    WurmFood foods[MAX_FOOD];
    WurmMine mines[MAX_MINES];
    WurmScorePopup popups[MAX_SCORE_POPUPS];

    WurmLevel levels[WURM_LEVEL_COUNT];
    WurmLevel *current_level;

    WurmHallEntry hall_of_fame[HALL_OF_FAME_ENTRIES];

    WurmState state;
    uint32_t rng_state;

    uint32_t score; // Global game score
    uint32_t food_eaten;
    uint32_t lives;
    uint32_t growth_pending;

    uint32_t state_timer;
    uint32_t level_number;

    char initials[4];
    uint32_t initials_pos;
    uint32_t hall_lines;
    uint32_t hall_pending_index;    // score BUGFIX

    uint32_t intro_timer;
    uint32_t level_intro_timer;
    uint32_t level_intro_step;

    uint32_t sound_direction_x;
    uint32_t sound_direction_y;

    uint32_t level_complete_phase;
    uint32_t level_complete_timer;
    uint32_t level_complete_wall_step;
    uint32_t level_complete_shrink_accumulator;
    uint32_t level_complete_start_length;

    uint32_t final_victory;
    uint32_t final_sound_step;
    uint32_t head_flash_timer;
    uint32_t respawn_flash_timer;

    uint32_t initials_cursor_timer;
    uint32_t mouth_timer;

    WurmIntroParticle intro_particles[INTRO_PARTICLE_COUNT];
    uint32_t intro_particle_count;
    uint32_t intro_explosion_timer;
    uint8_t intro_credits_exploded;

    uint32_t mine_spawn_timer;
    uint32_t speed_food_count;
    uint32_t speed_food_timer;
    uint32_t food_spawn_timer;

    bool mouse_control_active;
    int32_t mouse_target_x;
    int32_t mouse_target_y;
    bool mouse_target_valid;

    WurmAudioBackend audio_backend;
    bool audio_enabled;

    uint32_t audio_frequency;
    uint32_t audio_phase;
    uint32_t audio_phase_step;
    uint32_t audio_remaining_frames;

    uint32_t food_sound_phase;
    uint32_t food_sound_start_phase_step;
    uint32_t food_sound_end_phase_step;
    uint32_t food_sound_remaining_frames;
    uint32_t food_sound_total_frames;
    uint32_t food_sound_start_frequency;
    uint32_t food_sound_end_frequency;

    uint32_t move_sound_phase;
    uint32_t move_sound_start_phase_step;
    uint32_t move_sound_end_phase_step;
    uint32_t move_sound_remaining_frames;
    uint32_t move_sound_total_frames;

    // "V12" Sound
    bool boost_sound_active;
    uint32_t boost_sound_tick;
    uint32_t boost_sound_phase;
    uint32_t boost_sound_pulse_phase;
    uint32_t boost_sound_rpm;
    uint32_t boost_sound_target_rpm;
    uint32_t boost_sound_pulse_step;
    bool boost_sound_ducked;
    uint32_t boost_sound_resume_rpm;

} WurmContext;

static WurmContext *wurm;


//BEGIN Prototypes
static void wurm_sound_final_tick(void);

static void wurm_sound_death_tick(void);
static void wurm_sound_level_complete_tick(void);
static void wurm_update_game_over(void);
static void wurm_draw_level_complete(void);
static void wurm_draw_game_over(void);

static void wurm_sound_final(void);

static void wurm_move(void);
static void wurm_update_direction(void);

static void wurm_init_levels(void);
static void wurm_load_level(uint32_t level);
static void wurm_clear_objects(void);

static void wurm_spawn_food_slot(uint32_t slot);
static void wurm_update_food(void);
static void wurm_check_food(void);

static void wurm_check_mines(void);

static void wurm_check_wall(void);
static void wurm_check_internal_walls(void);
static void wurm_check_self(void);

static void wurm_grow(void);
static void wurm_update_growth(void);

static void wurm_add_score(uint32_t points);
static void wurm_add_popup(int32_t x, int32_t y, uint32_t value);
static void wurm_update_popups(void);

static void wurm_begin_death(void);
static void wurm_update_death(void);

static void wurm_begin_respawn(void);
static void wurm_update_respawn(void);

static void wurm_begin_level_complete(void);
static void wurm_update_level_complete(void);

static void wurm_begin_game_over(void);
static void wurm_update_hall_of_fame(void);

static void wurm_begin_hall_of_fame(void);
static void wurm_begin_level_intro(void);
static void wurm_update_intro(void);
static void wurm_update_level_intro(void);
static void wurm_draw_intro(void);
static void wurm_draw_big_char(uint32_t x, uint32_t y, char c, uint8_t color);

static void wurm_draw(void);
static void wurm_draw_food(const WurmFood *item);
static void wurm_draw_mine(const WurmMine *mine);
static void wurm_draw_walls(void);
static void wurm_draw_internal_walls(void);
static void wurm_draw_hud(void);
static void wurm_draw_popups(void);
static void wurm_draw_death_text(void);
static void wurm_draw_hall_of_fame(void);
static void wurm_draw_initials(void);
static void wurm_update_initials(void);

static void wurm_sound_step(void);

static void wurm_sound_food(WurmFoodType type);
static int32_t wurm_audio_food_wave(uint32_t phase);

static void wurm_sound_death(void);

static uint32_t wurm_rand(void);

static uint32_t wurm_food_points(WurmFoodType type);

static uint32_t wurm_food_growth(WurmFoodType type);

static WurmFoodType wurm_random_food_type(void);

static void wurm_update_speed_bonus(void);

static void wurm_add_text_popup(int32_t x, int32_t y, const char *text, uint8_t color);

static uint8_t wurm_rect_overlap(int32_t ax, int32_t ay, uint32_t aw, uint32_t ah, int32_t bx, int32_t by, uint32_t bw, uint32_t bh);

static void wurm_draw_special(uint32_t x, uint32_t y, uint32_t glyph, uint8_t color);

static uint32_t wurm_u32_to_text(uint32_t value, char *out);

static void wurm_draw_number(uint32_t x, uint32_t y, uint32_t value, uint32_t digits, uint8_t color);

static void wurm_update_mines(void);
static void wurm_update_mouth(void);

static void wurm_begin_intro_explosion(void);
static void wurm_update_intro_explosion(void);
static void wurm_draw_intro_explosion(void);
static void wurm_intro_emit_credit_particles(uint32_t x, uint32_t y, const char *text, uint8_t color);

static void wurm_draw_hall_of_fame_title(void);
static void wurm_draw_hall_of_fame_separator(void);
static void wurm_draw_hall_of_fame_column_separators(void);
static bool wurm_position_hits_head_safe_zone(int32_t x, int32_t y, uint32_t width, uint32_t height);

static void wurm_seed_rng(uint32_t seed);

static void wurm_audio_stop(void);

// V12 Sound
static void wurm_sound_boost_start(void);
static void wurm_sound_boost_stop(void);
static void wurm_sound_boost_tick(void);
static int32_t wurm_audio_triangle(uint32_t phase);
static int32_t wurm_audio_engine_wave(uint32_t phase);
static int32_t wurm_audio_engine_pulse(uint32_t phase);
static int32_t wurm_audio_move_wave(uint32_t phase);
//END Prototypes


//BEGIN Mouse Control

#define WURM_MOUSE_TARGET_COLOR COLOR_MINE
#define WURM_MOUSE_CURSOR_COLOR COLOR_WALL

static bool mouse_control_active;
static int32_t mouse_target_x;
static int32_t mouse_target_y;
static bool mouse_target_valid;

// Mouse position
static bool wurm_get_mouse_position(int32_t *x, int32_t *y)
{
    if (x == NULL || y == NULL) return false;

    *x = wurm_platform_mouse_x();
    *y = wurm_platform_mouse_y();

    if (*x < 0)
        *x = 0;

    if (*y < 0)
        *y = 0;

    if (*x >= SCREEN_WIDTH)
        *x = SCREEN_WIDTH - 1;

    if (*y >= SCREEN_HEIGHT)
        *y = SCREEN_HEIGHT - 1;

    return true;
}

// Collision helpers
static bool wurm_position_hits_wall(int32_t x, int32_t y)
{
    if (x < WALL_THICKNESS || x >= SCREEN_WIDTH  - WALL_THICKNESS - WURM_RECT_SIZE ||
        y < WALL_THICKNESS || y >= SCREEN_HEIGHT - WALL_THICKNESS - WURM_RECT_SIZE)
    {
        return true;
    }

    return false;
}

static bool wurm_position_hits_self(int32_t x, int32_t y)
{
    for (uint32_t i = 1; i < wurm->snake.segment_count; ++i)
    {
        if (wurm->snake.segment_x[i] == x && wurm->snake.segment_y[i] == y)
        {
            return true;
        }
    }

    return false;
}

static bool wurm_position_hits_internal_wall(int32_t x, int32_t y, uint32_t width, uint32_t height);


static bool wurm_direction_is_safe(int32_t dx, int32_t dy)
{
    int32_t x;
    int32_t y;

    x = wurm->snake.x + dx;
    y = wurm->snake.y + dy;

    // Outer wall.
    if (wurm_position_hits_wall(x, y))
        return false;

    // Internal walls.
    if (wurm_position_hits_internal_wall(
            x,
            y,
            WURM_RECT_SIZE,
            WURM_RECT_SIZE))
    {
        return false;
    }

    // Snake body.
    if (wurm_position_hits_self(x, y))
        return false;

    return true;
}

// Squared distance
static uint32_t wurm_distance_sq(int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    int32_t dx;
    int32_t dy;

    dx = x1 - x2;
    dy = y1 - y2;

    return (uint32_t)(dx * dx + dy * dy);
}

// Eight possible steering directions. Order is also the tie-break preference.
static const int32_t wurm_mouse_dirs[8][2] =
{
    {  0, -1 },  // N
    {  1, -1 },  // NE
    {  1,  0 },  // E
    {  1,  1 },  // SE
    {  0,  1 },  // S
    { -1,  1 },  // SW
    { -1,  0 },  // W
    { -1, -1 }   // NW
};

// Greedy obstacle-aware mouse steering. Try every direction. Reject directions that collide. Calculate distance to target. Pick the safe direction with the smallest distance.
static bool wurm_mouse_direction(int32_t target_x, int32_t target_y, int32_t *dx, int32_t *dy)
{
    uint32_t best_score;
    int32_t best_dx;
    int32_t best_dy;
    bool found;

    if (dx == NULL || dy == NULL)   return false;

    best_score = 0;
    best_dx = 0;
    best_dy = 0;
    found = false;

    for (uint32_t i = 0; i < 8u; ++i)
    {
        int32_t candidate_dx;
        int32_t candidate_dy;
        int32_t next_x;
        int32_t next_y;
        uint32_t distance_sq;

        candidate_dx = wurm_mouse_dirs[i][0];
        candidate_dy = wurm_mouse_dirs[i][1];

        // Reject this direction if the next head position would collide with anything.
        if (!wurm_direction_is_safe(candidate_dx, candidate_dy))    continue;

        next_x = wurm->snake.x + candidate_dx;
        next_y = wurm->snake.y + candidate_dy;

        distance_sq = wurm_distance_sq(next_x, next_y, target_x, target_y);

        if (!found || distance_sq < best_score)
        {
            best_score = distance_sq;

            best_dx = candidate_dx;
            best_dy = candidate_dy;

            found = true;
        }
    }

    if (!found) return false;

    *dx = best_dx;
    *dy = best_dy;

    return true;
}

// Update mouse target. Holding LMB activates mouse steering.
static void wurm_update_mouse_target(void)
{
    int32_t x;
    int32_t y;

    mouse_control_active = wurm_platform_mouse_left();

    if (!mouse_control_active)
    {
        mouse_target_valid = false;
        return;
    }

    if (!wurm_get_mouse_position(&x, &y))
    {
        mouse_target_valid = false;
        return;
    }

    mouse_target_x = x;
    mouse_target_y = y;
    mouse_target_valid = true;
}

// Mouse cursor
static const uint8_t wurm_mouse_cursor[8] =
{
    0x80,
    0xC0,
    0xE0,
    0xF0,
    0xF8,
    0xC0,
    0xA0,
    0x20
};


static void wurm_draw_mouse_cursor(void)
{
    WurmSurface *surface;
    int32_t x;
    int32_t y;

    if (g_wurm_renderer.target == NULL) return;

    surface = g_wurm_renderer.target;

    x = wurm_platform_mouse_x();
    y = wurm_platform_mouse_y();

    if (x < 0)
        x = 0;

    if (y < 0)
        y = 0;

    if (x >= (int32_t)surface->width)
        x = (int32_t)surface->width - 1;

    if (y >= (int32_t)surface->height)
        y = (int32_t)surface->height - 1;

    for (uint32_t row = 0; row < 8u; ++row)
    {
        uint8_t mask = wurm_mouse_cursor[row];

        for (uint32_t px = 0; px < 8u; ++px)
        {
            if (mask & (0x80u >> px))
            {
                int32_t draw_x = x + (int32_t)px;

                int32_t draw_y = y + (int32_t)row;

                if (
                    draw_x >= 0 && draw_y >= 0 && draw_x < (int32_t)surface->width && draw_y < (int32_t)surface->height)
                {
                    wurm_platform_putpixel(surface, (uint32_t)draw_x, (uint32_t)draw_y, WURM_MOUSE_CURSOR_COLOR);
                }
            }
        }
    }
}


/*
 * ---------------------------------------------------------
 * Mouse target
 *
 * Shape:
 *
 *     #
 *    ###
 *   #####
 *    ###
 *     #
 *
 * ---------------------------------------------------------
 */

static const uint8_t wurm_mouse_target[5] =
{
    0x04,
    0x0E,
    0x1F,
    0x0E,
    0x04
};


static void wurm_draw_mouse_target(void)
{
    WurmSurface *surface;
    int32_t x;
    int32_t y;

    if (!mouse_control_active)          return;
    if (!mouse_target_valid)            return;
    if (g_wurm_renderer.target == NULL) return;

    surface = g_wurm_renderer.target;

    x = mouse_target_x - 2;
    y = mouse_target_y - 2;

    for (uint32_t row = 0; row < 5u; ++row)
    {
        uint8_t mask = wurm_mouse_target[row];

        for (uint32_t px = 0; px < 5u; ++px)
        {
            if (mask & (0x10u >> px))
            {
                int32_t draw_x = x + (int32_t)px;
                int32_t draw_y = y + (int32_t)row;

                if (
                    draw_x >= 0 && draw_y >= 0 && draw_x < (int32_t)surface->width && draw_y < (int32_t)surface->height)
                {
                    wurm_platform_putpixel(surface, (uint32_t)draw_x, (uint32_t)draw_y, WURM_MOUSE_TARGET_COLOR);
                }
            }
        }
    }
}
//END Mouse Control


//BEGIN 🌟 PARTICLE EFFECT
static int32_t wurm_intro_random_velocity(int32_t minimum, int32_t maximum)
{
    uint32_t range;

    if (maximum <= minimum)
        return minimum;

    range = (uint32_t)(maximum - minimum + 1);

    return minimum + (int32_t)(wurm_rand() % range);


}

static uint8_t wurm_intro_random_color(uint8_t base)
{
    uint32_t r = wurm_rand() & 7u;

    if (r == 0u)
        return COLOR_TEXT;

    if (r == 1u)
        return COLOR_HUD;

    return base;


}

static void wurm_intro_spawn_particle(int32_t x, int32_t y, uint8_t color, uint32_t lifetime, uint8_t size)
{
    WurmIntroParticle *p;

    if (wurm->intro_particle_count >= INTRO_PARTICLE_COUNT) return;

    p = &wurm->intro_particles[wurm->intro_particle_count++];

    p->x = x << WURM_PARTICLE_FP;
    p->y = y << WURM_PARTICLE_FP;

    p->dx = wurm_intro_random_velocity(-320, 320);

    p->dy = wurm_intro_random_velocity(-300, 120);

    p->lifetime = lifetime;
    p->color = wurm_intro_random_color(color);
    p->size = size;
    p->active = 1;

}

static void wurm_intro_emit_char_particles(uint32_t x, uint32_t y, char c, uint8_t color)
{
    static const uint8_t h[7] =
    {
        0x11,
        0x11,
        0x11,
        0x1F,
        0x11,
        0x11,
        0x11
    };

    static const uint8_t y_char[7] =
    {
        0x11,
        0x11,
        0x0A,
        0x04,
        0x04,
        0x04,
        0x04
    };

    static const uint8_t p[7] =
    {
        0x1E,
        0x11,
        0x11,
        0x1E,
        0x10,
        0x10,
        0x10
    };

    static const uint8_t e[7] =
    {
        0x1F,
        0x10,
        0x10,
        0x1E,
        0x10,
        0x10,
        0x1F
    };

    static const uint8_t r[7] =
    {
        0x1E,
        0x11,
        0x11,
        0x1E,
        0x14,
        0x12,
        0x11
    };

    static const uint8_t w[7] =
    {
        0x11,
        0x11,
        0x11,
        0x15,
        0x15,
        0x15,
        0x0A
    };

    static const uint8_t u[7] =
    {
        0x11,
        0x11,
        0x11,
        0x11,
        0x11,
        0x11,
        0x0E
    };

    static const uint8_t m[7] =
    {
        0x11,
        0x1B,
        0x15,
        0x15,
        0x11,
        0x11,
        0x11
    };

    const uint8_t *pattern = NULL;

    if (c == 'H')
        pattern = h;
    else if (c == 'Y')
        pattern = y_char;
    else if (c == 'P')
        pattern = p;
    else if (c == 'E')
        pattern = e;
    else if (c == 'R')
        pattern = r;
    else if (c == 'W')
        pattern = w;
    else if (c == 'U')
        pattern = u;
    else if (c == 'M')
        pattern = m;
    else
        return;

    for (uint32_t row = 0; row < 7u; ++row)
    {
        uint8_t bits = pattern[row];

        for (uint32_t col = 0; col < 5u; ++col)
        {
            if ((bits & (1u << (4u - col))) == 0)
                continue;

            int32_t px = (int32_t)(x + col * 6u);
            int32_t py = (int32_t)(y + row * 6u);

            for (uint32_t i = 0; i < 4u; ++i)
            {
                uint8_t size;

                if (i == 0u)
                    size = 2u;
                else
                    size = 1u;

                wurm_intro_spawn_particle(
                    px + (int32_t)(wurm_rand() % 5u),
                    py + (int32_t)(wurm_rand() % 5u),
                    color,
                    30u + (wurm_rand() % 31u),
                    size);
            }
        }
    }
}

static void wurm_begin_intro_explosion(void)
{
    wurm->intro_particle_count = 0;
    wurm->intro_explosion_timer = WURM_INTRO_EXPLOSION_TICKS;
    wurm->intro_credits_exploded = 0;

    for (uint32_t i = 0; i < INTRO_PARTICLE_COUNT; ++i)
    {
        wurm->intro_particles[i].active = 0;
        wurm->intro_particles[i].lifetime = 0;
    }

    wurm_intro_emit_char_particles(
        62,
        42,
        'H',
        COLOR_TEXT);

    wurm_intro_emit_char_particles(
        98,
        42,
        'Y',
        COLOR_TEXT);

    wurm_intro_emit_char_particles(
        134,
        42,
        'P',
        COLOR_TEXT);

    wurm_intro_emit_char_particles(
        170,
        42,
        'E',
        COLOR_TEXT);

    wurm_intro_emit_char_particles(
        206,
        42,
        'R',
        COLOR_TEXT);

    wurm_intro_emit_char_particles(
        92,
        94,
        'W',
        COLOR_HUD);

    wurm_intro_emit_char_particles(
        128,
        94,
        'U',
        COLOR_HUD);

    wurm_intro_emit_char_particles(
        164,
        94,
        'R',
        COLOR_HUD);

    wurm_intro_emit_char_particles(
        200,
        94,
        'M',
        COLOR_HUD);

    wurm->state = WURM_INTRO_EXPLOSION;

}

static void wurm_update_intro_explosion(void)
{
    if (wurm->intro_explosion_timer > 0)
        wurm->intro_explosion_timer--;

    if (wurm->intro_explosion_timer == WURM_RED_TEXT_DELAY && !wurm->intro_credits_exploded)
    {
        wurm->intro_credits_exploded = 1;

        wurm_intro_emit_credit_particles(
            112,
            150,
            "von ArChanum",
            COLOR_DEAD);

        wurm_intro_emit_credit_particles(
            152,
            166,
            "2026",
            COLOR_DEAD);
    }

    for (uint32_t i = 0; i < wurm->intro_particle_count; ++i)
         {
             WurmIntroParticle *p = &wurm->intro_particles[i];

             if (!p->active)
                 continue;

             if (p->lifetime > 0)
                 p->lifetime--;
             else
             {
                 p->active = 0;
                 continue;
             }

             p->x += p->dx;
             p->y += p->dy;

             p->dy += 7;

             p->dx -= p->dx / 128;
             p->dy -= p->dy / 256;

             if (p->x < -(8 << WURM_PARTICLE_FP))
                 p->active = 0;

             if (p->x > (328 << WURM_PARTICLE_FP))
                 p->active = 0;

             if (p->y < -(8 << WURM_PARTICLE_FP))
                 p->active = 0;

             if (p->y > (248 << WURM_PARTICLE_FP))
                 p->active = 0;
         }

         if (wurm->intro_explosion_timer == 0)
             wurm_begin_hall_of_fame();
}

static void wurm_draw_intro_explosion(void)
{
    for (uint32_t i = 0; i < wurm->intro_particle_count; ++i)
         {
             WurmIntroParticle *p = &wurm->intro_particles[i];

             if (!p->active)
                 continue;

             int32_t x =
             p->x >> WURM_PARTICLE_FP;

             int32_t y =
             p->y >> WURM_PARTICLE_FP;

             if (x < 0)
                 continue;

             if (y < 0)
                 continue;

             if (x >= 320)
                 continue;

             if (y >= 240)
                 continue;

             Rect rect;

             rect.x = (uint32_t)x;
             rect.y = (uint32_t)y;
             rect.width = p->size;
             rect.height = p->size;
             rect.color = p->color;

             wurm_platform_draw_rect(&g_wurm_renderer, &rect);
         }

         if (!wurm->intro_credits_exploded)
         {
             wurm_platform_draw_text(
                 &g_wurm_renderer,
                 112,
                 150,
                 "von ArChanum",
                 COLOR_DEAD);

             wurm_platform_draw_text(
                 &g_wurm_renderer,
                 152,
                 166,
                 "2026",
                 COLOR_DEAD);
         }
}

// Explode the Credits
static const uint8_t wurm_credit_font_space[7] =
{
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00,
    0x00
};

static const uint8_t wurm_credit_font_v[7] =
{
    0x11,
    0x11,
    0x11,
    0x11,
    0x11,
    0x0A,
    0x04
};

static const uint8_t wurm_credit_font_o[7] =
{
    0x00,
    0x0E,
    0x11,
    0x11,
    0x11,
    0x11,
    0x0E
};

static const uint8_t wurm_credit_font_n[7] =
{
    0x00,
    0x1E,
    0x11,
    0x11,
    0x11,
    0x11,
    0x11
};

static const uint8_t wurm_credit_font_a[7] =
{
    0x00,
    0x0E,
    0x01,
    0x0F,
    0x11,
    0x11,
    0x0F
};

static const uint8_t wurm_credit_font_r[7] =
{
    0x00,
    0x16,
    0x19,
    0x10,
    0x10,
    0x10,
    0x10
};

static const uint8_t wurm_credit_font_c[7] =
{
    0x00,
    0x0E,
    0x11,
    0x10,
    0x10,
    0x11,
    0x0E
};

static const uint8_t wurm_credit_font_h[7] =
{
    0x11,
    0x11,
    0x11,
    0x1F,
    0x11,
    0x11,
    0x11
};

static const uint8_t wurm_credit_font_u[7] =
{
    0x11,
    0x11,
    0x11,
    0x11,
    0x11,
    0x11,
    0x0E
};

static const uint8_t wurm_credit_font_m[7] =
{
    0x00,
    0x1B,
    0x15,
    0x15,
    0x11,
    0x11,
    0x11
};

static const uint8_t wurm_credit_font_0[7] =
{
    0x0E,
    0x11,
    0x13,
    0x15,
    0x19,
    0x11,
    0x0E
};

static const uint8_t wurm_credit_font_2[7] =
{
    0x0E,
    0x11,
    0x01,
    0x06,
    0x08,
    0x10,
    0x1F
};

static const uint8_t wurm_credit_font_6[7] =
{
    0x06,
    0x08,
    0x10,
    0x1E,
    0x11,
    0x11,
    0x0E
};

static const uint8_t *wurm_credit_font_get(char c)
{
    if (c == ' ')
        return wurm_credit_font_space;

    if (c == 'v')
        return wurm_credit_font_v;

    if (c == 'o')
        return wurm_credit_font_o;

    if (c == 'n')
        return wurm_credit_font_n;

    if (c == 'A')
        return wurm_credit_font_a;

    if (c == 'r')
        return wurm_credit_font_r;

    if (c == 'C')
        return wurm_credit_font_c;

    if (c == 'h')
        return wurm_credit_font_h;

    if (c == 'a')
        return wurm_credit_font_a;

    if (c == 'U')
        return wurm_credit_font_u;

    if (c == 'm')
        return wurm_credit_font_m;

    if (c == '0')
        return wurm_credit_font_0;

    if (c == '2')
        return wurm_credit_font_2;

    if (c == '6')
        return wurm_credit_font_6;

    return NULL;
}

static void wurm_intro_spawn_credit_particle(int32_t x, int32_t y, uint8_t color, uint32_t lifetime)
{
    WurmIntroParticle *p;

    if (wurm->intro_particle_count >= INTRO_PARTICLE_COUNT)
        return;

    p = &wurm->intro_particles[wurm->intro_particle_count++];

    p->x = x << WURM_PARTICLE_FP;
    p->y = y << WURM_PARTICLE_FP;

    p->dx = wurm_intro_random_velocity(-384, 384);

    p->dy = wurm_intro_random_velocity(-300, 100);

    p->lifetime = lifetime;
    p->color = color;
    p->size = 1u;
    p->active = 1;
}

static void wurm_intro_emit_credit_particles(uint32_t x, uint32_t y, const char *text, uint8_t color)
{
    if (text == NULL)
        return;

    for (uint32_t character = 0; text[character] != '\0'; ++character)
         {
             const uint8_t *pattern;

             pattern = wurm_credit_font_get(text[character]);

             if (pattern == NULL)
                 continue;

             uint32_t char_x = x + character * 6u;

             for (uint32_t row = 0; row < 7u; ++row)
             {
                 uint8_t bits = pattern[row];

                 for (uint32_t col = 0; col < 5u; ++col)
                 {
                     if ((bits & (1u << (4u - col))) == 0)
                         continue;

                     int32_t px = (int32_t)char_x + (int32_t)col;
                     int32_t py = (int32_t)y + (int32_t)row;

                     wurm_intro_spawn_credit_particle(
                         px,
                         py,
                         color,
                         25u + (wurm_rand() % 36u));
                 }
             }
         }
}
//END 🌟 PARTICLE EFFECT

static void wurm_init_palette(void)
{
    wurm_platform_palette_set(
        COLOR_HEAD,
        0x2A,
        0x15,
        0x22
    );

    wurm_platform_palette_set(
        COLOR_BODY,
        0x3F,
        0x2A,
        0x35
    );

    wurm_platform_palette_set(
        COLOR_FOOD,
        0x3F,
        0x30,
        0x08
    );

    wurm_platform_palette_set(
        COLOR_FOOD_MEGA,
        0x3F,
        0x08,
        0x08
    );

    wurm_platform_palette_set(
        COLOR_FOOD_GIGA,
        0x3F,
        0x08,
        0x3F
    );

    wurm_platform_palette_set(
        COLOR_WALL,
        0x18,
        0x20,
        0x3F
    );

    wurm_platform_palette_set(
        COLOR_WALL_INNER,
        0x08,
        0x10,
        0x20
    );

    wurm_platform_palette_set(
        COLOR_MINE,
        0x18,
        0x3F,
        0x20
    );

    wurm_platform_palette_set(
        COLOR_HUD,
        0x3F,
        0x3F,
        0x20
    );

    wurm_platform_palette_set(
        COLOR_POPUP,
        0x3F,
        0x30,
        0x08
    );

    wurm_platform_palette_set(
        COLOR_DEAD,
        0x3F,
        0x08,
        0x08
    );

    wurm_platform_palette_set(
        COLOR_TEXT,
        0x3F,
        0x3F,
        0x3F
    );
}

static uint32_t wurm_rand(void)
{
    uint32_t x = wurm->rng_state;

    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;

    wurm->rng_state = x;

    return x;
}

static void wurm_seed_rng(uint32_t seed)
{
    seed ^= 0xA5C39E17u;

    if (seed == 0u)
        seed = 0x12345678u;

    wurm->rng_state = seed;
}

static uint8_t wurm_rect_overlap(int32_t ax, int32_t ay, uint32_t aw, uint32_t ah, int32_t bx, int32_t by, uint32_t bw, uint32_t bh)
{
    if (ax >= bx + (int32_t)bw) return 0;
    if (ax + (int32_t)aw <= bx) return 0;
    if (ay >= by + (int32_t)bh) return 0;
    if (ay + (int32_t)ah <= by) return 0;

    return 1;
}

static uint32_t wurm_food_points(WurmFoodType type)
{
    if (type == WURM_FOOD_MEGA)  return FOOD_MEGA_POINTS;
    if (type == WURM_FOOD_GIGA)  return FOOD_GIGA_POINTS;

    return FOOD_NORMAL_POINTS;

}

static uint32_t wurm_food_growth(WurmFoodType type)
{
    if (type == WURM_FOOD_MEGA)  return FOOD_MEGA_GROWTH;
    if (type == WURM_FOOD_GIGA)  return FOOD_GIGA_GROWTH;

    return FOOD_NORMAL_GROWTH;
}

static WurmFoodType wurm_random_food_type(void)
{
    uint32_t value = wurm_rand() % 100u;

    if (value < FOOD_NORMAL_CHANCE)                     return WURM_FOOD_NORMAL;
    if (value < FOOD_NORMAL_CHANCE + FOOD_MEGA_CHANCE)  return WURM_FOOD_MEGA;

    return WURM_FOOD_GIGA;
}

static void wurm_init_levels(void)
{
    wurm->levels[0].number = 1;
    wurm->levels[0].score_multiplier = 1;
    wurm->levels[0].food_target = LEVEL_ONE_FOOD_TARGET;
    wurm->levels[0].wall_count = 0;
    wurm->levels[0].max_food = 3;
    wurm->levels[0].food_lifetime = 999;
    wurm->levels[0].mine_count = 2;

    wurm->levels[1].number = 2;
    wurm->levels[1].score_multiplier = 2;
    wurm->levels[1].food_target = LEVEL_TWO_FOOD_TARGET;
    wurm->levels[1].wall_count = 4;
    wurm->levels[1].max_food = 5;
    wurm->levels[1].food_lifetime = 888;
    wurm->levels[1].mine_count = 4;

    wurm->levels[1].walls[0].x = 70;
    wurm->levels[1].walls[0].y = 65;
    wurm->levels[1].walls[0].width = 50;
    wurm->levels[1].walls[0].height = 10;

    wurm->levels[1].walls[1].x = 200;
    wurm->levels[1].walls[1].y = 65;
    wurm->levels[1].walls[1].width = 50;
    wurm->levels[1].walls[1].height = 10;

    wurm->levels[1].walls[2].x = 70;
    wurm->levels[1].walls[2].y = 165;
    wurm->levels[1].walls[2].width = 50;
    wurm->levels[1].walls[2].height = 10;

    wurm->levels[1].walls[3].x = 200;
    wurm->levels[1].walls[3].y = 165;
    wurm->levels[1].walls[3].width = 50;
    wurm->levels[1].walls[3].height = 10;

    wurm->levels[2].number = 3;
    wurm->levels[2].score_multiplier = 3;
    wurm->levels[2].food_target = LEVEL_THREE_FOOD_TARGET;
    wurm->levels[2].wall_count = 8;
    wurm->levels[2].max_food = 6;
    wurm->levels[2].food_lifetime = 777;
    wurm->levels[2].mine_count = 6;

    wurm->levels[2].walls[0].x = 60;
    wurm->levels[2].walls[0].y = 55;
    wurm->levels[2].walls[0].width = 60;
    wurm->levels[2].walls[0].height = 10;

    wurm->levels[2].walls[1].x = 200;
    wurm->levels[2].walls[1].y = 55;
    wurm->levels[2].walls[1].width = 60;
    wurm->levels[2].walls[1].height = 10;

    wurm->levels[2].walls[2].x = 60;
    wurm->levels[2].walls[2].y = 175;
    wurm->levels[2].walls[2].width = 60;
    wurm->levels[2].walls[2].height = 10;

    wurm->levels[2].walls[3].x = 200;
    wurm->levels[2].walls[3].y = 175;
    wurm->levels[2].walls[3].width = 60;
    wurm->levels[2].walls[3].height = 10;

    wurm->levels[2].walls[4].x = 90;
    wurm->levels[2].walls[4].y = 95;
    wurm->levels[2].walls[4].width = 10;
    wurm->levels[2].walls[4].height = 50;

    wurm->levels[2].walls[5].x = 220;
    wurm->levels[2].walls[5].y = 95;
    wurm->levels[2].walls[5].width = 10;
    wurm->levels[2].walls[5].height = 50;

    wurm->levels[2].walls[6].x = 145;
    wurm->levels[2].walls[6].y = 55;
    wurm->levels[2].walls[6].width = 10;
    wurm->levels[2].walls[6].height = 45;

    wurm->levels[2].walls[7].x = 165;
    wurm->levels[2].walls[7].y = 140;
    wurm->levels[2].walls[7].width = 10;
    wurm->levels[2].walls[7].height = 45;

    wurm->levels[3].number = 4;
    wurm->levels[3].score_multiplier = 4;
    wurm->levels[3].food_target = LEVEL_FOUR_FOOD_TARGET;
    wurm->levels[3].wall_count = 12;
    wurm->levels[3].max_food = 8;
    wurm->levels[3].food_lifetime = 666;
    wurm->levels[3].mine_count = 8;

    wurm->levels[3].walls[0] = (WurmWall){35, 40, 80, 10};
    wurm->levels[3].walls[1] = (WurmWall){205, 40, 80, 10};

    wurm->levels[3].walls[2] = (WurmWall){35, 190, 80, 10};
    wurm->levels[3].walls[3] = (WurmWall){205, 190, 80, 10};

    wurm->levels[3].walls[4] = (WurmWall){55, 70, 10, 80};
    wurm->levels[3].walls[5] = (WurmWall){255, 70, 10, 80};

    wurm->levels[3].walls[6] = (WurmWall){105, 85, 80, 10};
    wurm->levels[3].walls[7] = (WurmWall){135, 165, 80, 10};

    wurm->levels[3].walls[8] = (WurmWall){125, 105, 10, 40};
    wurm->levels[3].walls[9] = (WurmWall){185, 105, 10, 40};

    wurm->levels[3].walls[10] = (WurmWall){85, 125, 40, 10};
    wurm->levels[3].walls[11] = (WurmWall){195, 125, 40, 10};
}

static uint32_t wurm_food_capacity(void)
{
    uint32_t count;

    count = wurm->current_level->max_food * 4u;

    if (count > MAX_FOOD)
        count = MAX_FOOD;

    return count;
}

static void wurm_clear_objects(void)
{
    for (uint32_t i = 0; i < MAX_FOOD; i++)
    {
        wurm->foods[i].active = 0;
        wurm->foods[i].x = 0;
        wurm->foods[i].y = 0;
        wurm->foods[i].type = WURM_FOOD_NORMAL;
        wurm->foods[i].points = 0;
        wurm->foods[i].growth = 0;
        wurm->foods[i].lifetime = 0;
        wurm->foods[i].fade_timer = 0;
    }

    for (uint32_t i = 0; i < MAX_MINES; i++)
    {
        wurm->mines[i].active = 0;
        wurm->mines[i].x = 0;
        wurm->mines[i].y = 0;
        wurm->mines[i].lifetime = 0;
        wurm->mines[i].spawn_timer = 0;
        wurm->mines[i].explode_timer = 0;
        wurm->mines[i].exploding = 0;
    }

    for (uint32_t i = 0; i < MAX_SCORE_POPUPS; i++)
        wurm->popups[i].active = 0;
}

static void wurm_load_level(uint32_t level)
{
    if (level >= WURM_LEVEL_COUNT)
        level = WURM_LEVEL_COUNT - 1;

    wurm->current_level = &wurm->levels[level];
    wurm->level_number = level;

    wurm_clear_objects();

    wurm->snake.x = SNAKE_INITIAL_X;
    wurm->snake.y = SNAKE_INITIAL_Y;

    wurm->snake.dx = SNAKE_INITIAL_DIR_X;
    wurm->snake.dy = SNAKE_INITIAL_DIR_Y;

    wurm->snake.length = SNAKE_INITIAL_LEN;
    wurm->snake.segment_count = wurm->snake.length;

    for (uint32_t i = 0; i < MAX_SNAKE_LEN; i++)
    {
        wurm->snake.segment_x[i] = 0;
        wurm->snake.segment_y[i] = 0;
    }

    for (uint32_t i = 0; i < wurm->snake.length; i++)
    {
        wurm->snake.segment_x[i] = wurm->snake.x;
        wurm->snake.segment_y[i] = wurm->snake.y;
    }

    wurm->growth_pending = 0;
    wurm->food_eaten = 0;
    wurm->speed_food_count = 0;
    wurm->speed_food_timer = 0;

    wurm->food_spawn_timer = WURM_FOOD_FIRST_SPAWN_TICKS;
    wurm->mine_spawn_timer = WURM_MINE_FIRST_SPAWN_TICKS;

    wurm->state_timer = WURM_SPAWN_TICKS;
    wurm->state = WURM_RESPAWN;
}

static bool wurm_hof_valid(const WurmHallEntry *entries, uint32_t count)
{
    uint32_t i, j;

    if (entries == NULL || count != HALL_OF_FAME_ENTRIES)
        return false;

    for (i = 0u; i < count; ++i)
    {
        const WurmHallEntry *entry = &entries[i];

        if (entry->daily_score > WURM_MAX_SCORE || entry->total_score > WURM_MAX_SCORE || entry->initials[3] != '\0')
            return false;

        for (j = 0u; j < 3u; ++j)
        {
            uint8_t c = (uint8_t)entry->initials[j];

            if (c != '-' && c != '.' && c != '_' && (c < ' ' || c > '~'))
                return false;
        }
    }

    return true;
}

bool wurm_init(void *memory, uint32_t memory_size, uint32_t seed)
{
    if (memory == NULL || wurm != NULL || memory_size < sizeof(WurmContext) || ((uintptr_t)memory & 15u) != 0u)
        return false;

    wurm = (WurmContext *)memory;

    memset(wurm, 0, sizeof(*wurm));

    wurm->snake.segment_x = wurm->segment_x;
    wurm->snake.segment_y = wurm->segment_y;

    wurm->score = 0;
    wurm->food_eaten = 0;
    wurm->lives = 3;
    wurm->growth_pending = 0;

    wurm->initials[0] = '.';
    wurm->initials[1] = '.';
    wurm->initials[2] = '.';
    wurm->initials[3] = '\0';

    wurm->initials_pos = 0;

    wurm->sound_direction_x = 1;
    wurm->sound_direction_y = 0;

    wurm_seed_rng(seed);    // 🎲

    for (uint32_t i = 0u; i < HALL_OF_FAME_ENTRIES; ++i)
    {
        wurm->hall_of_fame[i].daily_score = 0u;
        wurm->hall_of_fame[i].total_score = 0u;
        wurm->hall_of_fame[i].initials[0] = '-';
        wurm->hall_of_fame[i].initials[1] = '-';
        wurm->hall_of_fame[i].initials[2] = '-';
        wurm->hall_of_fame[i].initials[3] = '\0';
    }

    wurm_init_levels();

    wurm->current_level = &wurm->levels[0];
    wurm->level_number = 0;

    wurm_clear_objects();

    wurm->snake.x = SNAKE_INITIAL_X;
    wurm->snake.y = SNAKE_INITIAL_Y;

    wurm->snake.dx = SNAKE_INITIAL_DIR_X;
    wurm->snake.dy = SNAKE_INITIAL_DIR_Y;

    wurm->snake.length = SNAKE_INITIAL_LEN;
    wurm->snake.segment_count = wurm->snake.length;

    for (uint32_t i = 0; i < MAX_SNAKE_LEN; i++)
    {
        wurm->snake.segment_x[i] = 0;
        wurm->snake.segment_y[i] = 0;
    }

    for (uint32_t i = 0; i < wurm->snake.length; i++)
    {
        wurm->snake.segment_x[i] = wurm->snake.x;
        wurm->snake.segment_y[i] = wurm->snake.y;
    }

    wurm_init_palette();

    camera_center(
        wurm->snake.x,
        wurm->snake.y,
        WORLD_WIDTH,
        WORLD_HEIGHT);

    wurm->intro_timer = WURM_INTRO_TICKS;
    wurm->hall_lines = 0;
    wurm->level_intro_timer = 0;
    wurm->state = WURM_INTRO;

    wurm_audio_reset();  // 🎼

    return true;
}

void wurm_shutdown(void)
{
    if (wurm == NULL)
        return;

    wurm_audio_deactivate();

    wurm = NULL;
}

static void wurm_handle_mouse_click(void)
{
    if (wurm_platform_mouse_left_pressed())
        wurm_handle_event(PNO_KEY_ENTER, 0u);
}

static bool wurm_boost_active(void)
{
    return wurm_platform_mouse_right() || wurm_platform_key_down(PNO_KEY_SPACE);
}

static void wurm_update_movement_step(void)
{
    wurm_move();

    camera_follow(
        wurm->snake.x,
        wurm->snake.y,
        WORLD_WIDTH,
        WORLD_HEIGHT);

    wurm_update_growth();

    wurm_check_food();

    if (wurm->state != WURM_RUNNING)
        return;

    wurm_check_mines();

    if (wurm->state != WURM_RUNNING)
        return;

    wurm_check_wall();

    if (wurm->state != WURM_RUNNING)
        return;

    wurm_check_internal_walls();

    if (wurm->state != WURM_RUNNING)
        return;

    wurm_check_self();
}

// 🧮 state machine
void wurm_update(void)
{
    // Mouse LMB is a logical ENTER press.
    wurm_handle_mouse_click();

    if (wurm->state == WURM_INTRO)
    {
        wurm_update_intro();
    }
    else if (wurm->state == WURM_INTRO_EXPLOSION)
    {
        wurm_update_intro_explosion();
    }
    else if (wurm->state == WURM_HALL_OF_FAME)
    {
        wurm_update_hall_of_fame();
    }
    else if (wurm->state == WURM_INITIALS)
    {
        wurm_update_initials();
    }
    else if (wurm->state == WURM_LEVEL_INTRO)
    {
        wurm_update_level_intro();
    }
    else if (wurm->state == WURM_RUNNING)
    {
        wurm_update_speed_bonus();

        wurm_update_mouse_target(); // 🖱️

        wurm_update_mines();

        wurm_update_mouth();
        wurm_update_direction();

        // Normal movement.
        wurm_update_movement_step();

        // V12 BOOST; RMB or SPACE held: normal step + second step. Collision checks happen after EACH step.
        if (wurm->state == WURM_RUNNING && wurm_boost_active())
        {
            if (!wurm->boost_sound_active)
                wurm_sound_boost_start(); // 🚂 🎼

            wurm_sound_boost_tick(); // 🚂 🎼

            wurm_update_movement_step();
        }
        else
        {
            if (wurm->boost_sound_active)
                wurm_sound_boost_stop();
        }

        camera_follow(
            wurm->snake.x,
            wurm->snake.y,
            WORLD_WIDTH,
            WORLD_HEIGHT);

        wurm_update_growth();

        wurm_check_food();

        if (wurm->state == WURM_RUNNING)
            wurm_check_mines();

        if (wurm->state == WURM_RUNNING)
            wurm_check_wall();

        if (wurm->state == WURM_RUNNING)
            wurm_check_internal_walls();

        if (wurm->state == WURM_RUNNING)
            wurm_check_self();

        if (wurm->state != WURM_RUNNING && wurm->boost_sound_active)
        {
            wurm_sound_boost_stop();
        }

        if (wurm->state == WURM_RUNNING)
            wurm_update_food();

        if (wurm->state == WURM_RUNNING)
            wurm_update_popups();

        if (wurm->state == WURM_RUNNING && wurm->food_eaten >= wurm->current_level->food_target)
        {
            wurm_begin_level_complete();
        }
    }
    else if (wurm->state == WURM_DEATH)
    {
        if (wurm->boost_sound_active)
            wurm_sound_boost_stop();

        wurm_update_death();
    }
    else if (wurm->state == WURM_RESPAWN)
    {
        if (wurm->boost_sound_active)
            wurm_sound_boost_stop();

        wurm_update_respawn();
    }
    else if (wurm->state == WURM_LEVEL_COMPLETE)
    {
        if (wurm->boost_sound_active)
            wurm_sound_boost_stop();

        wurm_update_level_complete();
    }
    else if (wurm->state == WURM_GAME_OVER)
    {
        if (wurm->boost_sound_active)
            wurm_sound_boost_stop();

        wurm_update_game_over();
    }


    if (wurm->state == WURM_INTRO_EXPLOSION)
    {
        wurm_draw_intro_explosion();
        wurm_draw_mouse_cursor(); // 🖱️
        return;
    }


    if (wurm->state == WURM_INTRO)
    {
        wurm_draw_intro();
        wurm_draw_mouse_cursor(); // 🖱️
        return;
    }


    if (wurm->state == WURM_HALL_OF_FAME)
    {
        wurm_draw_hall_of_fame();
        wurm_draw_mouse_cursor(); // 🖱️
        return;
    }


    if (wurm->state == WURM_INITIALS)
    {
        wurm_draw_initials();
        wurm_draw_mouse_cursor(); // 🖱️
        return;
    }


    if (wurm->state == WURM_LEVEL_INTRO)
    {
        wurm_draw_walls();

        wurm_platform_draw_text(
            &g_wurm_renderer,
            128,
            104,
            "RUNDE",
            COLOR_TEXT);

        wurm_draw_number(
            176,
            104,
            wurm->current_level->number,
            1,
            COLOR_TEXT);

        wurm_draw_number(
            128,
            120,
            wurm->current_level->score_multiplier,
            1,
            COLOR_TEXT);

        wurm_platform_draw_text(
            &g_wurm_renderer,
            144,
            120,
            "X PUNKTE",
            COLOR_TEXT);

        wurm_draw_mouse_cursor(); // 🖱️
        return;
    }


    if (wurm->state == WURM_LEVEL_COMPLETE)
    {
        wurm_draw_walls();
        wurm_draw();
        wurm_draw_hud();

        wurm_draw_level_complete();
        wurm_draw_mouse_cursor(); // 🖱️
        return;
    }


    if (wurm->state == WURM_GAME_OVER)
    {
        wurm_draw_game_over();
        wurm_draw_mouse_cursor(); // 🖱️
        return;
    }


    if (wurm->state == WURM_RUNNING || wurm->state == WURM_DEATH || wurm->state == WURM_RESPAWN)
    {
        wurm_draw_walls();
        wurm_draw();
        wurm_draw_popups();
        wurm_draw_hud();

        if (wurm->state == WURM_DEATH)
            wurm_draw_death_text();

        wurm_draw_mouse_cursor(); // 🖱️

        return;
    }
}

// 🪱 Hyper-Wurm stuff
static void wurm_update_mouth(void)
{
    wurm->mouth_timer++;

    if (wurm->mouth_timer >= 20u)
        wurm->mouth_timer = 0u;
}

static void wurm_update_direction(void)
{
    bool w = wurm_platform_key_down(PNO_KEY_W);
    bool a = wurm_platform_key_down(PNO_KEY_A);
    bool s = wurm_platform_key_down(PNO_KEY_S);
    bool d = wurm_platform_key_down(PNO_KEY_D);

    int32_t new_dx = wurm->snake.dx;
    int32_t new_dy = wurm->snake.dy;

    bool keyboard_control =  w || a || s || d;

    // KEYBOARD HAS PRIORITY! WASD can always override mouse steering.
    if (keyboard_control)
    {
        if (w && a)
        {
            new_dx = -1;
            new_dy = -1;
        }
        else if (w && d)
        {
            new_dx = 1;
            new_dy = -1;
        }
        else if (s && a)
        {
            new_dx = -1;
            new_dy = 1;
        }
        else if (s && d)
        {
            new_dx = 1;
            new_dy = 1;
        }
        else if (w)
        {
            new_dx = 0;
            new_dy = -1;
        }
        else if (s)
        {
            new_dx = 0;
            new_dy = 1;
        }
        else if (a)
        {
            new_dx = -1;
            new_dy = 0;
        }
        else if (d)
        {
            new_dx = 1;
            new_dy = 0;
        }
    }

    else if (mouse_control_active && mouse_target_valid)
    {
        wurm_mouse_direction(mouse_target_x, mouse_target_y, &new_dx, &new_dy);
    }

    // Never allow a 180 degree reversal.
    if (new_dx == -wurm->snake.dx && new_dy == -wurm->snake.dy)
    {
        return;
    }

    if (new_dx != wurm->snake.dx || new_dy != wurm->snake.dy)
    {
        wurm->snake.dx = new_dx;
        wurm->snake.dy = new_dy;

        wurm_sound_step();
    }
}

static void wurm_move(void)
{
    int32_t old_y = wurm->snake.y;

    wurm->snake.x += wurm->snake.dx;
    wurm->snake.y += wurm->snake.dy;

    for (int32_t i = (int32_t)wurm->snake.length - 1; i > 0; i--)
    {
        wurm->snake.segment_x[i] = wurm->snake.segment_x[i - 1];
        wurm->snake.segment_y[i] = wurm->snake.segment_y[i - 1];
    }

    wurm->snake.segment_x[0] = wurm->snake.x;
    wurm->snake.segment_y[0] = wurm->snake.y;

    wurm->snake.segment_count = wurm->snake.length;

    if (wurm->snake.dx != 0 && wurm->snake.dy != 0 && wurm->snake.segment_count < MAX_SNAKE_LEN)
    {
        for (int32_t i = (int32_t)wurm->snake.segment_count; i > 1; i--)
        {
            wurm->snake.segment_x[i] = wurm->snake.segment_x[i - 1];
            wurm->snake.segment_y[i] = wurm->snake.segment_y[i - 1];
        }

        wurm->snake.segment_x[1] = wurm->snake.x;
        wurm->snake.segment_y[1] = old_y;

        wurm->snake.segment_count++;
    }
}

static void wurm_grow(void)
{
    if (wurm->snake.length >= MAX_SNAKE_LEN)  return;

    wurm->snake.segment_count = wurm->snake.length;

    wurm->snake.segment_x[wurm->snake.length] = wurm->snake.segment_x[wurm->snake.length - 1];
    wurm->snake.segment_y[wurm->snake.length] = wurm->snake.segment_y[wurm->snake.length - 1];

    wurm->snake.length++;

    wurm->snake.segment_count = wurm->snake.length;
}

static void wurm_update_growth(void)
{
    if (wurm->growth_pending == 0)    return;

    if (wurm->snake.length < MAX_SNAKE_LEN)
    {
        wurm_grow();
        wurm->growth_pending--;
    }
    else
    {
        wurm->growth_pending = 0;
    }
}

static bool wurm_position_hits_internal_wall(int32_t x, int32_t y, uint32_t width, uint32_t height)
{
    for (uint32_t i = 0; i < wurm->current_level->wall_count; i++)
    {
        WurmWall *wall = &wurm->current_level->walls[i];

        if (wurm_rect_overlap(
            x,
            y,
            width,
            height,
            wall->x,
            wall->y,
            wall->width,
            wall->height))
        {
            return true;
        }
    }

    return false;
}

static void wurm_spawn_food_slot(uint32_t slot)
{
    uint32_t min_x;
    uint32_t max_x;
    uint32_t min_y;
    uint32_t max_y;
    uint32_t lifetime;

    int32_t x;
    int32_t y;

    if (slot >= MAX_FOOD)   return;

    min_x = WALL_THICKNESS + 2;
    max_x = SCREEN_WIDTH  - WALL_THICKNESS - FOOD_RECT_SIZE - 2;

    min_y = WALL_THICKNESS + 12;
    max_y = SCREEN_HEIGHT - WALL_THICKNESS - FOOD_RECT_SIZE - 2;

    for (uint32_t attempt = 0; attempt < 100u; attempt++)
    {
        x = (int32_t)(min_x + (wurm_rand() % (max_x - min_x + 1)));
        y = (int32_t)(min_y + (wurm_rand() % (max_y - min_y + 1)));

        if (wurm_position_hits_internal_wall(
            x,
            y,
            FOOD_RECT_SIZE,
            FOOD_RECT_SIZE))
        {
            continue;
        }

        if (wurm_position_hits_head_safe_zone(
            x,
            y,
            FOOD_RECT_SIZE,
            FOOD_RECT_SIZE))
        {
            continue;
        }

        wurm->foods[slot].x = x;
        wurm->foods[slot].y = y;

        wurm->foods[slot].type = wurm_random_food_type();
        wurm->foods[slot].points = wurm_food_points(wurm->foods[slot].type);
        wurm->foods[slot].growth = wurm_food_growth(wurm->foods[slot].type);

        lifetime = wurm->current_level->food_lifetime;

        wurm->foods[slot].fade_timer = WURM_FOOD_FADE_TICKS;

        if (lifetime > 30u)
        {
            lifetime = 30u + (wurm_rand() % (lifetime - 29u));
        }

        wurm->foods[slot].lifetime = lifetime;
        wurm->foods[slot].active = 1;

        return;
    }

    wurm->foods[slot].active = 0;
}

static void wurm_update_food(void)
{
    uint32_t active_count = 0;

    for (uint32_t i = 0; i < MAX_FOOD; i++)
    {
        if (!wurm->foods[i].active)
            continue;

        active_count++;

        if (wurm->foods[i].fade_timer > 0u)
            wurm->foods[i].fade_timer--;

        if (wurm->foods[i].lifetime > 0u)
            wurm->foods[i].lifetime--;

        if (wurm->foods[i].lifetime == 0u)
        {
            wurm->foods[i].active = 0;
            active_count--;
        }
    }

    if (wurm->food_spawn_timer > 0u)
    {
        wurm->food_spawn_timer--;
        return;
    }

    if (active_count < wurm_food_capacity())
    {
        for (uint32_t i = 0; i < MAX_FOOD; i++)
        {
            if (!wurm->foods[i].active)
            {
                wurm_spawn_food_slot(i);
                break;
            }
        }
    }

    wurm->food_spawn_timer = WURM_FOOD_RESPAWN_MIN_TICKS + (wurm_rand() % (WURM_FOOD_RESPAWN_MAX_TICKS - WURM_FOOD_RESPAWN_MIN_TICKS + 1u));
}

static void wurm_update_speed_bonus(void)
{
    if (wurm->speed_food_timer > 0u)
    {
        wurm->speed_food_timer--;

        if (wurm->speed_food_timer == 0u)
            wurm->speed_food_count = 0u;
    }
}

static void wurm_check_food(void)
{
    for (uint32_t i = 0; i < MAX_FOOD; i++)
    {
        uint32_t points;

        if (!wurm->foods[i].active)
            continue;

        if (!wurm_rect_overlap(
            wurm->snake.x,
            wurm->snake.y,
            WURM_RECT_SIZE,
            WURM_RECT_SIZE,
            wurm->foods[i].x,
            wurm->foods[i].y,
            FOOD_RECT_SIZE,
            FOOD_RECT_SIZE))
        {
            continue;
        }

        points = wurm->foods[i].points * wurm->current_level->score_multiplier;

        wurm->growth_pending += wurm->foods[i].growth;

        wurm_add_score(points);

        wurm->food_eaten++;

        if (wurm->speed_food_timer == 0u)
        {
            wurm->speed_food_count = 1u;
        }
        else
        {
            wurm->speed_food_count++;
        }

        wurm->speed_food_timer = WURM_SPEED_BONUS_WINDOW;

        if (wurm->speed_food_count >= WURM_SPEED_BONUS_COUNT)
        {
            wurm->speed_food_count = 0u;
            wurm->speed_food_timer = 0u;

            wurm_add_score(WURM_SPEED_BONUS_POINTS);

            wurm_add_text_popup(
                wurm->foods[i].x - 8,
                wurm->foods[i].y - 10,
                "BONUS",
                COLOR_MINE);    // mine = green
        }

        if (wurm->foods[i].type != WURM_FOOD_NORMAL)
        {
            wurm_add_popup(
                wurm->foods[i].x,
                wurm->foods[i].y,
                points);
        }

        wurm_sound_food(wurm->foods[i].type);

        wurm_spawn_food_slot(i);
    }
}

static bool wurm_position_hits_head_safe_zone(int32_t x, int32_t y, uint32_t width, uint32_t height)
{
    const int32_t safety = 32;

    return wurm_rect_overlap(
        x,
        y,
        width,
        height,
        wurm->snake.x - safety,
        wurm->snake.y - safety,
        WURM_RECT_SIZE + safety * 2u,
        WURM_RECT_SIZE + safety * 2u);
}

static bool wurm_position_hits_mine(int32_t x, int32_t y, uint32_t width, uint32_t height)
{
    for (uint32_t i = 0; i < MAX_MINES; i++)
    {
        if (!wurm->mines[i].active)
            continue;

        if (wurm_rect_overlap(
            x,
            y,
            width,
            height,
            wurm->mines[i].x,
            wurm->mines[i].y,
            8,
            8))
        {
            return true;
        }
    }

    return false;
}

static bool wurm_spawn_one_mine(uint32_t slot)
{
    uint32_t min_x;
    uint32_t max_x;
    uint32_t min_y;
    uint32_t max_y;
    uint32_t lifetime;
    uint32_t delay;

    int32_t x;
    int32_t y;

    if (slot >= MAX_MINES)  return false;

    min_x = WALL_THICKNESS + 16;
    max_x = SCREEN_WIDTH  - WALL_THICKNESS - 16 - 8;

    min_y = WALL_THICKNESS + 24;
    max_y = SCREEN_HEIGHT - WALL_THICKNESS - 16 - 8;

    for (uint32_t attempt = 0; attempt < 200u; attempt++)
    {
        x = (int32_t)(min_x + (wurm_rand() % (max_x - min_x + 1u)));
        y = (int32_t)(min_y + (wurm_rand() % (max_y - min_y + 1u)));

        if (wurm_position_hits_internal_wall(x, y, 8, 8))
        {
            continue;
        }

        if (wurm_position_hits_head_safe_zone(x, y, 8, 8))
        {
            continue;
        }

        if (wurm_position_hits_mine(x, y, 8, 8))
        {
            continue;
        }

        lifetime = WURM_MINE_LIFETIME - 60u + (wurm_rand() % 121u);

        delay = wurm_rand() % 31u;

        wurm->mines[slot].x = x;
        wurm->mines[slot].y = y;
        wurm->mines[slot].lifetime = lifetime;
        wurm->mines[slot].spawn_timer = WURM_MINE_SPAWN_FADE_TICKS + delay;
        wurm->mines[slot].explode_timer = 0;
        wurm->mines[slot].active = 1;
        wurm->mines[slot].exploding = 0;

        return true;
    }

    return false;
}

static void wurm_update_mines(void)
{
    uint32_t active_count = 0;

    for (uint32_t i = 0; i < MAX_MINES; i++)
    {
        if (!wurm->mines[i].active)
            continue;

        active_count++;

        if (wurm->mines[i].exploding)
        {
            if (wurm->mines[i].explode_timer > 0u)
                wurm->mines[i].explode_timer--;

            if (wurm->mines[i].explode_timer == 0u)
            {
                wurm->mines[i].active = 0;
                wurm->mines[i].exploding = 0;
            }

            continue;
        }

        if (wurm->mines[i].spawn_timer > 0u)
        {
            wurm->mines[i].spawn_timer--;
            continue;
        }

        if (wurm->mines[i].lifetime > 0u)
            wurm->mines[i].lifetime--;

        if (wurm->mines[i].lifetime == 0u)
        {
            wurm->mines[i].exploding = 1;
            wurm->mines[i].explode_timer = WURM_MINE_EXPLOSION_TICKS;
        }
    }

    if (wurm->mine_spawn_timer > 0u)
    {
        wurm->mine_spawn_timer--;
        return;
    }

    if (active_count < wurm->current_level->mine_count)
    {
        for (uint32_t i = 0; i < MAX_MINES; i++)
        {
            if (!wurm->mines[i].active)
            {
                if (wurm_spawn_one_mine(i))
                    break;
            }
        }
    }

    wurm->mine_spawn_timer = WURM_MINE_RESPAWN_MIN_TICKS + (wurm_rand() % (WURM_MINE_RESPAWN_MAX_TICKS - WURM_MINE_RESPAWN_MIN_TICKS + 1u));
}

static void wurm_check_mines(void)
{
    for (uint32_t i = 0; i < MAX_MINES; i++)
    {
        int32_t mine_x;
        int32_t mine_y;
        uint32_t size;
        int32_t offset;

        if (!wurm->mines[i].active)
            continue;

        if (wurm->mines[i].exploding)
        {
            uint32_t progress = WURM_MINE_EXPLOSION_TICKS - wurm->mines[i].explode_timer;

            size = 8u + progress;
            offset = (int32_t)(progress / 2u);

            mine_x = wurm->mines[i].x - offset;
            mine_y = wurm->mines[i].y - offset;

            if (wurm_rect_overlap(
                wurm->snake.x,
                wurm->snake.y,
                WURM_RECT_SIZE,
                WURM_RECT_SIZE,
                mine_x,
                mine_y,
                size,
                size))
            {
                wurm_begin_death();
                return;
            }

            continue;
        }

        if (wurm->mines[i].spawn_timer > 0u)
            continue;

        if (wurm_rect_overlap(
            wurm->snake.x,
            wurm->snake.y,
            WURM_RECT_SIZE,
            WURM_RECT_SIZE,
            wurm->mines[i].x,
            wurm->mines[i].y,
            8,
            8))
        {
            wurm_begin_death();
            return;
        }
    }
}

static void wurm_check_wall(void)
{
    if (wurm->snake.x < WALL_THICKNESS || wurm->snake.x >= SCREEN_WIDTH  - WALL_THICKNESS - WURM_RECT_SIZE ||
        wurm->snake.y < WALL_THICKNESS || wurm->snake.y >= SCREEN_HEIGHT - WALL_THICKNESS - WURM_RECT_SIZE)
    {
        wurm_begin_death();
    }
}

static void wurm_check_internal_walls(void)
{
    for (uint32_t i = 0; i < wurm->current_level->wall_count; i++)
    {
        WurmWall *wall = &wurm->current_level->walls[i];

        if (wurm_rect_overlap(
            wurm->snake.x,
            wurm->snake.y,
            WURM_RECT_SIZE,
            WURM_RECT_SIZE,
            wall->x,
            wall->y,
            wall->width,
            wall->height))
        {
            wurm_begin_death();
            return;
        }
    }
}

static void wurm_check_self(void)
{
    for (uint32_t i = 1; i < wurm->snake.segment_count; i++)
    {
        if (wurm->snake.segment_x[i] == wurm->snake.x && wurm->snake.segment_y[i] == wurm->snake.y)
        {
            wurm_begin_death();
            return;
        }
    }
}

static void wurm_add_score(uint32_t points)
{
    if (wurm->score >= WURM_MAX_SCORE)
    {
        wurm->score = WURM_MAX_SCORE;
        return;
    }

    if (points > WURM_MAX_SCORE - wurm->score)
        wurm->score = WURM_MAX_SCORE;
    else
        wurm->score += points;
}

static void wurm_add_popup(int32_t x, int32_t y, uint32_t value)
{
    for (uint32_t i = 0; i < MAX_SCORE_POPUPS; i++)
    {
        if (wurm->popups[i].active)
            continue;

        wurm->popups[i].x = x;
        wurm->popups[i].y = y;
        wurm->popups[i].value = value;
        wurm->popups[i].lifetime = WURM_POPUP_TICKS;
        wurm->popups[i].text = NULL;
        wurm->popups[i].color = COLOR_POPUP;
        wurm->popups[i].active = 1;

        return;
    }
}

static void wurm_add_text_popup(int32_t x, int32_t y, const char *text, uint8_t color)
{
    for (uint32_t i = 0; i < MAX_SCORE_POPUPS; i++)
    {
        if (wurm->popups[i].active)
            continue;

        wurm->popups[i].x = x;
        wurm->popups[i].y = y;
        wurm->popups[i].value = 0;
        wurm->popups[i].lifetime = WURM_POPUP_TICKS;
        wurm->popups[i].text = text;
        wurm->popups[i].color = color;
        wurm->popups[i].active = 1;

        return;
    }
}

static void wurm_update_popups(void)
{
    for (uint32_t i = 0; i < MAX_SCORE_POPUPS; i++)
    {
        if (!wurm->popups[i].active)
            continue;

        if (wurm->popups[i].y > 8)
            wurm->popups[i].y--;

        if (wurm->popups[i].lifetime > 0)
            wurm->popups[i].lifetime--;

        if (wurm->popups[i].lifetime == 0)
            wurm->popups[i].active = 0;
    }
}

static void wurm_begin_death(void)
{
    if (wurm->state != WURM_RUNNING)
        return;

    wurm->state = WURM_DEATH;
    wurm->state_timer = WURM_DEATH_TICKS;

    wurm_sound_death();
}

static void wurm_update_death(void)
{
    wurm_sound_death_tick();

    if (wurm->state_timer > 0u)
        wurm->state_timer--;

    if (wurm->state_timer != 0u)
        return;

    wurm_audio_stop();
    wurm_platform_audio_stop();

    if (wurm->lives > 0)
        wurm->lives--;

    if (wurm->lives == 0)
    {
        wurm->state = WURM_GAME_OVER;
        return;
    }

    wurm_begin_respawn();
}

static void wurm_begin_respawn(void)
{
    wurm_audio_stop();
    wurm_platform_audio_stop();

    wurm_clear_objects();

    wurm->snake.x = SNAKE_INITIAL_X;
    wurm->snake.y = SNAKE_INITIAL_Y;

    wurm->snake.dx = SNAKE_INITIAL_DIR_X;
    wurm->snake.dy = SNAKE_INITIAL_DIR_Y;

    wurm->snake.length = SNAKE_INITIAL_LEN;
    wurm->snake.segment_count = wurm->snake.length;

    for (uint32_t i = 0; i < wurm->snake.length; i++)
    {
        wurm->snake.segment_x[i] = wurm->snake.x;
        wurm->snake.segment_y[i] = wurm->snake.y;
    }

    wurm->food_spawn_timer = WURM_FOOD_FIRST_SPAWN_TICKS;
    wurm->mine_spawn_timer = WURM_MINE_FIRST_SPAWN_TICKS;

    wurm->respawn_flash_timer = WURM_SPAWN_TICKS;

    wurm->state_timer = WURM_SPAWN_TICKS;
    wurm->state = WURM_RESPAWN;
}

static void wurm_update_respawn(void)
{
    if (wurm->state_timer > 0u)
        wurm->state_timer--;

    if (wurm->respawn_flash_timer > 0u)
        wurm->respawn_flash_timer--;

    if (wurm->state_timer == 0u)
    {
        wurm->respawn_flash_timer = 0;
        wurm->state = WURM_RUNNING;
    }
}

static void wurm_begin_level_complete(void)
{
    wurm->level_complete_phase = 0;
    wurm->level_complete_timer = 0;
    wurm->level_complete_wall_step = 0;
    wurm->level_complete_shrink_accumulator = 0;

    wurm->level_complete_start_length = wurm->snake.length;

    wurm->head_flash_timer = 0;

    wurm->state = WURM_LEVEL_COMPLETE;

    wurm_platform_audio_stop();
    wurm_audio_stop();
}

static void wurm_update_level_complete(void)
{
    uint32_t pieces_x;
    uint32_t pieces_y;
    uint32_t total_outer_pieces;
    uint32_t progress;
    uint32_t target_length;

    if (wurm->level_complete_phase == 0u)
    {
        pieces_x = SCREEN_WIDTH / WALL_THICKNESS;
        pieces_y = SCREEN_HEIGHT / WALL_THICKNESS;

        total_outer_pieces = pieces_x * 2u +(pieces_y - 2u) * 2u;

        if (wurm->level_complete_timer < 90u)
            wurm->level_complete_timer++;

        progress = wurm->level_complete_timer;

        wurm->level_complete_wall_step = (total_outer_pieces * progress) / 90u;

        if (progress >= 90u)
        {
            wurm->level_complete_wall_step = total_outer_pieces;

            wurm->snake.length = 1u;
            wurm->snake.segment_count = 1u;
        }
        else
        {
            target_length = 1u + ((wurm->level_complete_start_length - 1u) * (90u - progress)) / 90u;

            if (target_length < 1u)
                target_length = 1u;

            if (target_length < wurm->snake.length)
            {
                wurm->snake.length = target_length;

                if (wurm->snake.segment_count > wurm->snake.length)
                    wurm->snake.segment_count = wurm->snake.length;
            }
        }

        wurm->head_flash_timer = 90u - progress;

        wurm_sound_level_complete_tick();

        if (progress >= 90u)
        {
            wurm_audio_stop();
            wurm_platform_audio_stop();

            wurm->level_complete_phase = 1u;
            wurm->level_complete_timer = 60u;
        }

        return;
    }

    if (wurm->level_complete_phase == 1u)
    {
        if (wurm->level_complete_timer > 0u)
            wurm->level_complete_timer--;

        if (wurm->level_complete_timer != 0u)
            return;

        if (wurm->level_number + 1u < WURM_LEVEL_COUNT)
        {
            wurm->level_number++;

            wurm_load_level(wurm->level_number);
            wurm_begin_level_intro();
        }
        else
        {
            wurm->final_victory = 1;
            wurm->state_timer = 180u;
            wurm->state = WURM_GAME_OVER;

            wurm_sound_final();
        }
    }
}

static void wurm_update_initials(void)
{
    wurm->initials_cursor_timer++;

    if (wurm->initials_cursor_timer >= 30u)
        wurm->initials_cursor_timer = 0u;

    if (wurm->hall_lines < 14u)
    {
        if (wurm->state_timer > 0u)
            wurm->state_timer--;

        if (wurm->state_timer == 0u)
        {
            wurm->hall_lines++;
            wurm->state_timer = WURM_HOF_LINE_TICKS;
        }
    }
}

static void wurm_begin_game_over(void)
{
    wurm_audio_stop();
    wurm_platform_audio_stop();

    for (uint32_t i = 0; i < HALL_OF_FAME_ENTRIES; i++)
    {
        if (wurm->score > wurm->hall_of_fame[i].total_score)
        {
            for (uint32_t j = HALL_OF_FAME_ENTRIES - 1; j > i; j--)
            {
                wurm->hall_of_fame[j] = wurm->hall_of_fame[j - 1];
            }

            wurm->hall_of_fame[i].daily_score = wurm->score;
            wurm->hall_of_fame[i].total_score = wurm->score;

            wurm->hall_of_fame[i].initials[0] = '_';
            wurm->hall_of_fame[i].initials[1] = '_';
            wurm->hall_of_fame[i].initials[2] = '_';
            wurm->hall_of_fame[i].initials[3] = '\0';

            // Remember exactly which entry needs initials.
            wurm->hall_pending_index = i;

            wurm->initials[0] = '.';
            wurm->initials[1] = '.';
            wurm->initials[2] = '.';
            wurm->initials[3] = '\0';

            wurm->initials_pos = 0;

            wurm->hall_lines = 0;
            wurm->state_timer = WURM_HOF_LINE_TICKS;

            wurm->state = WURM_INITIALS;

            return;
        }
    }

    wurm->state = WURM_HALL_OF_FAME;
}

static void wurm_start_new_game(uint32_t seed)
{
    wurm->score = 0;
    wurm->food_eaten = 0;

    wurm->lives = 3;

    wurm->growth_pending = 0;
    wurm->speed_food_count = 0;
    wurm->speed_food_timer = 0;

    wurm->initials[0] = '.';
    wurm->initials[1] = '.';
    wurm->initials[2] = '.';
    wurm->initials[3] = '\0';

    wurm->initials_pos = 0;

    wurm_seed_rng(seed); // 🎲

    wurm->sound_direction_x = 1;
    wurm->sound_direction_y = 0;

    wurm->current_level = &wurm->levels[0];
    wurm->level_number = 0;

    wurm_clear_objects();

    wurm->snake.x = SNAKE_INITIAL_X;
    wurm->snake.y = SNAKE_INITIAL_Y;

    wurm->snake.dx = SNAKE_INITIAL_DIR_X;
    wurm->snake.dy = SNAKE_INITIAL_DIR_Y;

    wurm->snake.length = SNAKE_INITIAL_LEN;
    wurm->snake.segment_count = wurm->snake.length;

    for (uint32_t i = 0; i < MAX_SNAKE_LEN; i++)
    {
        wurm->snake.segment_x[i] = 0;
        wurm->snake.segment_y[i] = 0;
    }

    for (uint32_t i = 0; i < wurm->snake.length; i++)
    {
        wurm->snake.segment_x[i] = wurm->snake.x;
        wurm->snake.segment_y[i] = wurm->snake.y;
    }

    wurm->state_timer = 0;

    wurm->food_spawn_timer = WURM_FOOD_FIRST_SPAWN_TICKS;
    wurm->mine_spawn_timer = WURM_MINE_FIRST_SPAWN_TICKS;

    wurm_platform_audio_stop();
    wurm_audio_stop();

    wurm_begin_level_intro();
}

static void wurm_begin_hall_of_fame(void)
{
    wurm->hall_lines = 0;
    wurm->state_timer = WURM_HOF_LINE_TICKS;
    wurm->state = WURM_HALL_OF_FAME;

}

static void wurm_begin_level_intro(void)
{
    wurm->level_intro_timer = WURM_LEVEL_INTRO_TICKS;
    wurm->level_intro_step = 0;

    wurm->respawn_flash_timer = WURM_SPAWN_TICKS;

    wurm->state = WURM_LEVEL_INTRO;
}

static void wurm_update_intro(void)
{
    if (wurm->intro_timer > 0)
        wurm->intro_timer--;

    if (wurm->intro_timer == 0)
        wurm_begin_intro_explosion();
}

static void wurm_update_level_intro(void)
{
    uint32_t pieces_x;
    uint32_t pieces_y;
    uint32_t total_pieces;

    pieces_x = SCREEN_WIDTH / WALL_THICKNESS;
    pieces_y = SCREEN_HEIGHT / WALL_THICKNESS;

    total_pieces = pieces_x * 2u + (pieces_y - 2u) * 2u;

    if (wurm->level_intro_timer > 0u)
        wurm->level_intro_timer--;

    if (wurm->respawn_flash_timer > 0u)
        wurm->respawn_flash_timer--;

    if (wurm->level_intro_step < total_pieces && (wurm->level_intro_timer % WURM_HOF_LINE_TICKS) == 0u)
    {
        wurm->level_intro_step++;
    }

    if (wurm->level_intro_step >= total_pieces)
    {
        wurm->level_intro_step = total_pieces;

        if (wurm->level_intro_timer == 0u)
        {
            wurm->respawn_flash_timer = 0u;
            wurm->state = WURM_RUNNING;
        }
    }
}

static void wurm_update_hall_of_fame(void)
{
    if (wurm->hall_lines < 15u)
    {
        if (wurm->state_timer > 0)
            wurm->state_timer--;

        if (wurm->state_timer == 0)
        {
            wurm->hall_lines++;
            wurm->state_timer = WURM_HOF_LINE_TICKS;
        }
    }
}

void wurm_handle_event(uint32_t key, uint32_t modifiers)
{
    char c;

    (void)modifiers;

    if (wurm == NULL)
        return;

    if (wurm->state == WURM_INTRO)
    {
        wurm_begin_hall_of_fame();
        return;
    }

    if (wurm->state == WURM_HALL_OF_FAME)
    {
        if (wurm->hall_lines < 15u)
            return;

        if (key == PNO_KEY_ENTER)
        {
            wurm_start_new_game(wurm_platform_ticks() ^ 0x12345678u);
            return;
        }

        if (key == PNO_KEY_ESCAPE)  // NOTE: this is intercepted by "wurm_pno_handle_event()" in wurm_pno.c
        {
            wurm->state = WURM_INTRO;
            return;
        }

        return;
    }

    if (wurm->state != WURM_INITIALS)
        return;

    if (key == PNO_KEY_BACKSPACE)
    {
        if (wurm->initials_pos > 0u)
        {
            wurm->initials_pos--;
            wurm->initials[wurm->initials_pos] = '.';
        }

        return;
    }

    if (key == PNO_KEY_ENTER)
    {
        if (wurm->initials[0] != '.' &&
            wurm->initials[1] != '.' &&
            wurm->initials[2] != '.')
        {
            if (wurm->hall_pending_index < HALL_OF_FAME_ENTRIES)
            {
                wurm->hall_of_fame[wurm->hall_pending_index].initials[0] = wurm->initials[0];
                wurm->hall_of_fame[wurm->hall_pending_index].initials[1] = wurm->initials[1];
                wurm->hall_of_fame[wurm->hall_pending_index].initials[2] = wurm->initials[2];
                wurm->hall_of_fame[wurm->hall_pending_index].initials[3] = '\0';
            }

            wurm_begin_hall_of_fame();
        }

        return;
    }

    if (key >= PNO_KEY_A && key <= PNO_KEY_Z)
        c = (char)('A' + (key - PNO_KEY_A));
    else if (key >= PNO_KEY_0 && key <= PNO_KEY_9)
        c = (char)('0' + (key - PNO_KEY_0));
    else
        return;

    if (wurm->initials_pos < 3u)
    {
        wurm->initials[wurm->initials_pos] = c;
        wurm->initials_pos++;
    }
}

static void wurm_update_game_over(void)
{
    if (!wurm->final_victory)
    {
        wurm_begin_game_over();
        return;
    }

    wurm_sound_final_tick();

    if (wurm->state_timer > 0u)
        wurm->state_timer--;

    if (wurm->state_timer == 0u)
    {
        wurm_audio_stop();
        wurm_platform_audio_stop();

        wurm->final_victory = 0;

        wurm_begin_game_over();
    }
}

//BEGIN 📺 Renderer 🪱

//TODO wurm_draw_special() has exactly the same structure as wurm_platform_draw_char(). Unify concept.
static void wurm_draw_special(
    uint32_t x,
    uint32_t y,
    uint32_t glyph,
    uint8_t color)
{
    const uint8_t *data;

    if (g_wurm_renderer.target == NULL)     return;
    if (glyph >= FONT_SPECIAL_COUNT)        return;

    data = &font_special_table[glyph * FONT_GLYPH_SIZE];

    for (uint32_t row = 0; row < FONT_GLYPH_SIZE; row++)
    {
        uint8_t bits = data[row];

        for (uint32_t col = 0; col < FONT_GLYPH_SIZE; col++)
        {
            if (bits & 0x80u)
            {
                wurm_platform_putpixel(
                    g_wurm_renderer.target,
                    x + col,
                    y + row,
                    color);
            }

            bits <<= 1;
        }
    }
}

static void wurm_draw_food(const WurmFood *item)
{
    uint8_t color;
    uint32_t blink;

    if (item == NULL)   return;
    if (!item->active)  return;

    if (item->type == WURM_FOOD_GIGA)
        color = COLOR_FOOD_GIGA;
    else if (item->type == WURM_FOOD_MEGA)
        color = COLOR_FOOD_MEGA;
    else
        color = COLOR_FOOD;

    if (item->fade_timer > 0u)
    {
        blink = WURM_FOOD_FADE_TICKS - item->fade_timer;

        if ((blink / 4u) & 1u)
            return;
    }

    if (
        item->lifetime <= WURM_FOOD_FADE_TICKS)
    {
        if ((item->lifetime / 4u) & 1u)
            return;
    }

    wurm_draw_special(
        (uint32_t)item->x,
        (uint32_t)item->y,
        FONT_SPECIAL_SPIKY_BALL,
        color);
}

static void wurm_draw_mine(const WurmMine *mine)
{
    Rect r;
    uint8_t outer_color;
    uint32_t progress;

    if (mine == NULL)       return;
    if (!mine->active)      return;

    if (mine->exploding)
    {
        progress = WURM_MINE_EXPLOSION_TICKS - mine->explode_timer;

        if (progress & 2u)  return;

        r.x = (uint32_t)mine->x - progress / 2u;
        r.y = (uint32_t)mine->y - progress / 2u;
        r.width = 8u + progress;
        r.height = 8u + progress;
        r.color = COLOR_DEAD;

        wurm_platform_draw_rect(&g_wurm_renderer, &r);

        if (progress < 10u)
        {
            r.x = (uint32_t)mine->x + 2u;
            r.y = (uint32_t)mine->y + 2u;
            r.width = 4u;
            r.height = 4u;
            r.color = COLOR_WALL_INNER;

            wurm_platform_draw_rect(&g_wurm_renderer, &r);
        }

        return;
    }

    if (mine->spawn_timer > 0u)
    {
        progress = WURM_MINE_SPAWN_FADE_TICKS - mine->spawn_timer;

        if ((progress / 4u) & 1u)
            return;
    }

    if ((mine->lifetime / WURM_MINE_FLASH_TICKS) & 1u)
    {
        outer_color = COLOR_DEAD;
    }
    else
    {
        outer_color = COLOR_MINE;
    }

    r.x = (uint32_t)mine->x;
    r.y = (uint32_t)mine->y;
    r.width = 8;
    r.height = 8;
    r.color = outer_color;

    wurm_platform_draw_rect(&g_wurm_renderer, &r);

    r.x += 2;
    r.y += 2;
    r.width = 4;
    r.height = 4;
    r.color = COLOR_WALL_INNER;

    wurm_platform_draw_rect(&g_wurm_renderer, &r);
}

static void wurm_draw(void)
{
    Rect r;

    r.width = WURM_RECT_SIZE;
    r.height = WURM_RECT_SIZE;
    r.color = COLOR_BODY;

    for (uint32_t i = 1; i < wurm->snake.segment_count; i++)
    {
        r.x = (uint32_t)wurm->snake.segment_x[i];
        r.y = (uint32_t)wurm->snake.segment_y[i];

        wurm_platform_draw_rect(&g_wurm_renderer, &r);
    }

    r.x = (uint32_t)wurm->snake.x;
    r.y = (uint32_t)wurm->snake.y;

    r.width = WURM_RECT_SIZE;
    r.height = WURM_RECT_SIZE;

    if (wurm->state == WURM_DEATH)
    {
        r.color = COLOR_DEAD;
    }
    else if ((wurm->state == WURM_RESPAWN || wurm->state == WURM_LEVEL_INTRO) && wurm->respawn_flash_timer > 0u && (wurm->respawn_flash_timer / 5u) % 2u == 0u)
    {
        r.color = COLOR_TEXT;
    }
    else if (wurm->state == WURM_LEVEL_COMPLETE && wurm->head_flash_timer > 0u && (wurm->head_flash_timer / 5u) % 2u == 0u)
    {
        r.color = COLOR_TEXT;
    }
    else
    {
        r.color = COLOR_HEAD;
    }

    wurm_platform_draw_rect(&g_wurm_renderer, &r);

    // 👄 Mouth NOTE: NO! It is NOT (!!!) too large - it's a perfect worm mouth!
    if (wurm->state != WURM_DEATH && (wurm->mouth_timer / 10u) == 0u)
    {

        wurm_platform_putpixel(
            g_wurm_renderer.target,
            (uint32_t)wurm->snake.x + 1u,
            (uint32_t)wurm->snake.y + 1u,
            COLOR_WALL_INNER);

        wurm_platform_putpixel(
            g_wurm_renderer.target,
            (uint32_t)wurm->snake.x + 1u,
            (uint32_t)wurm->snake.y + 2u,
            COLOR_WALL_INNER);

        wurm_platform_putpixel(
            g_wurm_renderer.target,
            (uint32_t)wurm->snake.x + 2u,
            (uint32_t)wurm->snake.y + 1u,
            COLOR_WALL_INNER);

        wurm_platform_putpixel(
            g_wurm_renderer.target,
            (uint32_t)wurm->snake.x + 2u,
            (uint32_t)wurm->snake.y + 2u,
            COLOR_WALL_INNER);
    }

    for (uint32_t i = 0; i < MAX_FOOD; i++)
        wurm_draw_food(&wurm->foods[i]);

    for (uint32_t i = 0; i < MAX_MINES; i++)
        wurm_draw_mine(&wurm->mines[i]);

    wurm_draw_mouse_target(); // 🌟 <- 🖱️
}

static void wurm_draw_wall_rect(
    uint32_t x,
    uint32_t y,
    uint32_t width,
    uint32_t height)
{
    Rect r;

    r.x = x;
    r.y = y;
    r.width = width;
    r.height = height;
    r.color = COLOR_WALL;

    wurm_platform_draw_rect(&g_wurm_renderer, &r);

    if (width > 4u && height > 4u)
    {
        r.x += 2u;
        r.y += 2u;
        r.width -= 4u;
        r.height -= 4u;
        r.color = COLOR_WALL_INNER;

        wurm_platform_draw_rect(&g_wurm_renderer, &r);
    }
}

static void wurm_draw_walls(void)
{
    uint32_t piece;
    uint32_t pieces_x;
    uint32_t pieces_y;
    uint32_t total_pieces;
    uint32_t visible_pieces;

    pieces_x = SCREEN_WIDTH / WALL_THICKNESS;
    pieces_y = SCREEN_HEIGHT / WALL_THICKNESS;

    total_pieces = pieces_x * 2u + (pieces_y - 2u) * 2u;

    if (wurm->state == WURM_LEVEL_INTRO)
    {
        visible_pieces = wurm->level_intro_step;

        if (visible_pieces > total_pieces)
            visible_pieces = total_pieces;
    }
    else if (wurm->state == WURM_LEVEL_COMPLETE)
    {
        if (wurm->level_complete_phase == 0u)
        {
            if (wurm->level_complete_wall_step >= total_pieces)
                visible_pieces = 0;
            else
                visible_pieces = total_pieces - wurm->level_complete_wall_step;
        }
        else
        {
            visible_pieces = 0;
        }
    }
    else
    {
        visible_pieces = total_pieces;
    }

    piece = 0;

    for (uint32_t i = 0; i < pieces_x; i++)
    {
        if (piece < visible_pieces)
        {
            wurm_draw_wall_rect(
                i * WALL_THICKNESS,
                0,
                WALL_THICKNESS,
                WALL_THICKNESS);
        }

        piece++;
    }

    for (uint32_t i = 0; i < pieces_x; i++)
    {
        if (piece < visible_pieces)
        {
            wurm_draw_wall_rect(
                i * WALL_THICKNESS,
                SCREEN_HEIGHT - WALL_THICKNESS,
                WALL_THICKNESS,
                WALL_THICKNESS);
        }

        piece++;
    }

    for (uint32_t i = 1; i < pieces_y - 1u; i++)
    {
        if (piece < visible_pieces)
        {
            wurm_draw_wall_rect(
                0,
                i * WALL_THICKNESS,
                WALL_THICKNESS,
                WALL_THICKNESS);
        }

        piece++;
    }

    for (uint32_t i = 1; i < pieces_y - 1u; i++)
    {
        if (piece < visible_pieces)
        {
            wurm_draw_wall_rect(
                SCREEN_WIDTH - WALL_THICKNESS,
                i * WALL_THICKNESS,
                WALL_THICKNESS,
                WALL_THICKNESS);
        }

        piece++;
    }

    if (wurm->state != WURM_LEVEL_COMPLETE || wurm->level_complete_phase == 0u)
    {
        wurm_draw_internal_walls();
    }
}

static void wurm_draw_internal_walls(void)
{
    for (uint32_t i = 0; i < wurm->current_level->wall_count; i++)
    {
        WurmWall *wall = &wurm->current_level->walls[i];

        wurm_draw_wall_rect(
            (uint32_t)wall->x,
            (uint32_t)wall->y,
            wall->width,
            wall->height);
    }
}

static void wurm_draw_number(uint32_t x, uint32_t y, uint32_t value, uint32_t digits, uint8_t color)
{
    char text[16];
    uint32_t len;

    len = wurm_u32_to_text(value, text);

    if (len > digits)
        len = digits;

    while (len < digits)
    {
        for (uint32_t i = len; i > 0; i--)
            text[i] = text[i - 1];

        text[0] = '0';
        len++;
    }

    text[len] = '\0';

    wurm_platform_draw_text(
        &g_wurm_renderer,
        x,
        y,
        text,
        color);
}

static uint32_t wurm_u32_to_text(uint32_t value, char *out)
{
    char temp[10];
    uint32_t digits = 0;

    if (value == 0)
    {
        out[0] = '0';
        out[1] = '\0';

        return 1;
    }

    while (value > 0)
    {
        temp[digits++] = (char)('0' + (value % 10));

        value /= 10;
    }

    for (uint32_t i = 0; i < digits; i++)
    {
        out[i] = temp[digits - 1 - i];
    }

    out[digits] = '\0';

    return digits;
}

static void wurm_draw_hud_shadow(void)
{
    wurm_draw_number(
        10,
        2,
        wurm->score,
        5,
        COLOR_WALL_INNER);

    for (uint32_t j = 0; j < 10u; j++)
    {
        wurm_draw_special(
            53 + j * 6u,
            2,
            FONT_SPECIAL_SPIKY_BALL,
            COLOR_WALL_INNER);
    }

    wurm_platform_draw_text(
        &g_wurm_renderer,
        121,
        2,
        "HYPER-WURM",
        COLOR_WALL_INNER);

    for (uint32_t l = 0; l < 10u; l++)
    {
        wurm_draw_special(
            209 + l * 6u,
            2,
            FONT_SPECIAL_SPIKY_BALL,
            COLOR_WALL_INNER);
    }

    for (uint32_t i = 0; i < wurm->lives; i++)
    {
        wurm_draw_special(
            278 + i * 12u,
            2,
            FONT_SPECIAL_HEART,
            COLOR_WALL_INNER);
    }
}

static void wurm_draw_hud(void)
{
    wurm_draw_hud_shadow();

    wurm_draw_number(
        9,
        1,
        wurm->score,
        5,
        COLOR_HUD);

    for (uint32_t j = 0; j < 10u; j++)
    {
        wurm_draw_special(
            52 + j * 6u,
            1,
            FONT_SPECIAL_SPIKY_BALL,
            COLOR_MINE);
    }

    wurm_platform_draw_text(
        &g_wurm_renderer,
        120,
        1,
        "HYPER-WURM",
        COLOR_HUD);

    for (uint32_t l = 0; l < 10u; l++)
    {
        wurm_draw_special(
            208 + l * 6u,
            1,
            FONT_SPECIAL_SPIKY_BALL,
            COLOR_MINE);
    }

    for (uint32_t i = 0; i < wurm->lives; i++)
    {
        wurm_draw_special(
            277 + i * 12u,
            1,
            FONT_SPECIAL_HEART,
            COLOR_DEAD);
    }
}

static void wurm_draw_popups(void)
{
    char text[16];

    for (uint32_t i = 0; i < MAX_SCORE_POPUPS; i++)
    {
        if (!wurm->popups[i].active)
            continue;

        if (wurm->popups[i].text != NULL)
        {
            wurm_platform_draw_text(
                &g_wurm_renderer,
                (uint32_t)wurm->popups[i].x,
                (uint32_t)wurm->popups[i].y,
                wurm->popups[i].text,
                wurm->popups[i].color);
        }
        else
        {
            wurm_u32_to_text(wurm->popups[i].value, text);

            wurm_platform_draw_text(
                &g_wurm_renderer,
                (uint32_t)wurm->popups[i].x,
                (uint32_t)wurm->popups[i].y,
                "+",
                wurm->popups[i].color);

            wurm_platform_draw_text(
                &g_wurm_renderer,
                (uint32_t)wurm->popups[i].x + 8,
                (uint32_t)wurm->popups[i].y,
                text,
                wurm->popups[i].color);
        }
    }
}

static void wurm_draw_death_text(void)
{
    wurm_platform_draw_text(
        &g_wurm_renderer,
        (uint32_t)wurm->snake.x - 12,
        (uint32_t)wurm->snake.y - 14,
        "ARRGH..",
        COLOR_DEAD);
}

static void wurm_draw_hall_of_fame(void)
{
    if (wurm->hall_lines >= 1u)
        wurm_draw_hall_of_fame_title();

    if (wurm->hall_lines >= 2u)
        wurm_draw_hall_of_fame_separator();

    if (wurm->hall_lines >= 3u)
    {
        wurm_platform_draw_text(
            &g_wurm_renderer,
            84,
            48,
            "Tages",
            COLOR_TEXT);

        wurm_platform_draw_text(
            &g_wurm_renderer,
            212,
            48,
            "Gesamt",
            COLOR_TEXT);
    }

    if (wurm->hall_lines >= 4u)
    {
        wurm_platform_draw_text(
            &g_wurm_renderer,
            84,
            56,
            "Beste",
            COLOR_TEXT);

        wurm_platform_draw_text(
            &g_wurm_renderer,
            212,
            56,
            "Beste",
            COLOR_TEXT);
    }

    if (wurm->hall_lines >= 5u)
        wurm_draw_hall_of_fame_column_separators();

    for (uint32_t i = 0; i < HALL_OF_FAME_ENTRIES; i++)
    {
        uint32_t row_line = 6u + i;
        uint32_t y = 76u + i * 16u;

        if (wurm->hall_lines < row_line)
            break;

        wurm_platform_draw_text(
            &g_wurm_renderer,
            54,
            y,
            i == 0 ? "1" :
            i == 1 ? "2" :
            i == 2 ? "3" :
            i == 3 ? "4" :
            i == 4 ? "5" :
            i == 5 ? "6" :
            i == 6 ? "7" : "8",
            COLOR_TEXT);

        wurm_draw_number(
            72,
            y,
            wurm->hall_of_fame[i].daily_score,
            5,
            COLOR_TEXT);

        wurm_platform_draw_text(
            &g_wurm_renderer,
            120,
            y,
            wurm->hall_of_fame[i].initials,
            COLOR_TEXT);

        wurm_draw_number(
            192,
            y,
            wurm->hall_of_fame[i].total_score,
            5,
            COLOR_TEXT);

        wurm_platform_draw_text(
            &g_wurm_renderer,
            240,
            y,
            wurm->hall_of_fame[i].initials,
            COLOR_TEXT);
    }

    if (wurm->state != WURM_INITIALS && wurm->hall_lines >= 14u)
    {
        wurm_platform_draw_text(
            &g_wurm_renderer,
            56,
            204,
            "<RETURN> = START",
            COLOR_TEXT);
    }

    if (wurm->state != WURM_INITIALS && wurm->hall_lines >= 15u)
    {
        wurm_platform_draw_text(
            &g_wurm_renderer,
            96,
            212,
            "<@> = ENDE",
            COLOR_TEXT);
    }
}

static void wurm_draw_initials(void)
{
    char slot[2];

    wurm_draw_hall_of_fame();

    if (wurm->hall_lines < 14u)
        return;

    wurm_platform_draw_text(
        &g_wurm_renderer,
        8,
        204,
        "GEBEN SIE IHRE INITALIEN EIN: ?",
        COLOR_TEXT);

    for (uint32_t i = 0; i < 3u; i++)
    {
        if (i == wurm->initials_pos && wurm->initials_cursor_timer < 15u)
        {
            slot[0] = ' ';
        }
        else
        {
            slot[0] = wurm->initials[i];
        }

        slot[1] = '\0';

        wurm_platform_draw_text(
            &g_wurm_renderer,
            272u + i * 8u,
            204,
            slot,
            COLOR_TEXT);
    }
}

static void wurm_draw_big_char(uint32_t x, uint32_t y, char c, uint8_t color)
{
    static const uint8_t h[7] =
    {
        0x11,
        0x11,
        0x11,
        0x1F,
        0x11,
        0x11,
        0x11
    };

    static const uint8_t y_char[7] =
    {
        0x11,
        0x11,
        0x0A,
        0x04,
        0x04,
        0x04,
        0x04
    };

    static const uint8_t p[7] =
    {
        0x1E,
        0x11,
        0x11,
        0x1E,
        0x10,
        0x10,
        0x10
    };

    static const uint8_t e[7] =
    {
        0x1F,
        0x10,
        0x10,
        0x1E,
        0x10,
        0x10,
        0x1F
    };

    static const uint8_t r[7] =
    {
        0x1E,
        0x11,
        0x11,
        0x1E,
        0x14,
        0x12,
        0x11
    };

    static const uint8_t w[7] =
    {
        0x11,
        0x11,
        0x11,
        0x15,
        0x15,
        0x15,
        0x0A
    };

    static const uint8_t u[7] =
    {
        0x11,
        0x11,
        0x11,
        0x11,
        0x11,
        0x11,
        0x0E
    };

    static const uint8_t m[7] =
    {
        0x11,
        0x1B,
        0x15,
        0x15,
        0x11,
        0x11,
        0x11
    };

    const uint8_t *pattern;

    if (c == 'H')
        pattern = h;
    else if (c == 'Y')
        pattern = y_char;
    else if (c == 'P')
        pattern = p;
    else if (c == 'E')
        pattern = e;
    else if (c == 'R')
        pattern = r;
    else if (c == 'W')
        pattern = w;
    else if (c == 'U')
        pattern = u;
    else if (c == 'M')
        pattern = m;
    else
        return;

    for (uint32_t row = 0; row < 7u; row++)
    {
        uint8_t bits = pattern[row];

        for (uint32_t col = 0; col < 5u; col++)
        {
            if (bits & (1u << (4u - col)))
            {
                Rect rect;

                rect.x = x + col * 6u;
                rect.y = y + row * 6u;
                rect.width = 5u;
                rect.height = 5u;
                rect.color = color;

                wurm_platform_draw_rect(&g_wurm_renderer, &rect);
            }
        }
    }
}

static void wurm_draw_intro(void)
{
    wurm_draw_big_char(62, 42, 'H', COLOR_TEXT);
    wurm_draw_big_char(98, 42, 'Y', COLOR_TEXT);
    wurm_draw_big_char(134, 42, 'P', COLOR_TEXT);
    wurm_draw_big_char(170, 42, 'E', COLOR_TEXT);
    wurm_draw_big_char(206, 42, 'R', COLOR_TEXT);
    wurm_draw_big_char(92, 94, 'W', COLOR_HUD);
    wurm_draw_big_char(128, 94, 'U', COLOR_HUD);
    wurm_draw_big_char(164, 94, 'R', COLOR_HUD);
    wurm_draw_big_char(200, 94, 'M', COLOR_HUD);
    wurm_platform_draw_text(&g_wurm_renderer, 112, 150, "von ArChanum", COLOR_DEAD);
    wurm_platform_draw_text(&g_wurm_renderer, 152, 166, "2026", COLOR_DEAD);
}

static void wurm_draw_level_complete(void)
{
    Rect r;

    if (wurm->level_complete_phase != 0u)
        return;

    if (wurm->head_flash_timer == 0u)
        return;

    if ((wurm->head_flash_timer / 5u) % 2u != 0u)
        return;

    r.x = (uint32_t)wurm->snake.x;
    r.y = (uint32_t)wurm->snake.y;
    r.width = WURM_RECT_SIZE;
    r.height = WURM_RECT_SIZE;
    r.color = COLOR_TEXT;

    wurm_platform_draw_rect(&g_wurm_renderer, &r);
}

static void wurm_draw_game_over(void)
{
    if (!wurm->final_victory)
        return;

    wurm_platform_draw_text(
        &g_wurm_renderer,
        120,
        112,
        "SPIELENDE",
        COLOR_TEXT);
}

static const uint8_t wurm_hof_h[7] =
{
    0x11,
    0x11,
    0x11,
    0x1F,
    0x11,
    0x11,
    0x11
};

static const uint8_t wurm_hof_a[7] =
{
    0x0E,
    0x11,
    0x11,
    0x1F,
    0x11,
    0x11,
    0x11
};

static const uint8_t wurm_hof_l[7] =
{
    0x10,
    0x10,
    0x10,
    0x10,
    0x10,
    0x10,
    0x1F
};

static const uint8_t wurm_hof_o[7] =
{
    0x0E,
    0x11,
    0x11,
    0x11,
    0x11,
    0x11,
    0x0E
};

static const uint8_t wurm_hof_f[7] =
{
    0x1F,
    0x10,
    0x10,
    0x1E,
    0x10,
    0x10,
    0x10
};

static const uint8_t wurm_hof_m[7] =
{
    0x11,
    0x1B,
    0x15,
    0x15,
    0x11,
    0x11,
    0x11
};

static const uint8_t wurm_hof_e[7] =
{
    0x1F,
    0x10,
    0x10,
    0x1E,
    0x10,
    0x10,
    0x1F
};

static const uint8_t *wurm_hof_get_char(
    char c)
{
    if (c == 'H')
        return wurm_hof_h;

    if (c == 'A')
        return wurm_hof_a;

    if (c == 'L')
        return wurm_hof_l;

    if (c == 'O')
        return wurm_hof_o;

    if (c == 'F')
        return wurm_hof_f;

    if (c == 'M')
        return wurm_hof_m;

    if (c == 'E')
        return wurm_hof_e;

    return NULL;


}

static void wurm_draw_hof_char(uint32_t x, uint32_t y, char c, uint8_t color)
{
    const uint8_t *pattern;
    const uint32_t scale = 2u;

    pattern = wurm_hof_get_char(c);

    if (pattern == NULL)
        return;

    for (uint32_t row = 0; row < 7u; ++row)
    {
        uint8_t bits = pattern[row];

        for (uint32_t col = 0; col < 5u; ++col)
        {
            if (bits & (1u << (4u - col)))
            {
                Rect rect;

                rect.x = x + col * scale;
                rect.y = y + row * scale;
                rect.width = scale;
                rect.height = scale;
                rect.color = color;

                wurm_platform_draw_rect(&g_wurm_renderer, &rect);
            }
        }
    }
}

static void wurm_draw_hall_of_fame_title(void)
{
    static const char title[] = "HALL OF FAME";

    const uint32_t scale = 2u;
    const uint32_t char_width = 5u * scale;
    const uint32_t char_advance = char_width + 2u;
    const uint32_t space_width = 6u;

    uint32_t width = 0;

    for (uint32_t i = 0; title[i] != '\0'; ++i)
    {
        if (title[i] == ' ')
            width += space_width;
        else
            width += char_advance;
    }

    if (width >= 320u)
        return;

    uint32_t x = (320u - width) / 2u;
    uint32_t y = 12u;

    for (uint32_t i = 0; title[i] != '\0'; ++i)
    {
        char c = title[i];

        if (c == ' ')
        {
            x += space_width;
            continue;
        }

        wurm_draw_hof_char(
            x + 2u,
            y + 2u,
            c,
            COLOR_DEAD);

        x += char_advance;
    }

    x = (320u - width) / 2u;

    for (uint32_t i = 0; title[i] != '\0'; ++i)
    {
        char c = title[i];

        if (c == ' ')
        {
            x += space_width;
            continue;
        }

        wurm_draw_hof_char(
            x,
            y,
            c,
            COLOR_TEXT);

        x += char_advance;
    }
}

static void wurm_draw_hall_of_fame_separator(void)
{
    Rect rect;

    rect.x = 78;
    rect.y = 31;
    rect.width = 164;
    rect.height = 2;
    rect.color = COLOR_DEAD;

    wurm_platform_draw_rect(&g_wurm_renderer, &rect);

    rect.x = 86;
    rect.y = 35;
    rect.width = 148;
    rect.height = 2;
    rect.color = COLOR_TEXT;

    wurm_platform_draw_rect(&g_wurm_renderer, &rect);

    rect.x = 96;
    rect.y = 39;
    rect.width = 128;
    rect.height = 1;
    rect.color = COLOR_DEAD;

    wurm_platform_draw_rect(&g_wurm_renderer, &rect);
}

static void wurm_draw_hall_of_fame_column_separators(void)
{
    Rect rect;

    rect.x = 82;
    rect.y = 66;
    rect.width = 42;
    rect.height = 2;
    rect.color = COLOR_TEXT;

    wurm_platform_draw_rect(&g_wurm_renderer, &rect);

    rect.x = 210;
    rect.y = 66;
    rect.width = 42;
    rect.height = 2;
    rect.color = COLOR_TEXT;

    wurm_platform_draw_rect(&g_wurm_renderer, &rect);

    rect.x = 88;
    rect.y = 69;
    rect.width = 30;
    rect.height = 1;
    rect.color = COLOR_DEAD;

    wurm_platform_draw_rect(&g_wurm_renderer, &rect);

    rect.x = 216;
    rect.y = 69;
    rect.width = 30;
    rect.height = 1;
    rect.color = COLOR_DEAD;

    wurm_platform_draw_rect(&g_wurm_renderer, &rect);
}
//END 📺 Renderer 🪱

//BEGIN 📢 Sound 🙉
// HD Audio stuff
static uint32_t wurm_audio_ticks_to_frames(uint32_t ticks)
{
    uint32_t frames;

    frames = ticks * 800u;

    if (frames == 0u && ticks != 0u)
        frames = 1u;

    return frames;
}

// V12 included
static void wurm_audio_hda_fill(void *user_data, int16_t *samples, uint32_t frames)
{
    uint32_t i;

    (void)user_data;

    if (samples == 0)   return;

    for (i = 0; i < frames; ++i)
    {
        int32_t sample_left;
        int32_t sample_right;

        if (!wurm->audio_enabled)
        {
            sample_left = 0;
            sample_right = 0;
        }

        else if (wurm->food_sound_remaining_frames != 0u)
        {
            int32_t food_wave;
            int32_t food_sample;
            uint32_t elapsed;
            uint32_t envelope;
            uint32_t progress;
            uint32_t phase_step;

            food_wave = wurm_audio_food_wave(wurm->food_sound_phase);

            elapsed = wurm->food_sound_total_frames - wurm->food_sound_remaining_frames;

            // Short attack, then decay. First ~15%: fade in quickly. Remaining ~85%: fade out.
            if (elapsed < wurm->food_sound_total_frames / 7u)
            {
                envelope = (elapsed * 255u) / (wurm->food_sound_total_frames / 7u + 1u);
            }
            else
            {
                envelope = (wurm->food_sound_remaining_frames * 255u) / (wurm->food_sound_total_frames * 6u / 7u + 1u);
            }

            if (envelope > 255u)
                envelope = 255u;

            food_sample = (food_wave * (int32_t)envelope) / 255;

            // Keep pickup clearly below the engine.
            food_sample = (food_sample * 30) / 128;

            sample_left = food_sample;

            sample_right = food_sample;

            // Linear pitch sweep.
            progress = elapsed;

            if (progress > wurm->food_sound_total_frames)
            {
                progress = wurm->food_sound_total_frames;
            }

            phase_step = wurm->food_sound_start_phase_step + (((wurm->food_sound_end_phase_step - wurm->food_sound_start_phase_step) * progress) / (wurm->food_sound_total_frames + 1u));

            wurm->food_sound_phase += phase_step;

            wurm->food_sound_remaining_frames--;

            if (wurm->food_sound_remaining_frames == 0u)
            {
                wurm->boost_sound_ducked = false;

                wurm->food_sound_phase = 0u;
                wurm->food_sound_start_phase_step = 0u;
                wurm->food_sound_end_phase_step = 0u;
                wurm->food_sound_total_frames = 0u;

                wurm->food_sound_start_frequency = 0u;
                wurm->food_sound_end_frequency = 0u;
            }
        }
        else if (wurm->boost_sound_active)
        {
            uint32_t phase;
            uint32_t pulse_phase;
            uint32_t rpm;
            uint32_t phase_step;
            uint32_t intake_phase;
            int32_t engine;
            int32_t pulse;
            int32_t rumble;
            int32_t mechanical;
            int32_t intake;
            int32_t bank_a;
            int32_t bank_b;

            rpm = wurm->boost_sound_rpm;

            if (rpm < 1200u)
                rpm = 1200u;

            if (rpm > 7200u)
                rpm = 7200u;

            phase = wurm->boost_sound_phase;

            pulse_phase = wurm->boost_sound_pulse_phase;

            phase_step = rpm * 1491u;

            intake_phase = phase * 23u;

            engine = wurm_audio_engine_wave(phase);

            pulse = wurm_audio_engine_pulse(pulse_phase);

            rumble = wurm_audio_triangle(phase >> 2);

            mechanical = wurm_audio_triangle(phase * 7u);

            intake = wurm_audio_triangle(intake_phase);

            bank_a = engine + pulse * 28 + rumble * 28 + mechanical * 8 + intake * 5;
            bank_b = engine + pulse * 24 + rumble * 28 + mechanical * 10 + intake * 7;

            sample_left = (bank_a * 48) / 128;
            sample_right = (bank_b * 48) / 128;

            wurm->boost_sound_phase += phase_step;
            wurm->boost_sound_pulse_phase += wurm->boost_sound_pulse_step;
        }

        else if (wurm->move_sound_remaining_frames != 0u)
        {
            int32_t move_wave;
            uint32_t elapsed;
            uint32_t envelope;
            uint32_t progress;
            uint32_t phase_step;

            elapsed = wurm->move_sound_total_frames - wurm->move_sound_remaining_frames;

            // Short attack: 0% -> 12% of sound; Then a relatively quick decay.
            if (elapsed < wurm->move_sound_total_frames / 8u)
            {
                envelope = (elapsed * 255u) / (wurm->move_sound_total_frames / 8u + 1u);
            }
            else
            {
                envelope = (wurm->move_sound_remaining_frames * 255u) / (wurm->move_sound_total_frames * 7u / 8u + 1u);
            }

            if (envelope > 255u)
                envelope = 255u;

            move_wave = wurm_audio_move_wave(wurm->move_sound_phase);

            // Keep movement below food and engine volume.
            move_wave = (move_wave * (int32_t)envelope) / 255;

            move_wave = (move_wave * 38) / 128;

            // Small stereo difference. This isn't a hard left/right pan; it simply gives the sound a little more character.
            sample_left = move_wave;
            sample_right = (move_wave * 92) / 100;

            // Linear pitch sweep.
            progress = elapsed;

            if (progress > wurm->move_sound_total_frames)
            {
                progress = wurm->move_sound_total_frames;
            }

            phase_step = wurm->move_sound_start_phase_step + (((wurm->move_sound_end_phase_step - wurm->move_sound_start_phase_step) * progress) / (wurm->move_sound_total_frames + 1u));

            wurm->move_sound_phase += phase_step;

            wurm->move_sound_remaining_frames--;

            if (wurm->move_sound_remaining_frames == 0u)
            {
                wurm->move_sound_phase = 0u;

                wurm->move_sound_start_phase_step = 0u;

                wurm->move_sound_end_phase_step = 0u;

                wurm->move_sound_total_frames = 0u;
            }
        }
        else if (wurm->audio_remaining_frames != 0 && wurm->audio_frequency != 0)
        {
            if (wurm->audio_phase < 0x80000000u)
                sample_left = WURM_AUDIO_AMPLITUDE;
            else
                sample_left = -WURM_AUDIO_AMPLITUDE;

            sample_right =
            sample_left;

            wurm->audio_phase +=
            wurm->audio_phase_step;

            wurm->audio_remaining_frames--;

            if (wurm->audio_remaining_frames == 0)
            {
                wurm->audio_frequency = 0;
                wurm->audio_phase = 0;
                wurm->audio_phase_step = 0;
            }
        }
        else
        {
            sample_left = 0;
            sample_right = 0;
        }

        if (sample_left > 32767)
            sample_left = 32767;

        if (sample_left < -32768)
            sample_left = -32768;

        if (sample_right > 32767)
            sample_right = 32767;

        if (sample_right < -32768)
            sample_right = -32768;

        samples[i * 2u]      = (int16_t)sample_left;
        samples[i * 2u + 1u] = (int16_t)sample_right;
    }
}

static void wurm_audio_play(uint32_t frequency, uint32_t duration_ticks)
{
    if (wurm == NULL || !wurm->audio_enabled)
        return;

    if (frequency == 0u || duration_ticks == 0u)
    {
        wurm_audio_stop();
        return;
    }

    if (wurm->audio_backend == WURM_AUDIO_BACKEND_EARBLEEDER)
    {
        wurm_platform_audio_play(frequency, duration_ticks);
        return;
    }

    if (wurm->audio_backend != WURM_AUDIO_BACKEND_HDA)
        return;

    wurm->audio_frequency = frequency;
    wurm->audio_phase_step = frequency * 89478u;
    wurm->audio_phase = 0u;
    wurm->audio_remaining_frames = wurm_audio_ticks_to_frames(duration_ticks);

    wurm->food_sound_remaining_frames = 0u;
    wurm->move_sound_remaining_frames = 0u;
    wurm->boost_sound_active = false;
}

static void wurm_audio_stop(void)
{
    wurm->audio_frequency = 0;
    wurm->audio_phase = 0;
    wurm->audio_phase_step = 0;
    wurm->audio_remaining_frames = 0;

    if (wurm->audio_backend == WURM_AUDIO_BACKEND_EARBLEEDER)
    {
        wurm_platform_audio_stop();
    }
}

static void wurm_sound_death(void)
{
    wurm_audio_play(700u, WURM_DEATH_TICKS);
}

static void wurm_sound_move_begin(uint32_t start_frequency, uint32_t end_frequency, uint32_t duration_ticks)
{
    if (!wurm->audio_enabled)  return;
    if (start_frequency == 0u || end_frequency == 0u || duration_ticks == 0u)   return;

    wurm->move_sound_phase = 0u;
    wurm->move_sound_start_phase_step = start_frequency * 89478u;
    wurm->move_sound_end_phase_step = end_frequency * 89478u;
    wurm->move_sound_remaining_frames = wurm_audio_ticks_to_frames(duration_ticks);
    wurm->move_sound_total_frames = wurm->move_sound_remaining_frames;

    // Earbleeder cannot reproduce the synthesized waveform, so it gets the starting pitch. HDA uses the full synthesized movement sound.
    if (wurm->audio_backend == WURM_AUDIO_BACKEND_EARBLEEDER)
    {
        wurm_platform_audio_play(start_frequency, duration_ticks);
    }
}

static void wurm_sound_step(void)
{
    uint32_t frequency;
    uint32_t end_frequency;

    // Keep the original directional pitch identity. The actual sound is now synthesized below, so these values no longer need to be extremely short / harsh.
    frequency = 300u;

    if (wurm->snake.dx == 0 && wurm->snake.dy < 0)
        frequency = 900u;
    else if (wurm->snake.dx == 0 && wurm->snake.dy > 0)
        frequency = 500u;
    else if (wurm->snake.dx < 0 && wurm->snake.dy == 0)
        frequency = 350u;
    else if (wurm->snake.dx > 0 && wurm->snake.dy == 0)
        frequency = 700u;
    else if (wurm->snake.dx < 0 && wurm->snake.dy < 0)
        frequency = 1000u;
    else if (wurm->snake.dx > 0 && wurm->snake.dy < 0)
        frequency = 1100u;
    else if (wurm->snake.dx < 0 && wurm->snake.dy > 0)
        frequency = 450u;
    else if (wurm->snake.dx > 0 && wurm->snake.dy > 0)
        frequency = 600u;

    wurm->sound_direction_x = (uint32_t)(wurm->snake.dx + 1);
    wurm->sound_direction_y = (uint32_t)(wurm->snake.dy + 1);

    // Give the movement sound a tiny downward pitch sweep. This makes it feel like a deliberate synthesized game sound rather than a beep.
    end_frequency = frequency - (frequency / 8u);

    if (end_frequency < 80u)
        end_frequency = 80u;

    // 2 game ticks = ~33 ms at 60 FPS. This is short enough to remain responsive while giving the waveform enough time to have an attack and decay.
    wurm_sound_move_begin(frequency, end_frequency, 2u);
}

static int32_t wurm_audio_food_wave(uint32_t phase)
{
    int32_t fundamental;
    int32_t harmonic2;
    int32_t harmonic3;

    fundamental = wurm_audio_triangle(phase);
    harmonic2 = wurm_audio_triangle(phase * 2u);
    harmonic3 = wurm_audio_triangle(phase * 3u);

    return fundamental * 96 + harmonic2 * 30 + harmonic3 * 10;
}

static void wurm_sound_food_begin(uint32_t start_frequency, uint32_t end_frequency, uint32_t duration_ticks)
{
    if (!wurm->audio_enabled)  return;
    if (start_frequency == 0u || end_frequency == 0u || duration_ticks == 0u)   return;

    // Store the musical shape of the pickup.
    // HDA: Uses these values for the synthesized waveform.
    // Earbleeder: Uses these values to sweep the PIT speaker.
    wurm->food_sound_start_frequency = start_frequency;
    wurm->food_sound_end_frequency = end_frequency;
    wurm->food_sound_phase = 0u;
    wurm->food_sound_start_phase_step = start_frequency * 89478u;
    wurm->food_sound_end_phase_step = end_frequency * 89478u;
    wurm->food_sound_remaining_frames = wurm_audio_ticks_to_frames(duration_ticks);
    wurm->food_sound_total_frames = wurm->food_sound_remaining_frames;

    // When boosting, temporarily duck the engine. This preserves the existing V12 pickup behavior.
    if (wurm->boost_sound_active)
    {
        if (wurm->boost_sound_rpm > 500u)
        {
            wurm->boost_sound_rpm -= 500u;
        }
        else
        {
            wurm->boost_sound_rpm = 500u;
        }

        wurm->boost_sound_resume_rpm = wurm->boost_sound_rpm;
        wurm->boost_sound_ducked = true;
    }

    // Earbleeder starts immediately. The actual sweep is continued by wurm_audio_update().
    if (wurm->audio_backend == WURM_AUDIO_BACKEND_EARBLEEDER)
    {
        wurm_platform_audio_play(start_frequency, duration_ticks);
    }
}

static void wurm_sound_food(WurmFoodType type)
{
    uint32_t start_frequency;
    uint32_t end_frequency;
    uint32_t duration;

    if (type == WURM_FOOD_MEGA)
    {
        // Nice higher pickup.
        start_frequency = 700u;
        end_frequency = 1250u;
        duration = 5u;
    }
    else if (type == WURM_FOOD_GIGA)
    {
        // Big, bright pickup.
        start_frequency = 900u;
        end_frequency = 1800u;
        duration = 8u;
    }
    else
    {
        // Normal food. This is deliberately the same pickup family as the boost food sound.
        start_frequency = 480u;
        end_frequency = 760u;
        duration = 3u;
    }

    wurm_sound_food_begin(start_frequency, end_frequency, duration);
}


static void wurm_sound_final(void)
{
    wurm->final_sound_step = 0u;
    wurm_audio_stop();
}

static void wurm_sound_final_tick(void) // 🎵 🎶 📢 🙉
{
    uint32_t elapsed;

    if (wurm->state_timer >= 180u)
        elapsed = 0u;
    else
        elapsed = 180u - wurm->state_timer;

    if (elapsed < 18u)
    {
        if (wurm->final_sound_step != 1u)
        {
            wurm->final_sound_step = 1u;
            wurm_platform_audio_play(523u, 8u);
            wurm_audio_play(523u, 8u);
        }
    }
    else if (elapsed < 36u)
    {
        if (wurm->final_sound_step != 2u)
        {
            wurm->final_sound_step = 2u;
            wurm_platform_audio_play(659u, 8u);
            wurm_audio_play(659u, 8u);
        }
    }
    else if (elapsed < 54u)
    {
        if (wurm->final_sound_step != 3u)
        {
            wurm->final_sound_step = 3u;
            wurm_platform_audio_play(784u, 8u);
            wurm_audio_play(784u, 8u);
        }
    }
    else if (elapsed < 78u)
    {
        if (wurm->final_sound_step != 4u)
        {
            wurm->final_sound_step = 4u;
            wurm_platform_audio_play(1047u, 12u);
            wurm_audio_play(1047u, 12u);
        }
    }
    else if (elapsed < 102u)
    {
        if (wurm->final_sound_step != 5u)
        {
            wurm->final_sound_step = 5u;
            wurm_platform_audio_play(1319u, 12u);
            wurm_audio_play(1319u, 12u);
        }
    }
    else if (elapsed < 138u)
    {
        if (wurm->final_sound_step != 6u)
        {
            wurm->final_sound_step = 6u;
            wurm_platform_audio_play(1047u, 16u);
            wurm_audio_play(1047u, 16u);
        }
    }
    else if (elapsed < 180u)
    {
        if (wurm->final_sound_step != 7u)
        {
            wurm->final_sound_step = 7u;
            wurm_platform_audio_play(1568u, 24u);
            wurm_audio_play(1568u, 24u);
        }
    }
}

static void wurm_audio_set_frequency(uint32_t frequency)
{
    if (wurm == NULL || !wurm->audio_enabled || frequency == 0u)
        return;

    if (wurm->audio_backend == WURM_AUDIO_BACKEND_HDA)
    {
        wurm->audio_frequency = frequency;
        wurm->audio_phase_step = frequency * 89478u;
    }
    else if (wurm->audio_backend == WURM_AUDIO_BACKEND_EARBLEEDER)
    {
        wurm_platform_audio_set_frequency(frequency);
    }
}

static void wurm_sound_death_tick(void)
{
    uint32_t elapsed;
    uint32_t frequency;

    if (wurm->state_timer >= WURM_DEATH_TICKS)
        elapsed = 0u;
    else
        elapsed = WURM_DEATH_TICKS - wurm->state_timer;

    frequency = 700u - (elapsed * 580u) / WURM_DEATH_TICKS;

    if (frequency < 120u)
        frequency = 120u;

    wurm_audio_set_frequency(frequency);
}

static void wurm_sound_level_complete_tick(void)
{
    uint32_t progress;
    uint32_t frequency;

    progress = wurm->level_complete_timer;

    if (progress > 90u)
        progress = 90u;

    frequency = 300u + (progress * 1400u) / 90u;

    if (frequency > 1700u)
        frequency = 1700u;

    wurm_platform_audio_play(frequency, 1u);
    wurm_audio_play(frequency, 1u);
}

// Ownership stuff
void wurm_audio_reset(void)
{
    wurm->audio_backend = WURM_AUDIO_BACKEND_NONE;

    wurm->audio_enabled = false;

    wurm->audio_frequency = 0u;
    wurm->audio_phase = 0u;
    wurm->audio_phase_step = 0u;
    wurm->audio_remaining_frames = 0u;

    wurm->move_sound_phase = 0u;
    wurm->move_sound_start_phase_step = 0u;
    wurm->move_sound_end_phase_step = 0u;
    wurm->move_sound_remaining_frames = 0u;
    wurm->move_sound_total_frames = 0u;

    wurm->food_sound_phase = 0u;
    wurm->food_sound_start_phase_step = 0u;
    wurm->food_sound_end_phase_step = 0u;
    wurm->food_sound_remaining_frames = 0u;
    wurm->food_sound_total_frames = 0u;

    wurm->food_sound_start_frequency = 0u;
    wurm->food_sound_end_frequency = 0u;
}

bool wurm_audio_activate(void)
{
    bool enabled;

    if (wurm == NULL)   return false;

    wurm_audio_reset();

    enabled = wurm_platform_audio_enabled();
    wurm->audio_enabled = enabled;

    if (!enabled)
    {
        wurm->audio_backend = WURM_AUDIO_BACKEND_NONE;
        return true;
    }

    if (wurm_platform_audio_pcm_start(wurm_audio_hda_fill, NULL))
    {
        wurm->audio_backend = WURM_AUDIO_BACKEND_HDA;
        return true;
    }

    wurm->audio_backend = WURM_AUDIO_BACKEND_EARBLEEDER;
    return true;
}

void wurm_audio_deactivate(void)
{
    if (wurm == NULL)   return;

    if (wurm->audio_backend == WURM_AUDIO_BACKEND_HDA)
        wurm_platform_audio_pcm_stop();
    else if (wurm->audio_backend == WURM_AUDIO_BACKEND_EARBLEEDER)
        wurm_platform_audio_stop();

    wurm_audio_reset();
}

void wurm_sound_set_enabled(bool enabled)
{
    wurm->audio_enabled = enabled;

    if (!enabled)
    {
        wurm_audio_stop();
        wurm->move_sound_remaining_frames = 0u;
        wurm->food_sound_remaining_frames = 0u;
        wurm->boost_sound_active = false;

        if (wurm->audio_backend == WURM_AUDIO_BACKEND_EARBLEEDER)
            wurm_platform_audio_stop();
    }
}

// 🚂 V12 Sound
#define RPM_MOVEMENT_STEPS 15u

static void wurm_sound_boost_start(void)
{
    wurm->boost_sound_active = true;
    wurm->boost_sound_tick = 0u;
    wurm->boost_sound_phase = 0u;
    wurm->boost_sound_pulse_phase = 0u;

    wurm->boost_sound_rpm =         750u;
    wurm->boost_sound_target_rpm = 1800u;

    wurm->boost_sound_pulse_step = 1800u * 6u * 89478u / 60u;
}

static void wurm_sound_boost_stop(void)
{
    wurm->boost_sound_active = false;

    wurm->boost_sound_rpm = 0u;
    wurm->boost_sound_target_rpm = 0u;

    wurm->boost_sound_phase = 0u;
    wurm->boost_sound_pulse_phase = 0u;
    wurm->boost_sound_pulse_step = 0u;

    wurm_audio_stop();
    wurm_platform_audio_stop();
}

static void wurm_sound_boost_tick(void)
{
    uint32_t target;

    if (!wurm->audio_enabled) return;

    if (!wurm->boost_sound_active) return;

    wurm->boost_sound_tick++;

    target = 2200u + (wurm->boost_sound_tick * RPM_MOVEMENT_STEPS);

    if (target > 6800u)
        target = 6800u;

    wurm->boost_sound_target_rpm = target;

    if (wurm->boost_sound_rpm < wurm->boost_sound_target_rpm)
    {
        wurm->boost_sound_rpm += RPM_MOVEMENT_STEPS;

        if (wurm->boost_sound_rpm > wurm->boost_sound_target_rpm)
        {
            wurm->boost_sound_rpm = wurm->boost_sound_target_rpm;
        }
    }
    else if (wurm->boost_sound_rpm > wurm->boost_sound_target_rpm)
    {
        if (wurm->boost_sound_rpm > RPM_MOVEMENT_STEPS)
            wurm->boost_sound_rpm -= RPM_MOVEMENT_STEPS;
        else
            wurm->boost_sound_rpm = 0u;
    }

    wurm->boost_sound_pulse_step = wurm->boost_sound_rpm * 89478u / 10u;
}


static int32_t wurm_audio_triangle(uint32_t phase)
{
    int32_t value;

    if (phase < 0x40000000u)
    {
        value = (int32_t)(phase >> 22);
    }
    else if (phase < 0xC0000000u)
    {
        value = 255 - (int32_t)((phase - 0x40000000u) >> 22);
    }
    else
    {
        value = -255 + (int32_t)((phase - 0xC0000000u) >> 22);
    }

    return value;
}


static int32_t wurm_audio_engine_wave(uint32_t phase)
{
    int32_t fundamental;
    int32_t harmonic2;
    int32_t harmonic3;
    int32_t harmonic4;
    int32_t harmonic5;
    int32_t harmonic6;

    fundamental = wurm_audio_triangle(phase);
    harmonic2 = wurm_audio_triangle(phase << 1);
    harmonic3 = wurm_audio_triangle(phase * 3u);
    harmonic4 = wurm_audio_triangle(phase * 4u);
    harmonic5 = wurm_audio_triangle(phase * 5u);
    harmonic6 = wurm_audio_triangle(phase * 6u);

    return
        fundamental * 80 +
        harmonic2 * 42 +
        harmonic3 * 24 +
        harmonic4 * 14 +
        harmonic5 * 8 +
        harmonic6 * 4;
}

static int32_t wurm_audio_move_wave(uint32_t phase)
{
    int32_t fundamental;
    int32_t harmonic2;
    int32_t harmonic3;
    int32_t click;

    // Fundamental gives the note body.
    fundamental = wurm_audio_triangle(phase);

    // Higher harmonics make the movement sound brighter and more modern than the old single square-wave beep.
    harmonic2 = wurm_audio_triangle(phase * 2u);


    harmonic3 = wurm_audio_triangle(phase * 3u);

    // Very short transient at the beginning. This gives each movement a little "tick" without making it sound like a click/pop.
    if (phase < 0x08000000u)
    {
        click = 255 - (int32_t)((phase * 255u) / 0x08000000u);
    }
    else
    {
        click = 0;
    }

    return
        fundamental * 96 +
        harmonic2 * 32 +
        harmonic3 * 12 +
        click * 36;
}

static int32_t wurm_audio_engine_pulse(uint32_t phase)
{
    uint32_t attack;
    uint32_t decay;
    int32_t pulse;

    attack = 0x08000000u;
    decay = 0x28000000u;

    if (phase < attack)
    {
        pulse = (int32_t)((phase * 255u) / attack);
    }
    else if (phase < attack + decay)
    {
        pulse = 255 - (int32_t)(((phase - attack) * 255u) / decay);
    }
    else
    {
        pulse = 0;
    }

    return pulse;
}

void wurm_audio_update(uint32_t delta_ticks)
{
    uint32_t elapsed_frames;
    uint32_t total_frames;
    uint32_t remaining_frames;
    uint32_t elapsed;
    uint32_t frequency;
    uint64_t numerator;

    if (wurm == NULL || !wurm->audio_enabled)                   return;
    if (wurm->audio_backend != WURM_AUDIO_BACKEND_EARBLEEDER)   return;
    if (wurm->food_sound_remaining_frames == 0u)                return;

    elapsed_frames = delta_ticks * 800u;
    total_frames = wurm->food_sound_total_frames;
    remaining_frames = wurm->food_sound_remaining_frames;

    if (total_frames == 0u)
        total_frames = 1u;

    if (elapsed_frames >= remaining_frames)
        elapsed = total_frames;
    else
        elapsed = total_frames - remaining_frames + elapsed_frames;

    if (elapsed > total_frames)
        elapsed = total_frames;

    numerator = (uint64_t)(wurm->food_sound_end_frequency - wurm->food_sound_start_frequency) * elapsed;

        frequency = wurm->food_sound_start_frequency + (uint32_t)(numerator / total_frames);

        if (frequency == 0u)
            frequency = 1u;

    wurm_platform_audio_set_frequency(frequency);

    if (elapsed_frames >= remaining_frames)
    {
        wurm->food_sound_remaining_frames = 0u;

        wurm_platform_audio_stop();

        wurm->boost_sound_ducked = false;
        wurm->food_sound_phase = 0u;
        wurm->food_sound_start_phase_step = 0u;
        wurm->food_sound_end_phase_step = 0u;
        wurm->food_sound_total_frames = 0u;
        wurm->food_sound_start_frequency = 0u;
        wurm->food_sound_end_frequency = 0u;
    }
    else
    {
        wurm->food_sound_remaining_frames -= elapsed_frames;
    }
}
//END 📢 Sound 🙉

// Setter&Getter for FAS data safe.
bool wurm_hof_get(WurmHallEntry *entries, uint32_t count)
{
    if (wurm == NULL || entries == NULL || count != HALL_OF_FAME_ENTRIES)   return false;

    memcpy(entries, wurm->hall_of_fame, sizeof(wurm->hall_of_fame));
    return true;
}

bool wurm_hof_set(const WurmHallEntry *entries, uint32_t count)
{
    if (wurm == NULL || entries == NULL || count != HALL_OF_FAME_ENTRIES)   return false;

    memcpy(wurm->hall_of_fame, entries, sizeof(wurm->hall_of_fame));
    return true;
}

#define WURM_SAVE_PAYLOAD_BYTES (HALL_OF_FAME_ENTRIES * 12u)

bool wurm_save_export(uint8_t *payload, uint32_t capacity, uint32_t *payload_size)
{
    uint32_t offset = 0u;
    uint32_t i;

    if (wurm == NULL || payload == NULL || payload_size == NULL || capacity < WURM_SAVE_PAYLOAD_BYTES)  return false;

    for (i = 0u; i < HALL_OF_FAME_ENTRIES; ++i)
    {
        const WurmHallEntry *entry = &wurm->hall_of_fame[i];

        if (!wurm_hof_valid(wurm->hall_of_fame, HALL_OF_FAME_ENTRIES))  return false;

        payload[offset++] = (uint8_t)entry->daily_score;
        payload[offset++] = (uint8_t)(entry->daily_score >> 8);
        payload[offset++] = (uint8_t)(entry->daily_score >> 16);
        payload[offset++] = (uint8_t)(entry->daily_score >> 24);

        payload[offset++] = (uint8_t)entry->total_score;
        payload[offset++] = (uint8_t)(entry->total_score >> 8);
        payload[offset++] = (uint8_t)(entry->total_score >> 16);
        payload[offset++] = (uint8_t)(entry->total_score >> 24);

        payload[offset++] = (uint8_t)entry->initials[0];
        payload[offset++] = (uint8_t)entry->initials[1];
        payload[offset++] = (uint8_t)entry->initials[2];
        payload[offset++] = (uint8_t)entry->initials[3];
    }

    *payload_size = offset;

    return true;
}

bool wurm_save_import(const uint8_t *payload, uint32_t payload_size)
{
    WurmHallEntry entries[HALL_OF_FAME_ENTRIES];
    uint32_t offset = 0u;
    uint32_t i;

    if (wurm == NULL || payload == NULL || payload_size != WURM_SAVE_PAYLOAD_BYTES) return false;

    for (i = 0u; i < HALL_OF_FAME_ENTRIES; ++i)
    {
        WurmHallEntry *entry = &entries[i];

        entry->daily_score =
        (uint32_t)payload[offset] |
        ((uint32_t)payload[offset + 1u] << 8) |
        ((uint32_t)payload[offset + 2u] << 16) |
        ((uint32_t)payload[offset + 3u] << 24);
        offset += 4u;

        entry->total_score =
        (uint32_t)payload[offset] |
        ((uint32_t)payload[offset + 1u] << 8) |
        ((uint32_t)payload[offset + 2u] << 16) |
        ((uint32_t)payload[offset + 3u] << 24);
        offset += 4u;

        entry->initials[0] = (char)payload[offset++];
        entry->initials[1] = (char)payload[offset++];
        entry->initials[2] = (char)payload[offset++];
        entry->initials[3] = (char)payload[offset++];
    }

    if (!wurm_hof_valid(entries, HALL_OF_FAME_ENTRIES))
        return false;

    memcpy(wurm->hall_of_fame, entries, sizeof(entries));
    return true;
}
