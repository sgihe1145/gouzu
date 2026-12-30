"""Local-only two endpoint NAT model. Both processes must make an outbound
check to the other external port before traffic in that direction is accepted.
No real Internet connection or server is used. Only peer addresses from the
two loopback sockets that sent STUN requests are eligible for translation.
"""
import base64
import select
import socket
import struct
import threading

def endpoint():
    s=socket.socket(socket.AF_INET,socket.SOCK_DGRAM)
    s.bind(("127.0.0.1",0))
    return s

class PairNAT:
    def __init__(self):
        self.stun=endpoint()
        self.public=[endpoint(),endpoint()]
        self.lan=[]
        self.opened=set()
        self.dropped=0
        self.forwarded=[0,0]
        self.stop=threading.Event()
        self.worker=threading.Thread(target=self.run)

    def __enter__(self):
        self.worker.start()
        return self

    def __exit__(self,*_):
        self.stop.set()
        self.worker.join()
        for s in [self.stun]+self.public:
            s.close()

    def run(self):
        while not self.stop.is_set():
            for s in select.select([self.stun]+self.public,[],[],.05)[0]:
                data,src=s.recvfrom(2048)
                if s is self.stun:
                    if len(data)<20 or data[:2]!=b'\x00\x01' or data[4:8]!=b'\x21\x12\xa4\x42':
                        continue
                    if src not in self.lan and len(self.lan)<2:
                        self.lan.append(src)
                    if src not in self.lan:
                        continue
                    port=self.public[self.lan.index(src)].getsockname()[1]
                    attr=struct.pack("!HHHHI",32,8,1,port^0x2112,0x7f000001^0x2112a442)
                    self.stun.sendto(struct.pack("!HH",257,len(attr))+data[4:20]+attr,src)
                    continue
                if src not in self.lan or len(self.lan)!=2:
                    continue
                sender=self.lan.index(src)
                dest=self.public.index(s)
                if sender==dest:
                    continue
                self.opened.add(sender)
                if dest not in self.opened:
                    self.dropped+=1
                    continue
                self.public[sender].sendto(data,self.lan[dest])
                self.forwarded[sender]+=1

    @staticmethod
    def public_only(invite):
        # Hide local host candidates from the peer so ICE cannot bypass NAT.
        raw=base64.urlsafe_b64decode(invite[5:].strip()+"===")
        lines=[line for line in raw[32:].splitlines(keepends=True) if b" typ host" not in line]
        sdp=b"".join(lines)
        assert b" typ srflx" in sdp and b" typ host" not in sdp
        return invite[:5]+base64.urlsafe_b64encode(raw[:32]+sdp).decode().rstrip("=")+"\n"
