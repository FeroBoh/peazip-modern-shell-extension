"""Offline source-level smoke test (not proof of Windows build/runtime)."""
from pathlib import Path
r=Path(__file__).resolve().parents[1]
cpp=(r/'src/PeaZipShellExtension.cpp').read_text('utf-8')
gui=(r/'src/PeaZipMenuConfig.cpp').read_text('utf-8')
runner=(r/'src/PeaZipTaskRunner.cpp').read_text('utf-8')
model=(r/'src/AdvancedTaskModel.h').read_text('utf-8')
editor=(r/'src/AdvancedTaskEditor.h').read_text('utf-8')
store=(r/'src/CustomCommands.h').read_text('utf-8')
msix=(r/'tools/Build-MSIX.ps1').read_text('utf-8')
iss=(r/'installer/PeaZip-ModernMenu.iss').read_text('utf-8')
assert 'if (definition_.advanced) return InvokeAdvancedTask(definition_,items)' in cpp
assert 'pmselection::Write(paths,handoff)' in cpp
assert 'PeaZipTaskRunner.exe' in cpp and 'int WINAPI wWinMain' in runner
assert 'CreateProcessW(runner.c_str()' in cpp
assert 'GetTempFileNameW' in (r/'src/TaskSelection.h').read_text('utf-8')
assert 'pmcustom::Load()' in runner
assert 'TaskOptions' in store and 'AskPassword' in store and 'Kind' in store
assert 'FromTokens' in model and 'passwordRequired' in model
assert 'SecureZeroMemory' in editor and 's->item.taskOptions=pmadvanced::JoinArguments' in editor
assert 'New Simple' in gui and 'New Task...' in gui and 'Advanced options' not in gui
assert 'PZM2' in gui and 'parts[0]==L"A"' in gui and 'parts[0]==L"S"' in gui
assert 'SafeAdvancedOptions' in gui and 'content=L"PZM2' in gui
assert 'Filename encryption requires password mode' in runner
assert 'PeaZipTaskRunner.cpp' in msix and 'Failed to compile Advanced Task Runner' in msix
assert 'stage\\PeaZipTaskRunner.exe' in iss
assert 'Set-AppxDefaultVolume' not in (r/'tools/Install-Companion.ps1').read_text('utf-8')
assert '-add2multi7zencrypt' in cpp and 'args.push_back(L"-add27zencrypt")' not in cpp
assert 'PeaZip-ModernMenu-Setup-v1.3.0.exe' in (r/'tools/Build-Inno.ps1').read_text('utf-8')
assert 'PeaZip-ModernMenu-Setup-v1.3.0.exe' in (r/'tools/Verify-Release-Bundle.ps1').read_text('utf-8')
assert 'src/AdvancedTaskModel.h' not in (r/'README.md').read_text('utf-8')  # documentation uses a friendly name
print('PASS: v1.3.0 Advanced Task models, GUI, COM runner, PZM2 and packaging')
