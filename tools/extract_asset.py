#!/usr/bin/env python3
"""Extract indexed CPK members, preserving game paths. No custom asset conversion."""
import argparse,csv,fnmatch,json,struct,pathlib
R=pathlib.Path(__file__).resolve().parents[1]
def crilayla(b):
    if b[:8]!=b'CRILAYLA':return b
    size,off=struct.unpack_from('<II',b,8);start=16+off
    if start+256>len(b):raise ValueError('bad CRILAYLA header')
    out=bytearray(size+256);out[:256]=b[start:start+256];i=start-1;bits=0;buf=0;j=len(out)-1
    def read(n):
        nonlocal i,bits,buf
        while bits<n:
            if i<16:raise ValueError('CRILAYLA bitstream exhausted')
            buf=(buf<<8)|b[i];i-=1;bits+=8
        bits-=n;v=(buf>>bits)&((1<<n)-1);buf&=(1<<bits)-1;return v
    while j>=256:
        if read(1):
            distance=read(13)+3;length=3
            for n in (2,3,5,8):
                x=read(n);length+=x
                if x!=(1<<n)-1:break
            else:
                while True:
                    x=read(8);length+=x
                    if x!=255:break
            if j+distance>=len(out) or j-length+1<256:raise ValueError('CRILAYLA backref bounds')
            for _ in range(length):out[j]=out[j+distance];j-=1
        else:out[j]=read(8);j-=1
    return bytes(out)
def main():
    p=argparse.ArgumentParser();p.add_argument('image',type=pathlib.Path);p.add_argument('pattern',nargs='+');p.add_argument('--out',type=pathlib.Path,default=R/'extracted/assets');p.add_argument('--stored',action='store_true',help='preserve compressed member bytes instead of decompressing');a=p.parse_args()
    rows=list(csv.DictReader((R/'config/cpk_files.csv').open()));rows=[r for r in rows if any(fnmatch.fnmatchcase(r['path'].lower(),s.lower()) for s in a.pattern)]
    if not rows:raise SystemExit('No matching assets')
    with a.image.open('rb') as f:
        for r in rows:
            path=pathlib.PurePosixPath(r['path']);dest=a.out/path
            if path.is_absolute() or '..' in path.parts:raise ValueError('unsafe archive path')
            f.seek(int(r['cci_offset']));b=f.read(int(r['stored_size']));assert len(b)==int(r['stored_size'])
            if not a.stored:
                b=crilayla(b)
                if len(b)!=int(r['extracted_size']):raise ValueError('decoded size mismatch: '+r['path'])
            dest.parent.mkdir(parents=True,exist_ok=True);dest.write_bytes(b);print(r['path'],len(b))
if __name__=='__main__':main()
