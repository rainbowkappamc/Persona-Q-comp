#!/usr/bin/env python3
"""Minimal unencrypted, unsigned homebrew CIA builder for this ARM ELF.
No retail game data or reference application code/assets are used.
Requires a homebrew-capable 3DS environment; not Nintendo signed.
"""
import hashlib, struct, pathlib, sys
romfs=pathlib.Path(sys.argv[3]).read_bytes() if len(sys.argv)>3 else b''
H=lambda x: hashlib.sha256(x).digest()
def align(x,n): return (x+n-1)//n*n
def pad(b,n): return bytes(b)+bytes(align(len(b),n)-len(b))
def put(b,o,f,*v): struct.pack_into(f,b,o,*v)
def setstr(b,o,s): b[o:o+len(s)]=s
TID=0x000400000f7a9d00
# Program segments from the freshly linked ELF, including page separation.
e=pathlib.Path(sys.argv[1]).read_bytes(); assert e[:7]==b'\x7fELF\x01\x01\x01'
assert struct.unpack_from('<H',e,18)[0]==40
entry,phoff=struct.unpack_from('<II',e,24); phsize,phnum=struct.unpack_from('<HH',e,42)
segments=[]
for i in range(phnum):
    typ,off,va,pa,fs,ms,fl,al=struct.unpack_from('<8I',e,phoff+i*phsize)
    if typ==1: segments.append((va,fs,ms,fl,e[off:off+fs]))
assert entry==0x100000 and len(segments)==3 and [x[3] for x in segments]==[5,4,6]
code=b''
for va,fs,ms,fl,raw in segments:
    assert va==entry+len(code)
    code+=pad(raw,0x1000)
# Standard NCCH extended header: SCI and access-control info.
ex=bytearray(0x800);setstr(ex,0,b'PQBOOT');ex[0xd]=0x02 # no BLZ compression; SD application
for off,(va,fs,ms,fl,raw) in zip((0x10,0x20,0x30),segments):
    put(ex,off,'<III',va,align(fs,0x1000)//0x1000,fs)
put(ex,0x1c,'<I',0x40000); put(ex,0x3c,'<I',segments[-1][2]-segments[-1][1]);put(ex,0x1c8,'<Q',TID)
# Standard Old 3DS system module dependencies (not game content).
mods=[0x24,0x15,0x34,0x16,0x26,0x17,0x18,0x27,0x28,0x1a,0x32,0x1b,0x1c,0x1d,0x29,0x1e,0x33,0x1f,0x20,0x2b,0x35,0x2c,0x2d,0x21,0x31,0x22,0x37,0x2e,0x23,0x2f]
for i,m in enumerate(mods):put(ex,0x40+i*8,'<Q',0x0004013000000002|(m<<8))
put(ex,0x200,'<Q',TID);put(ex,0x208,'<I',2);ex[0x20e:0x210]=bytes([0x04,0x30]);put(ex,0x210,'<H',0x009e) # affinity/system mode, priority, resource limit
# Read-only direct SDMC access and the service sessions used by the smoke test.
ex[0x238]=0x80
for i,n in enumerate((b'APT:U',b'gsp::Gpu',b'fs:USER',b'dsp::DSP',b'hid:USER')):setstr(ex,0x250+8*i,n)
# Standard application kernel capabilities, including IPC, sleep and handle operations.
cap=[0xf0fa9f4e,0xf1ffbfff,0xf2003fe7,
     0xff81ff50,0xff81ff58,0xff81ff70,0xff81ff78,0xff91f000,0xff91f600,
     0xff000100,0xfe000200,0xfc000221]
for i in range(28):put(ex,0x370+4*i,'<I',cap[i] if i<len(cap) else 0xffffffff)
ex[0x3f1]=1;ex[0x3ff]=2
# Access descriptor mirrors ACI; unsigned homebrew, no retail signature.
ex[0x600:0x800]=ex[0x200:0x400];ex[0x60e]=5;ex[0x60f]=0x18
# Generate SMDH metadata with the temporary Morgana icon.
smdh=bytearray(0x36c0);smdh[:4]=b'SMDH'
for i in range(12):
    p=8+0x200*i
    for off,s in [(0,'PQ Boot Proof'),(0x80,'C99 ARM11 runtime smoke test'),(0x180,'Persona-Q-comp')]:setstr(smdh,p+off,s.encode('utf-16le'))
put(smdh,0x2018,'<I',0x7fffffff);put(smdh,0x2028,'<I',0x101)
icon=pathlib.Path(__file__).with_name('art').joinpath('icon.rgb565').read_bytes()
assert len(icon)==0x1680
smdh[0x2040:0x36c0]=icon
# ExeFS entries are independently generated; no banner or RomFS.
fs=bytearray(0x200);payload=b''
for i,(name,data) in enumerate([(b'.code',code),(b'icon',bytes(smdh))]):
    setstr(fs,i*16,name);put(fs,i*16+8,'<II',len(payload),len(data));fs[0x1e0-i*32:0x200-i*32]=H(data);payload+=pad(data,0x200)
exe=bytes(fs)+payload
# NCCH/CXI, 0x200 media units.
n=bytearray(0x200);n[0x100:0x104]=b'NCCH';put(n,0x104,'<I',(0xa00+len(exe))//0x200);put(n,0x108,'<Q',TID);n[0x110:0x112]=b'00';put(n,0x112,'<H',2);put(n,0x118,'<Q',TID);setstr(n,0x150,b'CTR-P-PQBT');n[0x160:0x180]=H(ex[:0x400]);put(n,0x180,'<I',0x400);n[0x188:0x190]=bytes.fromhex('0000000001030007');put(n,0x1a0,'<III',5,len(exe)//512,1);n[0x1c0:0x1e0]=H(fs)
prefix=bytes(n)+bytes(ex)+exe
if romfs:
    assert romfs[:4]==b'IVFC' and len(romfs)%512==0
    off=align(len(prefix),4096); master=struct.unpack_from('<I',romfs,8)[0]; hash_size=align(0x60+master,512)
    put(n,0x104,'<I',(off+len(romfs))//512); n[0x18f]&=~2
    put(n,0x1b0,'<III',off//512,len(romfs)//512,hash_size//512); n[0x1e0:0x200]=H(romfs[:hash_size])
    prefix=bytes(n)+bytes(ex)+exe
    content=prefix+bytes(off-len(prefix))+romfs
    assert H(content[off:off+hash_size])==n[0x1e0:0x200]
else: content=prefix
assert len(content)%512==0
# Ticket and TMD are newly authored unsigned records (RSA2048 SHA256 envelope).
t=bytearray(0x350);put(t,0,'>I',0x10004);setstr(t,0x140,b'Root-CA00000003-XS0000000c');t[0x1bc]=1;put(t,0x1d0,'>Q',0x0004374a00000001);put(t,0x1dc,'>Q',TID)
# Standard one-content rights index (no title key encryption for plaintext content).
# The index structure describes content index 0 as permitted.
idx=bytes.fromhex('00010014000000ac00000014000100140000000000000028000000010000008400000084000300000000000001000000')
t[0x2a4:0x2a4+len(idx)]=idx
m=bytearray(0xb34);put(m,0,'>I',0x10004);setstr(m,0x140,b'Root-CA00000003-CP0000000b');m[0x180]=1;put(m,0x18c,'>Q',TID);put(m,0x194,'>I',0x40);put(m,0x1de,'>H',1)
rec=struct.pack('>IHHQ',1,0,0,len(content))+H(content);m[0xb04:0xb34]=rec
put(m,0x204,'>HH',0,1);m[0x208:0x228]=H(rec);m[0x1e4:0x204]=H(m[0x204:0xb04])
meta=bytearray(0x400)+smdh;meta[:0x180]=ex[0x40:0x1c0];put(meta,0x300,'<I',2)
cert=pathlib.Path(__file__).with_name('platform_cert_chain.bin').read_bytes();assert len(cert)==0xa00
head=bytearray(0x2020);put(head,0,'<IHHIIIIQ',len(head),0,0,len(cert),len(t),len(m),len(meta),len(content));head[0x20]=0x80
cia=b''.join(pad(x,64) for x in (head,cert,t,m,content))+bytes(meta)
out=pathlib.Path(sys.argv[2])
out.write_bytes(cia)
# Standalone NCCH for direct emulator loading (not a CIA installer).
out.with_suffix('.cxi').write_bytes(content)
# Verify the full nested chain against the freshly linked code, not just magic bytes.
assert H(content)==m[-32:] and H(m[0x204:0xb04])==m[0x1e4:0x204] and H(rec)==m[0x208:0x228]
assert H(ex[:0x400])==n[0x160:0x180] and H(fs)==n[0x1c0:0x1e0] and H(code)==fs[0x1e0:0x200]
assert content[0xc00:0xc00+len(code)]==code
assert ex[0x20c:0x212]==bytes.fromhex('000004309e00')
assert ex[0x60c:0x612]==bytes.fromhex('000005189e00')
assert bool(n[0x18f]&2)==(not romfs)
print(f'CIA built: {len(cia):,} bytes; title {TID:016X}; original ELF code {len(code):,} bytes; all content hashes verified')
