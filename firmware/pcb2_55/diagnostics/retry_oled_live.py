import json, time
from pathlib import Path
from pyocd.core.helpers import ConnectHelper
from pyocd.core.target import Target

root = Path(__file__).resolve().parent
result = {'time': time.strftime('%Y-%m-%d %H:%M:%S'), 'operation': 'read existing OLED diagnostic and restart only if firmware matches'}
session = None
fields = ['magic','version','stage','ms','cpuid','id','flash','reset_flags','hse','cr','cfgr','fault','bus_pins','scan_count','address','ready','frames','error','nacks','sr1','sr2']
try:
    session = ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619', options={
        'target_override':'cortex_m','frequency':100000,'connect_mode':'attach',
        'halt_on_connect':False,'resume_on_disconnect':False,'auto_unlock':False,
        'cache.enable_memory':False,'cache.enable_register':False})
    if session is None:
        raise RuntimeError('ST-LINK unavailable')
    session.open()
    target = session.target
    result['device_id'] = hex(target.read32(0xE0042000))
    expected = (root / 'oled_diag.bin').read_bytes()
    result['firmware_matches'] = bytes(target.read_memory_block8(0x08000000, len(expected))) == expected
    if not result['firmware_matches']:
        raise RuntimeError('Existing firmware differs; no reset or write performed')
    target.reset(Target.ResetType.SYSRESETREQ)
    result['snapshots'] = []
    for _ in range(3):
        time.sleep(2)
        snapshot = dict(zip(fields, target.read_memory_block32(0x20000000, len(fields))))
        result['snapshots'].append(snapshot)
        print(json.dumps(snapshot), flush=True)
    result['oled_responding'] = all(s['ready'] == 1 for s in result['snapshots']) and result['snapshots'][-1]['frames'] > result['snapshots'][0]['frames']
except Exception as exc:
    result['error'] = f'{type(exc).__name__}: {exc}'
finally:
    if session is not None:
        try:
            session.close()
        except Exception as exc:
            result['close_error'] = str(exc)
    (root / 'oled_direct_retry_latest.json').write_text(json.dumps(result, indent=2), encoding='utf-8')
    print(json.dumps(result, ensure_ascii=False), flush=True)
