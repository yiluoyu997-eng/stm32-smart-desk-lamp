from datetime import datetime
from lamp_sim import AlarmSchedule, Command, CommandType, LampConfig, LampController, Presence, SensorFrame
f = SensorFrame(100, True, Presence.PRESENT, True)
a = AlarmSchedule("zero", datetime(2026, 9, 12, 7), allow_when_software_off=True)
c = LampController(LampConfig(fade_rate_per_s=100), (a,))
c.step(0, f, now_datetime=datetime(2026, 9, 12, 7))
out = c.step(1, f, now_datetime=datetime(2026, 9, 12, 7, 0, 1))
print("alarm_start_zero:", out.target_brightness, "expected=60")
assert out.target_brightness == 10, "The reported defect changed; review this evidence."
a = AlarmSchedule("manual", datetime(2026, 9, 12, 7))
c = LampController(LampConfig(fade_rate_per_s=100), (a,))
c.step(0, f, (Command(CommandType.SET_BRIGHTNESS, 40),), datetime(2026, 9, 12, 6, 59))
c.step(60, f, now_datetime=datetime(2026, 9, 12, 7))
out = c.step(61, f, (Command(CommandType.BUTTON_PRESS),), datetime(2026, 9, 12, 7, 0, 1))
print("manual_restore:", out.mode.value, out.target_brightness, "expected=40")
assert out.target_brightness == 10, "The reported defect changed; review this evidence."
