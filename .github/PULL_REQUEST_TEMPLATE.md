## Summary

<!-- What does this pull request change, and why? -->

## Related issue

<!-- e.g. Closes #12 -->

## Type of change

- [ ] Bug fix
- [ ] New feature
- [ ] Format / codec interoperability change
- [ ] Documentation
- [ ] CI, build, or release tooling
- [ ] Refactor with no behaviour change

## Verification

<!-- Paste the commands you ran and their results. -->

- [ ] `blood check` passes
- [ ] `blood lint src/` reports no new warnings or advice
- [ ] `blood test --engine vm --all-reaching` passes
- [ ] Native build succeeds (`blood build office.main -o blood-office.exe` or `python scripts/windows_toolchain.py build`)
- [ ] `python scripts/validate_samples.py <dir>` passes for generated and converted files (when codecs or CLI changed)

## Screenshots

<!-- For visible UI changes, attach before/after captures of the 1440x900 window (dark theme). Remove this section if not applicable. -->

## Checklist

- [ ] Tests were added or updated for behaviour changes
- [ ] `docs/COMPATIBILITY.md` was updated if format support changed
- [ ] `CHANGELOG.md` has an entry under `Unreleased` for user-visible changes
- [ ] No build outputs, secrets, or personal documents are included
