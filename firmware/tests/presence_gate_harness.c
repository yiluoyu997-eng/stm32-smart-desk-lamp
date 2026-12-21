#include "presence_gate.h"

/* Return a failing scenario number, or zero when all scenarios pass. */
int presence_gate_test(void)
{
    PresenceGate gate;
    uint32_t now = 0U;
    uint32_t frames = 0U;
    PresenceGate_Init(&gate, now, frames, 0U);
    if (PresenceGate_Update(&gate, 1000U, 0U, 0U, false, 0U, 0U) != PRESENCE_HOLD) return 1;
    if (PresenceGate_Update(&gate, 2000U, 1U, 0U, true, 1U, 0U) != PRESENCE_HOLD) return 2;
    if (PresenceGate_Update(&gate, 3000U, 2U, 0U, true, 1U, 0U) != PRESENCE_HOLD) return 3;
    if (PresenceGate_Update(&gate, 4000U, 3U, 0U, true, 1U, 0U) != PRESENCE_TRACK) return 4;
    if (PresenceGate_Update(&gate, 5000U, 4U, 0U, true, 0U, 60U) != PRESENCE_STANDBY) return 5;

    now = 5000U;
    frames = 4U;
    for (uint32_t i = 0U; i < 60U; i++) {
        now += 1000U; frames++;
        if (PresenceGate_Update(&gate, now, frames, 0U, true, 0U, 10U) != PRESENCE_STANDBY) return 6;
    }
    now += 1000U;
    if (PresenceGate_Update(&gate, now, frames, 0U, false, 0U, 10U) != PRESENCE_HOLD) return 7;
    now += 60000U;
    if (PresenceGate_Update(&gate, now, frames, 0U, false, 0U, 10U) != PRESENCE_HOLD) return 8;
    now += 1000U; frames += 3U;
    if (PresenceGate_Update(&gate, now, frames, 0U, true, 0U, 10U) != PRESENCE_STANDBY) return 9;
    for (uint32_t i = 0U; i < 59U; i++) {
        now += 1000U; frames++;
        if (PresenceGate_Update(&gate, now, frames, 0U, true, 0U, 10U) != PRESENCE_STANDBY) return 10;
    }
    now += 1000U; frames++;
    if (PresenceGate_Update(&gate, now, frames, 0U, true, 0U, 10U) != PRESENCE_OFF) return 11;
    now += 1000U; frames++;
    if (PresenceGate_Update(&gate, now, frames, 0U, true, 1U, 0U) != PRESENCE_TRACK) return 12;
    now += 1000U;
    if (PresenceGate_Update(&gate, now, frames, 1U, true, 1U, 50U) != PRESENCE_HOLD) return 13;
    now += 1000U; frames += 2U;
    if (PresenceGate_Update(&gate, now, frames, 1U, true, 1U, 50U) != PRESENCE_HOLD) return 14;
    now += 1000U; frames++;
    if (PresenceGate_Update(&gate, now, frames, 1U, true, 1U, 50U) != PRESENCE_TRACK) return 15;
    PresenceGate_Init(&gate, 0U, 0U, 0U);
    if (PresenceGate_Update(&gate, 1000U, 3U, 0U, true, 0U, 0U) != PRESENCE_OFF) return 16;
    if (PresenceGate_Update(&gate, 2000U, 4U, 0U, true, 1U, 0U) != PRESENCE_TRACK) return 17;
    PresenceGate_Pause(&gate, 3000U, 4U, 0U);
    if (PresenceGate_Update(&gate, 4000U, 6U, 0U, true, 1U, 50U) != PRESENCE_HOLD) return 18;
    if (PresenceGate_Update(&gate, 5000U, 7U, 0U, true, 1U, 50U) != PRESENCE_TRACK) return 19;
    return 0;
}
