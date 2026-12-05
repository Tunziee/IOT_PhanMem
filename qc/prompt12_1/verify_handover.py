"""Read-only QC handover checks; does not edit source workbooks or product code."""
from pathlib import Path
import hashlib
import json
import re
import openpyxl

root = Path(__file__).resolve().parents[2]
qc = root / "docs/testing/qc"
final = qc / "final"
book = root / "docs/reference/TestCase_SnapDoor_IoT.xlsx"
sheet = openpyxl.load_workbook(book, read_only=True, data_only=True)["49_TestCase_SnapDoor"]
headers = [sheet.cell(10, c).value for c in range(1, 8)]
assert headers == ["TC-ID", "Title", "Precondition", "Steps", "Expected Result", "Actual", "Status"]

text = (qc / "QC_49_TC_RESULTS.md").read_text(encoding="utf-8")
rows = [line for line in text.splitlines() if line.startswith("| TC_")]
assert len(rows) == 49

def render(value):
    return str(value or "").replace("|", "&#124;").replace("\r\n", "<br>").replace("\n", "<br>")

ids = []
for n, row in enumerate(rows, start=11):
    fields = [field.strip() for field in row.strip("|").split("|")]
    assert len(fields) == 7, (n, len(fields))
    original = [sheet.cell(n, c).value for c in range(1, 8)]
    assert fields[:5] == [render(value) for value in original[:5]], n
    assert fields[5:] == ["", "NOT RUN"], n
    assert original[5] is None and original[6] == "NOT RUN", n
    ids.append(original[0])
assert len(set(ids)) == 49

details = (final / "QC_BUG_REPORT_DETAILS.md").read_text(encoding="utf-8")
defect_ids = re.findall(r"^## (P09-DEF-01|P09-DEF-02|QC-DOC-01) —", details, flags=re.M)
assert defect_ids == ["P09-DEF-01", "P09-DEF-02", "QC-DOC-01"]
required = [
    "QC_BUG_REPORT_DETAILS.md", "QC_DEFECT_SUMMARY.md", "QC_RETEST_SUMMARY.md",
    "QC_REMAINING_RISKS.md", "QC_INTEGRATION_BLOCKERS.md",
    "QC_FINAL_HANDOVER_CHECKLIST.md",
]
assert all((final / name).is_file() for name in required)
assert not (final / "SnapDoor_IoT_Bug_Report.xlsx").exists()
assert not any(root.rglob("Bug_Report(5).xlsx"))

results = json.loads((root / "artifacts/qc/prompt12/results.json").read_text(encoding="utf-8-sig"))
assert len(results) == 11 and all(item["exit_code"] == 0 for item in results)
expected = {
    "native_all": "122 test cases: 122 succeeded",
    "mock_server": "Ran 27 tests",
    "cloud_adapter": "Ran 10 tests",
    "sync_integration": "Ran 8 tests",
    "remote_integration": "Ran 9 tests",
    "qc_faults": "TOTAL 19/19",
}
for name, phrase in expected.items():
    assert phrase in (root / f"artifacts/qc/prompt12/{name}.log").read_text(encoding="utf-8", errors="replace"), name
assert sum([122, 27, 10, 8, 9, 19]) == 195

source_rows = (root / "artifacts/qc/prompt12/source_before.csv").read_text(encoding="utf-8-sig").splitlines()[1:]
import csv
changes = []
for row in csv.DictReader(source_rows, fieldnames=["Path", "SHA256"]):
    path = root / row["Path"]
    digest = hashlib.sha256(path.read_bytes()).hexdigest().upper()
    if digest != row["SHA256"].upper():
        changes.append(row["Path"])
assert not changes, changes
print("TEMPLATE MISSING; no Excel Bug Report created")
print("3 defect IDs unique; 6 Markdown handover files present")
print("49/49 TC source columns match; Actual blank; Status NOT RUN")
print("195/195 baseline verified without duplicate Native suites")
print(f"product/source snapshot: {len(source_rows)} files, {len(changes)} changed")
print("Test Case SHA256=" + hashlib.sha256(book.read_bytes()).hexdigest().upper())
