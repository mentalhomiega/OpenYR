---
format_id: scenario-terrain
title: Scenario terrain data
summary: Stores a scenario's terrain cells in the Base64-encoded IsoMapPack sections.
kind: file
filenames:
  - "*.MAP"
  - "*.MPR"
  - "*.YRM"
source_files:
  - code/display.cpp
  - code/map.cpp
  - code/ini.cpp
  - code/lcw.cpp
  - code/lcwpipe.cpp
  - code/lcwstraw.cpp
  - code/lzopipe.cpp
  - code/lzostraw.cpp
  - code/overlay.cpp
  - code/preview.cpp
  - code/session.cpp
related:
  - type: format
    id: ini-syntax
---

Scenario map files are INI files, but their terrain cells are stored as binary data. The data is Base64-encoded and split across the assignments of an IsoMapPack section. Each revision of the format has its own section, from `[IsoMapPack]` to `[IsoMapPack5]`.

The loader decodes the assignment values in section order and ignores their keys. Keep each value to 127 characters or fewer. A longer value is cut short, which corrupts the data.

The loader reads all five sections in revision order and applies every one that is present, so a later revision can overwrite cells that an earlier one set. A missing section changes nothing.

A damaged `[IsoMapPack4]` or `[IsoMapPack5]` section stops the load. The game shows an error message, and the debug log names the section. A map loaded after this failure still uses its own theater's resources. Damage in an older revision does not stop the load.

## Revisions

| Section | Compression | Cell data |
| --- | --- | --- |
| `[IsoMapPack]` | LCW | Tile type, sub-tile and height for the original 128 by 128 cell grid |
| `[IsoMapPack2]` | LCW | Cell records, ending with a 0,0 coordinate |
| `[IsoMapPack3]` | None | Cell records, ending with a 0,0 coordinate |
| `[IsoMapPack4]` | LZO | Cell records, ending with a 0,0 coordinate |
| `[IsoMapPack5]` | LZO | Cell records with the cell's ice-growth flag, ending with a 0,0 coordinate |

`[IsoMapPack]` stores no coordinates. It holds three runs of 16,384 entries, one entry per cell of the 128 by 128 grid, in rows of increasing Y with X increasing within each row. The first run holds every cell's tile type in 2 bytes, the second every sub-tile in 1 byte, and the third every height in 1 byte.

The later revisions store a list of cell records, only for the cells they set. Each record holds these fields, in order, with multi-byte values little-endian:

| Field | Size |
| --- | --- |
| X coordinate | 2 bytes |
| Y coordinate | 2 bytes |
| Tile type | 4 bytes |
| Sub-tile | 1 byte |
| Height | 1 byte, signed |
| Ice-growth flag | 1 byte, `[IsoMapPack5]` only |

The list ends with an X and Y of 0 and no further fields, so cell 0,0 cannot have a record. A record for a cell outside the map is skipped. A `[IsoMapPack4]` or `[IsoMapPack5]` list that ends cleanly between records loads in full even without the 0,0 terminator, and so does one that ends in one to three zero bytes.

Section size limits count decoded bytes: a section's bytes after Base64 decoding and before decompression. `[IsoMapPack5]` accepts up to 5,784,964 decoded bytes, enough for a record for every cell of the 512 by 512 grid written in 8 KiB blocks. A larger section is damaged. The other four sections are read up to 512,000 decoded bytes, and anything past that is dropped. A section cut short by this limit is damaged when the records read end inside a record.

`[IsoMapPack4]` and `[IsoMapPack5]` compress the record list with LZO in blocks. Each block starts with two 16-bit counts, the compressed size and then the uncompressed size, followed by the compressed bytes. Write blocks of at most 8 KiB of records. The size limit above assumes that block size, and a block that expands past 16 KiB is damaged.

An LZO section is damaged when any of these holds:

- A block does not decompress, or expands to a size other than its header states.
- The records end inside a record, even when every block present decompresses.

A section that ends partway through a block header or a block's compressed bytes ends at the last whole block, as gamemd reads it: the cells read before the cut are kept, and the debug log notes the cut. It is damaged only when those records end inside a record. Zero bytes after the last block are padding, not a partial header.

A block header with both counts 0 is an empty block and is skipped, wherever it stands. Bytes that follow the end of a block's compressed data are ignored when the block expands to the size its header states.

`[IsoMapPack]` and `[IsoMapPack2]` use LCW blocks with the same two-count header. Each block expands to at most 8 KiB and takes at most 10,308 compressed bytes. The read ends at a block that breaks either limit, has a count of zero, or runs out of bytes. It also ends at a block that decodes to fewer bytes than its header states, whose commands read past its compressed bytes, or that copies from a position it has not yet decoded.

When an `[IsoMapPack]`, `[IsoMapPack2]` or `[IsoMapPack3]` read ends early, the load continues. Cells the read did not reach keep the terrain they had, except for these cells, which become clear ground:

- In `[IsoMapPack]`, every cell whose tile type was not reached.
- In `[IsoMapPack2]` or `[IsoMapPack3]`, a cell whose record was cut off between its coordinates and its tile type.

A cell whose tile type is higher than the number of tile types the theater's INI file defines is clear ground too, in every pack. Such a cell is logged and keeps no sub-tile.

## Overlay packs

`[OverlayPack]` and `[OverlayDataPack]` store each cell's overlay type and overlay frame for the whole 512 by 512 cell grid. Each holds one byte per cell, in rows of increasing Y with X increasing within each row, compressed in LCW blocks and Base64-encoded as `[IsoMapPack]` is. In `[OverlayPack]`, `255` means no overlay, and so does a value that is not the index of an overlay type in the loaded rules.

With [`NewINIFormat=5`](/keys/newiniformat/), `[OverlayPack]` holds two bytes per cell, the low one first, and `65535` means no overlay.

The loader reads both sections only when `NewINIFormat` is above 1, and ignores the bytes for cells outside the playfield. It reads `[OverlayPack]` up to 512,000 decoded bytes and `[OverlayDataPack]` up to 256,000, and drops anything past that.

## Preview pack

`[Preview]` and `[PreviewPack]` hold the map's preview picture. The last two numbers of `Size=` in `[Preview]` are the picture's width and height in pixels. `[PreviewPack]` holds the pixels as red, green and blue bytes, row by row, in LZO blocks and Base64 as `[IsoMapPack4]` is. The multiplayer map list reads both sections wherever they stand in the file, before or after `[Map]`, and shows no preview for a file with neither.
