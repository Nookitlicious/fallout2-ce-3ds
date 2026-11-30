#!/usr/bin/env python3
"""Serve only a manifest and two explicitly selected test binaries on a trusted LAN."""
import argparse, hashlib, http.server, ipaddress, pathlib, re, shutil, tempfile, functools
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--ip', required=True, help='PC LAN IPv4 address')
p.add_argument('--port', type=int, default=8000)
p.add_argument('--build', type=int, required=True)
p.add_argument('--tag', default='v3.0-beta1.1-testB')
p.add_argument('--cia', type=pathlib.Path, required=True)
p.add_argument('--3dsx', dest='homebrew', type=pathlib.Path, required=True)
p.add_argument('--notes', type=pathlib.Path, help='ASCII release notes (max 7000 bytes)')
p.add_argument('--bad-hash', action='store_true', help='Intentionally fail integrity check')
p.add_argument('--manifest-only', type=pathlib.Path, help='Write manifest to this file; do not start server')
a=p.parse_args()
try: ip=ipaddress.IPv4Address(a.ip)
except ValueError: p.error('Use a private IPv4 address')
if not any(ip in ipaddress.IPv4Network(net) for net in ('10.0.0.0/8','172.16.0.0/12','192.168.0.0/16')): p.error('Private LAN only')
if not 1<=a.port<=65535 or not 1<=a.build<=999999999 or not re.fullmatch(r'[A-Za-z0-9_-][A-Za-z0-9._-]{0,63}',a.tag) or '..' in a.tag: p.error('Invalid port, build or tag')
with tempfile.TemporaryDirectory(prefix='fallout2-update-') as tmp:
    root=pathlib.Path(tmp); fields=['F2CTR1',str(a.build),a.tag]
    for path,name,magic in ((a.cia,'fallout2-ce.cia',b'\x20\x20\x00\x00'),(a.homebrew,'fallout2-ce.3dsx',b'3DSX')):
        dest=root/name; shutil.copyfile(path,dest); data=dest.read_bytes()
        if not 4<=len(data)<=32*1024*1024 or data[:4]!=magic: p.error('Invalid binary: '+str(path))
        fields.extend([str(len(data)), '0'*64 if a.bad_hash else hashlib.sha256(data).hexdigest()])
    notes=a.notes.read_text(encoding='ascii') if a.notes else 'Alpha 10.1 updater test.\nPersistent update notice.\nOriginal Pip-Boy artwork.\nDownload verification and changelog.\n'
    if len(notes)>7000 or any(ord(c)<32 and c not in '\r\n' for c in notes): p.error('Invalid notes')
    manifest=' '.join(fields)+'\n'+notes
    if a.manifest_only:
        a.manifest_only.write_text(manifest,encoding='ascii'); print('Manifest written:',a.manifest_only); raise SystemExit(0)
    (root/'update-manifest.txt').write_text(manifest,encoding='ascii')
    config=pathlib.Path('updater-test.txt'); config.write_text(f'http://{ip}:{a.port}\n',encoding='ascii')
    print('Copy',config.resolve(),'to sd:/3ds/fallout2/updater-test.txt')
    print(f'Serving test build {a.build} at http://{ip}:{a.port}; Ctrl+C stops server.',flush=True)
    handler=functools.partial(http.server.SimpleHTTPRequestHandler,directory=tmp)
    with http.server.ThreadingHTTPServer((str(ip),a.port),handler) as server:
        try: server.serve_forever()
        except KeyboardInterrupt: pass
