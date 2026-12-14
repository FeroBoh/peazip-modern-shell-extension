# Signing and release

- Build the MSIX with the maintainer's dedicated signing certificate; retain the private key only on the build PC.
- `Build-Inno.ps1` verifies the signed MSIX and pins the MSIX/certificate SHA-256 values into the setup EXE.
- The setup requests permission before importing the public code-signing certificate into `LocalMachine\TrustedPeople`. This is **not** a publicly trusted publisher certificate.
- Test the final installer on Windows and run `Verify-Release-Bundle.ps1` before uploading the release.
- Publish the installer and release checksums; the public `.cer` may also be supplied. Never publish `.pfx`, `.p12`, `.key` or credentials.

The bundled checks guard against component substitution; they do not prove the identity of the publisher of an unsigned outer setup EXE. Keep the consent dialog and trust safeguards enabled.
