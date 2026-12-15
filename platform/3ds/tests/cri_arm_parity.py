#!/usr/bin/env python3
"""Compare translated loader routines with original USA ARM instructions.
Uses a small fail-closed interpreter, not a 3DS emulator. Original strcmp and
64-bit division calls are ABI hooks; no retail executable bytes are bundled.
Usage: python cri_arm_parity.py path/to/original/code.bin [path/to/original.awb]
"""
import ctypes as C, hashlib, pathlib, struct, sys, subprocess, tempfile, random, os
code=pathlib.Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(code).hexdigest()=='2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140'
BASE=0x100000; MASK=0xffffffff; END=0xdead0000; BUF=0x2000000; OUT=0x3000000; STACK=0x4001000
class Mem:
    def __init__(self):self.d={}
    def put(self,a,b):self.d.update((a+i,v) for i,v in enumerate(b))
    def wr(self,a,v,n=4):self.put(a,(v&((1<<(8*n))-1)).to_bytes(n,'little'))
    def rd(self,a,n=4):
        if BASE<=a<=BASE+len(code)-n:return int.from_bytes(code[a-BASE:a-BASE+n],'little')
        return int.from_bytes(bytes(self.d[a+i] for i in range(n)),'little')
    def string(self,a):
        b=bytearray()
        while self.rd(a,1):b.append(self.rd(a,1));a+=1
        return bytes(b)
def arm(entry,args,m,initial=None,stop=END):
    r=[0]*16;r[:len(args)]=args;r[13]=STACK;r[14]=END
    if initial:
        for k,v in initial.items():r[k]=v
    N=Z=V=carry=False;pc=entry
    def signed(x):return x if x<0x80000000 else x-0x100000000
    def shift(v,kind,n):
        if kind==0:return (v<<n)&MASK
        if kind==1:return v>>(n or 32)
        if kind==2:return (signed(v)>>(n or 32))&MASK
        assert n;return ((v>>n)|(v<<(32-n)))&MASK
    for _ in range(10000):
        if pc==stop:return r
        if pc==0x3386a4: # strcmp, called by 0031BCB0
            a,b=m.string(r[0]),m.string(r[1]);r[0]=(0 if a==b else 1 if a>b else -1)&MASK;pc=r[14];continue
        if pc==0x32e180: # original unsigned division ABI (nonnegative operands here)
            x=(r[1]<<32)|r[0];q=x//r[2];r[0]=q&MASK;r[1]=q>>32;pc=r[14];continue
        w=m.rd(pc);old=pc;r[15]=pc+8;pc+=4;c=w>>28
        active=[Z,not Z,carry,not carry,N,not N,V,not V,carry and not Z,not carry or Z,N==V,N!=V,not Z and N==V,Z or N!=V,True,False][c]
        if not active or w==0xe320f000:continue
        def setr(k,v):
            nonlocal pc
            r[k]=v&MASK
            if k==15:pc=r[k]
        if w&0x0ffffff0==0x012fff10:pc=r[w&15];continue
        if w&0x0e000000==0x0a000000:
            d=w&0xffffff;d=(d^0x800000)-0x800000
            if w&(1<<24):r[14]=pc
            pc=(r[15]+d*4)&MASK;continue
        if w&0x0e000000==0x08000000:
            rn=(w>>16)&15;regs=[i for i in range(16) if w&(1<<i)];base=r[rn];up=bool(w&(1<<23));pre=bool(w&(1<<24));a=base+(4 if pre else 0) if up else base-4*len(regs)+(0 if pre else 4)
            for k in regs:
                if w&(1<<20):setr(k,m.rd(a))
                else:m.wr(a,r[k])
                a+=4
            if w&(1<<21):r[rn]=(base+(4 if up else -4)*len(regs))&MASK
            continue
        if w&0x0fff0ff0==0x06ff0070: # UXTH
            setr((w>>12)&15,r[w&15]&65535);continue
        if w&0x0fff0ff0 in (0x06bf0f30,0x06bf0fb0): # REV / REV16
            v=r[w&15];kind=w&0x0fff0ff0
            setr((w>>12)&15,int.from_bytes(v.to_bytes(4,'little'),'big') if kind==0x06bf0f30 else ((v&0xff00ff)<<8)|((v>>8)&0xff00ff));continue
        if w&0x0f8000f0==0x00800090: # UMULL
            v=r[w&15]*r[(w>>8)&15];setr((w>>12)&15,v);setr((w>>16)&15,v>>32);continue
        if w&0x0fc000f0==0x00000090: # MUL/MLA
            v=r[w&15]*r[(w>>8)&15];v+=r[(w>>12)&15] if w&(1<<21) else 0;setr((w>>16)&15,v);continue
        if w&0x0e000090==0x00000090: # halfword load/store, immediate or register
            assert w&(1<<24) and not w&(1<<21),hex(old)
            d=(w>>12)&15;off=(((w>>8)&15)<<4)|(w&15) if w&(1<<22) else r[w&15];a=(r[(w>>16)&15]+off*(1 if w&(1<<23) else -1))&MASK
            kind=(w>>5)&3
            if kind==1 and w&(1<<20):setr(d,m.rd(a,2))
            elif kind==1:m.wr(a,r[d],2)
            elif kind==2 and not w&(1<<20):setr(d,m.rd(a));setr(d+1,m.rd(a+4)) # LDRD
            else:raise AssertionError((hex(old),hex(w)))
            continue
        if w&0x0c000000==0x04000000:
            assert w&(1<<24) and not w&(1<<21),hex(old)
            d=(w>>12)&15;off=shift(r[w&15],(w>>5)&3,(w>>7)&31) if w&(1<<25) else w&4095;a=(r[(w>>16)&15]+off*(1 if w&(1<<23) else -1))&MASK;n=1 if w&(1<<22) else 4
            if w&(1<<20):setr(d,m.rd(a,n))
            else:m.wr(a,r[d],n)
            continue
        assert w&0x0c000000==0,(hex(old),hex(w))
        op=(w>>21)&15;d=(w>>12)&15;x=r[(w>>16)&15]
        if w&(1<<25):v=w&255;rot=2*((w>>8)&15);y=((v>>rot)|(v<<(32-rot)))&MASK
        else:
            assert not w&16,(hex(old),hex(w));y=shift(r[w&15],(w>>5)&3,(w>>7)&31)
        if op in (0,8):v=x&y
        elif op in (2,10):v=x-y
        elif op==3:v=y-x
        elif op in (4,11):v=x+y
        elif op==5:v=x+y+int(carry)
        elif op==12:v=x|y
        elif op==13:v=y
        elif op==14:v=x&~y
        elif op==15:v=~y
        else:raise AssertionError((hex(old),hex(w)))
        value=v&MASK
        if w&(1<<20):
            N=bool(value&0x80000000);Z=value==0
            if op in (2,10):carry=x>=y;V=bool((x^y)&(x^value)&0x80000000)
            if op in (4,11):carry=v>MASK;V=bool((~(x^y))&(x^value)&0x80000000)
        if op not in (8,10,11):setr(d,value)
    raise AssertionError(f'no return {pc:x}')
root=pathlib.Path(__file__).resolve().parents[1]
wrapper='''#include "pq_cri_original.h"
#include "src/runtime/cpk.c"
int idx(const uint8_t *p,uint32_t n,uint32_t w,uint32_t id){return pq_cri_awb_index(p,n,w,id);}
void range(const uint8_t *p,uint32_t w,uint32_t i,uint32_t a,uint32_t *o,uint32_t *n){pq_cri_awb_range(p,w,i,a,o,n);}
int findcol(const char **names,uint32_t n,const char *needle){Utf u={0};uint32_t pos=0;u.size=sizeof(table);u.ncols=n;for(uint32_t i=0;i<n;i++){u.cols[i].name=pos;const char *q=names[i];while(*q)table[pos++]=*q++;table[pos++]=0;}const Column *c=column(&u,needle);return c?(int)(c-u.cols):-1;}
uint32_t getval(const uint8_t *p,uint32_t stride,uint32_t rows,uint32_t row,uint32_t off,uint32_t type,uint32_t constant){Utf u={0};Column c={0};uint32_t v=0;u.rows=16;u.rowlen=stride;u.count=rows;c.type=type;c.storage=constant?0x30:0x50;c.pos=constant?16+off:off;for(uint32_t i=0;i<stride*rows;i++)table[16+i]=p[i];return colval(&u,&c,row,&v)?0xffffffffu:v;}
'''
with tempfile.TemporaryDirectory() as td:
    td=pathlib.Path(td);(td/'wrap.c').write_text(wrapper);subprocess.run([os.environ.get('CC','cc'),'-std=c99','-O2','-shared','-fPIC','-I'+str(root),'-I'+str(root/'include'),str(td/'wrap.c'),'-o',str(td/'lib.so')],check=True);lib=C.CDLL(str(td/'lib.so'))
    lib.idx.argtypes=[C.c_char_p,C.c_uint32,C.c_uint32,C.c_uint32];lib.idx.restype=C.c_int32
    lib.range.argtypes=[C.c_char_p,C.c_uint32,C.c_uint32,C.c_uint32,C.POINTER(C.c_uint32),C.POINTER(C.c_uint32)]
    lib.findcol.argtypes=[C.POINTER(C.c_char_p),C.c_uint32,C.c_char_p];lib.findcol.restype=C.c_int
    lib.getval.argtypes=[C.c_char_p]+[C.c_uint32]*6;lib.getval.restype=C.c_uint32
    cases=0;rng=random.Random(992)
    def verify_bank(header,ids,offsets,targets):
        global cases
        n=int.from_bytes(header[8:12],'little');iw=header[6];ow=header[5];al=int.from_bytes(header[12:14],'little');m=Mem();m.put(BUF,header+ids+offsets);m.put(STACK-128,bytes(128))
        for id in targets:
            r=arm(0x4ae074,[],m,{4:BUF,5:id&MASK,6:OUT,13:STACK-32},stop=0x4bc694);orig=C.c_int32(r[1]).value
            got=lib.idx(ids,n,iw,id);assert got==orig,(id,orig,got)
            if got>=0:
                r=arm(0x4bc694,[BUF,got,OUT],m);assert r[0]==1
                a=C.c_uint32();b=C.c_uint32();lib.range(offsets,ow,got,al,C.byref(a),C.byref(b));assert (a.value,b.value)==(m.rd(OUT+8),m.rd(OUT+4)),(id,a.value,b.value,m.rd(OUT+8),m.rd(OUT+4));assert m.rd(OUT)==id and m.rd(OUT+12)==0
            cases+=1
    for iw in (2,4):
      for ow in (2,4):
       for n in (1,2,3,16,75):
        vals=sorted(rng.sample(range(0,3000),n));al=32;offs=[2048+i*320+rng.randrange(32) for i in range(n+1)];hdr=b'AFS2'+bytes([1,ow,iw,0])+struct.pack('<IHH',n,al,0);ids=b''.join(v.to_bytes(iw,'little') for v in vals);offsets=b''.join(v.to_bytes(ow,'little') for v in offs);verify_bank(hdr,ids,offsets,vals+[0,3001,-1]+[v+1 for v in vals])
    if len(sys.argv)>2:
        with open(sys.argv[2],'rb') as f:
            hdr=f.read(16);n=int.from_bytes(hdr[8:12],'little');iw=hdr[6];ow=hdr[5];ids=f.read(n*iw);offsets=f.read((n+1)*ow)
        verify_bank(hdr,ids,offsets,[int.from_bytes(ids[i:i+iw],'little') for i in range(0,len(ids),iw)])
    print('AWB search and offset parity:',cases)
    colcases=0
    for n in range(1,17):
        names=[('Col%02d'%i).encode() for i in range(n)];m=Mem();m.wr(BUF+0x2c,n,2);m.wr(BUF+0x34,BUF+0x1000)
        for i,name in enumerate(names):a=BUF+0x4000+i*64;m.put(a,name+b'\0');m.wr(BUF+0x1000+i*40+4,a)
        for needle in names+[b'absent']:
            m.put(BUF+0x8000,needle+b'\0');r=arm(0x31bcb0,[BUF,BUF+0x8000],m);assert C.c_int32(r[0]).value==lib.findcol((C.c_char_p*n)(*names),n,needle);colcases+=1
    print('UTF column search parity:',colcases)
    valcases=0
    for typ in range(8):
      width=(1,1,2,2,4,4,8,8)[typ];stride=16;rows=4;off=4
      for const in (0,1):
       for row in range(rows):
        val=rng.randrange(1<<min(width*8,32));data=bytearray(stride*rows);where=off if const else row*stride+off;data[where:where+width]=val.to_bytes(width,'big');m=Mem();m.put(BUF+0x2000,data);m.wr(BUF+0x24,BUF+0x2000);m.wr(BUF+0x2e,stride,2);m.wr(BUF+0x30,rows);m.wr(BUF+0x34,BUF+0x1000);m.put(BUF+0x1000,bytes(40));m.wr(BUF+0x1000,typ,1);m.wr(BUF+0x1008,const,1);m.wr(BUF+0x1009,1-const,1);m.wr(BUF+0x100a,off,2);m.wr(BUF+0x1018,val);m.wr(BUF+0x101c,0)
        r=arm(0x311cd4 if width<8 else 0x311db0,[BUF,row,0],m);got=lib.getval(bytes(data),stride,rows,row,off,typ,const);assert got==r[0],(typ,const,row,got,r[0]);valcases+=1
    print('UTF numeric row/constant parity:',valcases)
