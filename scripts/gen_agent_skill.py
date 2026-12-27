#!/usr/bin/env python3
"""Regenerate src/agent_skill.blood from skills/blood-office/SKILL.md."""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def main() -> int:
    skill = (ROOT / "skills" / "blood-office" / "SKILL.md").read_text(encoding="utf-8")
    if "${" in skill or '"""' in skill:
        print("SKILL.md contains ${ or triple quotes; adjust the generator", flush=True)
        return 1
    src = (
        "namespace office\n\n"
        "// GENERATED from skills/blood-office/SKILL.md by scripts/gen_agent_skill.py.\n"
        "// Regenerate after editing the skill file: `python scripts/gen_agent_skill.py`\n\n"
        "pub fn agent_skill_md() -> str {\n    \"\"\"\n" + skill + '"""\n}\n'
    )
    (ROOT / "src" / "agent_skill.blood").write_text(src, encoding="utf-8", newline="\n")
    print(f"generated src/agent_skill.blood ({len(skill)} bytes)", flush=True)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
