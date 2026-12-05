"""Native CloudAdapter through the real MockCloud HTTP server (loopback only)."""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools" / "mock_cloud"))
from server import MockCloud  # noqa: E402

EVENT_ID = "SD001-00000000-0000-4000-8000-000000000001"


class AdapterMockIntegration(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        compiler = os.environ.get("SNAPDOOR_CXX") or shutil.which("g++")
        if not compiler:
            raise RuntimeError("Set SNAPDOOR_CXX to a host g++ compiler")
        cls.compiler = Path(compiler).resolve()
        cls.build_dir = tempfile.TemporaryDirectory(prefix="snapdoor-cloud-adapter-")
        cls.client = Path(cls.build_dir.name) / "adapter_client.exe"
        sources = [
            ROOT / "tools/cloud_adapter_integration/adapter_client.cpp",
            ROOT / "src/cloud/CloudAdapter.cpp",
            ROOT / "src/network/HttpsTransport.cpp",
            ROOT / "src/network/NetworkPolicy.cpp",
            ROOT / "src/storage/PendingStore.cpp",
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

    def run_adapter(self, provider="firebase", mode="full"):
        try:
            env = os.environ.copy()
            env["PATH"] = str(self.compiler.parent) + os.pathsep + env.get("PATH", "")
            proc = subprocess.run(
                [str(self.client), provider, str(self.cloud.port(provider)), mode],
                capture_output=True, text=True, timeout=25, check=True, env=env,
            )
        except subprocess.TimeoutExpired as exc:
            self.fail(f"client timeout; state={self.state(provider)}; stderr={exc.stderr}")
        self.assertFalse(proc.stderr, proc.stderr)
        return [[int(n) for n in line.split(",")] for line in proc.stdout.splitlines()]

    def state(self, provider="firebase"):
        with self.cloud.states[provider].lock:
            return self.cloud.states[provider].snapshot()

    def fault(self, name, endpoint="*", provider="firebase", remaining=None):
        with self.cloud.states[provider].lock:
            self.cloud.states[provider].set_fault({
                "fault": name, "endpoints": [endpoint], "remaining": remaining, "delay_s": 0,
            })

    def test_firebase_full_commit(self):
        row = self.run_adapter()[0]
        self.assertEqual((row[0], row[6], row[7]), (0, 1, 1))
        state = self.state()
        self.assertIn(EVENT_ID, state["images"])
        self.assertIn(EVENT_ID, state["events"])
        self.assertEqual(state["events"][EVENT_ID]["metadata"]["timestamp"], None)
        self.assertEqual(self.state("supabase")["request_count"], 0)

    def test_supabase_independent_commit(self):
        self.fault("http_503", provider="firebase")
        row = self.run_adapter("supabase")[0]
        self.assertEqual((row[0], row[6], row[7]), (0, 1, 1))
        self.assertIn(EVENT_ID, self.state("supabase")["events"])
        self.assertEqual(self.state()["request_count"], 0)

    def test_image_committed_metadata_failed(self):
        self.fault("http_503", "event_meta")
        row = self.run_adapter()[0]
        self.assertEqual((row[0], row[6], row[7]), (1, 1, 0))
        self.assertIn(EVENT_ID, self.state()["images"])
        self.assertNotIn(EVENT_ID, self.state()["events"])

    def test_lost_ack_retry_same_id(self):
        self.fault("lost_ack", "event_meta", remaining=1)
        rows = self.run_adapter(mode="retry")
        self.assertEqual([r[0] for r in rows], [1, 0])
        state = self.state()
        self.assertEqual(list(state["events"]), [EVENT_ID])
        self.assertEqual(state["images"][EVENT_ID]["put_count"], 2)
        self.assertEqual(state["events"][EVENT_ID]["put_count"], 2)

    def test_metadata_only_camera_error(self):
        row = self.run_adapter(mode="error")[0]
        self.assertEqual((row[0], row[6], row[7]), (0, 0, 1))
        state = self.state()
        self.assertFalse(state["images"])
        self.assertEqual(state["events"][EVENT_ID]["metadata"]["image_status"], "ERROR")

    def test_http_401_and_429(self):
        self.fault("http_401", "event_image")
        row = self.run_adapter()[0]
        self.assertEqual((row[0], row[3]), (2, 401))
        self.assertFalse(self.state()["images"])
        self.cloud.states["firebase"].set_fault({"fault": None})
        self.fault("http_429", "event_image")
        row = self.run_adapter()[0]
        self.assertEqual((row[0], row[3]), (2, 429))
        self.assertGreater(row[5], 0)

    def test_invalid_json_ack_never_commits(self):
        self.fault("invalid_json", "event_image")
        row = self.run_adapter()[0]
        self.assertNotEqual(row[0], 0)
        self.assertEqual(row[6], 0)

    def test_http_403_409_413_500_503(self):
        for status in (403, 409, 413, 500, 503):
            with self.subTest(status=status):
                self.fault(f"http_{status}", "event_image", remaining=1)
                row = self.run_adapter()[0]
                self.assertEqual((row[0], row[3], row[6]), (2, status, 0))

    def test_lost_image_ack_retry_same_id(self):
        self.fault("lost_ack", "event_image", remaining=1)
        rows = self.run_adapter(mode="retry")
        self.assertEqual([r[0] for r in rows], [2, 0])
        state = self.state()
        self.assertEqual(list(state["images"]), [EVENT_ID])
        self.assertEqual(state["images"][EVENT_ID]["put_count"], 2)
        self.assertEqual(state["events"][EVENT_ID]["put_count"], 1)

    def test_duplicate_idempotent(self):
        rows = self.run_adapter(mode="retry")
        self.assertEqual([r[0] for r in rows], [0, 0])
        self.assertEqual(self.state()["events"][EVENT_ID]["put_count"], 2)


if __name__ == "__main__":
    unittest.main(verbosity=2)
