#!/usr/bin/env python3
"""Read the original US Persona Q decrypted CCI or CIA, without changing it."""
import hashlib
import struct as s
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent
REPO=ROOT.parents[1]
sys.path.insert(0,str(REPO/'tools'))
from inspect_cci import read, u32, u64, align, packet
from extract_asset import crilayla
TITLE=0x0004000000123400
# These are the two displayed textures and the three existing decoder smoke samples.
PATHS=('title/fiction.ctpk','battle/panel/bokosuka/cutin_001.ctpk',
       'battle/panel/bustup/btl_face_001.ctpk','effect/be_0001.stex','font/f09_001.tmx')

def find_rom():
    files=sorted(p for p in (REPO/'baserom').iterdir() if p.is_file() and p.suffix.lower() in ('.cci','.3ds','.cia'))
    if len(files)!=1: raise ValueError('Put exactly one decrypted US Persona Q .cci/.3ds/.cia in baserom/, or specify --rom PATH.')
    return files[0]

def ncch(f,size):
    h=read(f,0,512)
    if h[0x100:0x104]==b'NCSD':
        unit=512<<h[0x18e];o,n=s.unpack_from('<II',h,0x120);base=o*unit;limit=base+n*unit
    else:
        # CIA header, then 64-byte aligned certificate, ticket, TMD and contents.
        hs,typ,ver,cert,tik,tmd,meta,total=s.unpack_from('<IHHIIIIQ',h)
        if hs<0x2020 or hs>size or typ!=0 or tmd<0x200: raise ValueError('Expected decrypted CCI/3DS or CIA')
        tmdo=align(align(align(hs,64)+cert,64)+tik,64);t=read(f,tmdo,tmd)
        sig=s.unpack_from('>I',t)[0];body={0x10000:0x240,0x10001:0x140,0x10002:0x80,0x10003:0x240,0x10004:0x140,0x10005:0x80}.get(sig)
        if body is None or len(t)<body+0x9c4: raise ValueError('Unsupported CIA TMD')
        if s.unpack_from('>Q',t,body+0x4c)[0]!=TITLE: raise ValueError('Not the original US Persona Q CIA')
        count=s.unpack_from('>H',t,body+0x9e)[0];p=body+0x9c4;cursor=align(tmdo+tmd,64);bitmap=read(f,0x20,0x2000);base=None
        if p+count*48>len(t): raise ValueError('Truncated CIA content records')
        for i in range(count):
            ident,index,flags,n=s.unpack_from('>IHHQ',t,p+i*48)
            if not bitmap[index//8]&(0x80>>(index%8)): continue
            if cursor+n>size: raise ValueError('Truncated CIA content')
            if index==0:
                if flags&1: raise ValueError('Encrypted CIA content: supply a decrypted dump')
                base=cursor;limit=cursor+n;break
            cursor+=n
        if base is None: raise ValueError('CIA has no main content (index 0)')
    if base<0 or limit>size or limit-base<512: raise ValueError('Invalid NCCH bounds')
    n=read(f,base,512)
    if n[0x100:0x104]!=b'NCCH' or u64(n,0x118)!=TITLE: raise ValueError('Not original US Persona Q main NCCH')
    if not n[0x18f]&4: raise ValueError('Encrypted NCCH: supply a decrypted dump')
    unit=512<<n[0x18e];rbase=base+u32(n,0x1b0)*unit;rlen=u32(n,0x1b4)*unit
    if not rlen or rbase+rlen>limit: raise ValueError('Invalid RomFS bounds')
    return rbase,rlen

def get_cpk(f,rbase,rlen):
    rh=read(f,rbase,0x60)
    if rh[:4]!=b'IVFC': raise ValueError('Invalid RomFS IVFC')
    shift=u32(rh,0x4c)
    if not 9<=shift<=20: raise ValueError('Invalid RomFS block size')
    l3=rbase+align(0x60+u32(rh,8),1<<shift)
    hs,dh,ds,dm,dms,fh,fhs,fm,fms,fd=s.unpack('<10I',read(f,l3,40))
    if hs!=40 or l3+fm+fms>rbase+rlen or l3+dm+dms>rbase+rlen: raise ValueError('Invalid RomFS metadata')
    root=read(f,l3+dm,24);fi=u32(root,12);files=read(f,l3+fm,fms);seen=set()
    while fi!=0xffffffff:
        if fi in seen or fi+32>len(files): raise ValueError('Invalid RomFS file chain')
        seen.add(fi);parent,nxt,off,n,link,ln=s.unpack_from('<IIQQII',files,fi)
        name=files[fi+32:fi+32+ln].decode('utf-16le')
        if name=='data.cpk':
            base=l3+fd+off
            if base+n>rbase+rlen: raise ValueError('CPK exceeds RomFS')
            return base,n
        fi=nxt
    raise ValueError('Missing original RomFS/data.cpk')

def prepare(image,assets,stored):
    with image.open('rb') as f:
        base,n=get_cpk(f,*ncch(f,image.stat().st_size))
        header=packet(f,base,0,b'CPK ')[0];toc=header['TocOffset'];origin=min(toc,header['ContentOffset'])
        rows=packet(f,base,toc,b'TOC ');index={}
        for row in rows:
            path='/'.join(x for x in (row.get('DirName'),row.get('FileName')) if x and x!='<NULL>')
            if path in PATHS:
                if path in index: raise ValueError('Duplicate asset '+path)
                index[path]=row
        for path in PATHS:
            if path not in index: raise ValueError('Missing '+path)
            row=index[path];offset=origin+row['FileOffset'];length=row['FileSize']
            if offset+length>n: raise ValueError('CPK member exceeds archive')
            compressed=read(f,base+offset,length);raw=crilayla(compressed)
            if len(raw)!=row['ExtractSize']: raise ValueError('Decoded size mismatch: '+path)
            dst=assets/path;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(raw)
            if compressed.startswith(b'CRILAYLA'):
                dst=stored/path;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(compressed)
            print(path, length, '->',len(raw), 'SHA256',hashlib.sha256(raw).hexdigest())
    (assets/'boot.bin').write_bytes(b'PQOK')

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('rom',type=Path,nargs='?');p.add_argument('--assets',type=Path,required=True);p.add_argument('--stored',type=Path,required=True);a=p.parse_args()
    prepare(a.rom or find_rom(),a.assets,a.stored)
