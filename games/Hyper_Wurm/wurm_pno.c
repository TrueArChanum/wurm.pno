
// wurm_pno.c

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

#include <stdint.h>
#include <stdbool.h>
#include "libc_compat.h"

#include "PNO_ABI.h"
#include "hyper_wurm.h"
#include "camera.h"
#include "wurm_platform.h"

#define WURM_PNO_GAME_MEMORY_BYTES (128u * 1024u)

typedef struct
{
    const KernelServices *services;
    uint8_t *game_memory;
    uint32_t frame_counter;
    bool platform_started;
    bool game_init_attempted;
    bool initialized;
    bool save_registered;

} WurmPNOState;

static void wurm_pno_log(const KernelServices *services, uint32_t level, const char *message)
{
    if (services != NULL && services->log != NULL)
        services->log(services->context, level, message);
}

static void wurm_pno_cleanup(WurmPNOState *state)
{
    const KernelServices *services;

    if (state == NULL)  return;

    services = state->services;

    if (state->save_registered && services != NULL)
    {
        if (services->game_save_unregister != NULL)
            services->game_save_unregister(services->context);

        state->save_registered = false;
    }

    if (state->game_init_attempted)
    {
        wurm_shutdown();
        state->game_init_attempted = false;
    }

    if (state->platform_started)
    {
        wurm_platform_shutdown();
        state->platform_started = false;
    }

    if (services != NULL && services->mem_free != NULL)
    {
        if (state->game_memory != NULL)
        {
            services->mem_free(services->context, state->game_memory);
            state->game_memory = NULL;
        }

        services->mem_free(services->context, state);
    }
}

// Two forwarding functions
static bool PNO_ABI_CALL wurm_pno_save_export(void *context, uint8_t *payload, uint32_t capacity, uint32_t *payload_size)
{
    (void)context;
    return wurm_save_export(payload, capacity, payload_size);
}

static bool PNO_ABI_CALL wurm_pno_save_import(void *context, const uint8_t *payload, uint32_t payload_size)
{
    (void)context;
    return wurm_save_import(payload, payload_size);
}

static int32_t PNO_ABI_CALL wurm_pno_init(const KernelServices *services, void **program_state)
{
    WurmPNOState *state;
    uint32_t seed;

    if (program_state == NULL || services == NULL)
        return -1;

    *program_state = NULL;

    if (PNO_ABI_ValidateServices(services) != PNO_ABI_OK)
        return -2;

    if ((services->capabilities & PNO_CAP_MEMORY) == 0u || (services->capabilities & PNO_CAP_VIDEO) == 0u)
        return -3;

    if (services->mem_alloc == NULL || services->mem_free == NULL)
        return -4;

    state = (WurmPNOState *)services->mem_alloc(services->context, (uint32_t)sizeof(WurmPNOState), 16u);

    if (state == NULL)
        return -5;

    memset(state, 0, sizeof(*state));
    state->services = services;

    state->game_memory = (uint8_t *)services->mem_alloc(services->context, WURM_PNO_GAME_MEMORY_BYTES, 16u);

    if (state->game_memory == NULL)
    {
        wurm_pno_cleanup(state);
        return -6;
    }

    if (!wurm_platform_init(services))
    {
        wurm_pno_cleanup(state);
        return -7;
    }

    state->platform_started = true;

    wurm_platform_clear(0u);
    starfield_init();

    seed = 0x12345678u;

    if (services->get_ticks != NULL)
        seed ^= services->get_ticks(services->context);

    state->game_init_attempted = true;

    if (!wurm_init(state->game_memory, WURM_PNO_GAME_MEMORY_BYTES, seed))
    {
        wurm_pno_cleanup(state);
        return -8;
    }

    if ((services->capabilities & PNO_CAP_GAME_SAVE) != 0u)
    {
        if (services->game_save_register(
            services->context,
            "WurmScore",
            HALL_OF_FAME_ENTRIES * 12u,
            wurm_pno_save_export,
            wurm_pno_save_import,
            NULL) == 0)
        {
            state->save_registered = true;
        }
        else
        {
            wurm_pno_log(services, PNO_LOG_WARNING, "WURM save registration failed");
        }
    }

    state->initialized = true;
    *program_state = state;

    wurm_pno_log(services, PNO_LOG_INFO, "WURM initialized");

    return 0;
}

static void PNO_ABI_CALL wurm_pno_update(void *program_state, uint32_t delta_ticks)
{
    WurmPNOState *state = (WurmPNOState *)program_state;
    WurmRenderer *renderer;

    if (state == NULL || !state->initialized)   return;

    wurm_platform_begin_frame(delta_ticks);

    renderer = wurm_platform_renderer();

    if (renderer != NULL)
    {
        draw_starfield(renderer, &g_camera, wurm_platform_ticks());
        wurm_update();
        wurm_audio_update(delta_ticks);
    }

    state->frame_counter += delta_ticks;

    wurm_platform_end_frame();
}

static void PNO_ABI_CALL wurm_pno_handle_event(void *program_state, const PNO_Event *event)
{
    WurmPNOState *state = (WurmPNOState *)program_state;

    if (state == NULL || !state->initialized || event == NULL)
        return;

    wurm_platform_handle_event(event);

    if (event->type == PNO_EVENT_KEY_DOWN && event->code == PNO_KEY_ESCAPE)
    {
        (void)wurm_platform_request_exit();
        return;
    }

    if (event->type == PNO_EVENT_KEY_DOWN)
        wurm_handle_event(event->code, event->modifiers);
}

static void PNO_ABI_CALL wurm_pno_on_activate(void *program_state)
{
    WurmPNOState *state = (WurmPNOState *)program_state;

    if (state == NULL || !state->initialized)   return;

    wurm_audio_activate();
}

static void PNO_ABI_CALL wurm_pno_on_deactivate(void *program_state)
{
    WurmPNOState *state = (WurmPNOState *)program_state;

    if (state == NULL || !state->initialized)   return;

    wurm_audio_deactivate();
}

static void PNO_ABI_CALL wurm_pno_shutdown(void *program_state)
{
    WurmPNOState *state = (WurmPNOState *)program_state;

    if (state == NULL)    return;

    wurm_pno_cleanup(state);
}

int32_t PNO_ABI_CALL pno_entry(const KernelServices *services, FAS_ProgramAPI *program_api)
{
    if (services == NULL)       return -100;
    if (program_api == NULL)    return -101;

    program_api->struct_size = sizeof(*program_api);
    program_api->abi_major = PNO_ABI_VERSION_MAJOR;
    program_api->abi_minor = PNO_ABI_VERSION_MINOR;
    program_api->flags = 0u;

    program_api->name[0] = 'W';
    program_api->name[1] = 'U';
    program_api->name[2] = 'R';
    program_api->name[3] = 'M';
    program_api->name[4] = '\0';

    program_api->init = wurm_pno_init;
    program_api->update = wurm_pno_update;
    program_api->handle_event = wurm_pno_handle_event;
    program_api->on_activate = wurm_pno_on_activate;
    program_api->on_deactivate = wurm_pno_on_deactivate;
    program_api->shutdown = wurm_pno_shutdown;

    return 0;
}
