# PeaZip Modern Shell Extension

**Community companion for the modern Windows 11 File Explorer context menu.**

Independent project for [PeaZip](https://peazip.github.io/); PeaZip is installed separately. The extension supports Windows 11 x64 (tested on Windows 11 26H2) and installed or portable PeaZip 11.4.0 / 11.5.0.

**Version:** 1.3.0

## Features

- Native Explorer context submenu for compression, extraction, encryption, conversion and archive operations.
- Customizable command visibility, ordering and icons.
- **Simple Commands:** searchable PeaZip command catalog and one selectable CLI action per menu item.
- **Advanced Tasks:** import PeaZip Console commands for 7Z/ZIP creation, including ZIP AES-256; reuse compression settings with the current Explorer selection. Supports fixed or `{name}` archive names and configurable output folders.
- Passwords are requested at execution; they are not saved in task settings.
- Per-user settings and portable PZM2 import/export.

## Screenshots and demo

![PeaZip modern context menu on Windows 11 26H2](screenshots/Context_menu_Win11-26H2_archive.png)

| Configure Menu | Simple Command Editor |
| --- | --- |
| ![Configure Menu](screenshots/Configure_menu_1.png) | ![Simple Command Editor](screenshots/Simple_Command_editor.png) |

[**Advanced Task Editor – video demo (MP4)**]

Create custom compression tasks from PeaZip Console commands.

https://github.com/user-attachments/assets/1fe1e5a4-7e7e-468d-874d-379a9b02f2ae



## Install

Download the installer from [GitHub Releases](https://github.com/FeroBoh/peazip-modern-shell-extension/releases). Run it under your Windows account and enable the extension in **Settings → Personalization → Context menu → Application extensions**, if needed.

The MSIX uses a **self-signed community certificate**. Setup requests explicit consent and may require UAC. Install only if you trust the release source. The installer does not include PeaZip.

See [INSTALL.md](INSTALL.md) for setup, portable PeaZip and removal.

## Source and releases

- [BUILDING.md](BUILDING.md) — build from source.
- [CHANGELOG.md](CHANGELOG.md) — release history.
- [SECURITY.md](SECURITY.md) — security reports.

**License:** [MIT](LICENSE) for companion-owned code. PeaZip, its logo and derivative artwork retain their respective licenses; see [credits and licenses](docs/PROVENANCE_AND_LICENSE.md). Not an official PeaZip project.
