"""Print a self-contained installer. The IP is provided at packaging time only."""
from pathlib import Path
import ipaddress, json, sys
base = Path(__file__).resolve().parent
ip = ipaddress.IPv4Address(sys.argv[1])
if not ip.is_global or ip.is_multicast:
    sys.exit('Specify the public IPv4 address of the game server')
ws = json.loads((base.parent/'package-lock.json').read_text())['packages']['node_modules/ws']
script = (base/'setup.sh.in').read_text()
for name, text in {
    'IP':str(ip), 'WS_VERSION':ws['version'], 'WS_SUM':ws['integrity'].split('sha512-')[1],
    'HUB':(base.parent/'hub.mjs').read_text(), 'SERVER':(base.parent/'server.mjs').read_text(),
    'PROBE':(base/'probe.cjs').read_text()
}.items():
    script = script.replace('@@'+name+'@@', text.rstrip())
assert '@@' not in script
print('# Gouzu Ubuntu 24.04 | Copy the entire file')
print("sudo -n /bin/bash <<'GOUZU_INSTALL_END'")
print(script.rstrip())
print('GOUZU_INSTALL_END')
