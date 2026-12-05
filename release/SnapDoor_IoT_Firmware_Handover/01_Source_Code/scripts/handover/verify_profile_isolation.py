"""Build artifact check: hardware diagnostics must be absent from production."""

from pathlib import Path
import re


ROOT = Path(__file__).resolve().parents[2]
RELEASE = ROOT / ".pio/build/esp32cam/firmware.bin"
HARDWARE_TEST = ROOT / ".pio/build/esp32cam_hw_test/firmware.bin"
MARKERS = (b"DIAG_PROFILE_READY", b"DIAG_CAMERA_CAPTURE", b"DIAG_CAMERA_SD")


def main() -> None:
    release = RELEASE.read_bytes()
    hardware_test = HARDWARE_TEST.read_bytes()
    for marker in MARKERS:
        assert marker not in release, f"production binary contains {marker!r}"
        assert marker in hardware_test, f"hardware test binary lacks {marker!r}"

    config = (ROOT / "include/config.h").read_text(encoding="utf-8")
    assert re.search(r"BUZZER_LEVEL_VERIFIED\s*=\s*false\s*;", config)
    ini = (ROOT / "platformio.ini").read_text(encoding="utf-8")
    release_ini = ini.split("[env:esp32cam]", 1)[1].split("[env:esp32cam_hw_test]", 1)[0]
    hardware_ini = ini.split("[env:esp32cam_hw_test]", 1)[1].split("[env:native]", 1)[0]
    assert "SNAPDOOR_HW_TEST_PROFILE" not in release_ini
    assert "-DSNAPDOOR_HW_TEST_PROFILE" in hardware_ini
    print("PROFILE_ISOLATION PASS: diagnostics absent from production binary; hardware profile contains diagnostics; buzzer lock preserved")


if __name__ == "__main__":
    main()
