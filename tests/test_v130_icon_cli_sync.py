"""Pure-source regression checks. Windows/MSVC and PeaZip CLI runtime still need testing."""
from pathlib import Path
import collections, re, struct

r=Path(__file__).resolve().parents[1]
cat=(r/'src/PeaZipCommandCatalog.h').read_text('utf-8')
cpp=(r/'src/PeaZipShellExtension.cpp').read_text('utf-8')
icons=(r/'src/PeaZipIconCatalog.h').read_text('utf-8')
custom=(r/'src/CustomCommands.h').read_text('utf-8')
tokens=re.findall(r'\{ L"([^-\"]*-[^\"]+)", L"', cat.split('static constexpr Entry kCommands[] = {')[1].split('};',1)[0])
assert len(tokens)>95, (len(tokens),tokens)
assert not [x for x,c in collections.Counter(tokens).items() if c>1]
for key in ('-add2split','-peaziplanguage','-add2convert','-add2crypt',
            '-add2multi7zencrypt','-add2peai','-add2zipi','-ext2herei',
            '-add2preset','-ext2test','-setcommentf'):
    assert key in tokens,key
assert '-add27zencrypt' not in tokens
assert 'Experimental encrypted 7Z multi-selection:' not in cpp
assert 'const HRESULT result=launch({L"-add2multi7zencrypt",path});' in cpp
assert 'it.icon<=68' in custom
asset=r/'packaging/Assets/CustomIcons'
names=re.findall(r'\{(\d+),L"[^"]+",L"([^\"]+\.ico)",L""\}',icons)
assert len(names)==37, len(names)
assert {int(num) for num,_ in names}==set(range(32,69))
for _,name in names:
    p=asset/name
    assert p.is_file(),name
    data=p.read_bytes()
    assert data[:4]==b'\x00\x00\x01\x00',name
    count=struct.unpack_from('<H',data,4)[0]
    dimensions={(data[6+16*i] or 256,data[7+16*i] or 256) for i in range(count)}
    assert (256,256) in dimensions,(name,dimensions)
config=r/'src/PeaZipMenuConfig.ico'
assert config.is_file()
data=config.read_bytes();assert data[:4]==b'\x00\x00\x01\x00'
assert any((data[6+16*i] or 256,data[7+16*i] or 256)==(256,256)
           for i in range(struct.unpack_from('<H',data,4)[0]))
print('PASS: CLI catalog deduplicated and updated, encrypted 7Z prompt removed, icons 32..68 valid')
