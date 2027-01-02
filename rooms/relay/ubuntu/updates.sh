sudo -n bash <<'GOUZU_INSTALL_UPDATES'
set -euo pipefail
trap 'echo "UPDATE_ERROR line=$LINENO"' ERR
site=/etc/nginx/conf.d/gouzu39.conf
test -f "$site"
test -d /opt/gouzu39
grep -Fq 'location = /v39/party' "$site"
nginx -t
if ! id -u gouzu-updates >/dev/null 2>&1; then
  useradd --system --no-create-home --shell /usr/sbin/nologin gouzu-updates
fi
install -d -m 755 -o gouzu-updates /var/www/gouzu39/updates
cat >/opt/gouzu39/updates.py <<'PYTHON'
import hashlib,json,os,re,tempfile,time,urllib.request
from pathlib import Path

class Fixed(urllib.request.HTTPRedirectHandler):
    def redirect_request(self,*args):
        return None

http=urllib.request.build_opener(Fixed)
def get(url,limit):
    req=urllib.request.Request(url,headers={'User-Agent':'Gouzu-Release-Cache'})
    with http.open(req,timeout=20) as response:
        data=response.read(limit+1)
        if response.status!=200 or not 0<len(data)<=limit:
            raise ValueError('bad response')
        return data

def store(path,data):
    path.parent.mkdir(parents=True,exist_ok=True)
    with tempfile.NamedTemporaryFile(dir=path.parent,delete=False) as temp:
        temp.write(data)
    os.chmod(temp.name,0o644)
    os.replace(temp.name,path)

latest=Path('latest')
repo='sgihe1145/gouzu'
def release():
    try:
        obj=json.loads(get('https://api.github.com/repos/'+repo+'/releases/latest',262144))
        if obj['draft'] is False and obj['prerelease'] is False:
            return obj['tag_name']
        raise ValueError('unpublished')
    except OSError:
        prefix='https://github.com/'+repo+'/releases/tag/'
        try:
            get('https://github.com/'+repo+'/releases/latest',262144)
        except urllib.error.HTTPError as e:
            location=e.headers.get('Location','')
            if e.code in (302,307) and location.startswith(prefix):
                return location[len(prefix):]
            raise
        raise ValueError('no stable tag')

def refresh():
    tag=release()
    if not re.fullmatch(r'v[0-9]{1,4}(\.[0-9]{1,4}){1,2}',tag):
        raise ValueError('invalid version')
    info=dict(tag_name=tag,draft=False,prerelease=False)
    # Only clients starting with 3.9.5 know this mirror.
    if tuple(map(int,tag[1:].split('.')))>(3,9,5):
        base='packages-'+tag+'/builds/'+tag+'/gouzu-'+tag+'-'
        source='https://raw.githubusercontent.com/'+repo+'/'+base
        checks=Path(base+'SHA256SUMS.txt')
        sums=checks.read_bytes() if checks.is_file() else get(source+'SHA256SUMS.txt',16384)
        for suffix in ('arm64.apk','setup.exe'):
            file=Path(base+suffix)
            digest,=[row[:64] for row in sums.decode().splitlines() if row[64:]=='  '+file.name]
            if file.exists() and hashlib.sha256(file.read_bytes()).hexdigest()==digest:
                continue
            data=get(source+suffix,100*1024*1024)
            if hashlib.sha256(data).hexdigest()!=digest:
                raise ValueError('package hash mismatch')
            store(file,data)
        store(checks,sums)
    store(latest,json.dumps(info).encode())
    print('UPDATE_CACHE_OK',tag)

if __name__=='__main__':
    try:
        refresh()
    except Exception:
        if latest.exists() and time.time()-latest.stat().st_mtime>86400:
            latest.unlink()
        raise
PYTHON
cat >/etc/systemd/system/gouzu-updates.service <<'UNIT'
[Unit]
Description=Gouzu stable release cache
After=network-online.target
[Service]
Type=oneshot
User=gouzu-updates
WorkingDirectory=/var/www/gouzu39/updates
ExecStart=/usr/bin/python3 -I /opt/gouzu39/updates.py
NoNewPrivileges=true
ProtectSystem=strict
ReadWritePaths=/var/www/gouzu39/updates
ProtectHome=true
PrivateTmp=true
MemoryMax=400M
TimeoutStartSec=5min
UNIT
cat >/etc/systemd/system/gouzu-updates.timer <<'UNIT'
[Unit]
Description=Refresh Gouzu stable releases
[Timer]
OnBootSec=2min
OnUnitActiveSec=30min
[Install]
WantedBy=timers.target
UNIT
cat >/etc/nginx/gouzu-updates.inc <<'NGINX'
location ^~ /updates/ {
    root /var/www/gouzu39;
    autoindex off;
    disable_symlinks on;
    limit_except GET { deny all; }
    add_header Cache-Control "no-store";
    add_header X-Content-Type-Options nosniff;
    limit_rate 2m;
}
NGINX
if ! grep -Fq 'include /etc/nginx/gouzu-updates.inc;' "$site"; then
    cp -p "$site" "$site.before-updates"
    sed -i '\|location = /v39/party|i\ include /etc/nginx/gouzu-updates.inc;' "$site"
    if ! nginx -t; then cp -p "$site.before-updates" "$site"; exit 1; fi
fi
nginx -t
systemctl reload nginx
systemctl daemon-reload
systemctl enable --now gouzu-updates.timer
if ! systemctl start gouzu-updates.service; then
    journalctl -u gouzu-updates -n 8 --no-pager
    echo UPDATE_CACHE_PENDING
    exit 1
fi
curl --noproxy '*' -fsS --max-time 10 --connect-to 39.106.220.73:443:127.0.0.1:443 https://39.106.220.73/updates/latest
echo
echo UPDATE_READY
GOUZU_INSTALL_UPDATES
