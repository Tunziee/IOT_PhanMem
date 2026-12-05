"""Verify Prompt 14 source, test records, secrets, manifest and optional ZIP.

Run after extraction: python -I 09_Handover/verify_release.py
Requires openpyxl only for detailed workbook content verification.
"""

import argparse
import csv
import hashlib
import json
import re
import zipfile
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
SUITES = {"Native Test": 122, "Mock Server": 27, "Cloud Adapter": 10,
          "SyncManager": 8, "Remote Control": 9, "Independent QC": 19}


def sha(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def manifest_check(root):
    path = root / "09_Handover/RELEASE_MANIFEST.csv"
    with path.open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    excluded = {"09_Handover/RELEASE_MANIFEST.csv", "09_Handover/SHA256SUMS.txt"}
    actual = {p.relative_to(root).as_posix() for p in root.rglob("*") if p.is_file()} - excluded
    expected = {r["Relative path"] for r in rows}
    assert actual == expected, f"Manifest file set differs: missing={expected-actual}, extra={actual-expected}"
    for row in rows:
        p = root / row["Relative path"]
        assert p.stat().st_size == int(row["File size bytes"]), row["Relative path"] + " size mismatch"
        assert sha(p) == row["SHA-256"], row["Relative path"] + " hash mismatch"
    sums = (root / "09_Handover/SHA256SUMS.txt").read_text(encoding="utf-8").splitlines()
    assert sums == [f'{r["SHA-256"]}  {r["Relative path"]}' for r in rows]
    print(f"MANIFEST PASS {len(rows)} files; two self-referential manifest files excluded")
    return rows


def source_check(root):
    source = root / "01_Source_Code"
    with (root / "09_Handover/SOURCE_SNAPSHOT_MANIFEST.csv").open(encoding="utf-8-sig", newline="") as stream:
        rows = list(csv.DictReader(stream))
    actual = {p.relative_to(source).as_posix() for p in source.rglob("*") if p.is_file()}
    expected = {r["Relative path in 01_Source_Code"] for r in rows}
    assert actual == expected, f"Source snapshot differs: missing={expected-actual}, extra={actual-expected}"
    for row in rows:
        path = source / row["Relative path in 01_Source_Code"]
        assert path.stat().st_size == int(row["File size bytes"])
        assert sha(path) == row["SHA-256"], path
    assert (source / "platformio.ini").is_file()
    assert (source / "include/secrets.example.h").is_file()
    print(f"SOURCE PASS {len(rows)} files; PlatformIO project root present")


def secrets_check(root):
    bad_names = []
    for p in root.rglob("*"):
        if not p.is_file():
            continue
        if any(x in p.parts for x in (".git", ".pio", "__pycache__", "node_modules")):
            bad_names.append(str(p.relative_to(root)))
        if p.name.lower() in {"secrets.h", ".env", "credentials.json", "service-account.json"}:
            bad_names.append(str(p.relative_to(root)))
        if p.suffix.lower() in {".key", ".p12", ".pfx"}:
            bad_names.append(str(p.relative_to(root)))
    assert not bad_names, f"Prohibited files: {bad_names}"
    marker = re.compile(rb"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----|\"private_key\"\s*:\s*\"-----BEGIN")
    pem_block = re.compile(rb"-----BEGIN (?:RSA |EC |OPENSSH )?PRIVATE KEY-----\s*[A-Za-z0-9+/=\r\n]{64,}-----END (?:RSA |EC |OPENSSH )?PRIVATE KEY-----")
    hits = []
    for p in root.rglob("*"):
        if not p.is_file():
            continue
        content = p.read_bytes()
        # TLS library binaries contain the literal PEM parser delimiters as
        # code constants. A credential requires a contiguous PEM payload.
        if (p.suffix.lower() == ".bin" and pem_block.search(content)) or (p.suffix.lower() != ".bin" and marker.search(content)):
            hits.append(str(p.relative_to(root)))
    assert not hits, f"Private key marker: {hits}"
    example = (root / "01_Source_Code/include/secrets.example.h").read_text(encoding="utf-8")
    assert '"YOUR_WIFI_SSID"' in example and '"YOUR_WIFI_PASSWORD"' in example
    print("SECRET SCAN PASS prohibited filenames/private-key payloads absent; binary TLS parser markers ignored; example values are placeholders")


def workbook_check(root):
    from openpyxl import load_workbook
    original = root / "01_Source_Code/docs/reference/TestCase_SnapDoor_IoT.xlsx"
    copy = root / "05_Test_Cases/TestCase_SnapDoor_IoT.xlsx"
    assert sha(original) == sha(copy) == "8C41E154B902788993CE3ADA8045F5BA2B8DCCCDF310E0A682C99691EEF21B96"
    source_rows = list(load_workbook(original, read_only=True, data_only=False).active.iter_rows(min_row=11, max_row=59, max_col=7, values_only=True))
    book_path = root / "05_Test_Cases/SnapDoor_IoT_Software_Test_Results.xlsx"
    wb = load_workbook(book_path, read_only=True, data_only=False)
    assert wb.sheetnames == ["Summary", *SUITES, "Acceptance Test", "Traceability", "Defect Summary"]
    total = 0
    for name, expected in SUITES.items():
        rows = list(wb[name].values)[1:]
        assert len(rows) == expected, (name, len(rows))
        assert all(r[6] == "PASS" and "artifacts/handover/prompt14/" in r[5] and "assert" in r[3] for r in rows), name
        total += len(rows)
    assert total == 195
    acceptance = list(wb["Acceptance Test"].values)[1:]
    assert len(acceptance) == 49
    for a, b in zip(acceptance, source_rows):
        assert tuple(a[:5]) == tuple(b[:5]) and a[6] == "NOT RUN" and not a[5]
    assert len(list(wb["Defect Summary"].values)[1:]) == 3
    assert [r[4] for r in list(wb["Defect Summary"].values)[1:]] == ["RESOLVED", "RESOLVED", "OPEN một phần"]
    summary = load_workbook(book_path, read_only=True, data_only=True)["Summary"]
    assert tuple(summary["B9"].value for _ in range(1)) == (195,)
    assert summary["C9"].value == 195 and summary["D9"].value == 0 and summary["E9"].value == 0
    assert summary["B10"].value == 49 and summary["C10"].value == 0
    bug = load_workbook(root / "06_QC_Bug_Report/SnapDoor_IoT_Bug_Report.xlsx", read_only=True)
    assert bug.active["A2"].value == "Defect ID"
    assert [bug.active[f"A{x}"].value for x in (3, 4, 5)] == ["P09-DEF-01", "P09-DEF-02", "QC-DOC-01"]
    assert [bug.active[f"E{x}"].value for x in (3, 4, 5)] == ["RESOLVED", "RESOLVED", "OPEN"]
    print("WORKBOOK PASS 195 software tests, 49 original acceptance rows NOT RUN, 3 defect rows")


def evidence_check(root):
    logs = root / "08_Test_Evidence/artifacts/handover/prompt14"
    results = {x["name"]: x for x in json.loads((logs / "results.json").read_text(encoding="utf-8-sig"))}
    required = ("build_esp32cam", "build_hw_test", "profile_isolation", "native_all", "mock_server",
                "cloud_adapter", "sync_integration", "remote_integration", "qc_compile", "qc_faults")
    assert all(results[x]["exit_code"] == 0 for x in required)
    assert results["handover_verify_old_snapshot"]["exit_code"] == 1  # historical snapshot, P13 changes
    info = (root / "02_Firmware/FIRMWARE_INFO.md").read_text(encoding="utf-8")
    for name in ("snapdoor_production.bin", "snapdoor_hardware_test.bin"):
        p = root / "02_Firmware" / name
        assert p.stat().st_size > 1_000_000 and sha(p) in info
    prod = (root / "02_Firmware/snapdoor_production.bin").read_bytes()
    hw = (root / "02_Firmware/snapdoor_hardware_test.bin").read_bytes()
    for marker in (b"DIAG_PROFILE_READY", b"DIAG_CAMERA_CAPTURE", b"DIAG_CAMERA_SD"):
        assert marker not in prod and marker in hw
    assert "BUZZER_LEVEL_VERIFIED     = false" in (root / "01_Source_Code/include/config.h").read_text(encoding="utf-8")
    print("EVIDENCE PASS build/regression exits, binary hashes, profile isolation and GPIO12 lock")


def verify(root):
    manifest_check(root)
    source_check(root)
    secrets_check(root)
    workbook_check(root)
    evidence_check(root)


def verify_zip(path, root, extract_to):
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None, "ZIP CRC failure"
        expected = {f"{root.name}/{p.relative_to(root).as_posix()}" for p in root.rglob("*") if p.is_file()}
        actual = set(z.namelist())
        assert actual == expected, f"ZIP member mismatch: missing={expected-actual}, extra={actual-expected}"
        if extract_to:
            assert not extract_to.exists(), "Extraction target already exists"
            for name in actual:
                safe = (extract_to / name).resolve()
                assert safe.is_relative_to(extract_to.resolve()), "ZIP path escapes extraction target"
            z.extractall(extract_to)
            verify(extract_to / root.name)
    print(f"ZIP PASS CRC, {len(actual)} members, extracted_hashes={'PASS' if extract_to else 'NOT RUN'}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--root", type=Path, default=ROOT)
    parser.add_argument("--zip", type=Path)
    parser.add_argument("--extract-to", type=Path)
    args = parser.parse_args()
    verify(args.root)
    if args.zip:
        verify_zip(args.zip, args.root, args.extract_to)
