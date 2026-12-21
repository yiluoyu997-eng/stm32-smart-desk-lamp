import json,time,hashlib
from pathlib import Path
from pyocd.core.helpers import ConnectHelper
from pyocd.core.target import Target

root=Path(__file__).resolve().parent
r={'time':time.strftime('%Y-%m-%d %H:%M:%S'),
   'operation':'temporary debugger launch of verified existing OLED diagnostic; no flash or option-byte writes',
   'cold_boot_verified':False}
s=None;t=None;changed=False
fields=['magic','version','stage','ms','cpuid','id','flash','reset_flags','hse','cr','cfgr','fault','bus_pins','scan_count','address','ready','frames','error','nacks','sr1','sr2']
try:
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={
  'target_override':'cortex_m','frequency':100000,'connect_mode':'attach','halt_on_connect':False,
  'resume_on_disconnect':False,'auto_unlock':False,'cache.enable_memory':False,'cache.enable_register':False})
 if s is None:raise RuntimeError('Probe unavailable')
 s.open();t=s.target
 r['uid']=[hex(v) for v in t.read_memory_block32(0x1fff7a10,3)]
 assert r['uid']==['0x23004d','0x34375117','0x34363836'],'Unexpected target UID'
 expected=(root/'oled_diag.bin').read_bytes()
 assert bytes(t.read_memory_block8(0x08000000,len(expected)))==expected,'Firmware mismatch'
 r['verified_flash_sha256']=hashlib.sha256(expected).hexdigest()
 initial_sp,entry=t.read_memory_block32(0x08000000,2)
 assert initial_sp==0x20020000 and 0x08000000<=entry<0x08000000+len(expected) and entry&1
 t.halt()
 assert str(t.get_state())=='State.HALTED'
 r['previous_pc']=hex(t.read_core_register('pc'))
 changed=True
 t.write_core_register('primask',1)
 t.write32(0xE000E010,0)  # Stop ROM SysTick before changing vector table.
 for i in range(3):
  t.write32(0xE000E180+4*i,0xffffffff)  # Disable external IRQs.
  t.write32(0xE000E280+4*i,0xffffffff)  # Clear pending external IRQs.
 t.write32(0xE000ED04,(1<<27)|(1<<25)) # Clear pending PendSV/SysTick.
 t.write32(0xE000ED08,0x08000000)
 for name,value in [('control',0),('basepri',0),('faultmask',0),('psp',0),('msp',initial_sp),('lr',0xffffffff),('xpsr',0x01000000),('pc',entry)]:
  t.write_core_register(name,value)
 t.resume()
 r['snapshots']=[]
 for i in range(3):
  time.sleep(2)
  x=dict(zip(fields,t.read_memory_block32(0x20000000,len(fields))))
  r['snapshots'].append(x)
  print('STATUS '+json.dumps(x),flush=True)
 r['application_running']=all(x['magic']==0x55334f4c and x['version']==2 and x['stage'] in (2,3) and x['fault']==0 for x in r['snapshots']) and r['snapshots'][-1]['ms']>r['snapshots'][0]['ms']
 r['oled_transactions_verified']=r['application_running'] and all(x['ready']==1 for x in r['snapshots']) and r['snapshots'][-1]['frames']>r['snapshots'][0]['frames']
 assert r['application_running'],'Application heartbeat not verified'
except Exception as exc:
 r['error']=f'{type(exc).__name__}: {exc}'
 if t is not None and changed:
  try:t.reset(Target.ResetType.SYSRESETREQ);r['fallback_reset']=True
  except Exception as e:r['fallback_error']=str(e)
finally:
 if s is not None:
  try:s.close()
  except Exception as exc:r['close_error']=str(exc)
 (root/'oled_debug_launch_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print('RESULT '+json.dumps(r),flush=True)
