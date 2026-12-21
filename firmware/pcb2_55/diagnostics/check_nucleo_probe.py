import json, time
from pathlib import Path
from pyocd.core.helpers import ConnectHelper

result = {'time': time.strftime('%Y-%m-%d %H:%M:%S'),
          'target_setup': 'User confirmed CN2 restored, external PCB disconnected; Nucleo onboard MCU only',
          'operation': 'read-only identification; no flash, erase, reset or halt requested'}
session = None
try:
    session = ConnectHelper.session_with_chosen_probe(unique_id='066BFF485282494867103619', options={
        'target_override':'cortex_m','frequency':100000,'connect_mode':'attach',
        'halt_on_connect':False,'resume_on_disconnect':False,'auto_unlock':False,
        'cache.enable_memory':False,'cache.enable_register':False})
    if session is None:
        raise RuntimeError('ST-LINK unavailable')
    session.probe.open()
    result['probe_version'] = session.probe._link.version_str
    result['probe_reported_voltage_V'] = session.probe._link.target_voltage
    session.probe.close()
    session.open()
    target = session.target
    result['cpuid'] = hex(target.read32(0xE000ED00))
    result['device_id'] = hex(target.read32(0xE0042000))
    result['flash_kb'] = target.read16(0x1FFF7A22)
    result['unique_id_words'] = [hex(x) for x in target.read_memory_block32(0x1FFF7A10,3)]
    result['flash_first_16_bytes'] = bytes(target.read_memory_block8(0x08000000,16)).hex()
    result['core_state'] = str(target.get_state())
    result['identification_success'] = True
except Exception as exc:
    result['error'] = f'{type(exc).__name__}: {exc}'
finally:
    if session is not None:
        try:
            session.close()
            if session.probe.is_open:
                session.probe.close()
        except Exception as exc:
            result['close_error'] = str(exc)
    (Path(__file__).resolve().parent / 'nucleo_probe_isolation_latest.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
    print(json.dumps(result,ensure_ascii=False),flush=True)
