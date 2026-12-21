"""Backup, program exact F411 target, verify bytes and observe running status."""
import hashlib
import json
import logging
import struct
import time
from pathlib import Path
from pyocd.core.helpers import ConnectHelper
from pyocd.core.target import Target
from pyocd.flash.file_programmer import FileProgrammer

logging.basicConfig(level=logging.INFO)
root = Path(__file__).resolve().parent
pack = r'C:\Users\Administrator\AppData\Local\Temp\Keil.STM32F4xx_DFP.3.1.1.pack'
options = dict(target_override='stm32f411retx', pack=pack, frequency=100000,
               connect_mode='attach', halt_on_connect=False,
               resume_on_disconnect=False, auto_unlock=False,
               reset_type='sysresetreq', **{'pack.debug_sequences.enable': False})
s = ConnectHelper.session_with_chosen_probe(
    unique_id='066BFF485282494867103619', options=options)
if s is None:
    raise RuntimeError('ST-LINK not found')
report = {}
try:
    s.open()
    t = s.target
    identity = {'cpuid': t.read32(0xE000ED00),
                'device_id': t.read32(0xE0042000),
                'flash_kb': t.read16(0x1FFF7A22)}
    print('IDENTITY', identity, flush=True)
    assert identity['device_id'] & 0xFFF == 0x431
    assert identity['flash_kb'] == 512
    report['identity'] = identity
    t.halt()
    backup = bytearray()
    for offset in range(0, 512*1024, 4096):
        backup.extend(t.read_memory_block8(0x08000000 + offset, 4096))
        if len(backup) % 65536 == 0:
            print('BACKUP_BYTES', len(backup), flush=True)
    backup_path = root / ('flash_backup_' + time.strftime('%Y%m%d_%H%M%S') + '.bin')
    backup_path.write_bytes(backup)
    report['backup'] = str(backup_path)
    report['backup_sha256'] = hashlib.sha256(backup).hexdigest()
    report['backup_all_ff'] = all(x == 255 for x in backup)
    print('BACKUP_DONE', report['backup_all_ff'], report['backup_sha256'], flush=True)
    binary = (root / 'selftest.bin').read_bytes()
    stack, entry = struct.unpack_from('<II', binary)
    assert stack == 0x20020000 and 0x08000001 <= entry < 0x08080000 and entry & 1
    FileProgrammer(s, chip_erase='sector', smart_flash=True,
                   trust_crc=False, keep_unwritten=True).program(
        str(root / 'selftest.bin'), base_address=0x08000000)
    t.halt()
    actual = bytes(t.read_memory_block8(0x08000000, len(binary)))
    assert actual == binary, 'Flash byte verification failed'
    report['verified_flash_bytes'] = len(binary)
    report['firmware_sha256'] = hashlib.sha256(binary).hexdigest()
    t.reset_and_halt(Target.ResetType.SYSRESETREQ)
    print('RESET_PC', hex(t.read_core_register('pc')), flush=True)
    t.resume()
    fields = ['magic','version','stage','milliseconds','cpuid','device_id',
              'flash_kb','reset_flags','hse_ready','rcc_cr','rcc_cfgr','fault']
    snapshots = []
    for _ in range(3):
        time.sleep(3)
        values = t.read_memory_block32(0x20000000, len(fields))
        snapshot = dict(zip(fields, values))
        snapshot['state'] = str(t.get_state())
        snapshots.append(snapshot)
        print('STATUS', json.dumps(snapshot), flush=True)
    report['snapshots'] = snapshots
    assert all(x['magic'] == 0x55335431 and x['stage'] == 3 and x['fault'] == 0
               for x in snapshots), 'Firmware did not reach run loop'
    assert snapshots[-1]['milliseconds'] > snapshots[0]['milliseconds'], 'No heartbeat progress'
    report['core_run_pass'] = True
    report['hse_ready_pass'] = all(x['hse_ready'] == 1 and x['rcc_cr'] & (1 << 17)
                                   for x in snapshots)
    print('SELFTEST_REPORT', json.dumps(report), flush=True)
finally:
    (root / 'selftest_result.json').write_text(json.dumps(report, indent=2), encoding='utf-8')
    s.close()
