"""Extract per-test Prompt 14 evidence for the handover workbooks.

Read-only with respect to source and original acceptance workbook. A suite with a
nonzero process exit is never promoted to PASS, even if individual lines say ok.
"""

import json
import re
from pathlib import Path

from openpyxl import load_workbook


ROOT = Path(__file__).resolve().parents[2]
LOGS = ROOT / "artifacts/handover/prompt14"
OUTPUT = LOGS / "test_dataset.json"
SUITES = [
    ("Native Test", "native_all", 122),
    ("Mock Server", "mock_server", 27),
    ("Cloud Adapter", "cloud_adapter", 10),
    ("SyncManager", "sync_integration", 8),
    ("Remote Control", "remote_integration", 9),
    ("Independent QC", "qc_faults", 19),
]


def source_for_test(name, suite):
    if suite == "Native Test":
        files = list((ROOT / "test").glob("*/test_main.cpp"))
        pattern = rf"\b(?:void|static void)\s+{re.escape(name)}\s*\("
    elif suite == "Independent QC":
        return "qc/prompt12/qc_faults.cpp", "check(\"" + name + "\")"
    else:
        folder = {
            "Mock Server": "tools/mock_cloud/tests",
            "Cloud Adapter": "tools/cloud_adapter_integration",
            "SyncManager": "tools/sync_integration",
            "Remote Control": "tools/remote_control_integration",
        }[suite]
        files = list((ROOT / folder).rglob("test*.py"))
        pattern = rf"^\s+def\s+{re.escape(name)}\s*\("
    for path in files:
        lines = path.read_text(encoding="utf-8").splitlines()
        for index, line in enumerate(lines):
            if re.search(pattern, line):
                tail = lines[index + 1:]
                if suite == "Native Test":
                    next_test = re.compile(r"^(?:void|static void)\s+test_\w+\s*\(")
                    end = next((j for j, text in enumerate(tail) if next_test.search(text)), len(tail))
                    assertions = [x.strip() for x in tail[:end] if "TEST_ASSERT" in x]
                else:
                    end = next((j for j, text in enumerate(tail) if re.match(r"^    def test_", text)), len(tail))
                    assertions = [x.strip() for x in tail[:end] if re.search(r"\b(?:self\.)?assert\w*\s*\(", x)]
                ref = f"{path.relative_to(ROOT).as_posix()}:{index + 1}"
                if assertions:
                    detail = "; ".join(assertions[:4])
                    if len(assertions) > 4:
                        detail += f"; ... ({len(assertions)} assertions, xem source)"
                else:
                    detail = "Xem điều kiện và assertion của method trong source"
                return ref, detail[:800]
    return "SOURCE NOT LOCATED", "Không xác định được assertion trong source"


def qc_source(name):
    path = ROOT / "qc/prompt12/qc_faults.cpp"
    lines = path.read_text(encoding="utf-8").splitlines()
    needle = f'check("{name}",'
    for i, line in enumerate(lines):
        if needle in line:
            snippet = " ".join(x.strip() for x in lines[i:i + 4])
            return f"qc/prompt12/qc_faults.cpp:{i + 1}", snippet[:550]
    return "SOURCE NOT LOCATED", "Không xác định được điều kiện check"


def main():
    results = {x["name"]: x for x in json.loads((LOGS / "results.json").read_text(encoding="utf-8-sig"))}
    data = {"source_head": __import__("subprocess").check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip(), "suites": {}, "acceptance": [], "traceability": [], "defects": []}
    for suite, job, expected_count in SUITES:
        path = LOGS / f"{job}.log"
        lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
        entries = []
        for line_no, line in enumerate(lines, 1):
            if suite == "Native Test":
                match = re.search(r"(?:test[\\/]\S+):\d+:\s*(test_\w+)\s*\[(PASSED|FAILED)\]", line)
                if not match:
                    continue
                name, result = match.groups()
                passed = result == "PASSED"
            elif suite == "Independent QC":
                match = re.match(r"^(PASS|FAIL) (.+)$", line)
                if not match:
                    continue
                passed, name = match.group(1) == "PASS", match.group(2)
            else:
                match = re.match(r"^(test_\w+) \(.+\) \.\.\. (ok|FAIL|ERROR)$", line)
                if not match:
                    continue
                name, result = match.groups()
                passed = result == "ok"
            source, assertion = qc_source(name) if suite == "Independent QC" else source_for_test(name, suite)
            verified = results.get(job, {}).get("exit_code") == 0 and passed and source != "SOURCE NOT LOCATED"
            entries.append({
                "TC-ID": f"{job.upper()}-{len(entries) + 1:03d}",
                "Title": name,
                "Precondition": f"Source snapshot HEAD {data['source_head'][:12]}; {source}; host test dependencies installed.",
                "Steps": f"Run: {results.get(job, {}).get('command', job)}; inspect {name} assertions at {source}.",
                "Expected Result": assertion,
                "Actual": f"{result if suite not in ('Native Test', 'Independent QC') else ('PASS' if passed else 'FAIL')}; exit={results.get(job, {}).get('exit_code', 'missing')}; artifacts/handover/prompt14/{job}.log:{line_no}",
                "Status": "PASS" if verified else "UNVERIFIED",
            })
        data["suites"][suite] = {"expected": expected_count, "found": len(entries), "rows": entries, "log": f"artifacts/handover/prompt14/{job}.log", "exit": results.get(job, {}).get("exit_code")}
    wb = load_workbook(ROOT / "docs/reference/TestCase_SnapDoor_IoT.xlsx", read_only=True, data_only=False)
    for row in wb.active.iter_rows(min_row=11, max_row=59, max_col=7, values_only=True):
        data["acceptance"].append(dict(zip(["TC-ID", "Title", "Precondition", "Steps", "Expected Result", "Actual", "Status"], row)))
    coverage = (ROOT / "docs/testing/qc/QC_REQUIREMENT_COVERAGE.md").read_text(encoding="utf-8")
    for line in coverage.splitlines():
        if re.match(r"^\| (?:FR|NFR)\d+", line):
            cells = [x.strip() for x in line.strip("|").split("|")]
            data["traceability"].append(cells[:5])
    data["defects"] = [
        ["P09-DEF-01", "Pending ACK Recovery", "Medium", "P2", "RESOLVED", "BUILD/NATIVE/MOCK; SD/FAT thật chưa xác minh"],
        ["P09-DEF-02", "Expired Command Execution", "Medium", "P2", "RESOLVED", "BUILD/NATIVE/MOCK; GPIO/camera/FreeRTOS thật chưa xác minh"],
        ["QC-DOC-01", "Outdated Workspace Path", "Low", "P3", "OPEN một phần", "CLAUDE.md còn D:; AGENTS.md và D-015 xác nhận C:"],
    ]
    OUTPUT.write_text(json.dumps(data, ensure_ascii=False, indent=2), encoding="utf-8")
    for suite, details in data["suites"].items():
        print(f"{suite}: {details['found']}/{details['expected']} extracted, {sum(x['Status']=='PASS' for x in details['rows'])} PASS, exit {details['exit']}")
    print(f"Acceptance: {len(data['acceptance'])}; traceability: {len(data['traceability'])}; output: {OUTPUT}")


if __name__ == "__main__":
    main()
