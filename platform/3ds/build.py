#!/usr/bin/env python3
"""Build with the bundled Windows LLVM; no Make or external SDK required."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
from prepare_assets import prepare, find_rom

ROOT = Path(__file__).resolve().parent
BIN = ROOT / 'llvm' / 'bin'
EXPORTS = ROOT.parents[1] / 'exports' / '3ds'
SOURCES = ('src/entry.S', 'src/main.c', 'src/runtime/startup.c', 'src/runtime/dispatch.c', 'src/runtime/assets.c', 'src/runtime/cpk.c', 'src/runtime/display.c', 'src/runtime/debug.c', 'src/game/sound/adx2/3ds/PqAdx.c', 'src/game/sound/adx2/3ds/PqDsp.c',
           'src/asdsdk/Sys/Graphics/texture/AsdGxTexture.c',
           'src/asdsdk/Sys/Graphics/texture/AsdTexTMX.c',
           'src/asdsdk/Sys/Graphics/texture/AsdTexTGA.c',
           'src/asdsdk/Sys/Graphics/texture/PqTextureDecode.c',
           'src/runtime/model_memory.c','../../src/asdsdk/Sys/Graphics/gfx/AsdGfxModel.c','../../tools/pqview/src/model.c')
FLAGS = ('--target=arm-none-eabi', '-mcpu=mpcore', '-marm', '-std=c99',
         '-Os', '-Wall', '-Wextra', '-Werror', '-ffreestanding', '-fno-builtin',
         '-ffunction-sections', '-fdata-sections', '-nostdinc',
         '-isystem', 'llvm/freestanding/include', '-Iinclude','-I../../include','-I../../tools/pqview/include','-DPQ_NATIVE=1','-mfpu=vfp','-mfloat-abi=softfp')

def run(*args):
    subprocess.run([str(x) for x in args], cwd=ROOT, check=True)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--host-tools', action='store_true',
                        help='Use Clang/LLD on PATH instead (for non-Windows testing).')
    parser.add_argument('--rom', type=Path, help='Original decrypted US Persona Q CCI or CIA')
    parser.add_argument('--exclude-extracted', action='store_true', help='Custom assets only; use assets/sound/dsp_component.bin or optional --rom for DSP firmware.')
    parser.add_argument('--model-filter',action='append',help='Limit extracted BAM/BCMDL paths using glob patterns; repeatable.')
    args = parser.parse_args()
    rom = args.rom.resolve() if args.rom else (None if args.exclude_extracted else find_rom())
    if args.host_tools:
        clang = shutil.which('clang')
        lld = shutil.which('ld.lld')
        if not clang or not lld:
            raise SystemExit('Clang and ld.lld must be on PATH for --host-tools.')
    else:
        if os.name != 'nt':
            raise SystemExit('Bundled LLVM is Windows x64. Use --host-tools on other systems.')
        clang = BIN / 'clang.exe'
        lld = BIN / 'ld.lld.exe'
        for tool in (clang, lld):
            if not tool.is_file():
                raise SystemExit('Missing bundled tool: ' + str(tool))
    print('Compiling C99 for ARM11...', flush=True)
    with tempfile.TemporaryDirectory(prefix='pq_build_', dir=ROOT) as work:
        work = Path(work)
        assets = work / 'assets'
        prepare(rom, assets, work / 'cpk_stored',args.exclude_extracted,args.model_filter)
        objects = []
        for i, src in enumerate(SOURCES):
            obj = work / ('unit%d.o' % i)
            run(clang, *(('--target=arm-none-eabi','-mcpu=mpcore','-marm') if src.endswith('.S') else FLAGS), '-c', src, '-o', obj)
            objects.append(obj)
        elf = work / 'pq_boot.elf'
        cia = work / 'pq_boot.cia'
        print('Linking ARM ELF...', flush=True)
        run(lld, '-m', 'armelf', '-T', 'boot.ld', '--no-undefined', '--emit-relocs', *objects, '-o', elf)
        print('Packaging and verifying CIA...', flush=True)
        run(sys.executable, '-B', 'pack_romfs.py', assets, work / 'romfs.bin')
        run(sys.executable, '-B', 'pack_cia.py', elf, cia, work / 'romfs.bin')
        run(sys.executable, '-B', 'pack_3dsx.py', elf, work / 'pq_boot.3dsx')
        run(sys.executable, '-B', 'pack_assets.py', assets, work / 'pq_boot.assets')
        # Keep previous valid outputs if compilation or packaging failed.
        EXPORTS.mkdir(parents=True, exist_ok=True)
        os.replace(elf, EXPORTS / elf.name)
        os.replace(cia, EXPORTS / cia.name)
        for suffix in ('.cxi', '.3dsx', '.assets'):
            os.replace(work / ('pq_boot'+suffix), EXPORTS / ('pq_boot'+suffix))
    print(f'Build successful: {EXPORTS} (pq_boot.cia, .cxi, .elf, .3dsx, .assets)', flush=True)

if __name__ == '__main__':
    try:
        main()
    except (OSError, ValueError, subprocess.CalledProcessError) as exc:
        print('Build failed: ' + str(exc), file=sys.stderr)
        sys.exit(1)
