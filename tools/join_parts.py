#!/usr/bin/env python3
"""Reassemble the user's four ZIP-wrapped split 7z parts, validating the manifest."""
import argparse,hashlib,pathlib,zipfile,re
p=argparse.ArgumentParser();p.add_argument('parts',type=pathlib.Path);p.add_argument('output',type=pathlib.Path);a=p.parse_args()
parts=sorted(a.parts.glob('Persona Q*.7z.part*of04.zip'))
if len(parts)!=4:raise SystemExit('Expected four ZIP parts')
h=hashlib.sha256()
with zipfile.ZipFile(parts[0]) as z:manifest=dict(line.split(': ',1) for line in z.read('manifest.txt').decode().splitlines() if ': ' in line)
a.output.parent.mkdir(parents=True,exist_ok=True)
with a.output.open('wb') as o:
    for i,p in enumerate(parts,1):
        with zipfile.ZipFile(p) as z:
            n=next(n for n in z.namelist() if n.endswith(f'.part{i:02}'))
            with z.open(n) as f:
                while b:=f.read(8*1024*1024):o.write(b);h.update(b)
        print('joined',p.name)
if h.hexdigest()!=manifest['sha256'] or a.output.stat().st_size!=int(manifest['size']):raise SystemExit('Manifest mismatch')
print('SHA-256 verified:',h.hexdigest())
