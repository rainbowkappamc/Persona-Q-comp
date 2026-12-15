#!/usr/bin/env python3
"""Pack files verbatim into PQASSET1; deterministic, no compression or embedded game data."""
import pathlib, struct, sys, shutil
root=pathlib.Path(sys.argv[1]); out=pathlib.Path(sys.argv[2]); files=[]
for p in sorted(root.rglob('*')):
    if p.is_file():
        name=p.relative_to(root).as_posix().encode('utf-8')
        if len(name)>=120 or b'\0' in name: raise ValueError('Asset path too long: '+str(p))
        files.append((p,name,p.stat().st_size))
start=16+128*len(files); total=start+sum(f[2] for f in files)
if total>0xffffffff: raise ValueError('Archive exceeds 32-bit size')
with out.open('wb') as w:
    w.write(struct.pack('<8sII',b'PQASSET1',len(files),total)); offset=start
    for p,name,size in files:
        w.write(struct.pack('<120sII',name,offset,size)); offset+=size
    for p,name,size in files:
        with p.open('rb') as r: shutil.copyfileobj(r,w)
assert out.stat().st_size==total
print(f'Assets: {len(files)} files, {total} bytes')
