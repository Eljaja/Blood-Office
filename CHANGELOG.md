# Changelog

All notable changes to Blood Office are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/), and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [Unreleased]

## [0.2.0] - 2026-12-27

### Added

- **Calc formula functions:** `IFERROR`, `MID`, `FIND`, `SEARCH`, `SUBSTITUTE`, and `VALUE`, with VM test coverage (the suite now contains 23 tests).
- **Project documentation:** `README.md` with badges, table of contents, and download links; `CONTRIBUTING.md`, `CODE_OF_CONDUCT.md`, `SECURITY.md`, `SUPPORT.md`, and `CHANGELOG.md`.
- **Technical documentation:** `docs/ARCHITECTURE.md` (layers, module map, OOXML/PDF pipelines, Windows bootstrap), `docs/USER_GUIDE.md` (studio tour, shortcuts, CLI workflows), and `docs/COMPATIBILITY.md` (format support matrix).
- **Project site:** static landing page in `docs/` published with GitHub Pages.
- **Automated validation:** `scripts/validate_samples.py` verifies generated `.docx`, `.xlsx`, `.pptx`, `.pdf`, `.csv`, `.md`, and native JSON files with independent third-party parsers (`python-docx`, `openpyxl`, `python-pptx`, `pypdf`), including CLI conversion roundtrips.
- **Tag-driven releases:** `.github/workflows/release.yml` builds, verifies, packages, and publishes a GitHub Release with `SHA256SUMS.txt` and release notes extracted from this changelog via `scripts/release_notes.py`.
- **Community health files:** issue forms, pull request template, Dependabot configuration for GitHub Actions, `CODEOWNERS`, and `.editorconfig`.

### Changed

- **CI pipeline:** caches the Blood toolchain, runs `blood lint src/`, builds the native Windows GUI through `scripts/windows_toolchain.py build`, exercises CLI error paths, validates every sample and converted artifact with third-party parsers, and publishes a single `blood-office-windows-x86_64` artifact that the release workflow reuses.
- **Windows native toolchain:** `windows_toolchain.py` now installs the header shims inside Clang's resource include tree and builds its own CRT-free `ccshim.exe` launcher; the CRT stubs gained `wmemchr`/`__imp_wmemchr` for ucrt 26100 `dllimport` call sites, and the `intrin.h` shim forwards to Clang's `immintrin.h` so SDK 26100's `wchar.h` compiles without MSVC inline-asm headers.
- **Release archive:** `blood-office-windows-x86_64.zip` now bundles `README.md`, `LICENSE`, `CHANGELOG.md`, and sample files alongside `blood-office.exe`, with a `SHA256SUMS.txt` companion asset.
- **`--help` output:** restructured with a usage block, option descriptions, and the list of supported formats; version strings now report `0.2.0`.

### Fixed

- `--help` printed a literal `Usage:/n` instead of a line break.

## [0.1.0] - 2026-12-26

### Added

- Initial public release of Blood Office, a native desktop office suite written in Blood `0.0.22`.
- **Writer:** styled paragraphs (Title, Subtitle, Heading 1–3, Quote, Code, Normal), alignment, bold/italic/underline, font sizing, text colors, bullet and numbered lists, outline navigator, find and replace, document statistics, `.docx` OpenXML import/export, Markdown, plain text, `.bdoc`, and multi-page PDF 1.4 export.
- **Calc:** multi-sheet workbooks, recursive-descent formula engine with 25+ functions and error values, cycle detection, number formats, AutoSum, sorting, row insertion/deletion, `.xlsx` OpenXML import/export with cached formula results and styles, CSV/TSV, and `.bsheet`.
- **Slides:** six layouts, theme presets, speaker notes, slide rail with reorder/duplicate/delete, 16:9 widescreen canvas, full-screen Present mode, `.pptx` OpenXML import/export, and `.bslides`.
- **Shell:** shared GPU-accelerated window (Win32 + Direct3D 12 + DirectWrite via Blood's `ui` toolkit), per-studio undo/redo, native open/save dialogs, keyboard shortcuts, modal dialogs, and batch CLI conversion.
- **Windows bootstrap:** CRT-free startup, header compatibility shims, and post-link PE TLS fixup for hosts with standalone LLVM + Windows SDK.
- **Tests:** 22 VM-engine unit and roundtrip tests covering models, formulas, codecs, CSV, JSON, state transitions, and PDF output.

[Unreleased]: https://github.com/saboorsarem/Blood-Office/compare/v0.2.0...HEAD
[0.2.0]: https://github.com/saboorsarem/Blood-Office/compare/v0.1.0...v0.2.0
[0.1.0]: https://github.com/saboorsarem/Blood-Office/releases/tag/v0.1.0
