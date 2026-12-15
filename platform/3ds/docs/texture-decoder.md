# Persona Q texture pass (USA)

Evidence from the supplied original ARM executable (SHA-256 `2c35a688f9f5df986105b5ca0a24756642fc0b72c05f778b907cfd01fb483140`) and actual CPK members, without web research.

| Address | Evidence / reconstruction |
|---|---|
| 0x004D0C98 | Original 14-entry GPU format table (224 bytes). All 14 entries match the C99 table byte-for-byte. |
| 0x001467F4 | Original indexed 16-byte format lookup. C99 adds bounds checking. |
| 0x003289D4 | Wrapper returning format/type/bits. |
| 0x0014ECE0 | TMX pixel-type to bit depth, reconstructed switch. |
| 0x0014FD24 | TMX palette-type to bit depth, reconstructed switch. |
| 0x0014DE38 / 0x0014DE84 | Original 4-bit and 8-bit palette conversion loops; alpha doubles below 128 and saturates otherwise. 8-bit index swaps bits 3 and 4. Output word is RRGGBBAA. |
| 0x00150C00 / 0x00150D18 | TMX indexed lookup and low-nibble-first 4-bit expansion. |
| 0x001434D0 | Original TMX loader: dimensions at +18/+20, palette and pixel data beginning at +64. |
| 0x00135B44 / 0x00146E00 | TGA header and pixel conversion path. Only portable uncompressed truecolor subset implemented. |

CTPK/STEX container parsing is a data-driven C99 reimplementation. ETC1/ETC1A4 pixel decoding is a software equivalent of the native GPU texture format, not a recovered CPU routine. Texture dimensions, alpha/color block ordering, and 8x8 tile layout were validated with real images. No GPU command sequence is translated yet. The table and palette arithmetic are reconstructed from original instructions; no assertion of full ARM instruction parity or exact GPU rounding is made.

## Original archive scan

807 successful files: 722 ETC1A4 CTPK, 38 ETC1 CTPK, 45 ETC1A4 STEX, 2 indexed TMX. Every successful CTPK contained one texture. Two `.ctpk`-named raw icon files (`Transrate/icon40.ctpk`, `Transrate/icon48.ctpk`) do not begin with CTPK magic and are deliberately rejected; their raw pixel layout is not verified. There are no loose TGA members. The scan verifies successful decoding, not pixel-perfect parity for every image; eight actual decoded previews were inspected visually.

## Runtime smoke tests

| Original member | Size | RGBA8 FNV-1a |
|---|---:|---|
| battle/panel/bustup/btl_face_001.ctpk | 33024 | 2819b77c |
| effect/be_0001.stex | 4224 | a175ddbe |
| font/f09_001.tmx | 32896 | 875590a7 |

All three remain original member bytes in assets/ and pq_boot.assets. The native startup smoke test reuses 33,024 bytes input and 262,144 bytes decoded output. The generic decoder itself uses caller-owned buffers and does not allocate. The boot smoke checksums are host reference values. Native SD I/O, GPU presentation and actual console boot still require testing. CIA ID unchanged from previous build: 000400000F7A9D00.

## Host verification

```sh
cc -std=c99 -O2 -Wall -Wextra -Werror -Iinclude tests/texture_test.c src/runtime/assets.c src/asdsdk/Sys/Graphics/texture/*.c -o texture_test
./texture_test pq_boot.assets
cc -std=c99 -O2 -Wall -Wextra -Werror -Iinclude tests/assets_test.c src/runtime/assets.c -o assets_test
./assets_test pq_boot.assets
python3 build.py --host-tools
```

All passed. Windows bundled compiler/batch execution has not been tested on Windows. Runtime display stays black as in the previous project; no unrelated boot changes.
