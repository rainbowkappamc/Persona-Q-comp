#!/usr/bin/env python3
"""Recover source-path evidence and startup/constructor entry points. Not a full function inventory."""
import csv, json, re, struct, collections, pathlib
R=pathlib.Path(__file__).resolve().parents[1]; B=(R/'extracted/exefs/code.bin').read_bytes(); M=json.loads((R/'config/image.json').read_text()); BASE=M['segments'][0]['vaddr']; END=BASE+M['segments'][0]['size']
def word(a):return struct.unpack_from('<I',B,a-BASE)[0]
def addr(off):
 for s in M['segments']:
  if s['file_offset']<=off<s['file_offset']+s['size']:return s['vaddr']+off-s['file_offset']
 return None
pat=rb'(?i)c:\\PQ\\xrd713\\psq\\(?:program\\src|AsdSDK\\Source)\\[ -~]+?\.(?:cpp|c|h)(?=\x00)'; paths=collections.defaultdict(list)
for m in re.finditer(pat,B):
 p=m.group().decode();paths[p].append(addr(m.start()))
with (R/'config/source_paths.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['original_path','virtual_addresses','proposed_c99_path'])
 for p,addresses in sorted(paths.items(),key=lambda x:x[0].lower()):
  parts=p.split('\\'); rel=pathlib.Path(*parts[6:]); dest=pathlib.Path('src')/('asdsdk' if parts[4].lower()=='asdsdk' else 'game')/rel.with_suffix('.h' if rel.suffix.lower()=='.h' else '.c');w.writerow([p,' '.join(f'0x{a:08X}' for a in addresses if a is not None),dest.as_posix()]);folder=R/dest.parent;folder.mkdir(parents=True,exist_ok=True);(folder/'.gitkeep').touch()
# Original startup calls and individually reviewed routines; names are analyst labels.
syms=[(0x100000,'arm','entry','reviewed'),(0x100024,'arm','clear_bss','translated'),(0x100d60,'thumb','run_relative_ctors','translated'),(0x100d84,'thumb','read_u16_advance','translated'),(0x101170,'arm','svc_03','reviewed'),(0x101178,'arm','wait_until_nonzero','reviewed'),(0x101198,'arm','run_absolute_ctors','translated'),(0x1011cc,'arm','startup_1011cc','entry_candidate'),(0x101220,'arm','startup_101220','entry_candidate'),(0x101240,'arm','startup_101240','entry_candidate'),(0x33db58,'arm','startup_33db58','entry_candidate')]
start=0x100d68+word(0x100d7c);end=0x100d6c+word(0x100d80); ct=[]
for i,a in enumerate(range(start,end,4)):
 t=(a+word(a))&0xffffffff;assert BASE<=(t&~1)<END;ct.append([i,f'0x{a:08X}',f'0x{word(a):08X}',f'0x{t&~1:08X}','thumb' if t&1 else 'arm']);syms.append((t&~1,'thumb' if t&1 else 'arm',f'ctor_{i:03d}','table_target'))
with (R/'config/constructors.csv').open('w',newline='') as f:w=csv.writer(f);w.writerow(['index','entry_address','relative_word','target_address','mode']);w.writerows(ct)
with (R/'config/symbols.csv').open('w',newline='') as f:
 w=csv.writer(f);w.writerow(['address','mode','name','status']);w.writerows((f'0x{a:08X}',m,n,s) for a,m,n,s in sorted(syms))
print(f'{len(paths)} source paths, {len(ct)} relative constructor entries')
