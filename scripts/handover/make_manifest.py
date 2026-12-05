"""Create a Prompt 13 source integrity manifest without changing the QC snapshot."""

import csv
import hashlib
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
OUTPUT = ROOT / "artifacts/handover/prompt13"


def digest(path: Path) -> str:
    return hashlib.sha256(path.read_bytes()).hexdigest().upper()


def main() -> None:
    with (OUTPUT / "before.csv").open(newline="", encoding="utf-8-sig") as stream:
        before = {row["Path"].replace("\\", "/"): row["SHA256"].upper()
                  for row in csv.DictReader(stream)}
    paths = set(before)
    paths.update(path.relative_to(ROOT).as_posix()
                 for folder in (ROOT / "docs/handover", ROOT / "scripts/handover")
                 for path in folder.rglob("*") if path.is_file() and path.suffix in {".md", ".ps1", ".py"})
    paths.update(("README.md", "docs/DECISIONS.md", "docs/HARDWARE_VERIFICATION_CHECKLIST.md",
                  "docs/IMPLEMENTATION_STATUS.md", "docs/testing/qc/QC_DEFECT_LIST.md",
                  "docs/reports/PROMPT13_SOFTWARE_HANDOVER_PREPARATION.md"))
    after_rows = []
    change_rows = []
    for name in sorted(paths):
        path = ROOT / name
        current = digest(path) if path.is_file() else ""
        previous = before.get(name, "")
        after_rows.append((name, current))
        if previous != current:
            status = "NEW_OR_NOT_IN_BEFORE_SNAPSHOT" if not previous else "CHANGED_OR_REMOVED"
            change_rows.append((name, previous, current, status))
    for filename, header, rows in (
        ("after.csv", ("Path", "SHA256"), after_rows),
        ("change_manifest.csv", ("Path", "BeforeSHA256", "AfterSHA256", "Status"), change_rows),
    ):
        with (OUTPUT / filename).open("w", newline="", encoding="utf-8") as stream:
            writer = csv.writer(stream)
            writer.writerow(header)
            writer.writerows(rows)
    print(f"Manifest: {len(after_rows)} files, {len(change_rows)} changed/new versus supplied before snapshot")
    for original in ("CLAUDE.md", "docs/reference/TestCase_SnapDoor_IoT.xlsx"):
        assert before[original] == digest(ROOT / original), f"Original changed: {original}"
        print(f"Original unchanged: {original} {before[original]}")


if __name__ == "__main__":
    main()
