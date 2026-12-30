"""Two independent native processes. Pipe invitations only, no gameplay proxy."""
from contextlib import ExitStack
import os
from nat_test import PairNAT
import subprocess
import sys

exe=sys.argv[1]
subprocess.run([exe,"--checks"],check=True,timeout=10)
def launch(role):
    env=os.environ.copy()
    if nat:
        env["GOUZU_STUN"]="127.0.0.1"
        env["GOUZU_STUN_PORT"]=str(nat.stun.getsockname()[1])
    if "LAB_SHOT_DIR" in env:
        env["LAB_SHOT"]=os.path.join(env["LAB_SHOT_DIR"],role+".png")
    return subprocess.Popen([exe,"--test-"+role],env=env,stdin=subprocess.PIPE,
                            stdout=subprocess.PIPE,text=True)
with ExitStack() as stack:
    nat=stack.enter_context(PairNAT()) if "--nat" in sys.argv else None
    pair=[stack.enter_context(launch(role)) for role in ("host","guest")]
    try:
        invites=[p.stdout.readline() for p in pair]
        if nat:
            invites=[nat.public_only(invite) for invite in invites]
        for i,p in enumerate(pair):
            assert invites[i].startswith(("GZ1H-" if i==0 else "GZ1G-"))
            p.stdin.write(invites[1-i])
            p.stdin.flush()
        records=[p.communicate(timeout=25)[0].strip() for p in pair]
        for record in records:
            print(record)
        assert all(p.returncode==0 for p in pair)
        states=[r.split("state=")[-1].split()[0] for r in records]
        assert len(states[0])==64 and states[0]==states[1], "snapshot mismatch at tick 240"
        if nat:
            assert min(nat.forwarded)>40 and nat.dropped>0
            print("NAT forward counts",nat.forwarded,"blocked before outbound",nat.dropped)
    finally:
        for p in pair:
            if p.poll() is None:
                p.kill()
