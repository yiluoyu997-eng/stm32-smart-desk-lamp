import json,time,struct
from pathlib import Path
from pyocd.core.helpers import ConnectHelper
r={'time':time.strftime('%Y-%m-%d %H:%M:%S'),'operation':'recover from interrupted RAM load with software system reset; no Flash or option-byte writes'}
s=None
try:
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={'target_override':'cortex_m','auto_unlock':False})
 if s is None:raise RuntimeError('No probe')
 s.probe.open();l=s.probe._link;l.set_swd_frequency(100000);l.enter_debug(l.Protocol.SWD)
 l.write_dap_register(l.DP_PORT,4,0x50000000)
 def rd(a):return struct.unpack('<I',bytes(l.read_mem32(a,4,0,0x23000052)))[0]
 def wr(a,v):l.write_mem32(a,list(struct.pack('<I',v)),0,0x23000052)
 uid=[rd(0x1fff7a10+4*i) for i in range(3)];r['uid']=[hex(v) for v in uid]
 assert uid==[0x23004d,0x34375117,0x34363836]
 r['dhcsr_before']=hex(rd(0xe000edf0))
 wr(0xe000edf0,0xa05f0001)
 wr(0xe000ed0c,0x05fa0004)
 time.sleep(.3)
 r['dhcsr_after']=hex(rd(0xe000edf0));r['core_not_halted']=(int(r['dhcsr_after'],16)&(1<<17))==0
except Exception as exc:r['error']=f'{type(exc).__name__}: {exc}'
finally:
 if s is not None:
  try:
   if s.probe.is_open:s.probe.close()
  except Exception as exc:r['close_error']=str(exc)
 (Path(__file__).resolve().parent/'debug_recovery_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print(json.dumps(r))
