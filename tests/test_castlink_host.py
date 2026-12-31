import json
import os
from pathlib import Path
import struct
import subprocess
import sys
import tempfile
import time
import unittest


HOST = Path(__file__).resolve().parents[1] / "package/contents/code/castlink_host.py"


def frame(message):
    body = json.dumps(message).encode("utf-8")
    return struct.pack("=I", len(body)) + body


def decode(data):
    size = struct.unpack("=I", data[:4])[0]
    assert size == len(data) - 4
    return json.loads(data[4:])


class CastLinkHostTests(unittest.TestCase):
    def setUp(self):
        self.directory = tempfile.TemporaryDirectory()
        self.addCleanup(self.directory.cleanup)
        self.runtime = Path(self.directory.name)
        self.env = dict(os.environ, XDG_RUNTIME_DIR=str(self.runtime), XDG_CONFIG_HOME=str(self.runtime))

    def run_host(self, *args, data=None):
        return subprocess.run([sys.executable, str(HOST), *args], input=data,
                              capture_output=True, check=True, env=self.env, timeout=12).stdout

    def test_handoff_acknowledgement_and_cleanup(self):
        url = "https://example.test/stream?signature=a%2Bb&quality=720"
        with subprocess.Popen([sys.executable, str(HOST)], stdin=subprocess.PIPE, stdout=subprocess.PIPE,
                              env=self.env) as process:
            process.stdin.write(frame({"version": 1, "action": "cast", "url": url}))
            process.stdin.flush()
            deadline = time.monotonic() + 3
            while time.monotonic() < deadline:
                result = self.run_host("--take")
                if result:
                    break
                time.sleep(0.05)
            self.assertTrue(result)
            request = json.loads(result)
            self.assertEqual(request["url"], url)
            self.run_host("--accept", request["id"])
            response, _ = process.communicate(timeout=10)
            self.assertEqual(decode(response), {"version": 1, "ok": True})
        self.assertEqual(list((self.runtime / "kcast-castlink").iterdir()), [])

    def test_unsupported_requests(self):
        for request in [
            {"version": 2, "action": "cast", "url": "https://example.test/a"},
            {"version": 1, "action": "other", "url": "https://example.test/a"},
            {"version": 1, "action": "cast", "url": "file:///tmp/a"},
            {"version": 1, "action": "cast", "url": "https://user:pass@example.test/a"},
            {"version": 1, "action": "cast", "url": "https://example.test/a\nnext"},
        ]:
            with self.subTest(request=request):
                response = decode(self.run_host(data=frame(request)))
                self.assertFalse(response["ok"])

    def test_registration(self):
        for extension_id in ["a" * 32, "b" * 32]:
            self.run_host("--register", "chromium", extension_id)
        manifest = self.runtime / "chromium/NativeMessagingHosts/de.agundur.kcast.json"
        data = json.loads(manifest.read_text())
        self.assertEqual(data["path"], str(HOST))
        self.assertEqual(data["allowed_origins"], [f"chrome-extension://{letter * 32}/" for letter in "ab"])


if __name__ == "__main__":
    unittest.main()
