import hashlib,json,time
from pathlib import Path
from pyocd.core.helpers import ConnectHelper
from pyocd.core.target import Target
from pyocd.flash.file_programmer import FileProgrammer
root=Path(__file__).resolve().parent
s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={
 'target_override':'stm32f411retx','pack':r'C:\Users\Administrator\AppData\Local\Temp\Keil.STM32F4xx_DFP.3.1.1.pack',
 'frequency':100000,'connect_mode':'attach','halt_on_connect':False,'resume_on_disconnect':False,
 'auto_unlock':False,'reset_type':'sysresetreq','pack.debug_sequences.enable':False,
 'cache.enable_memory':False,'cache.enable_register':False})
r={}
try:
 if s is None:raise RuntimeError('Probe unavailable')
 s.open();t=s.target
 r['device_id']=hex(t.read32(0xE0042000));r['flash_kb']=t.read16(0x1FFF7A22)
 assert int(r['device_id'],16)&0xFFF==0x431 and r['flash_kb']==512
 t.halt()
 backup=root/('before_oled_'+time.strftime('%Y%m%d_%H%M%S')+'.bin')
 backup.write_bytes(bytes(t.read_memory_block8(0x08000000,16384)))
 r['sector0_backup']=str(backup)
 p=root/'oled_diag.bin';binary=p.read_bytes()
 FileProgrammer(s,chip_erase='sector',smart_flash=True,trust_crc=False,keep_unwritten=True).program(str(p),base_address=0x08000000)
 t.halt();actual=bytes(t.read_memory_block8(0x08000000,len(binary)))
 assert actual==binary,'Readback mismatch'
 r['verified_bytes']=len(binary);r['firmware_sha256']=hashlib.sha256(binary).hexdigest()
 t.reset(Target.ResetType.SYSRESETREQ)
 fields=['magic','version','stage','ms','cpuid','id','flash','reset_flags','hse','cr','cfgr','fault',
         'bus_pins','scan_count','address','ready','frames','error','nacks','sr1','sr2']
 r['snapshots']=[]
 for i in range(3):
  time.sleep(2)
  x=dict(zip(fields,t.read_memory_block32(0x20000000,len(fields))))
  x['core_state']=str(t.get_state());r['snapshots'].append(x)
  print('STATUS',json.dumps(x),flush=True)
 assert all(x['magic']==0x55334F4C and x['version']==2 and x['fault']==0 for x in r['snapshots'])
 assert r['snapshots'][-1]['ms']>r['snapshots'][0]['ms']
 r['cpu_run_verified']=True
 r['oled_transactions_verified']=all(x['ready']==1 for x in r['snapshots']) and r['snapshots'][-1]['frames']>r['snapshots'][0]['frames']
 print('RESULT',json.dumps(r),flush=True)
finally:
 (root/'oled_diag_verification.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 if s is not None:s.close()
