#ifndef ALARM_GATE_H
#define ALARM_GATE_H
#include <stdbool.h>
#include <stdint.h>
typedef struct { bool armed; uint8_t hour, minute; } AlarmGate;
static inline void AlarmGate_Init(AlarmGate *a) { a->armed=false; a->hour=0U; a->minute=0U; }
static inline bool AlarmGate_Arm(AlarmGate *a, uint8_t hour, uint8_t minute) {
  if (hour>=24U || minute>=60U) return false;
  a->hour=hour; a->minute=minute; a->armed=true; return true;
}
static inline bool AlarmGate_Check(AlarmGate *a, bool valid, uint8_t hour, uint8_t minute) {
  if (!valid || !a->armed || a->hour!=hour || a->minute!=minute) return false;
  a->armed=false; return true;
}
#endif
