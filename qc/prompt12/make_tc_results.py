"""Produce a separate seven-column QC record from the read-only acceptance workbook."""
from pathlib import Path
import openpyxl

root = Path(__file__).resolve().parents[2]
source = root / "docs/reference/TestCase_SnapDoor_IoT.xlsx"
target = root / "docs/testing/qc/QC_49_TC_RESULTS.md"
sheet = openpyxl.load_workbook(source, read_only=True, data_only=True)["49_TestCase_SnapDoor"]
headers = [sheet.cell(10, c).value for c in range(1, 8)]
assert headers == ["TC-ID", "Title", "Precondition", "Steps", "Expected Result", "Actual", "Status"]

def cell(value):
    return str(value or "").replace("|", "&#124;").replace("\r\n", "<br>").replace("\n", "<br>")

lines = ["# QC — 49 test case nghiệm thu", "",
         "Nguồn 5 cột định nghĩa: `docs/reference/TestCase_SnapDoor_IoT.xlsx`, sheet `49_TestCase_SnapDoor`, hàng 11–59. Cột Actual để trống vì chưa chạy đủ Steps/Precondition trên HW/Cloud/App; kết quả thành phần ở `QC_TEST_EXECUTION_REPORT.md`.", "",
         "| " + " | ".join(headers) + " |", "|" + "|".join(["---"] * 7) + "|"]
ids = []
for row in range(11, 60):
    source_values = [sheet.cell(row, c).value for c in range(1, 8)]
    assert source_values[6] == "NOT RUN" and not source_values[5]
    ids.append(source_values[0])
    lines.append("| " + " | ".join(cell(v) for v in source_values[:5]) + " |  | NOT RUN |")
assert len(ids) == len(set(ids)) == 49
lines += ["", "49/49 NOT RUN; thiếu nghiệm thu trên board, Cloud staging và App theo điều kiện từng TC. Chi tiết blocker: `QC_REQUIREMENT_COVERAGE.md`.", ""]
target.parent.mkdir(parents=True, exist_ok=True)
target.write_text("\n".join(lines), encoding="utf-8")
print(f"wrote {target}: {len(ids)} TC, 7 columns")
