#!/usr/bin/env python3
"""Inspect a decrypted 3DS CCI; keep original bytes, verify sizes and hash entries."""
import argparse, csv, hashlib, json, os, re, struct, sys
from pathlib import Path

def u32(b,p): return struct.unpack_from('<I',b,p)[0]
def u64(b,p): return struct.unpack_from('<Q',b,p)[0]
def align(v,a): return (v+a-1)//a*a
def sha(b): return hashlib.sha256(b).hexdigest()
def read(f,o,n):
    f.seek(o); b=f.read(n)
    if len(b)!=n: raise ValueError(f'short read at {o:#x}: {len(b)} of {n}')
    return b

def blz(b):
    footer,extra=struct.unpack_from('<II',b,len(b)-8)
    head=footer>>24; size=footer&0xffffff
    if not (8<=head<=size<=len(b)) or not extra: raise ValueError('invalid BLZ footer')
    end=len(b)-size; i=len(b)-head; out=bytearray(b)+bytearray(extra); j=len(out)
    while i>end:
        i-=1; flags=out[i]
        for _ in range(8):
            if i<=end or j<=end: break
            if flags&128:
                if i-2<end: raise ValueError('truncated BLZ token')
                i-=2; token=out[i]|out[i+1]<<8; count=(token>>12)+3; distance=(token&4095)+3
                if j-count<end or j-1+distance>=len(out): raise ValueError('BLZ bounds')
                for _ in range(count):
                    j-=1; out[j]=out[j+distance]
            else:
                i-=1;j-=1;out[j]=out[i]
            flags<<=1
    if j!=end or i!=end: raise ValueError(f'BLZ did not finish: {i}, {j}, {end}')
    return bytes(out)

def utf(b):
    if b[:4]!=b'@UTF': raise ValueError('not plaintext @UTF')
    size,rows,strings,data,name,ncols,rowlen,nrows=struct.unpack_from('>IIIIIHHI',b,4)
    rows+=8;strings+=8;data+=8
    if size+8>len(b) or rows+nrows*rowlen>len(b): raise ValueError('bad UTF bounds')
    def string(o):
        p=strings+o; q=b.index(0,p);return b[p:q].decode('utf-8','replace')
    def value(t,p):
        fmt={0:'B',1:'b',2:'H',3:'h',4:'I',5:'i',6:'Q',7:'q',8:'f',9:'d',10:'I',11:'II'}[t]
        vals=struct.unpack_from('>'+fmt,b,p);v=vals[0]
        if t==10:v=string(v)
        elif t==11:v={'offset':data+v,'size':vals[1]}
        return v,p+struct.calcsize('>'+fmt)
    cols=[];p=32
    for _ in range(ncols):
        flag=b[p]; n=string(struct.unpack_from('>I',b,p+1)[0]);p+=5;t=flag&15;s=flag&240;v=None
        if s==0x30:v,p=value(t,p)
        elif s not in (0x10,0x50):raise ValueError(f'unsupported UTF storage {s:#x}')
        cols.append((n,t,s,v))
    result=[]
    for idx in range(nrows):
        p=rows+idx*rowlen;r={}
        for n,t,s,v in cols:
            if s==0x50:v,p=value(t,p)
            elif s==0x10:v=None
            r[n]=v
        result.append(r)
    return result

def packet(f,base,offset,magic):
    h=read(f,base+offset,16)
    if h[:4]!=magic:raise ValueError(f'bad CPK packet {h[:4]} at {offset:#x}')
    n=u64(h,8)
    if n>128*1024*1024:raise ValueError('implausible UTF size')
    return utf(read(f,base+offset+16,n))

def copy_range(f,off,n,path):
    path.parent.mkdir(parents=True,exist_ok=True);f.seek(off)
    with path.open('wb') as out:
        while n:
            b=f.read(min(n,8*1024*1024))
            if not b:raise ValueError('truncated range')
            out.write(b);n-=len(b)

def inspect(image,root,copy_romfs=False,partial=False):
    ex=root/'extracted';cfg=root/'config';ex.mkdir(parents=True,exist_ok=True);(ex/'exefs').mkdir(exist_ok=True);cfg.mkdir(exist_ok=True)
    with image.open('rb') as f:
        h=read(f,0,512)
        if h[0x100:0x104]!=b'NCSD':raise ValueError('not an NCSD cartridge image')
        media=512<<h[0x18e]; parts=[]
        for i in range(8):
            o,n=struct.unpack_from('<II',h,0x120+i*8)
            if n:parts.append({'index':i,'offset':o*media,'size':n*media})
        base=parts[0]['offset'];n=read(f,base,512)
        if n[0x100:0x104]!=b'NCCH':raise ValueError('bad main NCCH')
        if not n[0x18f]&4:raise ValueError('encrypted NCCH: supply a decrypted dump')
        unit=512<<n[0x18e]; e=read(f,base+512,0x800);(ex/'exheader.bin').write_bytes(e[:0x400]);(ex/'ncch_header.bin').write_bytes(n);(ex/'ncsd_header.bin').write_bytes(h)
        segments=[];cursor=0
        for name,off in [('text',0x10),('rodata',0x20),('data',0x30)]:
            addr,pages,size=struct.unpack_from('<III',e,off);segments.append({'name':name,'vaddr':addr,'size':size,'mapped_size':pages*4096,'file_offset':cursor});cursor+=pages*4096
        bss={'vaddr':segments[-1]['vaddr']+segments[-1]['size'],'size':u32(e,0x3c)}
        ebase=base+u32(n,0x1a0)*unit;eh=read(f,ebase,512);entries=[]
        for idx in range(10):
            nm,o,size=struct.unpack_from('<8sII',eh,idx*16);nm=nm.rstrip(b'\0').decode('ascii')
            if not nm:continue
            raw=read(f,ebase+512+o,size);hash_ok=hashlib.sha256(raw).digest()==eh[0x1e0-idx*32:0x200-idx*32]
            entries.append({'name':nm,'offset':ebase+512+o,'size':size,'sha256':sha(raw),'header_hash_matches':hash_ok})
            (ex/'exefs'/('code.compressed.bin' if nm=='.code' else nm+'.bin')).write_bytes(raw)
            if nm=='.code':code=blz(raw) if e[0xd]&1 else raw
        if len(code)!=cursor:raise ValueError(f'code length {len(code):#x} != mapped length {cursor:#x}')
        (ex/'exefs/code.bin').write_bytes(code)
        for seg in segments:
            (ex/'exefs'/(seg['name']+'.bin')).write_bytes(code[seg['file_offset']:seg['file_offset']+seg['size']])
        rbase=base+u32(n,0x1b0)*unit;rh=read(f,rbase,0x60)
        if rh[:4]!=b'IVFC':raise ValueError('no IVFC RomFS')
        # Physical level 3 starts after the master hash, aligned to its block size.
        block=1<<u32(rh,0x4c);level3=rbase+align(0x60+u32(rh,8),block)
        l3=read(f,level3,40);hs,dh,dhsize,dm,dmsize,fh,fhsize,fm,fmsize,fd=struct.unpack('<10I',l3)
        if hs!=40:raise ValueError('unexpected RomFS level-3 header')
        dirs=read(f,level3+dm,dmsize);files=read(f,level3+fm,fmsize);romfs=[];seen=set()
        def walk(d,prefix):
            if d in seen:raise ValueError('directory cycle')
            seen.add(d);parent,sib,child,fi,hlink,nlen=struct.unpack_from('<6I',dirs,d);name=dirs[d+24:d+24+nlen].decode('utf-16le');here=prefix+'/'+name if name else prefix
            while fi!=0xffffffff:
                parent,nsib,off,size,link,ln=struct.unpack_from('<IIQQII',files,fi);nm=files[fi+32:fi+32+ln].decode('utf-16le');path=(here+'/'+nm).lstrip('/');romfs.append({'path':path,'offset':level3+fd+off,'size':size});fi=nsib
            while child!=0xffffffff:
                walk(child,here);child=u32(dirs,child+4)
        walk(0,'')
        info={'image_name':image.name,'image_size':image.stat().st_size,'product_code':n[0x150:0x160].rstrip(b'\0').decode(),'title_id':f'{u64(n,0x118):016x}','application_name':e[:8].rstrip(b'\0').decode(),'partitions':parts,'segments':segments,'bss':bss,'exefs':entries,'code_size':len(code),'code_sha256':sha(code),'romfs':romfs,'romfs_level3_offset':level3,'compressed':bool(e[0xd]&1)}
        (cfg/'image.json').write_text(json.dumps(info,indent=2)+'\n');print(json.dumps(info,indent=2))
        for ent in romfs:
            if copy_romfs:copy_range(f,ent['offset'],ent['size'],ex/'romfs'/ent['path'])
            if ent['path'].lower().endswith('.cpk'):
                header=packet(f,ent['offset'],0,b'CPK ')[0];(cfg/'cpk_header.json').write_text(json.dumps(header,indent=2)+'\n')
                print('CPK header',header)
                if partial:continue
                toc=header['TocOffset'];content=header['ContentOffset'];rows=packet(f,ent['offset'],toc,b'TOC ');origin=min(toc,content)
                with (cfg/'cpk_files.csv').open('w',newline='',encoding='utf-8') as out:
                    w=csv.writer(out);w.writerow(['path','stored_size','extracted_size','cpk_offset','cci_offset','id'])
                    for row in rows:
                        path='/'.join(x for x in (row.get('DirName'),row.get('FileName')) if x and x!='<NULL>');off=origin+row['FileOffset'];size=row['FileSize'];assert off+size<=ent['size'];w.writerow([path,size,row.get('ExtractSize'),off,ent['offset']+off,row.get('ID')])
                print('CPK files',len(rows))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('image',type=Path);p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1]);p.add_argument('--copy-romfs',action='store_true');p.add_argument('--partial',action='store_true',help='inspect headers only if cartridge is still being extracted');a=p.parse_args();inspect(a.image,a.root,a.copy_romfs,a.partial)
