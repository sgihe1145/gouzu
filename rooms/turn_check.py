"""Default: unauthenticated Cloudflare UDP connectivity check. Never log addresses or keys."""
import argparse
import concurrent.futures
import os
import secrets
import socket
import struct
import subprocess
import time
from pathlib import Path


def classify(data, request, turn):
    if len(data) < 20 or data[4:20] != request[4:20]:
        return None
    kind, size = struct.unpack_from("!HH", data)
    if size != len(data)-20 or size % 4:
        return None
    offset = 20
    while offset < len(data):
        attr, n = struct.unpack_from("!HH", data, offset)
        offset += 4
        if offset+n > len(data):
            return None
        if not turn and kind == 0x101 and attr in (1, 32) and n in (8, 20):
            return "STUN binding OK"
        if turn and kind == 0x113 and attr == 9 and n >= 4:
            code = (data[offset+2] & 7)*100 + data[offset+3]
            if code == 401:
                return "TURN challenge OK (no login)"
            return f"TURN error {code}"
        offset += (n+3) & ~3
    return None


def check(endpoint):
    host, port = endpoint
    turn = host.startswith("turn.")
    name = f"{host} UDP {port}"
    attrs = struct.pack("!HHI", 25, 4, 17 << 24) if turn else b""
    request = struct.pack("!HHI12s", 3 if turn else 1, len(attrs),
                          0x2112A442, secrets.token_bytes(12)) + attrs
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as sock:
            sock.connect(endpoint)
            start = time.monotonic()
            for delay in (0.5, 1, 2):
                sock.send(request)
                sock.settimeout(delay)
                try:
                    result = classify(sock.recv(4096), request, turn)
                except socket.timeout:
                    continue
                if result:
                    return f"{name}  {result}  elapsed_ms={round((time.monotonic()-start)*1000)}"
            return f"{name}  no valid response"
    except OSError as err:
        return f"{name}  {type(err).__name__} {err.errno}"


def live(port):
    if not all(os.getenv(k) for k in ("CF_TURN_KEY_ID", "CF_TURN_TOKEN")):
        raise SystemExit("Set CF_TURN_KEY_ID and CF_TURN_TOKEN on a trusted test machine.")
    if os.getenv("TURN_SECRET"):
        raise SystemExit("Disable the other TURN provider for this test.")
    exe = Path(__file__).resolve().parents[1]/".build"/"turn-trial"
    if not exe.is_file():
        raise SystemExit("Run make turn-trial in the source tree first.")
    # No room listener is started. Use a process-local access code for service initialization.
    os.environ["ROOM_ACCESS"] = secrets.token_hex(24)
    try:
        import service
        service.TURN_TTL = 300
        lines = [service.relay_config(cf_port=port) for _ in range(5)]
    except Exception as err:
        raise SystemExit(f"Temporary credential request failed ({type(err).__name__}).") from None
    try:
        # Do not pass provider keys to the game or expose temporary secrets in argv.
        return subprocess.run([str(exe), "cloudflare"], input="\n".join(lines)+"\n",
                              text=True, env={}, timeout=65).returncode
    except (OSError, subprocess.TimeoutExpired):
        raise SystemExit("Trial could not start or timed out.") from None


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--live", action="store_true", help="Use account quota for a 30s game test")
    parser.add_argument("--port", type=int, choices=[3478, 443], default=3478, help="TURN port for --live")
    args = parser.parse_args()
    if args.live:
        return live(args.port)
    targets = [("stun.cloudflare.com", 3478), ("turn.cloudflare.com", 3478), ("turn.cloudflare.com", 443)]
    with concurrent.futures.ThreadPoolExecutor(3) as pool:
        rows = list(pool.map(check, targets))
    print(*rows, sep="\n")
    print("IPv4 only. A challenge confirms reachability, not successful relay or game latency.")
    return 0 if all(" OK " in row for row in rows) else 1


if __name__ == "__main__":
    raise SystemExit(main())
