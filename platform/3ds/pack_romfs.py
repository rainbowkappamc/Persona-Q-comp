#!/usr/bin/env python3
"""Build a standard CPK (uncompressed members) and IVFC RomFS, like retail PQ."""
from pathlib import Path
import struct as s
import hashlib
import sys

def al(n,a): return (n+a-1)&~(a-1)
def pad(b,a): return b+bytes(al(len(b),a)-len(b))
def utf(name,cols,rows):
    strings=bytearray(); offsets={}
    def st(v):
        if v not in offsets:
            offsets[v]=len(strings);strings.extend(v.encode()+b'\0')
        return offsets[v]
    nm=st(name); schema=b''.join(bytes([0x50|t])+s.pack('>I',st(n)) for n,t in cols)
    formats={2:'H',4:'I',6:'Q',10:'I'}
    data=b''.join(s.pack('>'+formats[t],st(v) if t==10 else v) for row in rows for (_,t),v in zip(cols,row))
    rowlen=sum(s.calcsize('>'+formats[t]) for _,t in cols); ro=32+len(schema); so=ro+len(data); do=so+len(strings)
    return b'@UTF'+s.pack('>IIIIIHHI',do-8,ro-8,so-8,do-8,nm,len(cols),rowlen,len(rows))+schema+data+strings

def packet(magic,t):return magic+s.pack('<IQ',255,len(t))+t

def cpk(root):
    files=[]
    for p in sorted(root.rglob('*')):
        if not p.is_file(): continue
        name=p.relative_to(root).as_posix(); raw=p.read_bytes(); stored=root.parent/'cpk_stored'/name
        b=stored.read_bytes() if stored.is_file() else raw
        if stored.is_file(): assert b[:8]==b'CRILAYLA' and s.unpack_from('<I',b,8)[0]+256==len(raw)
        files.append((name,b,len(raw)))
    cols=[('DirName',10),('FileName',10),('FileSize',4),('ExtractSize',4),('FileOffset',6),('ID',4)]
    def toc(start):
        rows=[]; off=start; chunks=[]
        for i,(name,data,decoded_size) in enumerate(files):
            d,_,n=name.rpartition('/');rows.append((d,n,len(data),decoded_size,off-0x800,i)); chunks.append(pad(data,0x800));off+=al(len(data),0x800)
        return packet(b'TOC ',utf('CpkTocInfo',cols,rows)),b''.join(chunks)
    table,discard=toc(0x800); del discard; start=al(0x800+len(table),0x800); table,payload=toc(start)
    hdr=packet(b'CPK ',utf('CpkHeader',[('ContentOffset',6),('ContentSize',6),('TocOffset',6),('TocSize',6),('Files',4),('Align',2),('Sorted',2),('Version',2),('Revision',2),('CpkMode',4),('Codec',4)],[(start,len(payload),0x800,len(table),len(files),0x800,1,7,2,1,0)]))
    assert len(hdr)<=0x7fa
    return hdr+bytes(0x7fa-len(hdr))+b'(c)CRI'+table+bytes(start-0x800-len(table))+payload

def hashes(b): return b''.join(hashlib.sha256(b[i:i+4096]).digest() for i in range(0,len(b),4096))
def romfs(data):
    # Same root directory and one-file Level 3 metadata as the original game.
    # Filename hash for parent offset zero, UTF16 data.cpk.
    h=123456789
    for c in 'data.cpk':h=((h>>5)|(h<<27)&0xffffffff)^ord(c)
    dh=s.pack('<3I',0,0xffffffff,0xffffffff)
    dm=s.pack('<6I',0,0xffffffff,0xffffffff,0,0xffffffff,0)
    buckets=[0xffffffff]*3;buckets[h%3]=0;fh=s.pack('<3I',*buckets)
    fm=s.pack('<IIQQII',0,0xffffffff,0,len(data),0xffffffff,16)+'data.cpk'.encode('utf-16le')
    l3=s.pack('<10I',40,40,12,52,24,76,12,88,48,144)+dh+dm+fh+fm+bytes(8)+data
    l2=hashes(pad(l3,4096));l1=hashes(pad(l2,4096));master=hashes(pad(l1,4096))
    head=b'IVFC'+s.pack('<II',0x10000,len(master)); off=0
    for level in (l1,l2,l3):
        head+=s.pack('<QQII',off,len(level),12,0);off+=al(len(level),4096)
    head+=s.pack('<III',0x5c,0,0);assert len(head)==0x60
    result=pad(head+master,4096)+pad(l3,4096)+pad(l1,4096)+pad(l2,4096)
    # Verify each physical hash tree layer and raw payload location.
    assert hashes(pad(l3,4096))==l2 and hashes(pad(l2,4096))==l1 and hashes(pad(l1,4096))==master
    assert result[4096+144:4096+144+len(data)]==data
    return result
if __name__=='__main__':
    data=cpk(Path(sys.argv[1]));Path(sys.argv[2]).write_bytes(romfs(data)); print('RomFS: data.cpk, %d bytes'%len(data))
