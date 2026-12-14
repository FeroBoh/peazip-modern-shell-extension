"""Source-only verification of the v1.3.0 icon gallery."""
from pathlib import Path
import re, struct

r=Path(__file__).resolve().parents[1]
cat=(r/'src/PeaZipIconCatalog.h').read_text('utf-8')
custom=(r/'src/CustomCommands.h').read_text('utf-8')
script=(r/'tools/Build-MSIX.ps1').read_text('utf-8')
iss=(r/'installer/PeaZip-ModernMenu.iss').read_text('utf-8')
defs={int(i):n for i,n in re.findall(r'\{(\d+),L"[^"]+",L"([^"\n]+\.ico)",L""\}',cat)}
assert set(range(32,69)) == set(defs)
assert len(defs)==37
assert 'it.icon<=68' in custom
assert 'packaging\\Assets' in script
assert r'Assets\CustomIcons\*.ico' in iss
for icon_id in range(57,69):
    name=defs[icon_id]
    ico=r/'packaging/Assets/CustomIcons'/name
    png=ico.with_suffix('.png')
    assert ico.exists() and png.exists()
    ico_data=ico.read_bytes()
    assert ico_data[:4] == b'\x00\x00\x01\x00'
    count=struct.unpack_from('<H',ico_data,4)[0]
    dimensions={(ico_data[6+16*i] or 256,ico_data[7+16*i] or 256) for i in range(count)}
    assert {(16,16),(256,256)} <= dimensions, (name,dimensions)
    png_data=png.read_bytes()
    assert png_data[:8] == b'\x89PNG\r\n\x1a\n'
    width,height,bits,color=struct.unpack_from('>IIBB',png_data,16)
    assert (width,height,bits,color)==(256,256,8,6),(name,width,height,bits,color)
assert 'Set-AppxDefaultVolume' not in (r/'tools/Install-Companion.ps1').read_text('utf-8')
print('PASS: 12 SFX-style icons, stable IDs 32..68, PNG/ICO and packaging')
