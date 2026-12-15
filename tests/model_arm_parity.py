#!/usr/bin/env python3
"""Execute original ARM/VFP instructions, fail closed on unsupported opcodes.
Run with original decompressed code.bin and extracted CGFX/BAM samples.
No retail bytes included in this test."""
import ctypes as C, hashlib, pathlib, struct, sys, random
code=pathlib.Path(sys.argv[1]).read_bytes()
assert hashlib.sha256(code).hexdigest()=='2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140'
MASK=0xffffffff; BASE=0x100000; STACK=0x900000; END=0xdead0000
class Mem:
    def __init__(self,asset=b'',initial=None): self.asset=asset; self.data=dict(initial or {});self.writes=[]
    def rd(self,a,n=4):
        if a in self.data:return self.data[a] & ((1<<(8*n))-1)
        if BASE<=a<=BASE+len(code)-4:return struct.unpack_from('<I',code,a-BASE)[0]
        if 0x2000000<=a<=0x2000000+len(self.asset)-4:return int.from_bytes(self.asset[a-0x2000000:a-0x2000000+n],'little')
        raise AssertionError(f'unmapped {a:08x}')
    def wr(self,a,v):self.data[a]=v&MASK;self.writes.append((a,v&MASK))
def execute(entry,args,m,regs=None,stop=END):
    r=[0]*16;r[:len(args)]=args;r[13]=STACK;r[14]=END;s=[0]*32;pc=entry;z=False
    if regs:
        for k,v in regs.items():r[k]=v
    for _ in range(1000):
        if pc==stop:return r[0]
        w=m.rd(pc);r[15]=pc+8;pc+=4;cond=w>>28
        assert cond in (0,1,14),hex(w)
        if (cond==0 and not z) or (cond==1 and z):continue
        if w&0x0ffffff0==0x012fff10:pc=r[w&15];continue
        if w&0x0e000000==0x0a000000:
            d=w&0xffffff;d=d-(1<<24) if d&0x800000 else d
            if w&(1<<24):r[14]=pc
            pc=(r[15]+d*4)&MASK;continue
        if w&0x0fff0000 in (0x092d0000,0x08bd0000):
            regs=[i for i in range(16) if w&(1<<i)]
            if w&(1<<20):
                for i in regs:r[i]=m.rd(r[13]);r[13]+=4
                if 15 in regs:pc=r[15]
            else:
                r[13]-=4*len(regs)
                for j,i in enumerate(regs):m.wr(r[13]+4*j,r[i])
            continue
        # VFP single register load/store, including PC-relative constants.
        if w&0x0f000f00==0x0d000a00:
            a=r[(w>>16)&15]+(w&255)*4*(1 if w&(1<<23) else -1);d=((w>>12)&15)*2+((w>>22)&1)
            if w&(1<<20):s[d]=m.rd(a)
            else:m.wr(a,s[d])
            continue
        # VFP move and store multiple, forms used by record initializer.
        if w&0x0fbf0fd0==0x0eb00a40:
            d=((w>>12)&15)*2+((w>>22)&1);src=(w&15)*2+((w>>5)&1);s[d]=s[src];continue
        if w&0x0fb00f00==0x0c800a00:
            a=r[(w>>16)&15];d=((w>>12)&15)*2+((w>>22)&1)
            for j in range(w&255):m.wr(a+j*4,s[d+j])
            continue
        # STRD immediate (ARM extra load/store encoding).
        if w&0x0ff000f0==0x01c000f0:
            a=(r[(w>>16)&15]+((w>>4)&0xf0)+(w&15))&MASK;d=(w>>12)&15
            m.wr(a,r[d]);m.wr(a+4,r[d+1]);continue
        # STMIA without writeback, used to emit consecutive PICA words.
        if w&0x0ff00000==0x08800000:
            a=r[(w>>16)&15]
            for j in range(16):
                if w&(1<<j):m.wr(a,r[j]);a+=4
            continue
        if w&0x0c000000==0x04000000:
            assert not w&(1<<25) and w&(1<<24),hex(w)
            a=(r[(w>>16)&15]+(w&4095)*(1 if w&(1<<23) else -1))&MASK;d=(w>>12)&15
            if w&(1<<20):r[d]=m.rd(a,1 if w&(1<<22) else 4)
            else:m.wr(a,r[d])
            if w&(1<<21):r[(w>>16)&15]=a
            continue
        assert w&0x0c000000==0,hex(w)
        op=(w>>21)&15;d=(w>>12)&15;x=r[(w>>16)&15]
        if w&(1<<25):
            v=w&255;rot=((w>>8)&15)*2;y=((v>>rot)|(v<<(32-rot)))&MASK
        else:
            assert w&0x10==0,hex(w)
            sh=(w>>7)&31;kind=(w>>5)&3
            if kind==0:y=(r[w&15]<<sh)&MASK
            elif kind==1:y=r[w&15]>>(sh or 32)
            else:raise AssertionError(hex(w))
        if op in (0,8):out=x&y
        elif op in (2,10):out=x-y
        elif op==4:out=x+y
        elif op==12:out=x|y
        elif op==13:out=y
        elif op==14:out=x&~y
        elif op==15:out=~y
        else:raise AssertionError(hex(w))
        out&=MASK
        if w&(1<<20):z=out==0
        if op not in (8,10):r[d]=out
    raise AssertionError('no return')
READ=C.CFUNCTYPE(C.c_uint32,C.c_void_p,C.c_uint32,C.c_uint)
WRITE=C.CFUNCTYPE(None,C.c_void_p,C.c_uint32,C.c_uint,C.c_uint32)
CALL=C.CFUNCTYPE(C.c_uint32,C.c_void_p,C.c_uint32,C.c_uint32,C.c_uint32)
class Runtime(C.Structure):_fields_=[('ctx',C.c_void_p),('read',READ),('write',WRITE),('call',CALL)]
lib=C.CDLL(str(pathlib.Path(sys.argv[2]).resolve()));cases=0
def check(name,entry,args,initial=None,asset=b'',void=False,flags=False):
    global cases
    a=Mem(asset,initial);b=Mem(asset,initial);expected=execute(entry,args,a)
    rd=READ(lambda _,p,n:b.rd(p,n));wr=WRITE(lambda _,p,n,v:b.wr(p,v));call=CALL(lambda *_:0);ctx=Runtime(None,rd,wr,call)
    f=getattr(lib,name);f.argtypes=([C.c_uint32]*len(args)) if flags else [C.POINTER(Runtime)]+[C.c_uint32]*len(args);f.restype=None if void else C.c_uint32
    result=f(*args) if flags else f(C.byref(ctx),*args)
    if not void:assert result==expected,(name,result,expected)
    assert [(p,v) for p,v in a.writes if not STACK-4096<=p<STACK]==b.writes,(name,a.writes,b.writes)
    cases+=1;return result
for i in range(64):
    v=(i&15)<<16 | ((i&16)<<17) | ((i&32)<<19) # irrelevant high bits too
    if i&16:v|=0x200000
    check('pq_model_flags',0x1818d8,[v],flags=True)
for v in [0,1,4,0xfffffffc,0x80000000,0x7fffffff]:check('pq_model_relative',0x328358,[0x800000],{0x800000:v})
for v in [0,1,0xffffffff,0x12345678]:
    check('pq_model_record_init',0x1809cc,[0x800000],{0x800000:v},void=True)
check('pq_model_identity',0x33a8b8,[0x800000],void=True)
check('pq_model_entry',0x1874ac,[0x800000,0],{0x800000:0x810000,0x810020:0})
for filename in sys.argv[3:]:
    asset=pathlib.Path(filename).read_bytes();root=0x2000000;wrap=0x800000
    off=check('pq_model_container',0x17d3b8,[root,0],asset=asset)-root
    assert asset[off:off+4]==b'CGFX';asset=asset[off:]
    n=check('pq_model_count',0x1878f4,[wrap],{wrap:root},asset)
    assert n<10000
    entries=[]
    for i in range(n):
        a=check('pq_model_entry',0x1874ac,[wrap,i],{wrap:root},asset);p=a-root;assert asset[p+4:p+8]==b'CMDL';entries.append(hex(p))
        shapes=check('pq_model_shape_count',0x187950,[wrap],{wrap:a},asset)
        meshes=check('pq_model_mesh_count',0x18bfd0,[wrap],{wrap:a},asset)
        assert shapes<1024 and meshes<1024
        check('pq_model_mesh_span',0x18a880,[wrap+16,wrap],{wrap:a},asset,void=True)
        for j in range(shapes):
            sh=check('pq_model_shape',0x187670,[wrap,j],{wrap:a},asset)
            assert asset[sh-root+4:sh-root+8]==b'SOBJ'
            attrs=check('pq_shape_attribute_count',0x187910,[wrap],{wrap:sh},asset)
            assert attrs<32
            check('pq_model_attribute_span',0x1829c4,[wrap+16,wrap],{wrap:sh},asset,void=True)
            check('pq_model_primitive_set_span',0x182bf4,[wrap+16,wrap],{wrap:sh},asset,void=True)
            def word(a):return struct.unpack_from('<I',asset,a-root)[0]
            def rel(a):return (a+word(a))&MASK
            for ps_i in range(word(sh+0x2c)):
                ps=rel(rel(sh+0x30)+ps_i*4)
                check('pq_model_primitive_span',0x1828f0,[wrap+16,wrap],{wrap:ps},asset,void=True)
                for pr_i in range(word(ps+12)):
                    pr=rel(rel(ps+16)+pr_i*4)
                    check('pq_model_face_span',0x1828b8,[wrap+16,wrap],{wrap:pr},asset,void=True)
            for k in range(attrs):
                at=check('pq_shape_attribute',0x1875a4,[wrap,k],{wrap:sh},asset)
                if word(at)==0x40000002:
                    d=check('pq_model_descriptor_count',0x187920,[wrap],{wrap:at},asset)
                    for j in range(d):check('pq_model_descriptor',0x1875d4,[wrap,j],{wrap:at},asset)
    print(pathlib.Path(filename).name,'CGFX offset',hex(off),'model count',n,'record offsets',','.join(entries))
# Compare the conditional 16-bit index setup block (initial packet fields
# already populated by 0048a290..0048a298). Check final memory, not stack.
for typ in (0x1401,0x1403,0x1405):
    for count in (0,1,6,7857,15714,0xffffffff):
        for off in (0,0x100,0x7fffffff):
            out=0x810000;face=0x820000;init={out:off,out+8:count,face:typ,face+8:count}
            a=Mem(initial=init);b=Mem(initial=init)
            execute(0x48a29c,[],a,{0:off,1:count,4:out,5:face},stop=0x48a2bc)
            rd=READ(lambda _,p,n:b.rd(p,n));wr=WRITE(lambda _,p,n,v:b.wr(p,v));call=CALL(lambda *_:0);rt=Runtime(None,rd,wr,call)
            f=lib.pq_model_index_fields;f.argtypes=[C.POINTER(Runtime),C.c_uint32,C.c_uint32,C.c_uint32];f.restype=None;f(C.byref(rt),out,face,off)
            assert a.data==b.data;cases+=1
print(f'{cases} original ARM/VFP parity cases passed')

# Original command writer, excluding external address conversion and buffer
# advance. Mode comes from the original table at 004d945c (or forced 6010).
for mode in range(3):
 for force in (0,1):
  for typ in (0x1401,0x1403):
   for count in (0,6,15714,0xffffffff):
    for off in (0,0x100,0x7fffffff):
     out=0x810000;face=0x820000;init={face:typ,face+4:mode,face+8:count}
     a=Mem(initial=init);b=Mem(initial=init)
     kind=0x6010 if force else a.rd(0x4d945c+4*mode)
     execute(0x48a290,[],a,{0:off,1:0xf0227,2:0xf0228,3:out+8,4:out,5:face,7:kind,9:0},stop=0x48a3a8)
     rd=READ(lambda _,p,n:b.rd(p,n));wr=WRITE(lambda _,p,n,v:b.wr(p,v));call=CALL(lambda *_:0);rt=Runtime(None,rd,wr,call)
     f=lib.pq_model_draw_packet;f.argtypes=[C.POINTER(Runtime)]+[C.c_uint32]*4;f.restype=C.c_uint32
     assert f(C.byref(rt),out,face,off,force)==1
     assert a.data==b.data,(mode,force,typ,count,off,[(hex(k),hex(v),hex(b.data.get(k,0))) for k,v in a.data.items() if b.data.get(k)!=v]);cases+=1
print(f'{cases} total original ARM/VFP parity cases, including 144 full draw-packet comparisons')
