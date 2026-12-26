# Security Policy

## Supported versions

Blood Office is a pre-1.0 project. Security fixes are applied to the latest release on the `main` branch.

| Version | Supported |
|---|---|
| 0.2.x (latest release) | Yes |
| < 0.2.0 | No |

## Reporting a vulnerability

Do **not** open a public issue for security problems. Report them privately through GitHub:

1. Open the repository's **Security** tab.
2. Select **Report a vulnerability** (GitHub Private Vulnerability Reporting).
3. Describe the issue, the affected version, reproduction steps, and any proof-of-concept files.

You can expect an initial acknowledgement within a few days. Please allow time for a fix to be prepared and released before public disclosure.

## Scope

Blood Office parses untrusted document files (`.docx`, `.xlsx`, `.pptx`, `.bdoc`, `.bsheet`, `.bslides`, `.csv`, `.tsv`, `.md`). Issues of particular interest include:

- Memory-safety problems triggered by malformed archives or XML (for example, decompression bombs or oversized ZIP entries).
- Crashes, hangs, or unbounded resource consumption while importing a crafted document.
- Path traversal or arbitrary file writes when opening or converting files.
- Formula-engine behaviour that escapes the in-process evaluator.

The following are generally **out of scope**:

- Vulnerabilities in Blood itself or its upstream packages (`ui`, `ui.app`, `ui.desktop`, `zip`, `xml`, `pdf`). Please report those to [anomalyco/blood](https://github.com/anomalyco/blood) and mention them here if they affect Blood Office.
- Issues that require a modified local build or debugging tools.
- Denial of service caused solely by intentionally huge, legitimate documents on a local desktop.

## Security model and limitations

- Blood Office is a local desktop application with no network features, telemetry, or remote content loading.
- Password-protected or encrypted Office archives are rejected rather than decrypted.
- Legacy binary formats (`.doc`, `.xls`, `.ppt`) and VBA macros are not supported and are never executed.
- The Windows binary is not code-signed; verify downloads against the `SHA256SUMS.txt` asset attached to each release.
