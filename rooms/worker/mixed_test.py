"""Run five native peers over UDP. Only relay the HTTP part to local workerd."""
import concurrent.futures
import os
import queue
import shlex
import subprocess
import threading
import urllib.request

access = os.environ['ROOM_ACCESS']
peers = {k:shlex.split(os.environ[k]) for k in ('ANDROID', 'WINDOWS')}
def trial(lineup):
    code=queue.Queue()
    results=[]
    def play(i):
        kind=lineup[i]
        p=subprocess.Popen(peers[kind]+[code.get(timeout=20) if i else '-',str(len(lineup))],
                           stdin=subprocess.PIPE,stdout=subprocess.PIPE,stderr=subprocess.PIPE,text=True,
                           env={k:v for k,v in os.environ.items() if k!='ROOM_ACCESS'})
        def watch():
            for line in p.stderr:
                if line.startswith('JOIN '):
                    if not i:
                        for _ in lineup[1:]:code.put(line.split()[1])
                elif line.startswith('END '):
                    results.append(line.strip())
                elif line.startswith(('PASS','FAIL','CANNOT','FATAL','Abort','qemu:')):
                    print(kind,line.strip(),flush=True)
        watcher=threading.Thread(target=watch,daemon=True)
        watcher.start()
        try:
            for line in p.stdout:
                assert line.startswith('POST ')
                body=line[5:].strip()
                if body.startswith('OPEN '):
                    assert body.endswith(' -')
                    body=body[:-1]+access
                request=urllib.request.Request('http://127.0.0.1:8795/v1/rooms',data=body.encode(),
                                              headers={'Content-Type':'text/plain'})
                with urllib.request.urlopen(request,timeout=5) as r:
                    result=r.read().decode().replace('\n','|')
                p.stdin.write(result+'\n')
                p.stdin.flush()
            assert p.wait(timeout=5)==0,kind+' failed with '+str(p.returncode)
            watcher.join(3)
        finally:
            if p.poll() is None:p.kill()
    print('Host',lineup[0],flush=True)
    with concurrent.futures.ThreadPoolExecutor(len(lineup)) as pool:
        list(pool.map(play,range(len(lineup))))
    assert len(results)==len(lineup) and len(set(results))==1,results
    print('All peers agree on final frame, outcome and breaks:',results[0],flush=True)

if __name__=='__main__':
    for first,second in [('ANDROID','WINDOWS'),('WINDOWS','ANDROID')]:
        trial([first,second,first,second,first])
