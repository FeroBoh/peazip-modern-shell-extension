"""Offline source-level smoke test for v1.3.0. Not a Windows compilation or runtime test."""
from pathlib import Path
from xml.etree import ElementTree as ET
p=Path(__file__).resolve().parents[1]
cpp=(p/'src/PeaZipShellExtension.cpp').read_text('utf-8')
gui=(p/'src/PeaZipMenuConfig.cpp').read_text('utf-8')
custom=(p/'src/CustomCommands.h').read_text('utf-8')
build=(p/'tools/Build-MSIX.ps1').read_text('utf-8')
installer=(p/'installer/PeaZip-ModernMenu.iss').read_text('utf-8')
manifest=ET.parse(p/'packaging/AppxManifest.xml').getroot()
ns='{http://schemas.microsoft.com/appx/manifest/foundation/windows10}'
assert manifest.find(ns+'Identity').attrib['Version']=='1.3.0.0'
assert '#define MyVersion "1.3.0"' in installer
assert 'args.push_back(L"-add2convert")' in cpp
assert 'args.push_back(L"-add2multiconvert")' not in cpp
assert 'args.push_back(L"-add27z")' in cpp and 'args.push_back(L"-add2zip")' in cpp
assert 'args.push_back(L"-add2multi7zencrypt")' in cpp  # requires separate encryption verification
assert all(x in cpp for x in ['pmcustom::Load()', 'pmcustom::IsToken', 'CommandLineToArgvW',
                              'GetCanonicalName(GUID* guid)', 'pmcustom::Find', 'pmcustom::Item'])
assert all(x in gui for x in ['AddCustom()', 'EditSelectedCustom()', 'RemoveSelectedCustom()',
                              'ExportSettings()', 'ImportSettings()', 'pmcatalog::Find', 'PZM2',
                              'EditorProc', 'pmcustom::Save'])
assert all(x in custom for x in ['Software\\\\PeaZipModernMenu\\\\CustomCommands',
                                 'kMaxCustom = 64', 'RegEnumKeyExW', 'RegDeleteTreeW'])
assert (p/'src/PeaZipMenuConfig.rc').is_file() and (p/'src/PeaZipMenuConfig.ico').is_file()
assert 'PeaZipMenuConfig.res' in build and 'rc.exe' in build and 'Ole32.lib' in build
assert 'Add-AppxPackage @addArgs' in (p/'tools/Install-Companion.ps1').read_text()
assert 'Set-AppxDefaultVolume' not in (p/'tools/Install-Companion.ps1').read_text()
assert ' -Volume ' not in (p/'tools/Install-Companion.ps1').read_text()
assert (p/'docs/ADVANCED_TASKS.md').is_file()
print('PASS: v1.3.0 source structure, certificate/deployment baseline, custom commands, icon, backup')
