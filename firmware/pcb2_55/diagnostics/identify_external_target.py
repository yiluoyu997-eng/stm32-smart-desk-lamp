import json, time, hashlib
from pathlib import Path
from pyocd.core.helpers import ConnectHelper

root = Path(__file__).resolve().parent
result = {'time':time.strftime('%Y-%m-%d %H:%M:%S'),'operation':'read-only target identity and firmware comparison'}
session = None
try:
    session = ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619',options={
        'target_override':'cortex_m','frequency':100000,'connect_mode':'attach',
        'halt_on_connect':False,'resume_on_disconnect':False,'auto_unlock':False,
        'cache.enable_memory':False,'cache.enable_register':False})
    if session is None: raise RuntimeError('ST-LINK unavailable')
    session.open()
    target = session.target
    result['probe_reported_voltage_V'] = session.probe._link.target_voltage
    result['device_id'] = hex(target.read32(0xE0042000))
    result['unique_id_words'] = [hex(v) for v in target.read_memory_block32(0x1FFF7A10,3)]
    baseline = json.loads((root/'nucleo_probe_isolation_latest.json').read_text(encoding='utf-8'))
    result['same_uid_as_nucleo_onboard'] = result['unique_id_words'] == baseline['unique_id_words']
    data = bytes(target.read_memory_block8(0x08000000,1960))
    result['flash_first_16_bytes'] = data[:16].hex()
    result['same_vectors_as_nucleo_onboard'] = result['flash_first_16_bytes'] == baseline['flash_first_16_bytes']
    result['flash_1960_sha256'] = hashlib.sha256(data).hexdigest()
    for name in ['oled_diag.bin','selftest.bin']:
        expected = (root/name).read_bytes()
        result[name+'_matches'] = data[:len(expected)] == expected
    result['status_words'] = target.read_memory_block32(0x20000000,21)
    result['state'] = str(target.get_state())
except Exception as exc:
    result['error'] = f'{type(exc).__name__}: {exc}'
finally:
    if session is not None:
        try: session.close()
        except Exception as exc: result['close_error'] = str(exc)
    (root/'external_identity_latest.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
    print(json.dumps(result,ensure_ascii=False),flush=True)
