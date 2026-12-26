#!/usr/bin/env python3
"""Print the CHANGELOG.md section for a given version (used for release notes).

Usage:
    python scripts/release_notes.py 0.2.0
"""

from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def extract_section(changelog: str, version: str) -> str | None:
    lines = changelog.splitlines()
    start: int | None = None
    header = re.compile(r"^##\s+\[?v?" + re.escape(version) + r"\]?(\s|$)")
    for index, line in enumerate(lines):
        if start is None:
            if header.match(line):
                start = index
        elif line.startswith("## "):
            return "\n".join(lines[start:index]).strip()
    if start is not None:
        return "\n".join(lines[start:]).strip()
    return None


def main() -> int:
    if len(sys.argv) != 2:
        print("usage: release_notes.py <version>", file=sys.stderr)
        return 2
    version = sys.argv[1].lstrip("v")
    changelog_path = ROOT / "CHANGELOG.md"
    if not changelog_path.is_file():
        print("CHANGELOG.md not found", file=sys.stderr)
        return 1
    section = extract_section(changelog_path.read_text(encoding="utf-8"), version)
    if not section:
        print(f"No CHANGELOG.md section found for version {version}", file=sys.stderr)
        return 1
    print(section)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
