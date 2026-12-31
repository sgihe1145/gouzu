"""Smoke test one private room on your own running service. No game clients required."""
import concurrent.futures
import os
import secrets
import ssl
import sys
import urllib.request

def verify(origin, ca_file=None):
    ctx = ssl.create_default_context(cafile=ca_file)
    keys = [secrets.token_hex(24) for _ in range(7)]
    access = os.environ.get("ROOM_ACCESS") or "-"
    def send(line):
        req = urllib.request.Request(origin+"/v1/rooms", data=line.encode("ascii"),
                                     headers={"Content-Type": "text/plain"})
        with urllib.request.urlopen(req, timeout=10, context=ctx) as res:
            assert res.status == 200 and res.getheader("Cache-Control") == "no-store"
            return res.read().decode().splitlines()
    def enter(key,code):
        return send(f"OPEN {key} {code} {access}")[0]
    host=keys[0]
    welcome=enter(host,"-").split()
    assert welcome[0]=="OK" and welcome[2]=="0"
    number=welcome[1]
    assert len(number)==6 and number.isdigit()
    try:
        with concurrent.futures.ThreadPoolExecutor(5) as pool:
            replies=list(pool.map(lambda k:enter(k,number),keys[1:6]))
        assert replies.count("ERR FULL")==1
        players={int(s.split()[2]):keys[j+1] for j,s in enumerate(replies) if s.startswith("OK")}
        assert sorted(players)==[1,2,3,4]
        print("PASS concurrent join, four distinct guest seats, sixth player refused")
        for i,key in players.items():
            assert send(f"GUEST {key} 1 GZ5G-"+str(i)*64)==["OK -"]
        lines=send(f"HOST {host} 1 0")[1:]
        assert len(lines)==4
        answers=[]
        for entry in lines:
            i,tag,invite=entry.split()
            assert invite=="GZ5G-"+i*64
            answers.extend([i,tag,"GZ5H-"+i*64])
        assert send(f"HOST {host} 2 1 "+" ".join(answers))[0]=="OK"
        for i,key in players.items():
            assert send(f"GUEST {key} 2 -")==["OK GZ5H-"+str(i)*64]
            assert send(f"GUEST {key} 3 ACK")==["OK -"]
        print("PASS seat-specific automatic offer and reply")
        send("LEAVE "+players[1])
        assert enter(keys[6],number)=="ERR LOCKED"
        send(f"HOST {host} 3 0")
        assert enter(keys[6],number)==f"OK {number} 1"
        print("PASS fight lock, return to lobby, seat reuse")
    finally:
        send("LEAVE "+host)
    assert send(f"GUEST {keys[6]} 1 -")==["ERR EXPIRED"]
    print("PASS host cleanup")

if __name__=="__main__":
    verify(*sys.argv[1:])
