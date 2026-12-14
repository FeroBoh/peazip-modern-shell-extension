# Installation

**Requirements:** Windows 11 x64 with supported modern context-menu extensions; installed or portable [PeaZip](https://peazip.github.io/). Tested with Windows 11 26H2, PeaZip 11.4.0 and PeaZip 11.5.0.

1. Download the Windows installer from [GitHub Releases](https://github.com/FeroBoh/peazip-modern-shell-extension/releases).
2. Run the setup EXE as your normal Windows user. It installs the companion for that account.
3. Review the certificate consent dialog and approve UAC if prompted. The MSIX is community self-signed; the setup EXE is **not publicly CA-signed**. Approval places its public signing certificate in `LocalMachine\TrustedPeople`, which also trusts other packages signed with that key. Continue only if you trust the release source.
4. If needed, enable **PeaZip Modern Menu** in **Settings → Personalization → Context menu → Application extensions**.
5. Open **Start → PeaZip Modern Menu → Configure menu** to customize commands and save the changes.

For **PeaZip Portable**, choose its `peazip.exe` in Configure menu. The companion itself still requires installation.

## Update or remove

- **Update:** run the newer setup under the same Windows account. Export a PZM2 backup first if you want an independent copy of your settings.
- **Remove:** uninstall **PeaZip Modern Shell Extension – Community Companion** from Windows Installed apps. This removes its MSIX registration and asks whether to retain settings and installer-managed certificate trust. It does not uninstall PeaZip.

## Troubleshooting

- Installer log: `%TEMP%\PeaZipModernMenu-Install.log`.
- Some Windows configurations with a non-system default AppX volume may reject initial MSIX registration. Check the log before changing system-wide Windows settings.
- If the context menu is missing, verify that the application extension is enabled and that Configure menu points to a valid `peazip.exe`.
