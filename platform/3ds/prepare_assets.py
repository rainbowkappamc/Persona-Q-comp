#!/usr/bin/env python3
"""Read the original US Persona Q decrypted CCI or CIA, without changing it."""
import hashlib
import struct as s
import sys
from pathlib import Path
ROOT=Path(__file__).resolve().parent
REPO=ROOT.parents[1]
sys.path.insert(0,str(REPO/'tools'))
from inspect_cci import read, u32, u64, align, packet, utf, blz
from extract_asset import crilayla
TITLE=0x0004000000123400
# These are the two displayed textures and the three existing decoder smoke samples.
PATHS=('title/fiction.ctpk','battle/panel/bokosuka/cutin_001.ctpk',
       'battle/panel/bustup/btl_face_001.ctpk','effect/be_0001.stex','font/f09_001.tmx')

def find_rom():
    files=sorted(p for p in (REPO/'baserom').iterdir() if p.is_file() and p.suffix.lower() in ('.cci','.3ds','.cia'))
    if not files and (REPO/'baserom'/'parts').exists():
        from restore_baserom import restore
        return restore(REPO)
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
    return rbase,rlen,base,n,unit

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

BGM_ACB='sound/bgm/sys_stream.acb'
BGM_AWB='sound/bgm/sys_stream_streamfiles.awb'

def prepare_dsp(f,base,header,unit,assets):
    ex=read(f,base+512,0x400)
    ebase=base+u32(header,0x1a0)*unit
    eh=read(f,ebase,512)
    for i in range(10):
        name,off,size=s.unpack_from('<8sII',eh,i*16)
        if name.rstrip(b'\0')!=b'.code': continue
        raw=read(f,ebase+512+off,size)
        if hashlib.sha256(raw).digest()!=eh[0x1e0-i*32:0x200-i*32]: raise ValueError('Original ExeFS code hash mismatch')
        code=blz(raw) if ex[0xd]&1 else raw
        if hashlib.sha256(code).hexdigest()!='2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140': raise ValueError('Unsupported Persona Q executable revision')
        # Retail 0x45FEB4 loads 0x58C214, size 0xC288, masks 0xFF/0xFF.
        component=code[0x48c214:0x48c214+0xc288]
        if component[0x100:0x104]!=b'DSP1' or u32(component,0x104)!=len(component) or hashlib.sha256(component).hexdigest()!='944b40b54693f4b1d952be8487e9e91f667fc489f815790f3d3e89265fe089c4': raise ValueError('Original DSP component mismatch')
        path=assets/'sound/dsp_component.bin';path.parent.mkdir(parents=True,exist_ok=True);path.write_bytes(component)
        print('Original DSP component:',len(component),'bytes (verified)')
        return
    raise ValueError('Missing original ExeFS .code')

def adx_supported(h, size):
    if len(h)<56 or h[:2]!=b'\x80\0': return False
    if (h[4],h[5],h[6],h[18],h[19])!=(3,18,4,4,0) or h[7] not in (1,2): return False
    rate,samples,cutoff=s.unpack_from('>IIH',h,8)
    offset=s.unpack_from('>H',h,2)[0]+4
    return rate==32728 and cutoff==500 and 0<samples<=0x10000000 and 38<=offset<=size and ((samples+31)//32)*18*h[7]<=size-offset

def prepare_music(f,base,n,index,assets):
    def member(path):
        row=index[path]; off=base+row['_origin']+row['FileOffset']; size=row['FileSize']
        if size!=row['ExtractSize'] or off+size>base+n: raise ValueError('Unexpected sound member storage')
        return off,size
    off,size=member(BGM_ACB); acb=read(f,off,size); root=utf(acb)[0]
    def table(key):
        v=root[key]; raw=acb[v['offset']:v['offset']+v['size']]; return raw,utf(raw)
    _,names=table('CueNameTable');_,cues=table('CueTable'); sr,synths=table('SynthTable');_,waves=table('WaveformTable')
    labels={}
    for name in names:
        cue=cues[name['CueIndex']];kind,idx=cue['ReferenceType'],cue['ReferenceIndex'];seen=set()
        while kind==2 and idx not in seen and idx<len(synths):
            seen.add(idx); v=synths[idx]['ReferenceItems']
            if v['size']!=4: break
            kind,idx=s.unpack_from('>HH',sr,v['offset'])
        if kind==1 and idx<len(waves): labels.setdefault(waves[idx]['Id'],name['CueName'])
    if labels.get(1)!='BGM_001': raise ValueError('Unexpected BGM_001 cue mapping')
    off,size=member(BGM_AWB);h=read(f,off,16);version,os,isz,_,count,al,key=s.unpack_from('<4BIHH',h,4)
    if h[:4]!=b'AFS2' or (version,os,isz,al,key)!=(1,4,2,32,0):raise ValueError('Unexpected AWB format')
    ids=s.unpack('<'+'H'*count,read(f,off+16,2*count)); offsets=s.unpack('<'+'I'*(count+1),read(f,off+16+2*count,4*(count+1)))
    chosen=[];max_pcm=0
    for i,wid in enumerate(ids):
        start=align(offsets[i],al);end=offsets[i+1]
        if not start<end<=size: raise ValueError('AWB bounds')
        if end-start>=56:
            head=read(f,off+start,56)
            if adx_supported(head,end-start):
                chosen.append((wid,start,end));max_pcm=max(max_pcm,min(4*s.unpack_from('>I',head,12)[0],32*1024*1024) if s.unpack_from('>I',head,12)[0]<=0x800000 else 2*1024*1024)
    if not any(wid==1 for wid,_,_ in chosen):raise ValueError('Missing BGM_001 ADX')
    # Same AFS2 format, waveform IDs and exact original ADX bytes; omit non-ADX payloads.
    dst=assets/BGM_AWB;dst.parent.mkdir(parents=True,exist_ok=True)
    end_header=16+2*len(chosen)+4*(len(chosen)+1);cursor=end_header;positions=[]
    for wid,start,end in chosen:
        positions.append(cursor);cursor=align(cursor,al)+end-start
    positions.append(cursor)
    with dst.open('wb') as out:
        out.write(b'AFS2'+s.pack('<4BIHH',1,4,2,0,len(chosen),al,0))
        out.write(s.pack('<'+'H'*len(chosen),*(w[0] for w in chosen)))
        out.write(s.pack('<'+'I'*len(positions),*positions))
        for wid,start,end in chosen:
            out.write(bytes(align(out.tell(),al)-out.tell()));out.write(read(f,off+start,end-start))
        assert out.tell()==cursor
    (assets/BGM_ACB).write_bytes(acb)
    print('ADX test:',len(chosen),'original waveforms,',cursor,'bytes',flush=True)
    return [(labels.get(wid,'Wave %03d'%wid),BGM_AWB,wid) for wid,_,_ in chosen],max_pcm

def texture_entries(path,raw):
    if len(raw)>2*1024*1024 or len(raw)<32 or raw[:4]!=b'CTPK' or s.unpack_from('<H',raw,4)[0]!=1:return []
    count,base,area=s.unpack_from('<HII',raw,6)
    if not count or 32+32*count>len(raw) or base+area>len(raw):return []
    out=[]
    for i in range(count):
        length,offset,fmt,w,h=s.unpack_from('<IIIHH',raw,36+32*i)
        if fmt not in (12,13) or not w or not h or w>1024 or h>1024 or w*h>1024*1024 or offset+length>area or ((w+7)//8)*((h+7)//8)*(64 if fmt==13 else 32)>length:continue
        label=path.rsplit('/',1)[-1]+(' #%d'%i if count>1 else '')
        out.append((label,path,i))
    return out

def write_catalog(path,entries):
    # Debug list metadata only; original image/audio encodings remain untouched.
    if len(entries)>4096:raise ValueError('Debug catalogue exceeds 4096 entries')
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('wb') as out:
        for label,name,index in entries:
            label=label.encode('ascii','replace')[:63];name=name.encode('utf-8')
            if len(name)>=120:raise ValueError('Asset path too long')
            out.write(s.pack('<64s120sI',label,name,index))

def model_entries(path,raw):
    # 0017d3b8: ATBC +0x14 -> MDLSIGN, +0x80 -> CGFX.
    if len(raw)<32 or len(raw)>2*1024*1024:return []
    off=0
    if raw[:4]==b'ATBC':
        p=u32(raw,0x14)
        if p>len(raw)-128 or raw[p:p+7]!=b'MDLSIGN':return []
        off=p+128
    if len(raw)-off<0x9c or raw[off:off+6]!=b'CGFX\xff\xfe':return []
    count=u32(raw,off+0x1c);length=u32(raw,off+12)
    if not 0<count<=1024 or length>len(raw)-off or length<0x9c:return []
    return [(Path(path).name+(' #%d'%i if count>1 else ''),path,i) for i in range(count)]

def prepare(image,assets,stored,exclude_extracted=False,model_filter=None):
    import fnmatch
    models=[];graphics=[];music=[];max_pcm=0
    assets.mkdir(parents=True,exist_ok=True)
    if exclude_extracted:
        (assets/'debug').mkdir(exist_ok=True)
        (assets/'debug/lightweight.bin').write_bytes(b'PQSM')
        # Only explicitly supplied ROM is read, for the verified DSP component.
        if image is not None:
            with image.open('rb') as f:
                _,_,code_base,header,unit=ncch(f,image.stat().st_size)
                prepare_dsp(f,code_base,header,unit,assets)
    else:
      with image.open('rb') as f:
        rbase,rlen,code_base,header,unit=ncch(f,image.stat().st_size)
        base,n=get_cpk(f,rbase,rlen)
        prepare_dsp(f,code_base,header,unit,assets)
        header=packet(f,base,0,b'CPK ')[0];toc=header['TocOffset'];origin=min(toc,header['ContentOffset'])
        rows=packet(f,base,toc,b'TOC ');index={}
        for row in rows:
            path='/'.join(x for x in (row.get('DirName'),row.get('FileName')) if x and x!='<NULL>')
            if path in PATHS+(BGM_ACB,BGM_AWB) or path.lower().endswith(('.ctpk','.adx')) or (path.lower().endswith(('.bam','.bcmdl','.cgfx')) and row['ExtractSize']<=2*1024*1024 and (not model_filter or any(fnmatch.fnmatchcase(path,p) for p in model_filter))):
                row['_origin']=origin
                if path in index: raise ValueError('Duplicate asset '+path)
                index[path]=row
        graphics=[];loose=[];loose_pcm=0
        for path in sorted(set(PATHS)|{x for x in index if x.lower().endswith(('.ctpk','.adx','.bam','.bcmdl','.cgfx'))}):
            if path not in index: raise ValueError('Missing '+path)
            row=index[path];offset=origin+row['FileOffset'];length=row['FileSize']
            if offset+length>n: raise ValueError('CPK member exceeds archive')
            compressed=read(f,base+offset,length);raw=crilayla(compressed)
            if len(raw)!=row['ExtractSize']: raise ValueError('Decoded size mismatch: '+path)
            if path.lower().endswith('.ctpk'):
                entries=texture_entries(path,raw)
                if not entries and path not in PATHS:continue
                graphics.extend(entries)
            elif path.lower().endswith('.adx'):
                if not adx_supported(raw[:56],len(raw)):continue
                loose.append((Path(path).name,path,0xffffffff));loose_pcm=max(loose_pcm,4*s.unpack_from('>I',raw,12)[0] if s.unpack_from('>I',raw,12)[0]<=0x800000 else 2*1024*1024)
            elif path.lower().endswith(('.bam','.bcmdl','.cgfx')):
                entries=model_entries(path,raw)
                if not entries:continue
                models.extend(entries)
            dst=assets/path;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(raw)
            if compressed.startswith(b'CRILAYLA') and not path.lower().endswith('.adx'):
                dst=stored/path;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(compressed)
            if path in PATHS:print(path, length, '->',len(raw), 'SHA256',hashlib.sha256(raw).hexdigest())
        music,max_pcm=prepare_music(f,base,n,index,assets);music+=loose;max_pcm=max(max_pcm,loose_pcm)
    # Optional project-local additions, discovered at each build; no source edits.
    additions=REPO/'assets'
    local_dsp=additions/'sound/dsp_component.bin'
    target_dsp=assets/'sound/dsp_component.bin'
    if exclude_extracted and not target_dsp.exists() and local_dsp.is_file():
        raw=local_dsp.read_bytes()
        if len(raw)!=0xc288 or hashlib.sha256(raw).hexdigest()!='944b40b54693f4b1d952be8487e9e91f667fc489f815790f3d3e89265fe089c4':
            raise ValueError('Invalid local sound/dsp_component.bin (expected original US component)')
        target_dsp.parent.mkdir(parents=True,exist_ok=True);target_dsp.write_bytes(raw)
    if additions.is_dir():
        for src in sorted(additions.rglob('*')):
            if not src.is_file() or src.suffix.lower() not in ('.adx','.ctpk','.bam','.bcmdl','.cgfx'):continue
            name='custom/'+src.relative_to(additions).as_posix();raw=src.read_bytes()
            if src.suffix.lower()=='.adx':
                if not adx_supported(raw[:56],len(raw)):continue
                music.append((src.name,name,0xffffffff));max_pcm=max(max_pcm,4*s.unpack_from('>I',raw,12)[0] if s.unpack_from('>I',raw,12)[0]<=0x800000 else 2*1024*1024)
            elif src.suffix.lower() in ('.bam','.bcmdl','.cgfx'):
                entries=model_entries(name,raw)
                if not entries:continue
                models.extend(entries)
            else:
                entries=texture_entries(name,raw)
                if not entries:continue
                graphics.extend(entries)
            dst=assets/name;dst.parent.mkdir(parents=True,exist_ok=True);dst.write_bytes(raw)
    music.sort(key=lambda e:(e[0].lower(),e[1],e[2]));graphics.sort(key=lambda e:(e[1],e[2]))
    write_catalog(assets/'debug/music.lst',music);write_catalog(assets/'debug/graphics.lst',graphics)
    write_catalog(assets/'debug/models.lst',sorted(models,key=lambda e:(e[1],e[2])))
    print('Model test:',len(models),'BAM/BCMDL/CGFX entries',flush=True)
    (assets/'debug/pcm_capacity.bin').write_bytes(s.pack('<I',max_pcm))
    print('PCM capacity:',max_pcm,flush=True)
    print('Graphic test:',len(graphics),'CTPK textures; Music test:',len(music),'ADX entries',flush=True)
    (assets/'boot.bin').write_bytes(b'PQOK')

if __name__=='__main__':
    import argparse
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('rom',type=Path,nargs='?');p.add_argument('--assets',type=Path,required=True);p.add_argument('--stored',type=Path,required=True);p.add_argument('--exclude-extracted',action='store_true');p.add_argument('--model-filter',action='append');a=p.parse_args()
    prepare(a.rom or (None if a.exclude_extracted else find_rom()),a.assets,a.stored,a.exclude_extracted,a.model_filter)
