PQConvert v1.1 - Persona Q 3DS asset converter
==========================================
Windows x64 converter with a WinForms frontend. C99 encoder source included.

Double-click pqconvert.exe to open the graphical interface. Choose an input,
output, CTPK or ADX options, and Convert. You can also drop a file into the
window. The GUI runs the unchanged C99 encoder and displays its output.
Windows .NET Framework 4.5 or later is required for the GUI (typically 4.8
on Windows 10/11). If the compiled GUI helper is absent, the native launcher
uses the installed Framework csc.exe to build it in a temporary directory
and removes it on exit. No SDK download is required. Keep src/PQConvertForm.cs
next to the tool in its src folder. CLI conversion does not require .NET.

Drag a single file onto pqconvert.exe. The result is saved next to the input
with .ctpk or .adx extension. The console pauses when launched by itself.
Or run from Command Prompt:

  pqconvert.exe "my picture.png"
  pqconvert.exe "my picture.png" --size 256x128 -o "custom.ctpk"
  pqconvert.exe "portrait.png" --size 256x256 --etc1a4
  pqconvert.exe "music.wav"
  pqconvert.exe "music.mp3" --stereo --loop-start 32728 --loop-end 327280
  pqconvert.exe "customgraphictest.webp" --size 256x128 --etc1
  pqconvert.exe --help

Inputs
------
Windows: PNG, JPEG, BMP, GIF (first frame), TIFF (first frame), using Windows
Imaging Component. PCM16 mono/stereo WAV is read and resampled by the tool.
Uncompressed BMP is supported directly (opaque). WIC is used for other
BMP variants. PNG/JPEG/WAV need no added libraries on Windows.

WebP (if not supported by installed WIC codecs), MP3, OGG, FLAC and other
formats require FFmpeg available on PATH; or specify --ffmpeg "C:\path\ffmpeg.exe".
FFmpeg is not bundled. It only decodes common source formats into raw
RGBA or PCM. The CTPK and ADX encoders are written in C99, not FFmpeg wrappers.

Graphics
--------
CTPK v1, one texture, native PICA little-endian 8x8 tile order; ETC1 or
ETC1A4 automatically selected from source alpha. Use --etc1 or --etc1a4 to
force either format. Output dimensions are powers of two (8..1024 per axis).
Default canvas is 256x128 for wide, 128x256 for tall, 256x256 otherwise.
--size WxH selects canvas; the source is aspect-fitted and centered, with
area resampling. Opaque canvas pads white, alpha canvas pads transparent.
No image is stretched. Native ETC block compression is lossy. Metadata is
modelled on the original game files; this is not the original retail encoder.

Audio
-----
ADX type 3/version 4, 18-byte blocks, 4-bit, 32728 Hz, 500 Hz highpass
parameter, unencrypted, mono or stereo; C99 quantization/predictor.
Native PCM16 WAV is resampled linearly; other audio uses FFmpeg input decoding.
--mono/--stereo chooses channels (WAV defaults to original, other inputs
are decoded to stereo unless --mono). Loop defaults to the entire clip.
--loop-start and --loop-end are sample frame indexes at OUTPUT sample rate
32728 Hz; end is exclusive. --no-loop omits embedded loop metadata; the
current Persona Q debug player may still loop such files by design.
No HCA or other game formats are implemented.

Integration
-----------
Copy the generated .ctpk/.adx into the Persona-Q-comp repository-root assets/
folder and run its build.bat. Existing asset discovery adds compatible files
to Graphic Test and Music Test. No source edits or original file replacement.
--force permits overwriting an existing output. Without it, existing outputs
are preserved. The converter itself does not need the original ROM.
Windows narrow-path CRT is used; use filenames representable in the current
Windows code page. This is a single-file conversion tool, not a batch editor.

Example
-------
examples/customgraphictest.ctpk is the supplied 1280x720 image, fitted into
256x128 with a 228x128 image area and 14 white pixels on each side. ETC1,
16512 bytes. customgraphictest-decoded.png is the actual engine-decoded
preview, not an independently resized source image.

Build & verification
--------------------
Run build.bat using LLVM clang.exe/lld-link.exe on PATH or in llvm/bin.
The Persona Q bundled LLVM can also be used from tools/pqconvert/.
No Windows SDK needed. build.bat also compiles the WinForms helper if the
installed Framework compiler is present. The prebuilt launcher/encoder was
cross-compiled for Windows x64. This environment cannot compile or run the
WinForms frontend, so its Windows runtime behavior is not verified.
Its Windows runtime/WIC/drag-and-drop behavior has not been run in Windows.
The same C99 encoder was built and run on Linux; engine compatibility was
verified with the existing project C99 texture and ADX decoders, catalogue
validators, and streaming loop tests. See tests/verification.txt.

Model conversion: select BAM / BCMDL / CGFX and OBJ in the GUI, or run pqconvert.exe input.bam -o output.obj. CLI also accepts -o output.png to export the single embedded texture atlas. Both tools compile the same model decoder from ../pqview/src; keep their source directories together when rebuilding. Model export is bind pose only, no model encoding.
