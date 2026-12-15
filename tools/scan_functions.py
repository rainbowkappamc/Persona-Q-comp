#!/usr/bin/env python3
"""Reproducible conservative function-entry scan of Persona Q USA ARMv6 code.
Candidates are not proven boundaries. Requires LLVM shared ARM disassembler.
"""
import argparse, collections, csv, ctypes as C, ctypes.util as CU, hashlib, json, pathlib, re, struct
HASH='2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140'
BASE=0x100000; SIZE=3969964; END=BASE+SIZE
ANCHORS='100000 100024 100d61 100d85 101170 101178 101198 1011cc 101220 101240 33db58 1012b0 101354 10179c 103490 102fc0 1022ec 10234c 1034ac 102208 101ac4 101ae0 101884 1019bc 101874 104658 101b4c 101414 101258 101b08 101be0 102e38 10138c 10182c 101590 1021b4 101eb8 104638 104684 102450 103eec 104dc4 103c00 1467f4 3289d4 14ece0 14fd24 14de38 14de84 150c00 150d18 1434d0 135b44 146e00'
def scan(code,library):
    if hashlib.sha256(code).hexdigest()!=HASH:raise ValueError('Wrong original executable')
    lib=C.CDLL(library)
    for name in ('TargetInfo','Target','TargetMC','Disassembler'):getattr(lib,'LLVMInitializeARM'+name)()
    lib.LLVMCreateDisasm.argtypes=[C.c_char_p,C.c_void_p,C.c_int,C.c_void_p,C.c_void_p];lib.LLVMCreateDisasm.restype=C.c_void_p
    lib.LLVMDisasmInstruction.argtypes=[C.c_void_p,C.c_void_p,C.c_uint64,C.c_uint64,C.c_char_p,C.c_size_t];lib.LLVMDisasmInstruction.restype=C.c_size_t
    ctx=[lib.LLVMCreateDisasm(x,None,0,None,None) for x in (b'armv6k-none-eabi',b'thumbv6k-none-eabi')]
    assert all(ctx),'ARM/Thumb LLVM target unavailable'
    ptr=C.cast(code,C.c_void_p).value; out=C.create_string_buffer(256)
    u32=lambda a:struct.unpack_from('<I',code,a-BASE)[0]
    start=0x100d68+u32(0x100d7c);end=0x100d6c+u32(0x100d80)
    ctor={(a+u32(a))&0xffffffff for a in range(start,end,4)}
    assert len(ctor)==670
    evidence=collections.defaultdict(set); calls=collections.Counter(); visited=[bytearray(SIZE//2),bytearray(SIZE//2)]; queue=collections.deque()
    def valid(k):
        a=k&~1;return BASE<=a<END and (k&1 or a%4==0)
    def seed(k,reason):
        if not valid(k):return
        if k not in evidence:queue.append(k)
        evidence[k].add(reason)
    for k in sorted(ctor):seed(k,'constructor')
    for k in map(lambda x:int(x,16),ANCHORS.split()):seed(k,'documented')
    conds=('eq','ne','hs','lo','mi','pl','vs','vc','hi','ls','ge','lt','gt','le','cs','cc','al')
    branch_mn={'b','bl','blx','bx'}|{p+c for p in ('b','bl','blx','bx') for c in conds}
    def walk():
        while queue:
            k=queue.popleft();mode=k&1;a=k&~1;blocks=[a]
            while blocks:
                a=blocks.pop()
                while BASE<=a<END and (mode or not a%4):
                    i=(a-BASE)//2
                    if visited[mode][i]:break
                    n=lib.LLVMDisasmInstruction(ctx[mode],ptr+a-BASE,END-a,a,out,256)
                    if not n:break
                    visited[mode][i]=1
                    parts=out.value.decode('ascii').strip().split(None,1)
                    if not parts:break
                    m=parts[0].split('.')[0];arg=parts[1] if len(parts)>1 else ''
                    if m in ('udf','bkpt') or (not mode and u32(a)==0):break
                    if m in branch_mn:
                        typ=m if m in ('b','bl','blx','bx') else m[:-2]
                        conditional=m!=typ and not m.endswith('al')
                        if arg.startswith('#'):
                            try: disp=int(arg[1:],0)
                            except ValueError:break
                            pc=a+(4 if mode else 8)
                            if mode and typ=='blx':pc&=~3
                            target=pc+disp;tm=(1-mode) if typ=='blx' else mode
                            if typ in ('bl','blx'):
                                if valid(target|tm):seed(target|tm,'direct_call');calls[target|tm]+=1
                            elif typ=='b' and valid(target|mode):blocks.append(target)
                        if typ in ('b','bx') and not conditional:break
                    else:
                        first=arg.split(',',1)[0].strip()
                        if ((first=='pc' and not m.startswith(('str','cmp','tst','teq','cmn'))) or
                            (m.startswith(('pop','ldm','rfe')) and re.search(r'\bpc\b',arg)) or m=='rfe'):
                            if mode or u32(a)>>28 in (14,15):break
                    a+=n
    walk()
    for off,(w,) in enumerate(struct.iter_unpack('<I',code[:SIZE])):
        a=BASE+off*4;i=off*2
        if ((w&0xffff4000)==0xe92d4000 or w==0xe52de004) and not (visited[1][i] or visited[1][i+1]):seed(a,'arm_stack_prologue')
    walk()
    for (k,) in struct.iter_unpack('<I',code[3973120:]):
        if k&1 and valid(k) and struct.unpack_from('<H',code,(k&~1)-BASE)[0]&0xff00==0xb500:seed(k,'thumb_pointer_prologue')
    walk()
    rows=[]
    for k,ev in sorted(evidence.items()):
        a=k&~1; mode=k&1;i=(a-BASE)//2
        if visited[1-mode][i] or (not mode and visited[1][i+1]):ev.add('mode_overlap')
        rows.append((f'0x{a:08X}','thumb' if mode else 'arm','+'.join(sorted(ev)),calls[k],int(bool(visited[mode][i]))))
    return rows
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('code',type=pathlib.Path);p.add_argument('--llvm',default=CU.find_library('LLVM-19') or 'libLLVM.so.19.1');p.add_argument('--out',type=pathlib.Path,default=pathlib.Path('discovered_functions.csv'));a=p.parse_args()
    rows=scan(a.code.read_bytes(),a.llvm)
    with a.out.open('w',newline='',encoding='utf-8') as f:
        w=csv.writer(f,lineterminator='\n');w.writerow(('address','mode','evidence','direct_call_sites','disassembled'));w.writerows(rows)
    stats={'total_entries':len(rows),'unique_addresses':len({r[0] for r in rows}),'modes':dict(collections.Counter(r[1] for r in rows)),'evidence':dict(collections.Counter(e for r in rows for e in r[2].split('+'))),'combinations':dict(collections.Counter(r[2] for r in rows)),'sha256':hashlib.sha256(a.out.read_bytes()).hexdigest()}
    print(json.dumps(stats,indent=2))
if __name__=='__main__':main()
