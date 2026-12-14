"""Import UX: no obsolete review/test warning, no silent overwrite."""
from pathlib import Path
p=Path(__file__).resolve().parents[1]
s=(p/'src/PeaZipMenuConfig.cpp').read_text('utf-8')
assert 'Please review imported tasks before enabling them' not in s
assert 'Replace the current command list with the selected PZM2 backup?' in s
assert 'Changes will take effect only after you click Save.' in s
assert 'MB_YESNO|MB_ICONQUESTION|MB_DEFBUTTON2' in s
assert 'g_entries=std::move(imported)' in s
assert 'Imported into editor. Click Save to apply, or Cancel to discard.' in s
assert 'The PeaZip executable path on this computer is never changed.' not in s
print('PASS: PZM2 import UX no experimental warning; preserves overwrite confirmation and Save semantics')
