import json,time,struct
from pathlib import Path
from pyocd.core.helpers import ConnectHelper
r={'time':time.strftime('%Y-%m-%d %H:%M:%S')};s=None;link=None;halted=False
try:
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={'target_override':'cortex_m','auto_unlock':False})
 if s is None:raise RuntimeError('No probe')
 s.probe.open();link=s.probe._link;link.set_swd_frequency(100000);link.enter_debug(link.Protocol.SWD)
 link.write_dap_register(link.DP_PORT,4,0x50000000)
 def rd(a):return struct.unpack('<I',bytes(link.read_mem32(a,4,0,0x23000052)))[0]
 def wr(a,v):link.write_mem32(a,list(struct.pack('<I',v)),0,0x23000052)
 def reg(i):
  wr(0xe000edf4,i)
  until=time.monotonic()+1
  while not (rd(0xe000edf0)&0x10000):
   if time.monotonic()>until:raise RuntimeError('Register timeout')
  return rd(0xe000edf8)
 r['voltage_V']=link.target_voltage;r['dhcsr_before']=hex(rd(0xe000edf0))
 wr(0xe000edf0,0xa05f0003);halted=True
 until=time.monotonic()+1
 while not (rd(0xe000edf0)&0x20000):
  if time.monotonic()>until:raise RuntimeError('Halt timeout')
 r['core']={n:hex(reg(i)) for n,i in [('pc',15),('lr',14),('sp',13),('msp',17),('xpsr',16),('cfbp',20)]}
 r['memory']={n:hex(rd(a)) for n,a in [('vtor',0xe000ed08),('cfsr',0xe000ed28),('hfsr',0xe000ed2c),('rcc_csr',0x40023874),('ram_v0',0x20001000),('ram_v1',0x20001004),('status_magic',0x20000000),('status_version',0x20000004)]}
except Exception as exc:r['error']=f'{type(exc).__name__}: {exc}'
finally:
 if halted:
  try:wr(0xe000edf0,0xa05f0001);r['resumed']=True
  except Exception as exc:r['resume_error']=str(exc)
 if s is not None:
  try:
   if s.probe.is_open:s.probe.close()
  except Exception as exc:r['close_error']=str(exc)
 (Path(__file__).resolve().parent/'raw_core_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print(json.dumps(r))
