# Blood Office — Agent Guide

Native Office suite (Writer, Calc, Slides) written in Blood `0.0.22` (`namespace office`, sources in `src/`). Reference upstream: https://github.com/anomalyco/blood at tag `v0.0.22`.

## Inner loop

- Pure logic, codecs, formula engine, and state transitions:
  `blood test --engine vm --all-reaching`
- Whole-package type & ownership check:
  `blood check`
- Lint (must exit 0 — 0 warnings/errors):
  `blood lint src/`
- Windows native GPU binary (works on machines with standalone LLVM + Windows SDK, no MSVC CRT):
  `python scripts/windows_toolchain.py build`
  On a Visual Studio x64 Developer Prompt with full MSVC CRT: `blood build office.main -o blood-office.exe`.
- Render offscreen screenshots without opening a window:
  `.blood-win/blood-office.exe --tab calc --headless-render out.png --frames 30`
  Note: Blood's offscreen `--headless-render` runs a scripted smoke sequence (`Tab`, `Space`, arrows, `'a'` text, `Ctrl+F`). The brand badge is intentionally the first focusable button with `.Noop` so this script does not switch tabs or type into fields.
- Validate generated and converted files with independent parsers (CI does this on every push):
  `python scripts/validate_samples.py target/ci-samples`
- Release notes for a version come from `CHANGELOG.md`:
  `python scripts/release_notes.py 0.2.0`
  Pushing a `v*` tag runs `.github/workflows/release.yml`, which reuses `.github/workflows/windows.yml` (`workflow_call`) and publishes the zip plus `SHA256SUMS.txt`.

## Blood 0.0.22 syntax reminders

- No imports; `namespace office` across `src/*.blood`. `package.blood` uses `src: "src"` and `entry: "office.main"`.
- `let x` is mutable; `let mut x` is a syntax error. `if value is .Some(v) { ... }` (no `if let`).
- Struct values need `.clone()` when built from a read parameter or temporary (`text: doc.title.clone()`). Array-index strings `arr[i]` need `.clone()` when stored into a `Msg` or struct.
- Function call sites with `mut` parameters require `mut` (`f(mut s)`).
- Statement-position `if` blocks must end in unit: write `let _ = bool_returning_fn()` inside them.
- Block strings `"""` require a newline immediately after the opener and before the closer. Literal `$` before a letter is interpolation — use `$$` (e.g. `"$$${body}"` renders `$` plus value).
- Callback type for `v.field` is `(move str) -> Msg`; use inline `{ move t => .SomeMsg(t) }`.
- `v.style(ui.Style { ... })` returns `ui.StyleId` (not `ui.Style`). `align`/`justify`/`pad` belong on `ui.Box` or `Style.pad` (never `Style.align` or `Style.w`); `w`/`h` sizing belong on `ui.Box` or `v.button_box`/`v.text_box` args.

## Adding formats or features

- Keep pure model/codec functions free of host `needs` so they run under `--engine vm`.
- File functions declare `needs { std.sys.Fs }` (and `ui.desktop.Host` for dialogs) before `fails { ... }`, and are called from `on` inside `main`'s `provide` block.
