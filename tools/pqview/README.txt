PQView - standalone Persona Q asset viewer / converter for Windows x64
========================================================
Double-click pqview.exe and click Open, or drag a file onto the window or EXE.
From CMD: pqview.exe "C:\path\file.ctpk"
          pqview.exe "C:\path\file.adx"
          pqview.exe --help

CTPK: displays ETC1/ETC1A4 using the current Persona Q C99 decoder. Native
stored dimensions and orientation, nearest-neighbor fit to window, alpha over
checkerboard. Previous/next texture buttons browse compatible entries in
multi-texture containers. This is a texture viewer, not the game's sprite
composition or PICA renderer.

ADX: automatically plays the current supported profile (type 3, version 4,
18-byte frames, 32728 Hz, 500 Hz cutoff, unencrypted, mono/stereo). Play starts
from the beginning, Pause/Resume holds the current playback position, Stop
stops output completely. Loop enabled by default: embedded loop points if
present, otherwise the full track. Changing Loop during playback restarts.
PCM is decoded in memory (256 MiB maximum decoded PCM); no temporary WAV or
external media player. Other game formats are not supported in this release.

Native C99 Win32 GUI and WaveOut output; no .NET, external SDK, PQConvert,
or ROM required. FFmpeg is optional for non-native import formats. The core decoder sources
are copied unchanged from the project's current implementation; core.c
provides a raw memory asset adapter. No engine files need to be replaced.

Examples: customgraphictest.ctpk and adxtest1.adx, from the previous PQConvert
examples. Open these directly; no rebuilding or conversion required.

Build: build.bat uses the project's bundled Windows LLVM, or LLVM on PATH.
No Microsoft SDK headers required. Native Windows runtime behavior has not
been tested here. The PE build and shared decoder tests were run on Linux.

Command-line conversion
-----------------------
  pqview.exe convert input.ctpk output.png
  pqview.exe convert input.adx output.wav
  pqview.exe convert input.png output.ctpk --size 256x128
  pqview.exe convert input.wav output.adx --mono
  pqview.exe convert input.ctpk --texture-index 1 -o entry.png
  pqview.exe convert --help

Omit output to use the input stem and destination extension in the same
folder. Existing outputs are protected unless --force is specified.
--texture-index is zero-based; export one entry at a time. PNG export
preserves decoded RGBA and native dimensions. ADX export uses PCM16 WAV
with original rate/channel count and a standard smpl loop chunk if present.
ADX import defaults to whole-track looping; use --loop-start N --loop-end N
(in 32728 Hz output samples) or --no-loop for other behavior. WAV smpl
metadata is not automatically imported. Re-encoding ETC1 or ADX is lossy.

Image import: PNG/JPEG/BMP/GIF/TIFF through Windows Imaging Component;
WebP and other listed formats may require FFmpeg on PATH. Audio import:
PCM16 mono/stereo WAV natively, other listed audio formats with FFmpeg.
--etc1/--etc1a4 select texture compression, --size WxH sets power-of-two
canvas dimensions (8..1024), --mono/--stereo select ADX output channels.
--ffmpeg PATH overrides the optional input decoder. CLI path arguments
use the Windows ANSI code page (as PQConvert does); GUI remains Unicode.

The converter is compiled into pqview.exe, not spawned as a separate tool.
The console subsystem provides synchronous CMD conversion and exit codes.
GUI startup detaches from the console; a brief console flash is possible
when opening the EXE directly. Existing file opening and viewer controls
are unchanged. Future format pairs are registered in src/convert.c's
routes table with their encoder mode or exporter callback.

MODEL VIEWING / EXPORT
Open, drop or run: pqview.exe examples\yu.bam
Hold left mouse and drag in the model preview to orbit horizontally/vertically. Hold right mouse and drag to pan. Reset view restores the original camera. Rotate left/right, Entry navigation and All meshes remain available. Preview is a bind-space PC rasterizer; no original animation or shader execution.
pqview.exe convert examples\yu.bam yu.obj
pqview.exe convert examples\yu.bam yu.png
--model-index N selects a model. OBJ contains positions, normals, UVs and all triangle lists. PNG exports the single supported embedded ETC atlas. The included textured OBJ example links its atlas with yu.mtl. Other model layouts may be rejected; multi-texture models use untextured preview. No model encoding or game runtime changes.
