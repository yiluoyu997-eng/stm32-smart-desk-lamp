#ifndef PRESENCE_GATE_H
#define PRESENCE_GATE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum { PRESENCE_HOLD, PRESENCE_TRACK, PRESENCE_STANDBY, PRESENCE_OFF } PresenceAction;
typedef struct {
    uint32_t last_tick_ms;
    uint32_t last_frame_count;
    uint32_t last_error_count;
    uint32_t vacancy_ms;
    uint8_t recovery_frames;
    bool healthy;
    bool vacancy_active;
} PresenceGate;

static inline void PresenceGate_Init(PresenceGate *gate, uint32_t now_ms,
                                     uint32_t frames, uint32_t errors)
{
    gate->last_tick_ms = now_ms;
    gate->last_frame_count = frames;
    gate->last_error_count = errors;
    gate->vacancy_ms = 0U;
    gate->recovery_frames = 0U;
    gate->healthy = false;
    gate->vacancy_active = false;
}

static inline PresenceAction PresenceGate_Update(PresenceGate *gate, uint32_t now_ms,
                                                  uint32_t frames, uint32_t errors,
                                                  bool fresh, uint8_t state,
                                                  uint8_t brightness)
{
    uint32_t new_frames = frames - gate->last_frame_count;
    uint32_t elapsed;
    gate->last_frame_count = frames;

    if (!fresh || state > 3U || errors != gate->last_error_count) {
        gate->last_error_count = errors;
        gate->recovery_frames = 0U;
        gate->healthy = false;
        gate->last_tick_ms = now_ms;
        return PRESENCE_HOLD;
    }

    if (!gate->healthy) {
        uint32_t recovered = (uint32_t)gate->recovery_frames + new_frames;
        gate->recovery_frames = recovered >= 3U ? 3U : (uint8_t)recovered;
        gate->last_tick_ms = now_ms;
        if (gate->recovery_frames < 3U) return PRESENCE_HOLD;
        gate->healthy = true;
    }

    if (state != 0U) {
        gate->vacancy_active = false;
        gate->vacancy_ms = 0U;
        gate->last_tick_ms = now_ms;
        return PRESENCE_TRACK;
    }

    if (!gate->vacancy_active) {
        gate->last_tick_ms = now_ms;
        if (brightness == 0U) return PRESENCE_OFF;
        gate->vacancy_active = true;
        gate->vacancy_ms = 0U;
        return PRESENCE_STANDBY;
    }

    elapsed = now_ms - gate->last_tick_ms;
    gate->last_tick_ms = now_ms;
    if (elapsed >= 120000U - gate->vacancy_ms) gate->vacancy_ms = 120000U;
    else gate->vacancy_ms += elapsed;
    return gate->vacancy_ms >= 120000U ? PRESENCE_OFF : PRESENCE_STANDBY;
}

static inline void PresenceGate_Pause(PresenceGate *gate, uint32_t now_ms,
                                      uint32_t frames, uint32_t errors)
{
    gate->last_tick_ms = now_ms;
    gate->last_frame_count = frames;
    gate->last_error_count = errors;
    gate->recovery_frames = 0U;
    gate->healthy = false;
}

#endif
