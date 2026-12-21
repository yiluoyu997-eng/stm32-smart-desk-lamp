#include "alarm_gate.h"
int presence_gate_test(void) {
  AlarmGate a; AlarmGate_Init(&a);
  if (AlarmGate_Check(&a,true,7,0)) return 1;
  if (!AlarmGate_Arm(&a,7,0)) return 2;
  if (AlarmGate_Check(&a,false,7,0)) return 3;
  if (AlarmGate_Check(&a,true,6,59)) return 4;
  if (!AlarmGate_Check(&a,true,7,0)) return 5;
  if (AlarmGate_Check(&a,true,7,0)) return 6;
  if (AlarmGate_Arm(&a,24,0) || AlarmGate_Arm(&a,7,60)) return 7;
  if (!AlarmGate_Arm(&a,0,0)) return 8;
  if (!AlarmGate_Check(&a,true,0,0)) return 9;
  return 0;
}
