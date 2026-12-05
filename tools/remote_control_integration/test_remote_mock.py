"""Host control-plane modules against the localhost Mock Cloud; no hardware claims."""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from datetime import timedelta
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/mock_cloud"))
from server import MockCloud, iso, utcnow  # noqa: E402


class RemoteMockIntegration(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        compiler = os.environ.get("SNAPDOOR_CXX") or shutil.which("g++")
        if not compiler:
            raise RuntimeError("Set SNAPDOOR_CXX to a host g++ compiler")
        cls.compiler = Path(compiler).resolve()
        cls.build_dir = tempfile.TemporaryDirectory(prefix="snapdoor-remote-")
        cls.client = Path(cls.build_dir.name) / "remote_client.exe"
        sources = [
            ROOT / "tools/remote_control_integration/remote_client.cpp",
            ROOT / "src/services/RemoteControl.cpp",
            ROOT / "src/services/ConfigManager.cpp",
            ROOT / "src/network/HttpsTransport.cpp",
            ROOT / "src/network/NetworkPolicy.cpp",
        ]
        subprocess.run([
            str(cls.compiler), "-std=gnu++17", "-I" + str(ROOT / "include"),
            "-I" + str(ROOT / "src"),
            "-I" + str(ROOT / ".pio/libdeps/native/ArduinoJson/src"),
            *map(str, sources), "-lws2_32", "-o", str(cls.client),
        ], check=True, cwd=ROOT)

    @classmethod
    def tearDownClass(cls):
        cls.build_dir.cleanup()

    def setUp(self):
        self.cloud = MockCloud(0, 0)
        self.cloud.start()

    def tearDown(self):
        self.cloud.stop()

    def run_client(self, mode, trusted=None):
        env = os.environ.copy()
        env["PATH"] = str(self.compiler.parent) + os.pathsep + env.get("PATH", "")
        now = trusted or utcnow().replace(microsecond=0).isoformat().replace("+00:00", "Z")
        proc = subprocess.run([
            str(self.client), str(self.cloud.port("firebase")), mode, now
        ], capture_output=True, text=True, check=True, timeout=40, env=env)
        self.assertEqual("", proc.stderr, proc.stderr)
        return [int(part) for part in proc.stdout.strip().split(",")]

    def fault(self, name, endpoint, remaining=1):
        state = self.cloud.states["firebase"]
        with state.lock:
            state.set_fault({"fault": name, "endpoints": [endpoint],
                             "remaining": remaining, "delay_s": 0})

    def command(self, command_id="CMD-1", command_type="TEST_BUZZER"):
        now = utcnow()
        state = self.cloud.states["firebase"]
        with state.lock:
            state.commands[command_id] = {
                "command_id": command_id, "device_id": "SD001",
                "type": command_type,
                "issued_at": iso(now - timedelta(seconds=5)),
                "expires_at": iso(now + timedelta(seconds=55)),
            }
        return now.replace(microsecond=0).isoformat().replace("+00:00", "Z")

    def state(self):
        state = self.cloud.states["firebase"]
        with state.lock:
            return state.snapshot()

    def test_remote_config_applies_only_after_valid_payload(self):
        self.assertEqual([25, 0, 1, 1], self.run_client("config"))
        self.fault("invalid_config", "config")
        row = self.run_client("config")
        self.assertEqual([25, 2, 0, 0], row)

    def test_offline_config_makes_no_request(self):
        row = self.run_client("offline")
        self.assertEqual(0, row[2])
        self.assertEqual(0, self.state()["request_count"])

    def test_heartbeat_reports_applied_snapshot(self):
        self.assertEqual([0, 200], self.run_client("heartbeat"))
        heartbeat = self.state()["last_heartbeat"]
        self.assertEqual(7, heartbeat["config_version_applied"])
        self.assertEqual(2, heartbeat["pending_count"])
        self.assertEqual("OPEN", heartbeat["door_status"])
        self.assertIsNone(heartbeat["health"]["camera"])

    def test_heartbeat_http_429_is_not_ack(self):
        self.fault("http_429", "heartbeat")
        row = self.run_client("heartbeat")
        self.assertEqual(429, row[1])
        self.assertNotEqual(0, row[0])
        self.assertEqual(0, self.state()["heartbeat_count"])

    def test_command_executes_once_then_acks(self):
        trusted = self.command()
        row = self.run_client("command", trusted)
        self.assertEqual([25, 1, 0, 1], row)
        self.assertEqual("EXECUTED", self.state()["acks"]["CMD-1"]["status"])

    def test_duplicate_command_in_one_poll_executes_once(self):
        trusted = self.command()
        self.fault("duplicate_command", "commands")
        row = self.run_client("command", trusted)
        self.assertEqual([25, 1, 1, 1], row)

    def test_lost_ack_retries_without_reexecution(self):
        trusted = self.command()
        self.fault("lost_ack", "ack")
        row = self.run_client("ack_retry", trusted)
        self.assertEqual([25, 1, 0, 1], row)
        self.assertEqual("EXECUTED", self.state()["acks"]["CMD-1"]["status"])

    def test_unauthorized_command_is_not_executed(self):
        self.command()
        self.fault("http_401", "commands")
        row = self.run_client("command")
        self.assertEqual(0, row[1])
        self.assertFalse(self.state()["acks"])

    def test_unsupported_type_is_rejected_without_execution(self):
        trusted = self.command(command_type="SHELL")
        row = self.run_client("command", trusted)
        self.assertEqual([25, 0, 0, 1], row)
        self.assertEqual("REJECTED", self.state()["acks"]["CMD-1"]["status"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
