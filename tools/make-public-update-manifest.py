#!/usr/bin/env python3
"""Generate the public release manifest from the exact release binaries."""
import argparse, hashlib, pathlib, re
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--build', type=int, required=True)
p.add_argument('--tag', required=True)
p.add_argument('--cia', type=pathlib.Path, default=pathlib.Path('fallout2-ce.cia'))
p.add_argument('--3dsx', dest='homebrew', type=pathlib.Path, default=pathlib.Path('fallout2-ce.3dsx'))
p.add_argument('--notes', required=True, type=pathlib.Path)
p.add_argument('--output', type=pathlib.Path, default=pathlib.Path('docs/update-manifest.txt'))
a=p.parse_args()
if not 1<=a.build<=999999999 or not re.fullmatch(r'[A-Za-z0-9_-][A-Za-z0-9._-]{0,63}',a.tag) or '..' in a.tag: p.error('Invalid build or tag')
fields=['F2CTR1',str(a.build),a.tag]; sums=[]
for path,name,magic in ((a.cia,'fallout2-ce.cia',b'\x20\x20\x00\x00'),(a.homebrew,'fallout2-ce.3dsx',b'3DSX')):
    data=path.read_bytes()
    if not 4<=len(data)<=32*1024*1024 or data[:4]!=magic: p.error('Invalid binary: '+str(path))
    digest=hashlib.sha256(data).hexdigest();fields.extend([str(len(data)),digest]);sums.append(digest+'  '+name)
notes=a.notes.read_text(encoding='ascii')
if any(c!='\n' and not 32<=ord(c)<=126 for c in notes): p.error('Notes must be printable ASCII')
manifest=' '.join(fields)+'\n'+notes.rstrip('\n')+'\n'
if len(manifest)>8192: p.error('Manifest too large')
a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_bytes(manifest.encode('ascii'))
a.output.with_name('SHA256SUMS.txt').write_bytes(('\n'.join(sums)+'\n').encode('ascii'))
print('Generated:',a.output,'and',a.output.with_name('SHA256SUMS.txt'))
