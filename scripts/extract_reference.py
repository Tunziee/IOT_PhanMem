"""Trích xuất nội dung tài liệu gốc SnapDoor IoT sang văn bản thuần (chỉ đọc, không sửa bản gốc).

Chạy từ thư mục gốc dự án:
    python -I scripts/extract_reference.py

Đầu ra:
    docs/reference/extracted/design_docx.txt   - toàn văn Word (đoạn + bảng)
    docs/reference/extracted/slides_pptx.txt   - text từng slide (slide ảnh cần xem PNG)
    docs/reference/extracted/testcases_xlsx.txt - dump các dòng Excel
    docs/testing/TEST_CASES.md                  - 49 test case nguyên văn từ Excel
Yêu cầu: python-docx, python-pptx, openpyxl.
"""
import sys
from pathlib import Path

import docx
import openpyxl
from docx.table import Table
from docx.text.paragraph import Paragraph
from pptx import Presentation

ROOT = Path(__file__).resolve().parent.parent
REF = ROOT / "docs" / "reference"
OUT = REF / "extracted"
DOCX = REF / "SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx"
PPTX = REF / "iot.pptx"
XLSX = REF / "TestCase_SnapDoor_IoT.xlsx"
TC_MD = ROOT / "docs" / "testing" / "TEST_CASES.md"


def extract_docx() -> str:
    d = docx.Document(str(DOCX))
    lines = []
    for el in d.element.body.iterchildren():
        tag = el.tag.split("}")[1]
        if tag == "p":
            p = Paragraph(el, d)
            if p.text.strip():
                prefix = "#" * int(p.style.name[-1]) + " " if p.style.name.startswith("Heading") and p.style.name[-1].isdigit() else ""
                lines.append(prefix + p.text)
        elif tag == "tbl":
            for r in Table(el, d).rows:
                lines.append(" | ".join(c.text.replace("\n", " / ") for c in r.cells))
            lines.append("---")
    lines.append(f"[inline images: {len(d.inline_shapes)}]")
    return "\n".join(lines) + "\n"


def extract_pptx() -> str:
    p = Presentation(str(PPTX))
    lines = []
    for i, s in enumerate(p.slides, 1):
        lines.append(f"=== Slide {i}")
        for sh in s.shapes:
            if sh.has_text_frame and sh.text_frame.text.strip():
                lines.append(sh.text_frame.text)
            if getattr(sh, "has_table", False) and sh.has_table:
                for r in sh.table.rows:
                    lines.append(" | ".join(c.text for c in r.cells))
    return "\n".join(lines) + "\n"


def load_testcases():
    wb = openpyxl.load_workbook(str(XLSX), data_only=True)
    ws = wb.worksheets[0]
    rows = [r for r in ws.iter_rows(values_only=True)]
    header_idx = next(i for i, r in enumerate(rows) if r and r[0] == "TC-ID")
    header = [str(c) for c in rows[header_idx]]
    meta = [r for r in rows[:header_idx] if any(c is not None for c in r)]
    tcs = [r for r in rows[header_idx + 1:] if r and r[0]]
    return ws.title, meta, header, tcs


def dump_xlsx(title, meta, header, tcs) -> str:
    lines = [f"=== SHEET {title}"]
    for r in meta:
        lines.append(" | ".join("" if c is None else str(c) for c in r))
    lines.append(" | ".join(header))
    for r in tcs:
        lines.append(" | ".join("" if c is None else str(c) for c in r))
    return "\n".join(lines) + "\n"


def cell(v) -> str:
    return "" if v is None else str(v).replace("|", "\\|").replace("\n", "<br>")


def build_tc_md(title, meta, header, tcs) -> str:
    groups = {}
    for r in tcs:
        groups.setdefault(r[0].split("_")[1], []).append(r[0])
    out = [
        "# TEST CASES — SnapDoor IoT",
        "",
        "> Sinh tự động bởi `scripts/extract_reference.py` từ `docs/reference/TestCase_SnapDoor_IoT.xlsx`",
        f"> (sheet `{title}`). **Nguyên văn** 7 cột gốc; không sửa TC-ID / Expected Result. Không chỉnh tay file này —",
        "> sửa nguồn Excel (do nhóm duyệt) rồi chạy lại script. Kết quả thực thi ghi ở file kết quả riêng, không ở đây.",
        "",
        f"Tổng số test case: **{len(tcs)}**",
        "",
        "| Nhóm | Số TC | TC-ID |",
        "|---|---|---|",
    ]
    for g, ids in groups.items():
        out.append(f"| {g} | {len(ids)} | {', '.join(ids)} |")
    out += ["", "## Thông tin sheet", ""]
    for r in meta:
        vals = [str(c) for c in r if c is not None]
        out.append("- " + " ".join(vals))
    out += ["", "## Danh sách", "", "| " + " | ".join(header) + " |", "|" + "---|" * len(header)]
    for r in tcs:
        out.append("| " + " | ".join(cell(c) for c in r) + " |")
    return "\n".join(out) + "\n"


def main() -> int:
    OUT.mkdir(parents=True, exist_ok=True)
    TC_MD.parent.mkdir(parents=True, exist_ok=True)
    (OUT / "design_docx.txt").write_text(extract_docx(), encoding="utf-8")
    (OUT / "slides_pptx.txt").write_text(extract_pptx(), encoding="utf-8")
    title, meta, header, tcs = load_testcases()
    (OUT / "testcases_xlsx.txt").write_text(dump_xlsx(title, meta, header, tcs), encoding="utf-8")
    TC_MD.write_text(build_tc_md(title, meta, header, tcs), encoding="utf-8")
    ids = [r[0] for r in tcs]
    assert len(ids) == len(set(ids)), "TC-ID trùng"
    assert len(header) == 7, f"Excel không còn 7 cột: {header}"
    print(f"OK: {len(tcs)} test case, header={header}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
