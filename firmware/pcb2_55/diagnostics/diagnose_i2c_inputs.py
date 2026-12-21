import json,time
from pathlib import Path
from pyocd.core.helpers import ConnectHelper

root=Path(__file__).resolve().parent
r={'time':time.strftime('%Y-%m-%d %H:%M:%S'),'operation':'OLED and other modules disconnected by user; compare PB8/PB9 weak pulls while input; restore settings'}
s=None;t=None;saved=None;was_running=False
GB=0x40020400;I2C=0x40005400;RCC=0x40023800
def sample():
 v=t.read32(GB+0x10)
 return {'SCL':(v>>8)&1,'SDA':(v>>9)&1}
try:
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={
  'target_override':'cortex_m','frequency':100000,'connect_mode':'attach','halt_on_connect':False,
  'resume_on_disconnect':False,'auto_unlock':False,'cache.enable_memory':False,'cache.enable_register':False})
 if s is None:raise RuntimeError('No probe')
 s.open();t=s.target
 assert t.read_memory_block32(0x1fff7a10,3)==[0x23004d,0x34375117,0x34363836]
 assert t.read32(0x20000000)==0x55334f4c,'Known diagnostic not running'
 was_running=str(t.get_state())=='State.RUNNING';t.halt()
 saved={'mode':t.read32(GB),'pull':t.read32(GB+12),'i2c':{o:t.read32(I2C+o) for o in [0,4,0x1c,0x20]}}
 r['initial']=sample()
 t.write32(I2C,saved['i2c'][0]&~1)
 t.write32(GB,saved['mode']&~(15<<16))
 for name,value in [('no_pull',0),('weak_pull_up',5),('weak_pull_down',10)]:
  t.write32(GB+12,(saved['pull']&~(15<<16))|(value<<16))
  time.sleep(.02)
  r[name]=[sample() for _ in range(3)]
except Exception as exc:r['error']=f'{type(exc).__name__}: {exc}'
finally:
 if saved is not None:
  try:
   t.write32(RCC+0x20,t.read32(RCC+0x20)|(1<<21));t.write32(RCC+0x20,t.read32(RCC+0x20)&~(1<<21))
   for o in [4,0x1c,0x20]:t.write32(I2C+o,saved['i2c'][o])
   t.write32(GB+12,saved['pull']);t.write32(GB,saved['mode'])
   t.write32(I2C,saved['i2c'][0]&~((1<<8)|(1<<9)|(1<<15)))
   r['restored']=True
  except Exception as exc:r['restore_error']=str(exc)
 if t is not None and was_running:
  try:t.resume()
  except Exception as exc:r['resume_error']=str(exc)
 if s is not None:
  try:s.close()
  except Exception as exc:r['close_error']=str(exc)
 (root/'i2c_bare_board_pull_test_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print(json.dumps(r),flush=True)
