# Release checklist

Run against the **exact** installer intended for publication.

- [ ] Build x64 MSIX and Inno Setup successfully; confirm `PeaZipTaskRunner.exe` is included.
- [ ] Run automated Python/C++ tests and record any skipped checks.
- [ ] Verify release checksums, MSIX signature and certificate using `Verify-Release-Bundle.ps1`.
- [ ] Test installation, cancellation/UAC refusal, context-menu operations and uninstall on a clean Windows 11 VM.
- [ ] Test ZIP/7Z multi-selection, Advanced Task output, passwords and preservation of original files.
- [ ] Confirm PZM2 export/import and upgrade/reinstall settings behavior.
- [ ] Verify public release files contain no private keys or credentials.
- [ ] Review artwork attribution, installer licensing and release/tag names.
