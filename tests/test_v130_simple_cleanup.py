"""Source smoke checks for the intentionally simplified Simple editor."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
gui=(r/'src/PeaZipMenuConfig.cpp').read_text('utf-8')
picker=(r/'src/InteractivePickers.h').read_text('utf-8')
model=(r/'src/CustomCommands.h').read_text('utf-8')
launcher=(r/'src/PeaZipShellExtension.cpp').read_text('utf-8')
cat=(r/'src/PeaZipCommandCatalog.h').read_text('utf-8')
advanced=(r/'src/AdvancedTaskEditor.h').read_text('utf-8')
assert all(x not in gui for x in ('Advanced options', 'Choose options...', 'Additional arguments', 'ID_EDITOR_TOGGLE', 'ID_EDITOR_EXTRA', 'g_editor->args'))
assert 'pmpicker::ChooseCommand(wnd,selected)' in gui
assert 'pmpicker::ChooseIcon(wnd,ConfigPeaZip(),selected)' in gui
assert 'e.extra' not in gui
assert 'extra;' not in model and 'e.extra' not in model and 'custom->extra' not in launcher
assert 'Put(sub,L"Extra"' not in model and 'RegDeleteValueW(sub,L"Extra")' in model
assert 'kExtras' not in cat and 'state->extra' not in picker and 's->extra' not in picker
assert 'parts.size()==6 || parts.size()==7' in gui
assert 'content+=L"S|"' in gui and 'Escape(c.sw)' in gui
assert 's->item.taskOptions=' in advanced and 's->item.sw.clear()' in advanced
assert 'InvokeAdvancedTask' in launcher
print('PASS: simple editor has only command, name, icon; legacy extras retired; Advanced untouched')
