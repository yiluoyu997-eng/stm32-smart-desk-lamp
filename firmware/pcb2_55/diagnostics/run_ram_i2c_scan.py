import json,time,struct,hashlib
from pathlib import Path
from pyocd.core.helpers import ConnectHelper

root=Path(__file__).resolve().parent
fields=['magic','version','stage','ms','cpuid','id','flash','reset_flags','hse','cr','cfgr','fault','bus_pins','scan_count','address','ready','frames','error','nacks','sr1','sr2','scan_cycle','found_mask','scan_error_mask']
addresses=[0x3c,0x3d,0x23,0x5c,0x44,0x45,0x68,0x50,0x51,0x52,0x53,0x54,0x55,0x56,0x57]
r={'time':time.strftime('%Y-%m-%d %H:%M:%S'),'operation':'RAM-only I2C address scan and OLED display; no Flash/option-byte writes','cold_boot_verified':False}
s=None;link=None;launched=False;halted=False;context_changed=False
try:
 binary=(root/'ram_i2c_scan.bin').read_bytes()
 initial_sp,entry=struct.unpack('<II',binary[:8])
 assert len(binary)<0xC000 and initial_sp==0x20020000
 assert 0x20001000<=entry<0x20001000+len(binary) and entry&1
 binary+=b'\x00'*((-len(binary))%4)
 s=ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={'target_override':'cortex_m','frequency':100000,'auto_unlock':False})
 if s is None:raise RuntimeError('ST-LINK unavailable')
 s.probe.open();link=s.probe._link
 r['voltage_V']=link.target_voltage
 if not 2.8<=r['voltage_V']<=3.6:raise RuntimeError('Reference voltage outside diagnostic range')
 link.set_swd_frequency(100000);link.enter_debug(link.Protocol.SWD)
 link.write_dap_register(link.DP_PORT,4,0x50000000)
 def read(addr,size):
  return b''.join(bytes(link.read_mem32(addr+i,min(256,size-i),0,0x23000052)) for i in range(0,size,256))
 def write(addr,data):
  for i in range(0,len(data),256):link.write_mem32(addr+i,list(data[i:i+256]),0,0x23000052)
 def rd(addr):return struct.unpack('<I',read(addr,4))[0]
 def wr(addr,value):link.write_mem32(addr,list(struct.pack('<I',value)),0,0x23000052)
 def waitbit(addr,mask):
  until=time.monotonic()+2
  while time.monotonic()<until:
   if rd(addr)&mask:return
   time.sleep(.005)
  raise RuntimeError('Debug register operation timed out')
 def regwrite(index,value):
  wr(0xE000EDF8,value);wr(0xE000EDF4,0x10000|index);waitbit(0xE000EDF0,1<<16)
 def regread(index):
  wr(0xE000EDF4,index);waitbit(0xE000EDF0,1<<16);return rd(0xE000EDF8)
 uid=list(struct.unpack('<III',read(0x1fff7a10,12)));r['uid']=[hex(v) for v in uid]
 assert uid==[0x23004d,0x34375117,0x34363836],'Unexpected target'
 wr(0xE000EDF0,0xA05F0003);waitbit(0xE000EDF0,1<<17);halted=True
 r['previous_pc']=hex(regread(15))
 flash_before=read(0x08000000,1960)
 r['flash_before_sha256']=hashlib.sha256(flash_before).hexdigest()
 assert flash_before==(root/'oled_diag.bin').read_bytes(),'Existing flash differs; leave untouched'
 backup=root/('ram_before_scan_'+time.strftime('%Y%m%d_%H%M%S')+'.bin')
 backup.write_bytes(read(0x20001000,len(binary)));r['ram_backup']=str(backup)
 context_changed=True
 regwrite(20,1) # CONTROL=0, FAULTMASK=0, BASEPRI=0, PRIMASK=1.
 wr(0xE000E010,0)
 for i in range(3):wr(0xE000E180+4*i,0xffffffff);wr(0xE000E280+4*i,0xffffffff)
 wr(0xE000ED04,(1<<27)|(1<<25))
 write(0x20001000,binary)
 assert read(0x20001000,len(binary))==binary,'RAM readback mismatch'
 r['ram_verified_bytes']=len(binary)
 wr(0xE000ED08,0x20001000)
 for index,value in [(18,0),(17,initial_sp),(14,0xffffffff),(16,0x01000000),(15,entry)]:regwrite(index,value)
 r['core_before_resume']={n:hex(regread(i)) for n,i in [('pc',15),('msp',17),('xpsr',16),('cfbp',20)]}
 assert (int(r['core_before_resume']['pc'],16)&~1)==(entry&~1),'Core PC write not confirmed'
 assert int(r['core_before_resume']['msp'],16)==initial_sp,'Core MSP write not confirmed'
 r['reset_flags_before']=hex(rd(0x40023874))
 wr(0x40023874,rd(0x40023874)|(1<<24))
 r['reset_flags_cleared']=hex(rd(0x40023874))
 wr(0xE000EDF0,0xA05F0001);halted=False;launched=True
 r['snapshots']=[]
 for _ in range(3):
  time.sleep(2)
  x=dict(zip(fields,struct.unpack('<'+'I'*len(fields),read(0x20000000,4*len(fields)))))
  r['snapshots'].append(x);print('STATUS '+json.dumps(x),flush=True)
 r['running_verified']=all(x['magic']==0x55334f4c and x['version']==3 and x['fault']==0 for x in r['snapshots']) and r['snapshots'][-1]['ms']>r['snapshots'][0]['ms'] and r['snapshots'][-1]['scan_cycle']>r['snapshots'][0]['scan_cycle']
 assert r['running_verified'],'Scan heartbeat not verified'
 last=r['snapshots'][-1]
 r['ack_addresses']=[hex(a) for i,a in enumerate(addresses) if last['found_mask']&(1<<i)]
 r['bus_error_addresses']=[hex(a) for i,a in enumerate(addresses) if last['scan_error_mask']&(1<<i)]
 r['oled_refresh_verified']=all(x['ready']==1 for x in r['snapshots']) and last['frames']>r['snapshots'][0]['frames']
 r['flash_unchanged']=read(0x08000000,1960)==flash_before
 assert r['flash_unchanged'],'Unexpected flash change'
except Exception as exc:
 r['error']=f'{type(exc).__name__}: {exc}'
 if link is not None and launched:
  try:
   wr(0xE000EDF0,0xA05F0003);waitbit(0xE000EDF0,1<<17);halted=True
   r['failure_core_pc']=hex(regread(15));r['failure_reset_flags']=hex(rd(0x40023874))
   r['failure_cfsr']=hex(rd(0xE000ED28));r['failure_hfsr']=hex(rd(0xE000ED2C))
   wr(0xE000EDF0,0xA05F0001);halted=False
  except Exception as e:r['failure_inspection_error']=str(e)
finally:
 if halted and not context_changed and link is not None:
  try:wr(0xE000EDF0,0xA05F0001);halted=False;r['original_execution_resumed']=True
  except Exception as exc:r['resume_error']=str(exc)
 r['ram_program_launched']=launched;r['left_halted']=halted
 if s is not None:
  try:
   if s.probe.is_open:s.probe.close()
  except Exception as exc:r['close_error']=str(exc)
 (root/'ram_i2c_scan_latest.json').write_text(json.dumps(r,indent=2),encoding='utf-8')
 print('RESULT '+json.dumps(r),flush=True)
