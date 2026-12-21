import json,time
from pathlib import Path
from pyocd.core.helpers import ConnectHelper
root=Path(__file__).resolve().parent
r={'time':time.strftime('%Y-%m-%d %H:%M:%S'),'operation':'inspect boot mapping and registers, briefly halt then restore running state; no flash writes'}
s=None;t=None;was_running=False
try:
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={
  'target_override':'cortex_m','frequency':100000,'connect_mode':'attach','halt_on_connect':False,
  'resume_on_disconnect':False,'auto_unlock':False,'cache.enable_memory':False,'cache.enable_register':False})
 if s is None:raise RuntimeError('Probe unavailable')
 s.open();t=s.target
 r['initial_state']=str(t.get_state());was_running=r['initial_state']=='State.RUNNING'
 r['vectors_alias']=t.read_memory_block32(0,8)
 r['vectors_flash']=t.read_memory_block32(0x08000000,8)
 r['vectors_rom']=t.read_memory_block32(0x1fff0000,8)
 r['registers']={name:hex(t.read32(addr)) for name,addr in {
  'VTOR':0xE000ED08,'CFSR':0xE000ED28,'HFSR':0xE000ED2C,'RCC_CR':0x40023800,
  'RCC_CFGR':0x40023808,'RCC_CSR':0x40023874,'SYSCFG_MEMRMP':0x40013800}.items()}
 t.halt()
 r['halted_state']=str(t.get_state())
 r['core_registers']={name:hex(t.read_core_register(name)) for name in ['pc','lr','sp','msp','psp','xpsr']}
except Exception as exc:r['error']=f'{type(exc).__name__}: {exc}'
finally:
 if t is not None and was_running:
  try:t.resume();r['state_restored']=str(t.get_state())
  except Exception as exc:r['resume_error']=str(exc)
 if s is not None:
  try:s.close()
  except Exception as exc:r['close_error']=str(exc)
 (root/'boot_state_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print(json.dumps(r),flush=True)
