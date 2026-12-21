"""Read-only comparison of the user's actual BOM, released design and manufacturing nets."""
import csv
import hashlib
import io
import json
import collections
from pathlib import Path
from zipfile import ZipFile
import xml.etree.ElementTree as ET

root = Path(__file__).resolve().parent
release = Path(r'C:\Users\Administrator\Documents\Codex\2026-11-26\new-chat\outputs\PCB2_55')
source = Path(r'C:\Users\Administrator\Desktop\BOM_DeskLamp_R55_DFU_PCB2_55_2026-11-28.xlsx')
ns = {'s':'http://schemas.openxmlformats.org/spreadsheetml/2006/main'}
with ZipFile(source) as z:
    strings = []
    if 'xl/sharedStrings.xml' in z.namelist():
        for si in ET.fromstring(z.read('xl/sharedStrings.xml')).findall('s:si', ns):
            strings.append(''.join(si.itertext()))
    rows = []
    for row in ET.fromstring(z.read('xl/worksheets/sheet1.xml')).findall('.//s:sheetData/s:row', ns):
        values = {}
        for cell in row.findall('s:c', ns):
            v = cell.find('s:v', ns)
            value = v.text if v is not None else ''
            if cell.get('t') == 's': value = strings[int(value)]
            if cell.get('t') == 'inlineStr': value = ''.join(cell.find('s:is', ns).itertext())
            values[''.join(x for x in cell.get('r') if x.isalpha())] = value
        rows.append(values)
headers = rows[0]
user_rows = [{headers[k]:v for k,v in r.items() if k in headers} for r in rows[1:] if r.get('D')]
export_rows = list(csv.DictReader((release/'PCB2_55-BOM.csv').read_text(encoding='utf-16').splitlines(), delimiter='\t'))
def explode(rows):
    result = {}
    for row in rows:
        refs = [s.strip() for s in row['Designator'].split(',')]
        assert int(row['Quantity']) == len(refs)
        for ref in refs:
            assert ref not in result
            result[ref] = row
    return result
user, exported = explode(user_rows), explode(export_rows)
diffs = []
for ref in sorted(set(user)|set(exported)):
    if ref not in user or ref not in exported:
        diffs.append({'ref':ref, 'missing':'user' if ref not in user else 'release'})
        continue
    for field in ['Manufacturer Part', 'Supplier Part', 'Footprint']:
        if user[ref].get(field,'') != exported[ref].get(field,''):
            diffs.append({'ref':ref, 'field':field, 'user':user[ref].get(field), 'release':exported[ref].get(field)})
with ZipFile(release/'KT-DeskLamp-PCB2_55.epro2') as z:
    assert z.testzip() is None
    source_text = z.read(next(n for n in z.namelist() if n.endswith('.epru'))).decode()
docs = {json.loads(s.split('\n',1)[0].split('||')[1].rstrip('|'))['uuid']:s
        for s in source_text.split('{"type":"DOCHEAD"')[1:]}
records = {}
for line in docs['ab311f3b57b15eb5'].split('\n')[1:]:
    if '||' not in line: continue
    a,b = line.split('||',1)
    h = json.loads(a); key = (h['type'],h.get('id')); b = b.rstrip('|')
    if b and b != 'null': records[key] = (h,json.loads(b))
    else: records.pop(key,None)
records = list(records.values())
refs = {p['parentId']:p['value'] for h,p in records if h['type']=='ATTR' and p['key']=='Designator'}
pcb_map = {(refs[c],str(pin)):p['padNet'] for h,p in records if h['type']=='PAD_NET'
           for _,c,pin,_ in [json.loads(h['id'])]}
schematic = json.loads((release/'Schematic-Netlist-R55.json').read_text(encoding='utf-8-sig'))
sch_map = {(c['props']['Designator'],str(p['number'])):p['net']
           for c in schematic['components'].values() for p in c['pinInfoMap'].values()}
with ZipFile(release/'PCB2_55-Gerber.zip') as z:
    assert z.testzip() is None
    cam = json.loads(z.read('FlyingProbeTesting.json'))
    cam_map = {}
    for row in cam['pins']['rows']:
        key = tuple(row[1].split('_',1))
        assert key not in cam_map or cam_map[key] == row[6]
        cam_map[key] = row[6]
def partition(mapping):
    groups = collections.defaultdict(set)
    for key,net in mapping.items(): groups[net or key].add(key)
    return set(map(frozenset,groups.values()))
expected = {}
def check(ref, pairs):
    for pin, net in pairs.items(): expected[(ref,str(pin))] = net
check('U2', {1:'3V3',5:'HSE_IN',6:'HSE_OUT',7:'NRST',12:'GND',13:'3V3',18:'GND',19:'3V3',
             31:'GND',32:'3V3',46:'SWDIO',47:'GND',48:'3V3',49:'SWCLK',
             60:'BOOT0',61:'I2C_SCL',62:'I2C_SDA',63:'GND',64:'3V3',37:'MCU_TX',38:'MCU_RX',
             39:'LED_CW_PWM',40:'LED_WW_PWM',16:'RADAR_MCU_TX',17:'RADAR_MCU_RX',
             14:'ENC_A',15:'ENC_B',26:'ENC_SW',27:'RTC_INT',8:'RADAR_OUT'})
check('C7',{1:'GND'})
check('H13',{1:'BUCK_5V',2:'USB-5V',3:'USB_SW_5V'})
check('H11',{1:'LED_12V',2:'LED_CW_NEG',3:'LED_WW_NEG'})
check('H12',{1:'VIN_12V',2:'GND'})
check('U4',{1:'BUCK_BS',2:'GND',3:'BUCK_FB_5V',4:'LED_12V',5:'LED_12V',6:'BUCK_LX_5V'})
check('U3',{2:'GND',3:'NEW_FB',4:'USB-5V',5:'USB-5V',6:'NEW_BUCK_LX'})
check('U1',{1:'USB_SW_5V',2:'GND',4:'USB_RAW',5:'USB_RAW'})
check('Q1',{1:'GATE_CW',2:'GND',3:'LED_CW_NEG'})
check('Q2',{1:'GATE_WW',2:'GND',3:'LED_WW_NEG'})
check('D1',{1:'LED_12V',2:'VIN_FUSED'})
check('Y1',{1:'HSE_IN',2:'GND',3:'HSE_OUT',4:'GND'})
pin_errors = [{'ref':r,'pin':p,'expected':net,'actual':sch_map.get((r,p))}
              for (r,p),net in expected.items() if sch_map.get((r,p)) != net]
anonymous_groups = [{('U2','30'),('C7','2')}, {('U3','1'),('C14','2')}, {('U1','3'),('R4','2')}]
for group in anonymous_groups:
    refpin = next(iter(group)); actual_net = sch_map[refpin]
    actual_group = {key for key,net in sch_map.items() if net == actual_net}
    if actual_group != group:
        pin_errors.append({'group':sorted(group),'actual_group':sorted(actual_group)})
assert len(user)==66 and set(user)==set(refs.values())
assert pcb_map==sch_map and partition(cam_map)==partition(sch_map)
if diffs or pin_errors:
    print('BOM_DIFFERENCES',json.dumps(diffs,ensure_ascii=True))
    print('PIN_ERRORS',json.dumps(pin_errors,ensure_ascii=True))
report = {'date':'2026-12-01','scope':'Static release-file and actual supplied BOM review; no live board tests in this review.',
          'bom_path':str(source),'bom_sha256':hashlib.sha256(source.read_bytes()).hexdigest(),
          'bom_groups':len(user_rows),'component_count':len(user),'bom_vs_release_differences':diffs,
          'schematic_pin_count':len(sch_map),'pcb_matches_schematic':pcb_map==sch_map,
          'cam_connectivity_matches_schematic':partition(cam_map)==partition(sch_map),
          'critical_named_pin_checks':len(expected),'isolated_pair_checks':len(anonymous_groups),'critical_pin_errors':pin_errors,
          'archived_drc':json.loads((release/'PCB2_55-DRC.json').read_text(encoding='utf-8-sig')),
          'buck_5V_nominal':0.6*(1+73200/10000),'buck_3V3_nominal':0.6*(1+453000/100000),
          'usb_current_limit_nominal_A':6800/6800,
          'known_finding':'Y1 physical substitution: active YSO110TR vs passive crystal in design.',
          'not_verified':['Actual fitted identities and values except MCU identity and Y1 evidence',
                          '12V buck under load, ripple and thermal behavior','LED MOSFET switching',
                          'External sensor and ESP interfaces','Cold-start/restart under full load']}
(root/'design_review_20261201.json').write_text(json.dumps(report,indent=2,ensure_ascii=False),encoding='utf-8')
print(json.dumps({k:v for k,v in report.items() if k!='archived_drc'},indent=2,ensure_ascii=True))
