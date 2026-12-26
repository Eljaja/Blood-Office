#!/usr/bin/env python3
"""Validate files produced by Blood Office with independent third-party parsers.

Usage:
    python scripts/validate_samples.py <directory>

The directory is expected to contain the output of:

    blood-office --write-samples <directory>

Checks are performed with python-docx, openpyxl, python-pptx and pypdf, i.e.
libraries that share no code with Blood Office. Optional CLI-converted files
(converted.pdf, converted.csv, roundtrip.docx, roundtrip.pptx) are validated
as well when present.

Exit code 0 means every check passed.
"""

from __future__ import annotations

import argparse
import csv
import json
import sys
from pathlib import Path

REQUIRED_SAMPLES = (
    "sample.docx",
    "sample.xlsx",
    "sample.pptx",
    "sample.pdf",
    "sample.csv",
    "sample.md",
    "sample.bdoc",
    "sample.bsheet",
    "sample.bslides",
)

EMU_16_9_WIDTH = 12192000
EMU_16_9_HEIGHT = 6858000


class Checker:
    def __init__(self) -> None:
        self.failures: list[str] = []
        self.passed = 0

    def check(self, label: str, condition: bool, detail: str = "") -> None:
        if condition:
            self.passed += 1
            suffix = f" ({detail})" if detail else ""
            print(f"  PASS {label}{suffix}")
        else:
            self.failures.append(label)
            suffix = f" ({detail})" if detail else ""
            print(f"  FAIL {label}{suffix}")


def validate_docx(c: Checker, path: Path, label: str) -> None:
    from docx import Document

    doc = Document(str(path))
    styles = {p.style.name for p in doc.paragraphs}
    text = "\n".join(p.text for p in doc.paragraphs)
    c.check(f"{label}: opens with python-docx", True)
    c.check(f"{label}: has >= 10 paragraphs", len(doc.paragraphs) >= 10, f"{len(doc.paragraphs)} paragraphs")
    for style in ("Title", "Subtitle", "Heading 1", "Heading 2", "Quote"):
        c.check(f"{label}: uses '{style}' style", style in styles)
    c.check(f"{label}: contains document title", "Blood Office" in text)
    numbering = doc.part.numbering_part.element
    num_defs = numbering.findall(".//{http://schemas.openxmlformats.org/wordprocessingml/2006/main}num")
    c.check(f"{label}: defines list numbering", len(num_defs) >= 1, f"{len(num_defs)} definitions")


def validate_xlsx(c: Checker, path: Path) -> None:
    from openpyxl import load_workbook

    wb = load_workbook(str(path))
    wb_values = load_workbook(str(path), data_only=True)
    c.check("sample.xlsx: opens with openpyxl", True)
    c.check("sample.xlsx: sheet named 'Revenue'", wb.sheetnames == ["Revenue"], ", ".join(wb.sheetnames))
    ws = wb["Revenue"]
    wsv = wb_values["Revenue"]
    formulas = [cell.coordinate for row in ws.iter_rows() for cell in row if isinstance(cell.value, str) and cell.value.startswith("=")]
    c.check("sample.xlsx: contains formulas", len(formulas) >= 8, f"{len(formulas)} formula cells")
    c.check("sample.xlsx: SUM formula in D2", ws["D2"].value == "=SUM(B2:C2)", str(ws["D2"].value))
    c.check("sample.xlsx: cached SUM value in D2", wsv["D2"].value == 2650, str(wsv["D2"].value))
    c.check("sample.xlsx: cached SUM value in D5", wsv["D5"].value == 6600, str(wsv["D5"].value))
    c.check("sample.xlsx: cached IF text in D6", wsv["D6"].value == "Above target", str(wsv["D6"].value))
    c.check("sample.xlsx: currency number format on D2", ws["D2"].number_format == "$#,##0.00", ws["D2"].number_format)
    c.check("sample.xlsx: percent number format on E2", ws["E2"].number_format == "0.00%", ws["E2"].number_format)
    c.check("sample.xlsx: header row is bold", bool(ws["A1"].font.bold))
    c.check("sample.xlsx: numeric cells right-aligned", ws["D2"].alignment.horizontal == "right", str(ws["D2"].alignment.horizontal))


def validate_pptx(c: Checker, path: Path, label: str, require_first_slide: bool = True) -> None:
    from pptx import Presentation

    prs = Presentation(str(path))
    c.check(f"{label}: opens with python-pptx", True)
    c.check(f"{label}: has 4 slides", len(prs.slides) == 4, f"{len(prs.slides)} slides")
    c.check(f"{label}: 16:9 widescreen size", (prs.slide_width, prs.slide_height) == (EMU_16_9_WIDTH, EMU_16_9_HEIGHT), f"{prs.slide_width}x{prs.slide_height}")
    c.check(f"{label}: has slide master and layout", len(prs.slide_masters) >= 1 and len(prs.slide_layouts) >= 1)
    slide_texts = ["\n".join(sh.text_frame.text for sh in s.shapes if sh.has_text_frame) for s in prs.slides]
    c.check(f"{label}: every slide has text", all(t.strip() for t in slide_texts))
    if require_first_slide:
        c.check(f"{label}: title slide text", "Introducing Blood Office" in slide_texts[0])
        c.check(f"{label}: closing slide text", "Own your documents." in slide_texts[3])


def validate_pdf(c: Checker, path: Path, label: str) -> None:
    from pypdf import PdfReader

    reader = PdfReader(str(path))
    raw = path.read_bytes()
    c.check(f"{label}: opens with pypdf", True)
    c.check(f"{label}: PDF 1.4 header", raw.startswith(b"%PDF-1.4"))
    c.check(f"{label}: has at least one page", len(reader.pages) >= 1, f"{len(reader.pages)} page(s)")
    text = "\n".join((page.extract_text() or "") for page in reader.pages)
    c.check(f"{label}: extracts readable text", "Blood Office Manifesto" in text)


def validate_csv(c: Checker, path: Path, label: str) -> None:
    with path.open("r", encoding="utf-8-sig", newline="") as handle:
        rows = list(csv.reader(handle))
    c.check(f"{label}: parses as RFC 4180 CSV", len(rows) >= 2, f"{len(rows)} rows")
    c.check(f"{label}: rectangular rows", all(len(r) == len(rows[0]) for r in rows), f"{len(rows[0])} columns")
    c.check(f"{label}: header row present", rows[0][0] == "Region" and rows[0][1] == "Q1 Sales", ", ".join(rows[0]))


def validate_markdown(c: Checker, path: Path) -> None:
    text = path.read_text(encoding="utf-8")
    lines = text.splitlines()
    c.check("sample.md: starts with a level-1 heading", lines[0] == "# The Blood Office Manifesto", lines[0])
    c.check("sample.md: contains level-2 headings", sum(1 for line in lines if line.startswith("## ")) >= 2)
    c.check("sample.md: contains a blockquote", any(line.startswith("> ") for line in lines))


def validate_native_json(c: Checker, directory: Path) -> None:
    bdoc = json.loads((directory / "sample.bdoc").read_text(encoding="utf-8"))
    c.check("sample.bdoc: valid JSON with writer keys", {"title", "author", "paragraphs"} <= set(bdoc) and len(bdoc["paragraphs"]) >= 10)
    bsheet = json.loads((directory / "sample.bsheet").read_text(encoding="utf-8"))
    c.check("sample.bsheet: valid JSON with calc keys", {"title", "sheets", "active"} <= set(bsheet) and len(bsheet["sheets"]) >= 1)
    bslides = json.loads((directory / "sample.bslides").read_text(encoding="utf-8"))
    c.check("sample.bslides: valid JSON with slides keys", {"title", "author", "slides", "active"} <= set(bslides) and len(bslides["slides"]) == 4)


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate Blood Office output files with third-party parsers.")
    parser.add_argument("directory", type=Path, help="directory containing --write-samples output")
    args = parser.parse_args()
    directory: Path = args.directory

    missing = [name for name in REQUIRED_SAMPLES if not (directory / name).is_file()]
    if missing:
        print(f"error: missing required sample files in {directory}: {', '.join(missing)}", file=sys.stderr)
        return 2

    c = Checker()
    print(f"Validating Blood Office output in {directory}")
    print("[Writer]")
    validate_docx(c, directory / "sample.docx", "sample.docx")
    validate_pdf(c, directory / "sample.pdf", "sample.pdf")
    validate_markdown(c, directory / "sample.md")
    print("[Calc]")
    validate_xlsx(c, directory / "sample.xlsx")
    validate_csv(c, directory / "sample.csv", "sample.csv")
    print("[Slides]")
    validate_pptx(c, directory / "sample.pptx", "sample.pptx")
    print("[Native JSON]")
    validate_native_json(c, directory)

    optional = {
        "converted.pdf": lambda: validate_pdf(c, directory / "converted.pdf", "converted.pdf (docx -> pdf)"),
        "converted.csv": lambda: validate_csv(c, directory / "converted.csv", "converted.csv (xlsx -> csv)"),
        "roundtrip.docx": lambda: validate_docx(c, directory / "roundtrip.docx", "roundtrip.docx (bdoc -> docx)"),
        "roundtrip.pptx": lambda: validate_pptx(c, directory / "roundtrip.pptx", "roundtrip.pptx (pptx -> bslides -> pptx)"),
    }
    present = [name for name in optional if (directory / name).is_file()]
    if present:
        print("[CLI conversions]")
        for name in present:
            optional[name]()

    total = c.passed + len(c.failures)
    print(f"\n{c.passed}/{total} checks passed")
    if c.failures:
        print("Failed checks:", file=sys.stderr)
        for name in c.failures:
            print(f"  - {name}", file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
