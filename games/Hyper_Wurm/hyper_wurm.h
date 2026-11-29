
// hyper_wurm.h

/*
 * Part of Penetrizzel
 * Copyright (c) 2026 ArChanum
 */

#ifndef HYPER_WURM_H
#define HYPER_WURM_H

#include <stdbool.h>
#include <stdint.h>

#define HALL_OF_FAME_ENTRIES    8   // used in wurm.pno

bool wurm_init(void *memory, uint32_t memory_size, uint32_t seed);
void wurm_shutdown(void);

void wurm_update(void);
void wurm_handle_event(uint32_t key, uint32_t modifiers);

void wurm_sound_set_enabled(bool enabled);

void wurm_audio_reset(void);
bool wurm_audio_activate(void);
void wurm_audio_deactivate(void);

void wurm_audio_update(uint32_t delta_ticks);

bool wurm_save_export(uint8_t *payload, uint32_t capacity, uint32_t *payload_size);
bool wurm_save_import(const uint8_t *payload, uint32_t payload_size);

#endif
