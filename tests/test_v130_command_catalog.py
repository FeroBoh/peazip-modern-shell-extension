"""Static source smoke checks only. Cannot replace Windows C++ build/run tests."""
from pathlib import Path
p=Path(__file__).resolve().parents[1]
cpp=(p/'src/PeaZipShellExtension.cpp').read_text('utf-8')
gui=(p/'src/PeaZipMenuConfig.cpp').read_text('utf-8')
cat=(p/'src/PeaZipCommandCatalog.h').read_text('utf-8')
picker=(p/'src/InteractivePickers.h').read_text('utf-8')
icon=(p/'src/PeaZipIconCatalog.h').read_text('utf-8')
reg=(p/'src/CustomCommands.h').read_text('utf-8')
installer=(p/'installer/PeaZip-ModernMenu.iss').read_text('utf-8')
assert 'args.push_back(L"-add2convert")' in cpp
assert 'args.push_back(L"-add2multiconvert")' not in cpp
assert 'args.push_back(L"-add2multi7zencrypt")' in cpp
assert 'args.push_back(L"-add27zencrypt")' not in cpp  # never execute undocumented encryption switch
assert 'const HRESULT result=launch({L"-add2multi7zencrypt",path});' in cpp
assert 'paths.size() > 1' in cpp
assert 'Experimental encrypted 7Z multi-selection:' not in cpp
assert 'Browse commands...' in gui and 'Choose icon...' in gui and 'Choose options...' not in gui
assert 'Command help' not in gui and 'KnownSwitch' not in gui and 'Validate' not in gui
assert 'ChooseCommand' in picker and 'ChooseIcon' in picker and 'ID_SEARCH' in picker
assert 'RefreshCatalog' in picker and 'RefreshDetails' in picker
assert 'EditorPickerShortcut' in gui and 'wp==VK_SPACE' in gui and 'GetKeyState(VK_CONTROL)' in gui
assert 'pmcatalog::Find(e.sw)' in gui
assert all(x in cat for x in ('-add2archive','-add2convert','-add2convimm', '-ext2bookmark8','-setcommentf','-add2multi7zencrypt','-ext2here','-add2preset'))
assert 'PZM2' in gui and 'ImportSettings' in gui and 'ExportSettings' in gui
assert 'it.icon<=68' in reg and 'iconIndex >= 32' in cpp
# Regression: literal directory separators must not escape the closing quote.
assert r'const auto fromMsix=dir+L"Assets\\CustomIcons\\"+entry->artwork;' in icon
assert r'const auto fromInstaller=dir+L"Icons\\"+entry->artwork;' in icon
assert r'const auto full=DirectoryOf(peazipExe)+L"res\\share\\icons\\"+entry->upstreamIcon;' in icon
for name in ('encrypted7z','lock','convert','task','extract','add','config','custom',
             'fmt7z','fmtzip','fmtrar','fmttar','fmtarc','fmtzstd','fmtxz',
             'fmtgzip','fmtbzip2','fmtpea','fmtzpaq','ziplock','rarlock',
             'pealock','arclock','zpaqlock','preset'):
    assert (p/f'packaging/Assets/CustomIcons/{name}.ico').is_file(),name
assert 'Assets\\CustomIcons\\*.ico' in installer
assert 'Shell32.lib' in (p/'tools/Build-MSIX.ps1').read_text()
assert 'Set-AppxDefaultVolume' not in (p/'tools/Install-Companion.ps1').read_text()
assert ' -Volume ' not in (p/'tools/Install-Companion.ps1').read_text()
print('PASS: v1.3.0 command catalog checks, interactive catalog, icon assets, encryption guard, and stable AppX deployment')
