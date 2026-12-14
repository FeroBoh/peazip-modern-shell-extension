# Security

This is an independent community extension, not an official PeaZip release.

Report vulnerabilities privately to the repository maintainer using GitHub's private vulnerability reporting feature if available. Do not post passwords, signing keys or sensitive file paths in public issues.

The MSIX uses a self-signed code-signing certificate and the outer setup EXE is not publicly CA-signed. Certificate approval is a local trust decision. The installer requests consent before adding the public certificate to `LocalMachine\TrustedPeople`.

The companion does not store Advanced Task passwords. Do not use unverified builds or unknown installers with sensitive files.
