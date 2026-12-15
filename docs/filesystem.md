# Original asset filesystem

RomFS has one file, data.cpk (1,842,081,704 bytes). Its TOC contains 7,722 unique paths. config/cpk_files.csv records original filenames, sizes and exact CCI/CPK offsets. Generate it with make inspect.

| Top-level directory | Members |
|---|---:|
| event | 2322 |
| battle | 2220 |
| sound | 1233 |
| foe | 360 |
| dungeon | 316 |
| bustup | 311 |
| camp | 286 |
| effect | 189 |
| mapdat | 149 |
| init | 57 |
| quest | 53 |
| tutorial | 46 |
| font | 39 |
| facility | 37 |
| staff | 30 |
| Item | 28 |
| movie | 11 |
| title | 9 |
| Other | 22 |

Source directories are derived from 243 original source-path references, not recovered source files or proven compilation-unit boundaries.
