"""Offline checks only. Never call Cloudflare or launch a process."""
import io
import json
import os
import struct
import unittest
from unittest.mock import patch

import service
import turn_check


class CheckTrial(unittest.TestCase):
    def test_udp_responses(self):
        token = b"0123456789abcdef"
        request = bytes(4)+token
        def message(kind, attr, value):
            return (struct.pack("!HH", kind, len(value)+4)+token+
                    struct.pack("!HH", attr, len(value))+value)
        binding = message(0x101, 32, bytes(8))
        challenge = message(0x113, 9, bytes([0, 0, 4, 1]))
        self.assertIn("binding OK", turn_check.classify(binding, request, False))
        self.assertIn("challenge OK", turn_check.classify(challenge, request, True))
        self.assertIsNone(turn_check.classify(challenge, bytes(20), True))
        self.assertIsNone(turn_check.classify(challenge[:-1], request, True))
        self.assertIsNone(turn_check.classify(binding, request, True))

    @patch.dict(os.environ, {"CF_TURN_KEY_ID":"test", "CF_TURN_TOKEN":"mock-provider-secret",
                             "ROOM_ACCESS":"mock-private-12345"}, clear=True)
    @patch("service.urllib.request.urlopen")
    def test_room_routes(self, fetch):
        registry = service.Rooms()
        def request(i, code):
            return registry.request(f"OPEN {str(i)*48} {code} mock-private-12345","127.0.0.1")
        code = "-"
        for i in range(5):
            item = {"username":f"player{i}", "credential":f"pass{i}",
                    "urls":["turn:turn.cloudflare.com:3478?transport=udp"]}
            fetch.return_value = io.BytesIO(json.dumps({"iceServers":[item]}).encode())
            joined = request(i, code)
            self.assertEqual(joined, request(i, code))
            if not i:
                code = joined.split()[1]
            self.assertEqual(joined.splitlines(), [f"OK {code} {i}", "STUN stun.cloudflare.com 3478",
                                                    f"TURN turn.cloudflare.com 3478 player{i} pass{i}"])
        self.assertEqual(request(5, code), "ERR FULL")
        self.assertEqual(fetch.call_count, 5)
        fetch.side_effect = TimeoutError()
        self.assertEqual(request(6, "-").splitlines()[-1], "DIRECT")

    @patch.dict(os.environ, {}, clear=True)
    @patch("turn_check.subprocess.run")
    @patch("service.urllib.request.urlopen")
    def test_no_keys(self, fetch, run):
        with self.assertRaises(SystemExit):
            turn_check.live(3478)
        fetch.assert_not_called()
        run.assert_not_called()

    @patch.dict(os.environ, {"CF_TURN_KEY_ID":"test", "CF_TURN_TOKEN":"mock-provider-secret"}, clear=True)
    @patch.object(service, "TURN_TTL", 3600)
    @patch("turn_check.Path.is_file", return_value=True)
    @patch("turn_check.subprocess.run")
    @patch("service.urllib.request.urlopen")
    def test_provider(self, fetch, run, exists):
        def generate(req, timeout):
            self.assertTrue(req.full_url.endswith("/keys/test/credentials/generate-ice-servers"))
            self.assertEqual(json.loads(req.data), {"ttl":300})
            self.assertEqual(req.get_header("Authorization"), "Bearer mock-provider-secret")
            servers = [{"urls":["stun:stun.cloudflare.com:3478"]},
                       {"urls":["turn:turn.cloudflare.com:3478?transport=tcp",
                                "turn:turn.cloudflare.com:3478?transport=udp",
                                "turn:turn.cloudflare.com:443?transport=udp"],
                        "username":f"temporary{fetch.call_count}","credential":"temporary-value"}]
            return io.BytesIO(json.dumps({"iceServers":servers}).encode())
        fetch.side_effect = generate
        run.return_value.returncode = 0
        for port in (3478, 443):
            self.assertEqual(turn_check.live(port), 0)
            args, kwargs = run.call_args
            lines = kwargs["input"].splitlines()
            self.assertEqual(len(set(lines)), 5)
            self.assertTrue(all(row.startswith(f"TURN turn.cloudflare.com {port} ") for row in lines))
            self.assertEqual(kwargs["env"], {})
            self.assertNotIn("temporary", str(args))
            self.assertNotIn("mock-provider-secret", str(run.call_args))
        self.assertEqual(fetch.call_count, 10)
        fetch.side_effect = ValueError("private-error-text")
        with self.assertRaises(SystemExit) as ex:
            turn_check.live(3478)
        self.assertNotIn("private-error-text", str(ex.exception))
        self.assertEqual(run.call_count, 2)


if __name__ == "__main__":
    unittest.main()
