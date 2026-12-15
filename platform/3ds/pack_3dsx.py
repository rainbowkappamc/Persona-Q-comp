#!/usr/bin/env python3
"""Build 3DSX from our linked ARM ELF, using retained ELF relocation records.
The loader uses page-aligned segments and base-relative absolute pointer values.
Unsupported relocations are errors, never silently dropped.
"""
import pathlib, struct, sys

def align(n,a): return (n+a-1)&~(a-1)
def unpack(fmt,b,o): return struct.unpack_from('<'+fmt,b,o)
def main(elf,out):
    e=elf.read_bytes()
    if e[:7]!=b'\x7fELF\x01\x01\x01' or unpack('H',e,18)[0]!=40: raise ValueError('Expected ARM ELF32 LE')
    base,phoff,shoff=unpack('III',e,24); phsize,phnum,shsize,shnum=unpack('4H',e,42)
    seg=[]
    for i in range(phnum):
        typ,off,va,pa,fs,ms,flags,al=unpack('8I',e,phoff+i*phsize)
        if typ==1: seg.append((va,fs,ms,flags,bytearray(e[off:off+fs])))
    if base!=0x100000 or len(seg)!=3 or [x[3] for x in seg]!=[5,4,6]: raise ValueError('Unexpected load layout')
    for i,(va,fs,ms,flags,raw) in enumerate(seg):
        expected=base if i==0 else seg[i-1][0]+align(seg[i-1][2],4096)
        if va!=expected or fs%4 or ms%4 or (i<2 and fs!=ms): raise ValueError('Unsupported segment sizes/layout')
    if seg[0][4][4:8]!=b'_prm': raise ValueError('Missing homebrew parameter block')
    rels=[set(),set(),set()]
    # Only accept actual known invariant PC-relative forms; MOVW/MOVT absolute not supported.
    relative_types={3,10,28,29,30,42}
    for i in range(shnum):
        nm,typ,fl,va,off,size,link,info,al,entsz=unpack('10I',e,shoff+i*shsize)
        if typ not in (4,9): continue
        target_flags=unpack('10I',e,shoff+info*shsize)[2]
        if not target_flags&2: continue
        if typ!=9 or entsz!=8: raise ValueError('Unsupported allocated relocation section')
        for j in range(0,size,entsz):
            addr,ri=unpack('II',e,off+j); rt=ri&255
            idx=next((k for k,(v,f,m,_,_) in enumerate(seg) if v<=addr<v+f),None)
            if idx is None: raise ValueError('Relocation outside file-backed segment')
            if rt in relative_types or rt==0: continue
            if rt!=2: raise ValueError(f'Unsupported ARM relocation {rt} at {addr:#x}')
            va,fs,ms,flags,raw=seg[idx]; off2=addr-va
            if off2%4 or off2+4>fs or off2 in rels[idx]: raise ValueError('Invalid ABS32 site')
            v=unpack('I',raw,off2)[0]
            if not any(a<=v<a+m for a,f,m,_,_ in seg): raise ValueError(f'ABS32 target {v:#x} outside loaded memory')
            struct.pack_into('<I',raw,off2,v-base); rels[idx].add(off2)
    if not any(rels): raise ValueError('No retained absolute relocation records')
    tables=[]
    for sites in rels:
        cursor=0; records=[]
        for off in sorted(sites):
            skip=off//4-cursor
            while skip>65535: records.append((65535,0));skip-=65535
            records.append((skip,1));cursor=off//4+1
        tables.append(records)
    text,ro,data=seg; bss=data[2]-data[1]
    head=struct.pack('<4sHH6I',b'3DSX',44,8,0,0,text[1],ro[1],data[2],bss)
    icon=pathlib.Path(__file__).with_name('art').joinpath('icon.rgb565').read_bytes()
    assert len(icon)==0x1680
    smdh=bytearray(0x36c0); smdh[:4]=b'SMDH'
    for i in range(12):
        for off,title in [(0,'PQ Boot Proof'),(0x80,'C99 ARM11 runtime smoke test'),(0x180,'Persona-Q-comp')]:
            v=title.encode('utf-16le'); start=8+i*0x200+off; smdh[start:start+len(v)]=v
    struct.pack_into('<I',smdh,0x2018,0x7fffffff); struct.pack_into('<I',smdh,0x2028,0x101)
    smdh[0x2040:]=icon
    smdh_offset=44+24+sum(x[1] for x in seg)+4*sum(map(len,tables))
    head+=struct.pack('<III',smdh_offset,len(smdh),0)
    headers=b''.join(struct.pack('<II',len(t),0) for t in tables)
    payload=head+headers+b''.join(x[4] for x in seg)+b''.join(struct.pack('<HH',*r) for t in tables for r in t)
    assert len(payload)==smdh_offset
    payload+=smdh
    out.write_bytes(payload)
    # Independently consume the serialized relocation stream and reconstruct original ELF segment bytes.
    cursor=68; copied=[]
    for va,fs,ms,flags,raw in seg:
        copied.append(bytearray(payload[cursor:cursor+fs]));cursor+=fs
    for i,t in enumerate(tables):
        p=0
        for j in range(len(t)):
            skip,num=unpack('HH',payload,cursor);cursor+=4;p+=skip
            for k in range(num):
                off=p*4; v=unpack('I',copied[i],off)[0];struct.pack_into('<I',copied[i],off,v+base);p+=1
    assert cursor==smdh_offset and payload[cursor:]==smdh
    ph=[unpack('8I',e,phoff+i*phsize) for i in range(phnum)]
    for raw,h in zip(copied,[h for h in ph if h[0]==1]): assert raw==e[h[1]:h[1]+h[4]]
    print(f'3DSX built: {len(payload):,} bytes, {sum(map(len,rels))} absolute relocations; load segments verified')
if __name__=='__main__': main(pathlib.Path(sys.argv[1]),pathlib.Path(sys.argv[2]))
