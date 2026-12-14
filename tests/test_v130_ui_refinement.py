"""Static source checks for v1.3.0 editor layout and behavior."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
a=(r/'src/AdvancedTaskEditor.h').read_text('utf-8')
s=(r/'src/PeaZipMenuConfig.cpp').read_text('utf-8')
runner=(r/'src/PeaZipTaskRunner.cpp').read_text('utf-8')
assert 'ADV_NAME_MODE' in a
assert 'L"Selected item ({name})"' in a
assert 'L"Fixed / custom name"' in a
assert 's->importedName=result.task.outputName' in a
assert 'AutomaticArchiveName' in a
assert 'return L"{name}."+s->item.taskFormat;' in a
assert 's->iconPreview=Ctrl' in a and 'STM_SETICON' in a
assert 'RefreshIconPreview(s)' in a and 'DestroyIcon(s->iconPreviewHandle)' in a
assert 's->item.icon=s->icon;' in a
assert 's->item.outputName=Text(s->archive);' in a
assert 'L"Tip: Ctrl+Space opens the command catalog.' not in s
assert 'CW_USEDEFAULT,CW_USEDEFAULT,793,320,g_window' in s
assert '556,237,96,32' in s and '664,237,96,32' in s
assert 'while((i=pattern.find(L"{name}",i))!=std::wstring::npos)' in runner
assert 'if(!pmadvanced::ValidName(pattern))' not in runner  # runner validates expanded result
print('PASS: icon preview, naming choice, compact Simple Editor and unchanged runtime template')

assert (r/"docs/ADVANCED_TASKS.md").is_file()
