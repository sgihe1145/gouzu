"""Isolated protocol tests. No provider credentials or external requests."""
import io
import os
import unittest
from unittest.mock import patch

import service

A, B, C = ("a"*48, "b"*48, "c"*48)


class TestRooms(unittest.TestCase):
    def setUp(self):
        env=patch.dict(os.environ, {"ROOM_STUN":""}, clear=True)
        env.start()
        self.addCleanup(env.stop)
        self.time=0
        self.registry=service.Rooms(lambda:self.time)
        self.code=self.call(f"OPEN {A} - -").split()[1]

    def call(self, line):
        return self.registry.request(line,"127.0.0.1")

    def test_isolation_and_replay(self):
        self.assertEqual(self.call(f"OPEN {A} - -"),f"OK {self.code} 0")
        self.assertEqual(self.call(f"OPEN {B} {self.code} -"),f"OK {self.code} 1")
        self.assertEqual(self.call(f"OPEN {B} {self.code} -"),f"OK {self.code} 1")
        self.assertEqual(self.call(f"HOST {B} 1 1"),"ERR BAD")
        self.assertEqual(self.call(f"GUEST {B} 2 GZ5H-"+"b"*64),"ERR BAD")
        self.assertEqual(self.call(f"HOST {A} 3 1").splitlines()[0],"OK")
        self.assertEqual(self.call(f"HOST {A} 2 0"),"ERR STALE")
        self.assertEqual(self.call(f"OPEN {C} {self.code} -"),"ERR LOCKED")

    def test_timeout_and_stale_kick(self):
        self.call(f"OPEN {B} {self.code} -")
        tag=self.call(f"HOST {A} 1 0").split()[2]
        self.time=35
        self.call(f"HOST {A} 2 0")
        self.time=46
        self.assertEqual(self.call(f"OPEN {C} {self.code} -"),f"OK {self.code} 1")
        self.call(f"HOST {A} 3 0 1 {tag} DROP")
        self.assertEqual(self.call(f"GUEST {C} 1 -"),"OK -")
        self.assertEqual(self.call(f"GUEST {B} 1 -"),"ERR EXPIRED")
        self.time=92
        self.assertEqual(self.call(f"GUEST {C} 2 -"),"ERR EXPIRED")
        self.assertFalse(self.registry.rooms or self.registry.sessions)

    def test_kick(self):
        self.call(f"OPEN {B} {self.code} -")
        tag=self.call(f"HOST {A} 1 0").split()[2]
        self.call(f"HOST {A} 2 0 1 {tag} DROP")
        self.assertEqual(self.call(f"GUEST {B} 1 -"),"ERR EXPIRED")

    def test_limits(self):
        for _ in range(24):
            self.call(f"OPEN {B} 000000 -")
        self.assertEqual(self.call(f"OPEN {B} 000000 -"),"ERR RATE")
        self.time+=61
        self.assertEqual(self.call(f"OPEN {B} 000000 -"),"ERR MISSING")

    def test_relay_guard_and_expiry(self):
        os.environ.update(TURN_SECRET="unit-test-only",TURN_HOST="turn.example.org")
        with self.assertRaises(ValueError):
            service.Rooms()
        access="test-private-12345"
        os.environ["ROOM_ACCESS"]=access
        self.registry=service.Rooms()
        self.assertEqual(self.call(f"OPEN {B} - -"),"ERR ACCESS")
        with patch.object(service.time,"time",return_value=100):
            s=self.call(f"OPEN {B} - {access}")
        self.assertIn("TURN turn.example.org 3478 3700:",s)
        self.assertNotIn("unit-test-only",s)
        self.assertNotIn(access,s)

    def test_provider_mock(self):
        os.environ.update(CF_TURN_KEY_ID="test",CF_TURN_TOKEN="unit-test-only")
        data=b'{"iceServers":[{"urls":["turn:turn.cloudflare.com:3478?transport=udp"],"username":"temp","credential":"pass"}]}'
        with patch.object(service.urllib.request,"urlopen",return_value=io.BytesIO(data)):
            self.assertEqual(service.relay_config(),"TURN turn.cloudflare.com 3478 temp pass")

if __name__ == "__main__":
    unittest.main()
