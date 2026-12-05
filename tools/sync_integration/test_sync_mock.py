"""End-to-end Native SyncManager + adapters + PendingStore against MockCloud."""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools/mock_cloud"))
from server import MockCloud  # noqa: E402

EVENT_ID = "SD001-00000000-0000-4000-8000-000000000001"


class SyncMockIntegration(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        compiler = os.environ.get("SNAPDOOR_CXX") or shutil.which("g++")
        if not compiler:
            raise RuntimeError("Set SNAPDOOR_CXX to a host g++ compiler")
        cls.compiler = Path(compiler).resolve()
        cls.build_dir = tempfile.TemporaryDirectory(prefix="snapdoor-sync-")
        cls.client = Path(cls.build_dir.name) / "sync_client.exe"
        sources = [
            ROOT / "tools/sync_integration/sync_client.cpp",
            ROOT / "src/services/SyncManager.cpp",
            ROOT / "src/storage/PendingCodec.cpp",
            ROOT / "src/storage/PendingStore.cpp",
            ROOT / "src/cloud/CloudAdapter.cpp",
            ROOT / "src/network/HttpsTransport.cpp",
            ROOT / "src/network/NetworkPolicy.cpp",
            ROOT / "src/hardware/CameraFrame.cpp",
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

    def fault(self, provider, name, endpoint="event_image", remaining=None):
        with self.cloud.states[provider].lock:
            self.cloud.states[provider].set_fault({
                "fault": name, "endpoints": [endpoint], "remaining": remaining, "delay_s": 0,
            })

    def state(self, provider):
        with self.cloud.states[provider].lock:
            return self.cloud.states[provider].snapshot()

    def run_client(self, mode="full"):
        env = os.environ.copy()
        env["PATH"] = str(self.compiler.parent) + os.pathsep + env.get("PATH", "")
        proc = subprocess.run([
            str(self.client), str(self.cloud.port("firebase")),
            str(self.cloud.port("supabase")), mode,
        ], capture_output=True, text=True, check=True, timeout=35, env=env)
        self.assertFalse(proc.stderr, proc.stderr)
        return [[int(v) for v in line.split(",")] for line in proc.stdout.splitlines()]

    def test_firebase_success_stops_chain(self):
        rows = self.run_client()
        self.assertEqual((rows[0][0], rows[0][2], rows[0][3:5]), (0, 1, [1, 0]))
        self.assertIn(EVENT_ID, self.state("firebase")["events"])
        self.assertEqual(self.state("supabase")["request_count"], 0)

    def test_firebase_503_supabase_success(self):
        self.fault("firebase", "http_503")
        rows = self.run_client()
        self.assertEqual((rows[0][0], rows[0][2], rows[0][3:5]), (0, 2, [1, 1]))
        self.assertIn(EVENT_ID, self.state("supabase")["events"])

    def test_both_clouds_fail_pending_ready(self):
        self.fault("firebase", "http_503")
        self.fault("supabase", "http_503")
        row = self.run_client()[0]
        self.assertEqual((row[0], row[6], row[7]), (1, 1, 0))
        self.assertFalse(self.state("firebase")["events"])
        self.assertFalse(self.state("supabase")["events"])

    def test_offline_skips_cloud_and_saves_pending(self):
        row = self.run_client("offline")[0]
        self.assertEqual((row[0], row[3:5], row[6]), (1, [0, 0], 1))
        self.assertEqual(self.state("firebase")["request_count"], 0)
        self.assertEqual(self.state("supabase")["request_count"], 0)

    def test_partial_firebase_then_supabase(self):
        self.fault("firebase", "http_503", endpoint="event_meta")
        row = self.run_client()[0]
        self.assertEqual((row[0], row[2], row[8]), (0, 2, 1))
        self.assertIn(EVENT_ID, self.state("firebase")["images"])
        self.assertNotIn(EVENT_ID, self.state("firebase")["events"])
        self.assertIn(EVENT_ID, self.state("supabase")["events"])

    def test_pending_replay_after_transient_fault(self):
        self.fault("firebase", "http_503", remaining=1)
        self.fault("supabase", "http_503", remaining=1)
        rows = self.run_client("replay")
        self.assertEqual([r[0] for r in rows], [1, 0])
        self.assertEqual((rows[1][6], rows[1][7]), (1, 1))
        self.assertIn(EVENT_ID, self.state("firebase")["events"])
        self.assertEqual(self.state("supabase")["request_count"], 1)

    def test_invalid_json_ack_falls_back(self):
        self.fault("firebase", "invalid_json")
        row = self.run_client()[0]
        self.assertEqual((row[0], row[2], row[3:5]), (0, 2, [1, 1]))
        self.assertIn(EVENT_ID, self.state("supabase")["events"])

    def test_lost_firebase_ack_can_exist_on_both_providers(self):
        self.fault("firebase", "lost_ack", endpoint="event_meta", remaining=1)
        row = self.run_client()[0]
        self.assertEqual((row[0], row[2], row[3:5]), (0, 2, [1, 1]))
        self.assertIn(EVENT_ID, self.state("firebase")["events"])
        self.assertIn(EVENT_ID, self.state("supabase")["events"])


if __name__ == "__main__":
    unittest.main(verbosity=2)
