# IW9 1.25 anchors

RVAs of the IW9 1.25 (S6) executable, image base 0. The dump in `re_reference/iw9/ship/` is a later build, so its addresses differ. Use these RVAs with the flat 1.25 image (`img125.bin`, file offset = RVA) and the `tools/re/` scripts. A live process or a crash file uses ASLR: RVA = address - module base.

Proof levels are the ones in `AGENTS.md`. A row with `hint` or `control` needs an `asm` proof before code depends on it.

## Stream

| RVA | Function | Facts | Proof |
|---|---|---|---|
| 0x326D460 | Load_Stream | `ecx` 1 reads nothing. Block 11 is zero-filled | asm |
| 0x326D0B0 | push stream | `ecx` is the block. Remap at 0x326D130 | asm |
| 0x326D01F | pop stream | Block 1 restores its position. Block 2 aligns to 32 and is cumulative | asm |
| 0x326D080 | push preload (`DB_PushPreloadProcessing`) | Increments the depth. At depth 0 it calls 0x3012C70 | asm |
| 0x326D010 | pop preload (`DB_PopPreloadProcessing`) | Decrements the depth. At depth 0 it jumps to 0x3012CB0 | asm |
| 0x3012C70 | preload region start | Saves the position of all 16 blocks (0x28EB440) | asm |
| 0x3012CB0 | preload region end | For each of the 16 blocks with a changed position: 1 byte block id and u32 delta. Then 1 byte 0. Walk size = 5 * changed blocks + 1 | asm |
| 0x28EB440 | block position | Position of block `ecx` | asm |
| 0x28EB210 | align and allocate | `ecx` is the alignment mask | asm |

## Zone load

| RVA | Function | Facts | Proof |
|---|---|---|---|
| 0x3261A90 | header check | Reads `header_version` 0x17. Sets descriptor+0x44 = (magic == `IWffa100`), accepts `IWffc100` | asm |
| 0x32618C6 | preload buffer allocation | Sizes a buffer from header 0x38 before the file reader | hint |
| 0x28E62F0 | unsigned zone gate | `jz` at 0x28E6304 (`74 30`) calls DirtyDiscError for an unsigned zone | asm |
| 0x28E6350 | InitInflator | r8b = descriptor+0x44 | asm |
| 0x28EC2A0 | asset loop | Calls the asset switch. The asset index is on the stack near return address 0x28EC30D | asm |
| 0x6BC4270 | `Load_XAsset` switch (active) | 0x6BBA230 is a second copy that the asset loop does not call | asm |
| 0x6BC4479, 0x6BC42AB | asset switch return addresses | Used by `tools/re/idx.py` and `tools/iw9_bench.py --triage` | asm |

## File reader (object at `[zone + 0x808]`)

| RVA | Function | Facts | Proof |
|---|---|---|---|
| 0x28E6590 | setup | `[reader + 0x158]` total size. `[reader + 0xA0]` buffer count, 0x80000 bytes each, limit 0x10 or 0x14 | asm |
| 0x28E6BA0 | raw read | slot = `[reader + 0xA4] % [reader + 0xA0]` | asm |
| 0x28E69A0 | compressed read | Sub-reader at `reader + 0xB8`. Ring base `+0x80`, index `+0x88`, count `+0x90`, entry 0x8F968 bytes | asm |
| 0x28E6D40 | close | Frees the buffers and sets both counts to 0 | asm |
| 0x3016B70 | zone slot teardown | Calls close for `[zone + 0x808]` | asm |

## Loaders

| RVA | Loader | Facts | Proof |
|---|---|---|---|
| 0x7EDE2C0, body 0x7EDD240 | XModel (type 9) | 6 pushes of block 2, none of block 1 | asm |
| 0x6BBDCE0 | light grid chunk | Pushes block 2 at 0x6BBDD27 | asm |
| 0x6BBEDE0 | GfxWorld array entry at 0x1A60 (0x48 bytes, count at 0x1A58) | Pushes block 14, then arrays at 0x20, 0x28 and 0x30 | asm |
| 0x7F0484B | compressed buffer resident data | Pushes block 2 | asm |
| 0x7EB731D | image pixels | Pushes block 1 | asm |
| 0x7ED55A0, 0x7EDA400 | StTerrain (type 129), both switches | Push block 2. The block 1 copy at 0x7ED0780 is not called | asm |

## Header (`IWffc100`, 0xD8 bytes)

| Offset | Field |
|---|---|
| 0x14 | resident size (file size - 0xD8) |
| 0x30 | decompressed size |
| 0x38 | preload walk size |
| 0x40 | `block_sizes[16]`, u64 |

## Preload region asset types

`opens_preload_region` in `src/games/iw9/zone/zone.cpp` lists 20 types: `XANIMPARTS`, `XMODEL_SURFS`, `MATERIAL`, `COMPUTESHADER`, `LIBSHADER`, `VERTEXSHADER`, `HULLSHADER`, `DOMAINSHADER`, `PIXELSHADER`, `TECHNIQUE_SET`, `IMAGE`, `SOUND_BANK`, `SOUND_BANK_TRANSIENT`, `STREAMING_INFO`, `KEY_VALUE_PAIRS`, `DECAL_VOLUME_MATERIAL`, `DECAL_VOLUME_MASK`, `SNDMODIFIER`, `SNDASSET`, `GFXUMBRATOME`.

Proof: `hint`. The first 16 come from the IW8 model. The last 4 make the `mp_fort_zt` walk size close to stock (control). Re-verify each type: find the loaders in the active switch 0x6BC4270 that call 0x326D080.
