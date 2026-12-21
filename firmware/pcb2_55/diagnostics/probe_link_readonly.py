import json,time,struct
from pathlib import Path
from pyocd.core.helpers import ConnectHelper

r={'time':time.strftime('%Y-%m-%d %H:%M:%S'),'operation':'probe telemetry and debug-port/memory reads only; no reset, halt, flash or GPIO writes'}
s=None
try:
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={'target_override':'cortex_m','frequency':100000,'auto_unlock':False})
 if s is None:raise RuntimeError('ST-LINK unavailable')
 s.probe.open();link=s.probe._link
 r['version']=link.version_str;r['voltage_V']=link.target_voltage
 link.set_swd_frequency(100000)
 link.enter_debug(link.Protocol.SWD)
 r['dp_idr']=hex(link.read_dap_register(link.DP_PORT,0))
 r['dp_ctrl_stat_before']=hex(link.read_dap_register(link.DP_PORT,4))
 link.write_dap_register(link.DP_PORT,4,0x50000000)
 r['dp_ctrl_stat_after']=hex(link.read_dap_register(link.DP_PORT,4))
 r['ap_idr']=hex(link.read_dap_register(0,0xfc))
 r['reads']={}
 for name,addr,size in [('cpuid',0xe000ed00,4),('device_id',0xe0042000,4),('uid',0x1fff7a10,12),('oled_status',0x20000000,84),('gpio_b',0x40020400,24)]:
  try:r['reads'][name]=list(struct.unpack('<'+'I'*(size//4),bytes(link.read_mem32(addr,size,0,0x23000052))))
  except Exception as exc:r['reads'][name]={'error':str(exc)}
except Exception as exc:r['error']=f'{type(exc).__name__}: {exc}'
finally:
 if s is not None:
  try:
   if s.probe.is_open:s.probe.close()
  except Exception as exc:r['close_error']=str(exc)
 (Path(__file__).resolve().parent/'probe_link_readonly_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print(json.dumps(r),flush=True)
