"""Regression: successful Advanced Analyze is non-modal; invalid imports still warn."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
s=(r/'src/AdvancedTaskEditor.h').read_text('utf-8')
assert 'L"Import complete"' not in s
assert 'L"Imported: compression options retained.' not in s
assert 'if(!result.ok){MessageBoxW(s->window,result.diagnostic.c_str()' in s
assert 'L"Unsupported PeaZip Console command"' in s
assert 's->item.passwordRequired=result.task.passwordRequired;' in s
assert 's->item.taskOptions=pmadvanced::JoinArguments(result.task.options);' in s
assert 'Update(s);\n    return true;\n}' in s
assert 'if(LOWORD(wp)==ADV_ANALYZE){Analyze(s);return 0;}' in s
assert 'if(!Text(s->raw).empty() && !Analyze(s))return 0;' in s
print('PASS: Advanced Analyze completion is non-modal; warnings and Save logic retained')
