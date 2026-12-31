"""Exercise four simultaneous port-restricted NATs. No Internet traffic."""
import contextlib
import pathlib
import subprocess
import sys
sys.path.insert(0, str(pathlib.Path(__file__).resolve().parents[1] / 'p2p'))
from nat_test import PairNAT

with contextlib.ExitStack() as stack:
    routes = [stack.enter_context(PairNAT()) for _ in range(4)]
    ports = [str(r.stun.getsockname()[1]) for r in routes]
    proc = subprocess.Popen([sys.argv[1], *ports], stdout=subprocess.PIPE,
                            stdin=subprocess.PIPE, text=True)
    try:
        for r in routes:
            for _ in range(2):
                invite = proc.stdout.readline()
                if not invite.startswith("GZ5"):
                    raise RuntimeError("missing local invitation")
                proc.stdin.write(r.public_only(invite))
            proc.stdin.flush()
        assert proc.wait(timeout=22) == 0
        assert all(min(r.forwarded) > 15 for r in routes)
        print('PASS five participants via four simulated NAT pairs, forwarded',
              [r.forwarded for r in routes])
    finally:
        if proc.poll() is None:
            proc.kill()
            proc.wait()
