# Architecture

```text
File Explorer (IExplorerCommand)
  → PeaZip.ModernShellExtension.dll (MSIX)
    → peazip.exe (built-in / Simple Commands)
    → PeaZipTaskRunner.exe → PeaZip bundled 7z.exe (Advanced Tasks)
```

- **MSIX:** COM registration and Explorer context-menu integration.
- **Inno Setup:** per-user installer, updater and uninstaller.
- **PeaZipMenuConfig.exe:** native Win32 editor for built-in commands, Simple Commands and Advanced Tasks.
- **Settings:** `HKCU\Software\PeaZipModernMenu`; portable command backups use PZM2.
- **Runtime:** selected filesystem paths are forwarded via argument-safe process execution; virtual shell items are not supported.
- **PeaZip:** remains separately installed or unpacked; this project does not modify it.

Current package identity: `PeaZip.ModernMenu.Community`, MSIX `1.3.0.0`. Compatible upgrades depend on maintaining package identity and signing trust.
