"""Prepare/finalize the Prompt 14 integration handover without touching originals."""

import argparse
import csv
import hashlib
import json
import re
import shutil
import subprocess
import zipfile
from datetime import datetime
from pathlib import Path
from zoneinfo import ZoneInfo


ROOT = Path(__file__).resolve().parents[2]
RELEASE = ROOT / "release/SnapDoor_IoT_Firmware_Handover"
ZIP = RELEASE.with_suffix(".zip")
SOURCE = RELEASE / "01_Source_Code"
EVIDENCE = ROOT / "artifacts/handover/prompt14"
SKIP_DIRS = {".git", ".pio", "__pycache__", "node_modules", ".vscode-test"}
SKIP_SUFFIXES = {".pyc", ".exe", ".obj", ".o", ".pdb", ".inspect.ndjson"}
COPY_ROOT = ("src", "include", "test", "tools", "scripts", "qc", "docs", "artifacts", "lib", ".vscode")
ROOT_FILES = ("platformio.ini", "README.md", "AGENTS.md", "CLAUDE.md", ".gitignore", ".gitattributes")


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            h.update(chunk)
    return h.hexdigest().upper()


def copy_tree(source, target, evidence_only=False):
    target.mkdir(parents=True, exist_ok=True)
    for path in sorted(source.rglob("*")):
        if not path.is_file() or any(part in SKIP_DIRS for part in path.relative_to(source).parts):
            continue
        if path.name.lower() in {"secrets.h", ".env", "credentials.json"}:
            continue
        if any(path.name.endswith(suffix) for suffix in SKIP_SUFFIXES):
            continue
        if evidence_only and path.suffix.lower() not in {".log", ".json", ".csv", ".md", ".txt"}:
            continue
        if evidence_only and path.name == "test_dataset.json":
            continue
        dest = target / path.relative_to(source)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, dest)


def copy_document(source_relative, folder, name=None):
    original = ROOT / source_relative
    if not original.is_file():
        raise FileNotFoundError(original)
    dest = RELEASE / folder / (name or original.name)
    dest.parent.mkdir(parents=True, exist_ok=True)
    if original.suffix.lower() != ".md":
        shutil.copy2(original, dest)
    else:
        text = original.read_text(encoding="utf-8")
        # Canonical copies remain in 01_Source_Code. Repoint relative Markdown
        # links in convenience copies so they work after extraction.
        def redirect(match):
            label, href = match.groups()
            if href.startswith(("http:", "https:", "#", "mailto:")):
                return match.group(0)
            path_part, sep, anchor = href.partition("#")
            resolved = (original.parent / path_part).resolve()
            if not resolved.is_relative_to(ROOT):
                return match.group(0)
            new = "../01_Source_Code/" + resolved.relative_to(ROOT).as_posix()
            return f"[{label}]({new}{sep}{anchor})"
        dest.write_text(re.sub(r"\[([^\]]+)\]\(([^)]+)\)", redirect, text), encoding="utf-8")


def source_manifest():
    rows = []
    for path in sorted(SOURCE.rglob("*")):
        if path.is_file():
            rows.append((path.relative_to(SOURCE).as_posix(), path.stat().st_size, digest(path)))
    output = RELEASE / "09_Handover/SOURCE_SNAPSHOT_MANIFEST.csv"
    with output.open("w", newline="", encoding="utf-8-sig") as stream:
        writer = csv.writer(stream)
        writer.writerow(("Relative path in 01_Source_Code", "File size bytes", "SHA-256"))
        writer.writerows(rows)
    return rows


def prepare():
    if ZIP.exists() or (RELEASE.exists() and (RELEASE / "START_HERE.md").exists()):
        raise FileExistsError("Completed release target already exists; preserve it and choose a new target before rebuilding")
    RELEASE.mkdir(parents=True, exist_ok=True)
    for name in COPY_ROOT:
        source = ROOT / name
        if source.exists():
            copy_tree(source, SOURCE / name, evidence_only=name == "artifacts")
    for name in ROOT_FILES:
        shutil.copy2(ROOT / name, SOURCE / name)
    for name in ("esp32cam", "esp32cam_hw_test"):
        build = ROOT / ".pio/build" / name
        (RELEASE / "02_Firmware").mkdir(parents=True, exist_ok=True)
        for component in ("firmware.bin", "bootloader.bin", "partitions.bin"):
            if not (build / component).is_file():
                raise FileNotFoundError(build / component)
            target_name = ("snapdoor_production.bin" if name == "esp32cam" else "snapdoor_hardware_test.bin") if component == "firmware.bin" else f"{name}_{component}"
            shutil.copy2(build / component, RELEASE / "02_Firmware" / target_name)
    groups = {
        "03_Hardware_Guide": ["docs/handover/HARDWARE_FLASHING_GUIDE.md", "docs/handover/HARDWARE_TEST_GUIDE.md", "docs/handover/WIFI_CONFIGURATION_GUIDE.md", "docs/HARDWARE_VERIFICATION_CHECKLIST.md", "docs/testing/PROMPT09_HW_E2E_CHECKLIST.md", "docs/reference/Pics/1.jpg", "docs/reference/Pics/2.jpg", "docs/reference/Pics/3.jpg"],
        "04_Cloud_App_Guide": ["docs/API_CONTRACT.md", "docs/CLOUD_INTEGRATION_REQUEST.md", "docs/handover/CLOUD_APP_INTEGRATION_GUIDE.md", "docs/handover/KNOWN_LIMITATIONS_AND_DECISIONS.md", "docs/reports/PROMPT06_REPORT.md"],
        "05_Test_Cases": ["docs/reference/TestCase_SnapDoor_IoT.xlsx", "docs/testing/qc/final/SnapDoor_IoT_Software_Test_Results.xlsx", "docs/testing/qc/QC_49_TC_RESULTS.md", "docs/testing/qc/QC_REQUIREMENT_COVERAGE.md", "docs/testing/PROMPT09_HW_E2E_CHECKLIST.md"],
        "06_QC_Bug_Report": ["docs/testing/qc/final/SnapDoor_IoT_Bug_Report.xlsx", "docs/testing/qc/final/QC_BUG_REPORT_DETAILS.md", "docs/testing/qc/final/QC_DEFECT_SUMMARY.md", "docs/testing/qc/final/QC_RETEST_SUMMARY.md", "docs/reports/PROMPT12_INDEPENDENT_QC_REPORT.md", "docs/testing/qc/final/QC_REMAINING_RISKS.md", "docs/testing/qc/final/QC_INTEGRATION_BLOCKERS.md", "docs/testing/qc/final/PROMPT14_BUG_REPORT_UPDATE.md"],
        "07_Technical_Documents": ["docs/reference/SnapDoor_IoT_Thiet_Ke_Phan_Mem.docx", "docs/reference/iot.pptx", "docs/requirements/REQUIREMENTS.md", "docs/architecture/ARCHITECTURE.md", "docs/DECISIONS.md", "docs/RISK_REGISTER.md", "docs/REQUIREMENTS_TRACEABILITY.md", "docs/requirements/SOURCE_CONFLICTS.md"],
        "09_Handover": ["docs/handover/BUILD_AND_TEST_GUIDE.md", "docs/handover/HANDOVER_CHECKLIST.md", "docs/handover/KNOWN_LIMITATIONS_AND_DECISIONS.md", "docs/reports/PROMPT13_SOFTWARE_HANDOVER_PREPARATION.md"],
    }
    for folder, files in groups.items():
        for item in files:
            copy_document(item, folder)
    copy_tree(ROOT / "artifacts", RELEASE / "08_Test_Evidence/artifacts", evidence_only=True)
    head = subprocess.check_output(["git", "rev-parse", "HEAD"], cwd=ROOT, text=True).strip()
    now = datetime.now(ZoneInfo("Asia/Ho_Chi_Minh")).strftime("%Y-%m-%d %H:%M:%S %Z")
    original = ROOT / "docs/reference/TestCase_SnapDoor_IoT.xlsx"
    copied = RELEASE / "05_Test_Cases/TestCase_SnapDoor_IoT.xlsx"
    assert digest(original) == digest(copied)
    assert digest(ROOT / "CLAUDE.md") == digest(SOURCE / "CLAUDE.md")
    rows = source_manifest()
    source_hash = digest(RELEASE / "09_Handover/SOURCE_SNAPSHOT_MANIFEST.csv")
    bins = []
    for name, log, env in (("snapdoor_production.bin", "build_esp32cam.log", "esp32cam"), ("snapdoor_hardware_test.bin", "build_hw_test.log", "esp32cam_hw_test")):
        path = RELEASE / "02_Firmware" / name
        body = (EVIDENCE / log).read_text(encoding="utf-8", errors="replace")
        ram = re.search(r"RAM:.*used (\d+) bytes", body)
        flash = re.search(r"Flash:.*used (\d+) bytes", body)
        if not all((ram, flash, "[SUCCESS]" in body)):
            raise ValueError(f"Build evidence missing for {env}")
        bins.append((name, env, path.stat().st_size, digest(path), int(ram.group(1)), int(flash.group(1))))
    info = ["# Firmware build information", "", f"Ngày tạo gói: {now}", f"Git HEAD: `{head}`; working tree có thay đổi chưa commit. Source snapshot: `09_Handover/SOURCE_SNAPSHOT_MANIFEST.csv` SHA-256 `{source_hash}` ({len(rows)} files).", "", "Board: AI-Thinker ESP32-CAM (OV2640), Arduino; PlatformIO `platformio/espressif32 @ 7.1.3`; ArduinoJson 7.4.3; xtensa-esp32 toolchain theo package PlatformIO đã cài. Build log ở `08_Test_Evidence/artifacts/handover/prompt14/`.", "", "| Binary | Environment | Size B | SHA-256 | RAM B | Flash B |", "|---|---|---:|---|---:|---:|"]
    for row in bins:
        info.append(f"| {row[0]} | {row[1]} | {row[2]} | `{row[3]}` | {row[4]} | {row[5]} |")
    info += ["", "Hai profile build từ cùng source snapshot. `snapdoor_production.bin` chưa provisioned, chưa nghiệm thu; Cloud production fail closed. `snapdoor_hardware_test.bin` có DIAG, GPIO12 bị khóa (`BUZZER_LEVEL_VERIFIED=false`). Chưa nạp hoặc chạy board.", "", "Có bootloader và partitions.bin từ build tương ứng để lưu vết. **Ưu tiên nạp từ 01_Source_Code bằng PlatformIO** theo hướng dẫn. Không nạp application bin riêng ở địa chỉ suy đoán; cần xác minh flash layout thực tế bằng công cụ/manifest PlatformIO của môi trường nạp.", ""]
    (RELEASE / "02_Firmware/FIRMWARE_INFO.md").write_text("\n".join(info), encoding="utf-8")
    start = f"""# SnapDoor IoT — Bắt đầu bàn giao firmware tích hợp\n\nGói ngày {now}; HEAD `{head[:12]}` cộng working tree theo source manifest. Đây là **firmware phục vụ tích hợp**, chưa phải Production Release. 195 bài host PASS theo log Prompt 14; 49 TC nghiệm thu **NOT RUN**.\n\n1. Giải nén toàn bộ ZIP, giữ nguyên cấu trúc thư mục.\n2. Mở `01_Source_Code` bằng VS Code, cài PlatformIO IDE và đọc `01_Source_Code/README.md`.\n3. Nhóm phần cứng đọc `03_Hardware_Guide/HARDWARE_FLASHING_GUIDE.md`, checklist, xác minh nguồn/GPIO12/13/SD/camera trước khi nạp.\n4. Build `pio run -e esp32cam_hw_test`; nhóm HW có thể nạp profile này theo hướng dẫn sau khi kiểm tra phần cứng. Không dùng binary production chưa provisioned để nghiệm thu Cloud.\n5. Mở Serial Monitor 115200; xem `DIAG HELP`, `DIAG STATUS`; chạy SD/CAMERA/CAM_SD chỉ khi điều kiện và người vận hành cho phép. `DIAG BUZZER_TIMER` không kích GPIO12; `DIAG BUZZER` khóa trong bản bàn giao. Lưu log và kết quả.\n6. Nhóm Cloud & App đọc `04_Cloud_App_Guide/`; API **DRAFT**, 28 mục còn chờ thống nhất, chưa có caller production `NetworkRuntime::configureCloud()`.\n7. Nhóm QC dùng `05_Test_Cases/TestCase_SnapDoor_IoT.xlsx` cho 49 TC nghiệm thu sau khi có HW/Cloud/App; đừng cộng với 195 bài host.\n\n| Tìm gì | Vị trí |\n|---|---|\n| Source/build | `01_Source_Code/`, `02_Firmware/FIRMWARE_INFO.md` |\n| Hướng dẫn HW | `03_Hardware_Guide/` |\n| API và tích hợp | `04_Cloud_App_Guide/` |\n| Kết quả 195 bài | `05_Test_Cases/SnapDoor_IoT_Software_Test_Results.xlsx` |\n| 49 TC gốc | `05_Test_Cases/TestCase_SnapDoor_IoT.xlsx` |\n| Bug Report | `06_QC_Bug_Report/SnapDoor_IoT_Bug_Report.xlsx` |\n| Log/bằng chứng | `08_Test_Evidence/` |\n| Giới hạn, hash, biên bản | `09_Handover/` |\n\nHai product defect `RESOLVED` ở mức BUILD/NATIVE/MOCK, QC-DOC-01 `OPEN` một phần. GPIO12 khóa, Cloud/App thật và DIAG trên board chưa xác minh. Xem `09_Handover/KNOWN_LIMITATIONS_AND_DECISIONS.md`.\n"""
    (RELEASE / "START_HERE.md").write_text(start, encoding="utf-8")
    record = f"""# Biên bản bàn giao phần mềm SnapDoor IoT\n\n- Phiên bản: Prompt 14 Integration Firmware Handover, {now}; HEAD `{head}` cộng working tree theo source manifest.\n- Sản phẩm: source PlatformIO, hai firmware bin cùng bootloader/partition từ build, hướng dẫn HW/Cloud/App, 49 TC gốc, workbook 195 bài, Bug Report, log, manifest/hash.\n- Kiểm thử phần mềm: 122 Native + 27 Mock Server + 10 Cloud Adapter + 8 SyncManager + 9 Remote Control + 19 Independent QC = 195/195 PASS trên máy phát triển. DIAG mới chưa QC độc lập trên board.\n- Defect: P09-DEF-01 và P09-DEF-02 Medium/P2/RESOLVED (BUILD/NATIVE/MOCK), chưa CLOSED; QC-DOC-01 Low/P3/OPEN một phần.\n- Chức năng: sensor/debounce/FSM, cấu hình Arm/Disarm, camera/SD, queue/worker, Wi-Fi/NTP/TLS, adapters, failover Firebase → Supabase → microSD, Pending sync, remote config/command/heartbeat, DIAG riêng HW profile.\n- Đang khóa/chưa tích hợp: GPIO12 khi chưa xác minh; Cloud production caller/provisioning; Durable Outbox; chính sách OPEN/PROVISIONAL. Firmware production chưa nghiệm thu.\n- Nhóm phần mềm: duy trì source, giải thích log/contract, điều tra lỗi có bằng chứng, hồi quy sau thay đổi.\n- Nhóm phần cứng: xác minh nguồn, pinout, strap GPIO12/13, camera/PSRAM/SD/UPS; nạp HW profile và ghi log DIAG; không tự đổi GPIO.\n- Nhóm Cloud & App: trả lời 28 mục Cloud request, xác nhận identity, ingress độc lập, CA/token/ACK/dedup/FCM/private image; triển khai backend và DoorGuard.\n- Nhóm QC: thực hiện 49 TC khi đủ môi trường, lưu Actual/log/ảnh/đo; retest defect trên board/Cloud/App và chỉ CLOSED theo bằng chứng.\n- Gửi lỗi về nhóm phần mềm kèm phiên bản/hash, môi trường, bước tái hiện, Expected/Actual, log thô, ảnh và thông tin nguồn/đấu nối khi liên quan.\n- Chưa xác minh: board/linh kiện, tải nguồn, GPIO12, Cloud/App thật, 49 TC; staging build cùng máy không phải kiểm tra máy thứ hai.\n\nNgười bàn giao: ____________________  Ngày: __________  Chữ ký: __________\n\nNgười tiếp nhận: ____________________  Nhóm: __________  Ngày: __________  Chữ ký: __________\n"""
    (RELEASE / "09_Handover/SOFTWARE_HANDOVER_RECORD.md").write_text(record, encoding="utf-8")
    print(f"PREPARED {RELEASE} source_files={len(rows)} source_manifest_sha256={source_hash} original_TC_sha256={digest(original)}")


def role(path):
    top = path.parts[0]
    return {
        "01_Source_Code": "PlatformIO source and dependencies", "02_Firmware": "Build output and flash companions",
        "03_Hardware_Guide": "Hardware team guide", "04_Cloud_App_Guide": "Cloud and App contract",
        "05_Test_Cases": "Software and acceptance test workbooks", "06_QC_Bug_Report": "Defect and QC record",
        "07_Technical_Documents": "Technical baseline", "08_Test_Evidence": "Build, regression and QC evidence",
        "09_Handover": "Integrity and handover record",
    }.get(top, "Entry guide")


def finalize():
    if not SOURCE.is_dir() or ZIP.exists():
        raise FileNotFoundError("Prepared release is missing or ZIP already exists")
    excluded = {"09_Handover/RELEASE_MANIFEST.csv", "09_Handover/SHA256SUMS.txt"}
    rows = []
    for path in sorted(RELEASE.rglob("*")):
        if path.is_file():
            rel = path.relative_to(RELEASE).as_posix()
            if rel not in excluded:
                rows.append((rel, path.stat().st_size, digest(path), path.suffix.lower() or "(none)", role(Path(rel))))
    with (RELEASE / "09_Handover/RELEASE_MANIFEST.csv").open("w", newline="", encoding="utf-8-sig") as stream:
        writer = csv.writer(stream)
        writer.writerow(("Relative path", "File size bytes", "SHA-256", "File type", "Role"))
        writer.writerows(rows)
    (RELEASE / "09_Handover/SHA256SUMS.txt").write_text("".join(f"{r[2]}  {r[0]}\n" for r in rows), encoding="utf-8")
    with zipfile.ZipFile(ZIP, "w", compression=zipfile.ZIP_DEFLATED, compresslevel=6) as z:
        for path in sorted(RELEASE.rglob("*")):
            if path.is_file():
                z.write(path, arcname=(Path(RELEASE.name) / path.relative_to(RELEASE)).as_posix())
    print(f"FINALIZED files={len(rows)} zip_bytes={ZIP.stat().st_size} zip_sha256={digest(ZIP)}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("mode", choices=("prepare", "finalize"))
    args = parser.parse_args()
    {"prepare": prepare, "finalize": finalize}[args.mode]()
