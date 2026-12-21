import json,time
from pathlib import Path
from pyocd.core.helpers import ConnectHelper

root=Path(__file__).resolve().parent
r={'time':time.strftime('%Y-%m-%d %H:%M:%S'),'operation':'open-drain I2C clock recovery, restore GPIO/I2C configuration; no flash write'}
s=None;t=None;saved=None;resume=False
GB=0x40020400;I2C=0x40005400;RCC=0x40023800
def pins():
 value=t.read32(GB+0x10)
 return {'scl':(value>>8)&1,'sda':(value>>9)&1}
def restore():
 t.write32(RCC+0x20,t.read32(RCC+0x20)|(1<<21))
 t.write32(RCC+0x20,t.read32(RCC+0x20)&~(1<<21))
 for offset in [4,0x1c,0x20]:t.write32(I2C+offset,saved['i2c'][offset])
 for offset in [4,8,12,0x24]:t.write32(GB+offset,saved['gpio'][offset])
 t.write32(GB+0x18,(0x300<<16)|(saved['gpio'][0x14]&0x300))
 t.write32(GB,saved['gpio'][0])
 t.write32(I2C,saved['i2c'][0]&~((1<<8)|(1<<9)|(1<<15)))
try:
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={
  'target_override':'cortex_m','frequency':100000,'connect_mode':'attach','halt_on_connect':False,
  'resume_on_disconnect':False,'auto_unlock':False,'cache.enable_memory':False,'cache.enable_register':False})
 if s is None:raise RuntimeError('Probe unavailable')
 s.open();t=s.target
 assert t.read_memory_block32(0x1fff7a10,3)==[0x23004d,0x34375117,0x34363836]
 assert t.read32(0x20000000)==0x55334f4c,'Known diagnostic not active'
 resume=str(t.get_state())=='State.RUNNING';t.halt()
 saved={'gpio':{o:t.read32(GB+o) for o in [0,4,8,12,0x14,0x24]},'i2c':{o:t.read32(I2C+o) for o in [0,4,0x1c,0x20]}}
 r['before']=pins()
 t.write32(I2C,saved['i2c'][0]&~1)
 t.write32(GB+0x18,0x300)
 t.write32(GB+4,saved['gpio'][4]|0x300)
 t.write32(GB+12,saved['gpio'][12]&~(15<<16))
 t.write32(GB,(saved['gpio'][0]&~(15<<16))|(5<<16))
 r['released_gpio']=pins();r['clock_samples']=[]
 for i in range(9):
  t.write32(GB+0x18,0x100<<16);time.sleep(.005)
  t.write32(GB+0x18,0x100);time.sleep(.005)
  sample=pins();r['clock_samples'].append(sample)
  if not sample['scl']:raise RuntimeError('SCL held low; no further pulses')
 # Generate STOP using open drain only.
 t.write32(GB+0x18,0x100<<16);t.write32(GB+0x18,0x200<<16);time.sleep(.005)
 t.write32(GB+0x18,0x100);time.sleep(.005)
 t.write32(GB+0x18,0x200);time.sleep(.005)
 r['after_stop']=pins()
 restore();saved=None
 t.resume();resume=False
 r['application_snapshots']=[]
 for i in range(2):
  time.sleep(2)
  values=t.read_memory_block32(0x20000000,21)
  r['application_snapshots'].append({'magic':hex(values[0]),'ms':values[3],'bus_pins':values[12],'address':values[14],'ready':values[15],'frames':values[16],'error':values[17]})
except Exception as exc:r['error']=f'{type(exc).__name__}: {exc}'
finally:
 if saved is not None:
  try:restore();r['configuration_restored']=True
  except Exception as exc:r['restore_error']=str(exc)
 if t is not None and resume:
  try:t.resume()
  except Exception as exc:r['resume_error']=str(exc)
 if s is not None:
  try:s.close()
  except Exception as exc:r['close_error']=str(exc)
 (root/'i2c_recovery_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print(json.dumps(r),flush=True)
