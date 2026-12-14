# Build from source

**Requirements:** Windows 11 x64, Visual Studio 2022/2026 with MSVC C++ x64 tools, Windows SDK and Inno Setup 6/7. PowerShell 5.1+ is used by the build scripts.

## Build

Use an existing project code-signing certificate or create one once:

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\New-CommunitySigningCertificate.ps1
```

Then use its thumbprint to build and package:

```bat
tools\Build-x64.cmd -SignMode Community -CertThumbprint YOUR_CERT_THUMBPRINT
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\Build-Inno.ps1
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\Prepare-Binary-Release.ps1
```

The installer is written to `out\installer\PeaZip-ModernMenu-Setup-v1.3.0.exe`; release files are staged in `out\release-v1.3.0`.

## Validate

```powershell
powershell.exe -NoProfile -ExecutionPolicy Bypass -File .\tools\Verify-Release-Bundle.ps1 -ProjectDir . -ReleaseDir .\out\release-v1.3.0
```

Test the **exact** installer on Windows before publishing. The repository also contains offline regressions under `tests/`. Build verification does not substitute for an Explorer integration test.

Only publish the intended release files. Never commit or distribute private signing keys, `.pfx`/`.p12` files or credentials. Technical details: [Signing and distribution](docs/SIGNING_AND_DISTRIBUTION.md).
