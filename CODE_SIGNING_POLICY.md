# Code Signing Policy

Free code signing provided by [SignPath.io](https://signpath.io/), certificate
by [SignPath Foundation](https://signpath.org/).

This document describes the code signing policy for **Quassel IRC** — what is
signed, how signed releases are built and approved, who holds signing roles,
and how users can verify downloaded installers.

## Scope

Only official, tagged Windows release installers built directly from the public
Quassel IRC repository are signed:

- **Signed:** Official Windows NSIS installers (`quassel-windows-setup-<version>.exe`)
  published on [GitHub Releases](https://github.com/quassel/quassel/releases)
  and linked from [quassel-irc.org/downloads](https://quassel-irc.org/downloads).
- **Not signed:**
  - Automated development builds from `master`, pull request builds, and
    developer local builds.
  - Portable `.7z` archives and third-party runtime libraries bundled with
    Quassel (third-party dependencies retain their own upstream signatures or
    remain unsigned).

## Build and Signing Pipeline

Every signed release follows an automated, auditable pipeline:

1. **Source code:** Maintained publicly in
   [github.com/quassel/quassel](https://github.com/quassel/quassel) (and Windows
   packaging blueprints in
   [github.com/quassel/craft-blueprints-quassel](https://github.com/quassel/craft-blueprints-quassel)).
2. **Build environment:** Release installers are built exclusively on hosted
   GitHub Actions runners via [`.github/workflows/main.yml`](.github/workflows/main.yml)
   from tagged commits — never on a maintainer's local machine.
3. **Provenance verification:** SignPath.io retrieves the unsigned installer
   directly from the GitHub Actions workflow artifact and verifies its origin.
4. **Manual approval:** Every production signing request requires explicit
   manual review and approval by a designated Approver in SignPath.io.
5. **HSM signing:** The signing key is stored and operated exclusively inside a
   Hardware Security Module (HSM) managed by SignPath; Quassel maintainers do
   not have access to the private key.

## Team Roles

- **Committers and Reviewers:** `@Sput42`
  - External contributions are submitted via pull requests and require
    maintainer review and approval before being merged.
- **Approvers:** `@Sput42`
  - Review and approve release signing requests on SignPath.io.

All accounts with repository write access or SignPath approval privileges use
Multi-Factor Authentication (MFA).

## Verifying a Signed Installer

When running a signed installer on Windows, User Account Control (UAC) and
Windows SmartScreen will display **SignPath Foundation** as the verified
publisher.

- **File Explorer:** Right-click the `.exe` installer → **Properties** →
  **Digital Signatures** → select the signature → **Details** to confirm it is
  valid and issued to **SignPath Foundation**.
- **PowerShell:**
  ```powershell
  Get-AuthenticodeSignature .\quassel-windows-setup-<version>.exe | Format-List Status, SignerCertificate
  ```
  `Status` should be `Valid` and `SignerCertificate` should be issued to
  `SignPath Foundation`.

## Privacy Statement

Quassel IRC does not collect, store, or transmit telemetry, analytics, or
personal user data to the Quassel project or any third party. Network
connections are made solely to IRC servers or a Quassel Core configured by the
user (and, if URL link previews are enabled, to URLs the user hovers over in
chat).
