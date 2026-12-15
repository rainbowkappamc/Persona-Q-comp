#!/usr/bin/env python3
"""Build an address-correct analysis ELF and mode-specific reviewed disassembly."""
import pathlib, subprocess, json, shutil
R=pathlib.Path(__file__).resolve().parents[1]; M=json.loads((R/'config/image.json').read_text()); B=R/'build';B.mkdir(exist_ok=True);A=R/'asm';A.mkdir(exist_ok=True)
def run(args,output=None):
    result=subprocess.run(args,cwd=R,check=True,stdout=subprocess.PIPE,stderr=subprocess.PIPE)
    if output:output.write_bytes(result.stdout)
for exe in ('clang','ld.lld','llvm-objcopy','llvm-objdump'):
    if not shutil.which(exe):raise SystemExit(f'Missing {exe}; install LLVM tooling')
S=[]; L=['ENTRY(_start)','SECTIONS {']
for s in M['segments']:
    name=s['name']; flag={'text':'ax','rodata':'a','data':'aw'}[name]
    S+=[f'.section .{name},"{flag}",%progbits']
    if name=='text':S+=['.global _start','_start:']
    S+=[f'.incbin "extracted/exefs/{name}.bin"']
    L+=[f'  .{name} 0x{s["vaddr"]:x} : {{ *(.{name}) }}']
s=M['bss'];S+=['.section .bss,"aw",%nobits',f'.space {s["size"]}'];L+=[f'  .bss 0x{s["vaddr"]:x} (NOLOAD) : {{ *(.bss) }}','}']
(B/'reference.S').write_text('\n'.join(S)+'\n');(B/'reference.ld').write_text('\n'.join(L)+'\n')
run(['clang','--target=armv6k-none-eabi','-c','build/reference.S','-o','build/reference.o']);run(['ld.lld','-T','build/reference.ld','build/reference.o','-o','extracted/reference.elf'])
run(['llvm-objcopy','-I','binary','-O','elf32-littlearm','--rename-section','.data=.text,alloc,load,readonly,code,contents','extracted/exefs/text.bin','build/text_raw.o'])
base=M['segments'][0]['vaddr']
for name,mode,start,end in [('startup_entry_arm','arm',0x100000,0x100048),('relative_ctors_thumb','thumb',0x100d60,0x100d8e),('startup_helpers_arm','arm',0x101170,0x101258),('startup_33db58_arm','arm',0x33db58,0x33dbb8)]:
    run(['llvm-objdump','-d','--triple='+mode+'v6k-none-eabi','--adjust-vma='+hex(base),'--start-address='+hex(start-base),'--stop-address='+hex(end-base),'build/text_raw.o'],A/(name+'.s'))
print('Reference ELF and four targeted disassembly windows generated.')
