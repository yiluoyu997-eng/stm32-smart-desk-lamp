from pathlib import Path
from zipfile import ZipFile
import re
import hashlib
import copy

root = Path("outputs/PCB2_55")
anchors = {930: 1390, 1390: 1850, 1850: 930}
words = {930: b"OLED", 1390: b"SHT30", 1850: b"RTC"}
units = 2540

def gerber(raw):
    coords = re.compile(rb"G01X(-?\d+)Y(-?\d+)D(0[12])\*")
    points = {a: [] for a in anchors}
    def shift(m):
        x, y = map(int, m.group(1, 2))
        for a, b in anchors.items():
            if a*units-8000 <= x < (a+150)*units and -235000 < y < -168000:
                points[a].append((x,y,m[3]))
                return b"G01X%dY%dD%s*" % (x+(b-a)*units,y,m[3])
        return m[0]
    before,text,after = re.split(rb"(G04 Text Start\*.*?G04 Text End\*)",raw,flags=re.S)
    changed=coords.sub(shift,text)
    for a,pts in points.items():
        assert len(pts)>15 and pts[0][2]==b'02'
        for x,y,d in pts:
            assert b"G01X%dY%dD%s*" % (x+(anchors[a]-a)*units,y,d) in changed
        print(words[a],len(pts),a,'->',anchors[a])
    # Check every pen-down stroke touching the chosen boxes has both ends inside.
    prev=None
    for m in coords.finditer(text):
        cur=tuple(map(int,m.group(1,2)))
        if m[3]==b'01':
            for pts in points.values():
                xy={(x,y) for x,y,_ in pts}
                assert (prev in xy)==(cur in xy)
        prev=cur
    return before+changed+after

def project(raw):
    start=raw.index(b'"uuid":"ab311f3b57b15eb5"')
    end=raw.find(b'{"type":"DOCHEAD"',start)
    if end<0: end=len(raw)
    part=raw[start:end]
    for a,b in anchors.items():
        key=b'"x":%d,"y":-65,"text":"%s"'%(a,words[a])
        assert part.count(key)==1
        part=part.replace(key,b'"x":%d,"y":-65,"text":"%s"'%(b,words[a]))
    return raw[:start]+part+raw[end:]

for filename,extension,edit in [('PCB2_55-Gerber.zip','.GTO',gerber),('KT-DeskLamp-PCB2_55.epro2','.epru',project)]:
    path=root/filename
    out=path.with_stem(path.stem+'-SilkFix')
    with ZipFile(path) as src, ZipFile(out,'w') as dest:
        for entry in src.infolist():
            data=src.read(entry)
            if entry.filename.endswith(extension): data=edit(data)
            dest.writestr(copy.copy(entry),data)
    with ZipFile(path) as src,ZipFile(out) as dest:
        assert dest.testzip() is None and src.namelist()==dest.namelist()
        diff=[n for n in src.namelist() if src.read(n)!=dest.read(n)]
        assert len(diff)==1 and diff[0].endswith(extension)
        print(out.name,hashlib.sha256(out.read_bytes()).hexdigest())
