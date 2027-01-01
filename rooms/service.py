"""Single-process matchmaking service. Run behind a TLS reverse proxy."""
import hashlib
import hmac
import base64
import ipaddress
import json
import os
import re
import secrets
import threading
import time
import urllib.request
from dataclasses import dataclass, field
from wsgiref.simple_server import make_server, WSGIRequestHandler

LIMIT = 30000
TTL = 45
TURN_TTL = 3600
TOKEN = re.compile(r"[0-9a-f]{48}")
INVITE = re.compile(r"GZ5([GH])-[a-zA-Z0-9_-]{43,5995}")


def relay_config(*, cf_port=3478):
    """Generate only short-lived client credentials. Never return a master secret."""
    user = f"{int(time.time())+TURN_TTL}:{secrets.token_hex(8)}"
    secret = os.getenv("TURN_SECRET")
    if secret:
        digest = hmac.digest(secret.encode(), user.encode(), hashlib.sha1)
        return f"TURN {os.environ['TURN_HOST']} {int(os.getenv('TURN_PORT','3478'))} {user} {base64.b64encode(digest).decode()}"
    key = os.getenv("CF_TURN_KEY_ID")
    if key:
        req = urllib.request.Request(
            f"https://rtc.live.cloudflare.com/v1/turn/keys/{key}/credentials/generate-ice-servers",
            data=json.dumps({"ttl": TURN_TTL}).encode(),
            headers={"Authorization": "Bearer "+os.environ["CF_TURN_TOKEN"], "Content-Type": "application/json"})
        with urllib.request.urlopen(req, timeout=3) as res:
            servers = json.loads(res.read(16384))["iceServers"]
        for item in servers if isinstance(servers, list) else [servers]:
            urls = item["urls"]
            if isinstance(urls, str):
                urls = [urls]
            if cf_port in (3478, 443) and f"turn:turn.cloudflare.com:{cf_port}?transport=udp" in urls:
                return f"TURN turn.cloudflare.com {cf_port} {item['username']} {item['credential']}"
        raise ValueError("UDP unavailable")
    return ""


@dataclass
class Member:
    key: str
    seen: float
    tag: str = field(default_factory=lambda: secrets.token_hex(8))
    offer: str = ""
    reply: str = ""
    routes: str = ""
    sent: bool = False
    last_seq: int = 0


@dataclass
class Party:
    code: str
    people: dict
    locked: bool = False


class Rooms:
    def __init__(self, clock=time.monotonic):
        self.clock = clock
        self.lock = threading.Lock()
        self.rooms, self.sessions, self.limits = {}, {}, {}
        self.access = os.getenv("ROOM_ACCESS", "")
        self.stun = os.getenv("ROOM_STUN", "stun.cloudflare.com 3478")
        self.max_rooms = int(os.getenv("ROOM_LIMIT", "200"))
        self.turn = bool(os.getenv("TURN_SECRET") or os.getenv("CF_TURN_KEY_ID"))
        if self.turn and len(self.access) < 16:
            raise ValueError("Set a private ROOM_ACCESS of at least 16 characters before enabling TURN")
        self.sweep = -1

    def remove(self, room, pos):
        if pos == 0:
            del self.rooms[room.code]
            for member in room.people.values():
                self.sessions.pop(member.key, None)
            room.people.clear()
        else:
            self.sessions.pop(room.people.pop(pos).key, None)

    def expire(self, now):
        if self.sweep > now:
            return
        self.sweep = now + 1
        self.limits = {k:v for k,v in self.limits.items() if v[0] > now}
        for r in list(self.rooms.values()):
            for i, m in list(r.people.items()):
                if now-m.seen >= TTL:
                    self.remove(r, i)
                    if not i:
                        break

    def allow(self, addr, kind, cap, now):
        k = (addr, kind)
        end, n = self.limits.get(k, (now+60, 0))
        if n >= cap or (len(self.limits) >= 8192 and k not in self.limits):
            return False
        self.limits[k] = (end, n+1)
        return True

    def open(self, key, code, access, ip, now):
        if key in self.sessions:
            r, i = self.sessions[key]
            if code != (r.code if i else "-"):
                return "ERR BAD"
            return self.welcome(r, i)
        if not self.allow(ip, "open", 24, now):
            return "ERR RATE"
        if not hmac.compare_digest(access, self.access or "-"):
            return "ERR ACCESS"
        if code == "-":
            if len(self.rooms) >= self.max_rooms or not self.allow(ip, "host", 8, now):
                return "ERR BUSY"
            while True:
                code = str(100000 + secrets.randbelow(900000))
                if code not in self.rooms:
                    break
            r = self.rooms[code] = Party(code, {})
            i = 0
        else:
            r = self.rooms.get(code)
            if not r:
                return "ERR MISSING"
            if r.locked or now-r.people[0].seen > 15:
                return "ERR LOCKED"
            if len(r.people) >= 5:
                return "ERR FULL"
            i = next(i for i in range(1,5) if i not in r.people)
        m = r.people[i] = Member(key, now)
        self.sessions[key] = (r, i)
        if self.stun:
            m.routes = "\nSTUN "+self.stun
        return self.welcome(r, i)

    @staticmethod
    def welcome(room, i):
        return f"OK {room.code} {i}"+room.people[i].routes

    def request(self, body, ip):
        fields = body.split()
        if len(fields) < 2 or not TOKEN.fullmatch(fields[1]):
            return "ERR BAD"
        op, key, *args = fields
        with self.lock:
            now = self.clock()
            self.expire(now)
            if not self.allow(ip, "requests", 1800, now):
                return "ERR RATE"
            if op == "OPEN" and len(args)==2:
                new = key not in self.sessions
                result = self.open(key, *args, ip, now)
                if not (self.turn and new and result.startswith("OK")):
                    return result
                r, pos = self.sessions[key]
                m = r.people[pos]
            else:
                if key not in self.sessions:
                    return "ERR EXPIRED"
                r, pos = self.sessions[key]
                if op == "LEAVE":
                    self.remove(r, pos)
                    return "OK"
                if len(args)<2 or not re.fullmatch("[0-9]{1,10}", args[0]):
                    return "ERR BAD"
                m = r.people[pos]
                seq = int(args[0])
                if seq <= m.last_seq:
                    return "ERR STALE"
                m.last_seq, m.seen = seq, now
                if op == "GUEST" and pos and len(args)==2:
                    return self.guest(m, args[1])
                if op == "HOST" and not pos:
                    return self.host(r, args[1:])
                return "ERR BAD"
        # External credential calls never hold the room lock.
        try:
            config = relay_config()
        except (OSError, ValueError, TypeError, KeyError):
            config = "DIRECT"
        with self.lock:
            if r.people.get(pos) is not m:
                return "ERR EXPIRED"
            m.routes += "\n"+config
            return self.welcome(r, pos)

    @staticmethod
    def guest(m, offer):
        if offer == "ACK" and m.reply:
            m.sent = True
        elif offer != "-":
            if not INVITE.fullmatch(offer) or not offer.startswith("GZ5G-") or (m.offer and offer != m.offer):
                return "ERR BAD"
            m.offer = offer
        return "OK "+(m.reply if not m.sent and m.reply else "-")

    def host(self, r, args):
        if args[0] not in ("0","1") or len(args)>13 or (len(args)-1)%3:
            return "ERR BAD"
        r.locked = args[0]=="1"
        for index, tag, reply in zip(args[1::3],args[2::3],args[3::3]):
            if index not in ("1","2","3","4"):
                return "ERR BAD"
            i = int(index)
            m = r.people.get(i)
            if not m or m.tag != tag:
                continue  # old messages cannot reset a reused seat
            if reply == "DROP":
                self.remove(r, i)
            elif m.offer and INVITE.fullmatch(reply) and reply.startswith("GZ5H-") and (not m.reply or m.reply == reply):
                m.reply = reply
            else:
                return "ERR BAD"
        lines = ["OK"]
        for i,m in r.people.items():
            if i:
                lines.append(f"{i} {m.tag} "+("ACK" if m.reply else m.offer or "-"))
        return "\n".join(lines)


rooms = Rooms()


def app(env, start):
    def send(data, status="200 OK"):
        payload = data.encode("ascii")
        start(status, [("Content-Type","text/plain"),("Cache-Control","no-store"),
                       ("Content-Length", str(len(payload)))])
        return [payload]
    if env.get("PATH_INFO") == "/health":
        return send("ok")
    if env.get("PATH_INFO") != "/v1/rooms" or env.get("REQUEST_METHOD") != "POST":
        return send("ERR BAD","404 Not Found")
    try:
        size = int(env.get("CONTENT_LENGTH") or 0)
        if not 0<size<=LIMIT:
            return send("ERR BAD","413 Payload Too Large")
        raw = env["wsgi.input"].read(size).decode("ascii")
        ip = env["REMOTE_ADDR"]
        if ip in ("127.0.0.1","::1") and os.getenv("ROOM_TRUST_PROXY")=="1":
            ip = str(ipaddress.ip_address(env["HTTP_X_REAL_IP"]))
        return send(rooms.request(raw, ip))
    except (KeyError, ValueError):
        return send("ERR BAD")


if __name__ == "__main__":
    class Quiet(WSGIRequestHandler):
        def log_message(self, *args):
            pass
    with make_server("127.0.0.1", int(os.getenv("PORT", "8765")), app, handler_class=Quiet) as server:
        server.serve_forever()
