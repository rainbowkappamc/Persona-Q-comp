#!/usr/bin/env python3
"""Execute the original ARM leaf instructions for three routines; compare native C99 writes/results.
This is a deliberately limited instruction interpreter, not a 3DS emulator.
"""
import ctypes as c
import hashlib, pathlib, struct, sys
root=pathlib.Path(__file__).resolve().parents[1]
code=(root/'extracted/exefs/code.bin').read_bytes()
assert hashlib.sha256(code).hexdigest()=='2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140'
MASK=0xffffffff
READ=c.CFUNCTYPE(c.c_uint32,c.c_void_p,c.c_uint32,c.c_uint)
WRITE=c.CFUNCTYPE(None,c.c_void_p,c.c_uint32,c.c_uint,c.c_uint32)
CALL=c.CFUNCTYPE(c.c_uint32,c.c_void_p,c.c_uint32,c.c_uint32,c.c_uint32)
class Runtime(c.Structure):
    _fields_=[('ctx',c.c_void_p),('read',READ),('write',WRITE),('call',CALL)]
def arm(entry,initial):
    m=dict(initial); r=[0]*16; z=False; pc=entry
    def rd(a):
        if 0x100000<=a<0x4ca000:return struct.unpack_from('<I',code,a-0x100000)[0]
        return m.get(a,0)
    for _ in range(32):
        w=rd(pc); r[15]=pc+8; pc+=4; cond=w>>28
        assert cond in (0,1,14),hex(w)
        if (cond==0 and not z) or (cond==1 and z):continue
        if w&0x0fffffff==0x012fff1e:return r[0],m
        if w&0x0c000000==0x04000000:
            assert w&0x03e00000==0x01800000 or w&0x03e00000==0x01900000 or w&0x03e00000==0x01000000 or w&0x03e00000==0x01100000,hex(w)
            a=(r[(w>>16)&15]+(w&4095)*(1 if w&(1<<23) else -1))&MASK; d=(w>>12)&15
            if w&(1<<20):r[d]=rd(a)
            else:m[a]=r[d]
            continue
        assert w&0x0e000000==0x02000000,hex(w)
        op=(w>>21)&15; d=(w>>12)&15; x=r[(w>>16)&15]; rot=2*((w>>8)&15); v=w&255; y=((v>>rot)|(v<<(32-rot)))&MASK
        if op==0:out=x&y
        elif op==4:out=(x+y)&MASK
        elif op==10:out=(x-y)&MASK
        elif op==11:out=(x+y)&MASK
        elif op==13:out=y
        else:raise AssertionError(hex(w))
        if w&(1<<20):z=(out==0)
        if op not in (10,11):r[d]=out
    raise AssertionError('no return')
lib=c.CDLL(str(pathlib.Path(sys.argv[1]).resolve()))
cases=0
for name,entry,inputs,has_return in [('pq_counter_tick',0x10179c,[{0x5271c0:0x2000000,0x2000004:v} for v in (0,1,0xfffffffe,MASK)],False),('pq_buffer_init',0x103490,[{}, {0x549034:1,0x549038:2}],False),('pq_mode_is_six',0x102fc0,[{0x58aa30:v} for v in range(32)],True)]:
    f=getattr(lib,name);f.argtypes=[c.POINTER(Runtime)];f.restype=c.c_uint32 if has_return else None
    for initial in inputs:
        mem=dict(initial); ret,expected=arm(entry,initial)
        read=READ(lambda _,a,n:mem.get(a,0)); write=WRITE(lambda _,a,n,v:mem.__setitem__(a,v)); call=CALL(lambda *_:0)
        runtime=Runtime(None,read,write,call); got=f(c.byref(runtime)); assert mem==expected,(name,mem,expected)
        if has_return:assert got==ret,(name,got,ret)
        cases+=1
print(f'ARM leaf parity: {cases} cases passed')
