# ROM data formats

The formats of the data in the ROMs of Oracle of Ages and Oracle of Seasons (US), as the native readers of `engine/game/data/`, the ghost's room classification and the mods' composition read them. They are described as the data sits in the ROM and as oracles-disasm and LynnaLab rebuild it. Sources: the `data/ages/*.s`, `objects/`, `rooms/`, `tileset_layouts/` and `tools/build/*.py` files of the disassembly at the commit pinned in `config/disasm.json`, and the classes of LynnaLib (LynnaLab, MIT licence), which implement these formats.

Conventions:

- the addresses of tables come from the disassembly's symbol files (`ages.sym`, `seasons.sym`), through the tables generated from them (`engine/game/data/oracles_tables_*.c`, `engine/game/guest/guest_tables_*.c`); this document describes formats, not places;
- "BE" is a 16-bit word written high byte first, as the disassembly's `dwbe` macro does; other words are little-endian, as on the Game Boy;
- a "3-byte pointer" is `bank, address BE`;
- a room is identified by a 12-bit index, `group << 8 | room`; there are eight groups of 256 rooms;
- the disassembly keeps the original compressed forms under `precompressed/` to rebuild the ROM bit for bit; a reader that starts from the ROM decompresses itself, with the algorithms of section 9.

Seasons shares these formats; its differences are noted inline and summed up in section 12.

## 1. Tables by room

Each group has, for its 256 rooms, a byte or a pointer in the following tables.

| Table | Per room | File |
| --- | --- | --- |
| `roomTilesetsGroupTable` → `groupNTilesets.bin` | tileset index; groups 6 and 7 share the tables of groups 4 and 5 | `tilesetAssignments.s` |
| `roomLayoutGroupTable` | pointer to the compressed layout, section 2 | `roomLayoutGroupTable.s` |
| `objectData` (`objects/ages/pointers.s`) | pointer to the room's object stream, section 5 | `objects/ages/` |
| `warpSourcesTable` | the warps leaving the room, section 6 | `warpSources.s` |
| `chestDataGroupTable` | the group's chests, entries `yx, room, treasure` ended by `$ff` | `chestData.s` |
| `roomPackData` (groups 0 and 1) | bits 0-6 graphics pack, bit 7 forced reload when leaving the pack | `roomPacks.s` |
| `musicAssignmentGroupTable` | music identifier | `musicAssignments.s` |
| `roomsInAltWorldTable` | bit set if the room is in the past | `roomsInAltWorld.s` |
| `dungeonRoomPropertiesGroupTable` (groups 4 and 5) | bits: up `$01`, right `$02`, down `$04`, left `$08`, key `$10`, chest `$20`, boss `$40`, dark `$80` | `dungeonProperties.s` |
| `singleTileChangeGroupTable` | entries `room, flag mask, position, tile`; special masks `$f0` unlinked, `$f1` linked, `$f2` after an unlinked game | `singleTileChanges.s` |

## 2. Room layouts

### 2.1 Group table

`roomLayoutGroupTable` holds, per group: a mode byte (`$01` small rooms, `$00` large rooms), a 3-byte pointer to the group's table of rooms, a 3-byte pointer to the base of the data, a padding byte.

### 2.2 Small rooms (layout groups 0 to 3 in Ages, 0 to 4 in Seasons)

The decompressed layout is 80 bytes: 8 rows of 10 metatile indices. In RAM the game lays it out with a stride of 16 per row.

The group's table has a word per room: bits 0-13 offset from the base, bits 14-15 compression mode.

| Mode | Encoding |
| --- | --- |
| 0 | 80 raw bytes |
| 1 | per block of 8 bytes: a key byte, then the block's most frequent byte if the key is not zero, then the bytes that differ from it in order; bit `i` of the key says byte `i` is the common one; a zero key means 8 raw bytes |
| 2 | the same per block of 16 bytes with a 2-byte key |

This is `compressData_commonByte` of `tools/common.py`. The original game picks mode 0 unless one of the others is strictly smaller.

### 2.3 Large rooms (layout groups 4 and 5 in Ages, 5 and 6 in Seasons)

The decompressed layout is 176 bytes: 11 rows of 16 bytes, 15 of them used. The file `rooms/ages/large/roomGGRR.bin` is 176 bytes.

Each group has a dictionary of 4096 bytes (`dictionary4.bin`, `dictionary5.bin`) at the start of its data. The group's table has a word per room: offset from the base plus `$200`. The stream is a series of blocks: a flag byte, then eight items, a bit per item read from bit 0 to bit 7. Bit 0: a literal byte. Bit 1: a little-endian word, bits 0-11 offset in the dictionary, bits 12-15 length minus 3, so copies of 3 to 18 bytes. Decompression stops after 176 bytes (`compressRoomLayout.py`, dictionary mode).

An image with expanded tilesets (section 3.5) stores its large rooms raw: the group's table has a word per room, offset from the base plus `$200`, and the 176 bytes follow, without a dictionary (its `@loadLargeRoomLayout`). Its small rooms are as above.

### 2.4 Substitutions after loading

The layout in RAM is only true after `applyAllTileSubstitutions`: `standardTileSubstitutions` (by room flag bit and collision mode, pairs `new, old` ended by `$00`; indexed by `wActiveCollisions` in Ages, by `wActiveGroup` in Seasons), `singleTileChanges` (section 1), then the room's own code (`code/ages/roomSpecificTileChanges.s`). This is why the host never computes a neighbouring room's terrain itself: the ghost instance lets the game load it (`docs/ARCHITECTURE.md`).

### 2.5 Where a small layout may be placed

`loadRoomLayout` (`code/bank0.s`, `@loadSmallRoomLayout` and `@loadLayoutData`) keeps the bank of the offset table apart from the bank of the streams' base, so both blocks can be pointed elsewhere without moving the loader. The table of 256 words is read directly in its bank and must fit in it whole. Each stream starts between zero and `$3fff` bytes from the base; the compression bits are not extra address bits (`m_RoomLayoutPointer`, `include/macros.s`, encodes the same physical offset).

The start is normalised differently by the two games. Ages takes `$40` off the high byte and moves to the next bank while the address is past `$7fff`, without changing `hFF8C`. Seasons corrects a single overflow: an address from `$8000` to `$bfff` is brought back by `xor $c0` and the bank `hFF8C` is incremented in place; an address of `$c000` or more would land in `$0000-$3fff`, outside the switchable bank. A small layout's start, at most base plus `$3fff`, stays in the case both games correct; a validator of large layouts must apply each game's rule.

The loader then prefetches 176 bytes with `readByteSequential` into a scratch buffer before decompressing: the stream may cross a bank boundary, but the whole prefetch window must stay readable, and no placement may make the one-byte bank selector wrap to zero. The reach of the starts does not mean a recompressed group fits: 256 distinct raw layouts take 20 480 bytes, and a composer checks the offsets of its final placement.

## 3. Tilesets

### 3.1 Definition

`tilesetData`: 8 bytes per tileset.

| Byte | Meaning |
| --- | --- |
| 0 | bits 4-7 collision mode (`wActiveCollisions`), bits 0-3 dungeon index, `$f` none |
| 1 | flags: `$80` past (Subrosia in Seasons), `$40` underwater, `$20` side-scrolling, others in `tilesetFlags.s` |
| 2 | unique graphics header index (`uniqueGfxHeaders.s`) |
| 3 | main graphics header index (`gfxHeaders.s`) |
| 4 | palette header index (`paletteHeaders.s`) |
| 5 | tileset layout index: mappings and collisions (`tilesetHeaders.s`) |
| 6 | room layout group |
| 7 | tile animation group, `$ff` none |

Seasons: an entry may be `$ff, pointer, 5 zero bytes` (`m_SeasonalTileset`); the pointer designates four 8-byte entries, spring, summer, autumn, winter, chosen by `wRoomStateModifier`.

### 3.2 Metatile mappings

Decompressed, a tileset's mappings are 2048 bytes: 256 metatiles x 8 bytes, four 8x8 tile indices in the order top-left, top-right, bottom-left, bottom-right, then four CGB attribute bytes in the same order (bits 0-2 palette, bit 3 VRAM bank, bit 5 flip X, bit 6 flip Y, bit 7 priority). LynnaLab reads `index*8 + y*2 + x` for the indices and `+4` for the attributes.

In the ROM this table is stored in two steps. `tilesetLayoutTable` points, per layout index, to a list of 8-byte `m_TilesetLayoutHeader`: dictionary index, source bank, source address BE, destination BE with the WRAM bank in the low 4 bits, size BE with a continuation bit 7 in the high byte. The destinations are `w3TileMappingIndices` and `w3TileCollisions`. The mapping data loaded are **indices** of mapping rows; `loadTilesetLayout` unfolds them into 8 bytes per metatile through `tileMappingTable`, `tileMappingIndexData` and `tileMappingAttributeData`, tables shared by every tileset that deduplicate the 4-byte rows. The index and collision streams are compressed with the dictionary LZ of section 9.3, with the dictionaries `mappingsDictionary.bin` and `collisionsDictionary.bin` of `tilesetHeaders.s`.

A native reader can reproduce this unfolding, as LynnaLab does and as `engine/game/data/tileset.c` does, or rebuild the 2048 bytes per tileset beforehand from the same tables.

### 3.3 Collisions

256 bytes per tileset, one per metatile: `0` free, `1` to `15` shapes by quadrant (a bit per solid subtile), `16` and more special shapes read through the code's `@specialCollisions` table. In RAM, `wRoomCollisions` receives each cell's metatile byte.

### 3.4 Tile properties

Tables by collision mode (overworld, indoors, dungeon, side-scrolling, underwater, a fifth), lists of pairs `tile, value` ended by `$00`: `tileTypeMappings.s` (the tile's type for Link: hole, vine, grass, stairs, whirlpool, ice, puddle, water, sea...), `hazards.s` (water `$01`, hole `$02`, lava `$04` for objects), `breakableTiles.s`, `cliffTiles.s`, `pushableTiles.s`, `keydoorTiles.s`, `warpTiles.s`, `interactableTiles.s`, `itemPassableTiles.s`, `enemyUnspawnableTiles.s`, `conveyor*.s`, `seaEffectTiles*.s`, `timewarp*.s`, `landableTilesFromCliffs.s`, `facingDirAfterWarp.s`, all in `data/ages/tile_properties/`.

### 3.5 Expanded tilesets

A fan game built on the disassembly's expanded tilesets (Gifts of Kinomi and Moonrise Regalia; Temple of Seasons on Seasons' engine) replaces sections 3.2 and 3.3 and the layout group of section 3.1. `expandedTilesetMappingsTable` has 3 bytes per tileset, by the low seven bits of `wTilesetIndex` (the room's byte in `roomTilesetsGroupTable`, unless the code chooses another): the data's address BE, then its bank; a first byte `$ff` makes it seasonal, the next two a little-endian pointer within the table's bank to four such entries chosen by `wRoomStateModifier` (`lookupExpandedTilesetTable`). The data is the 2048 bytes of mappings, already unfolded (8 bytes per metatile), then the 256 collisions; `loadTilesetLayout` copies both, whenever `wTilesetIndex` differs from `wLoadedTilesetLayout`: a seasonal tileset kept from one room to the next keeps the season it was loaded in.

The room's layout group is no longer the tileset's: `wLayoutGroupOverride` (the old `wTilesetLayoutGroup`) is `$ff` unless the code chooses one (the Maku tree's screen, a season); while it is `$ff`, `loadRoomLayout@getLayoutGroup` reads `@layoutGroupTable` at the group `getAdjustedRoomGroup` gives (Ages' engine: groups 0 and 1 as 2 and 3 when bit 0 of the room's flags is set; Seasons' engine: group 0 by the season).

## 4. Graphics and palettes

### 4.1 Graphics headers

`gfxHeaderTable`: `$bb` pointers to lists of 6-byte entries (`m_GfxHeaderHelper`):

| Bytes | Meaning |
| --- | --- |
| 0 | bits 0-5 source bank, bits 6-7 compression mode |
| 1-2 | source address BE |
| 3-4 | destination BE; the low 4 bits are the VRAM or WRAM bank; the address is a multiple of 16 |
| 5 | bits 0-6 size in 16-byte blocks minus 1; bit 7 set when another entry follows |

`loadGfxHeader` requires the screen off. The tilesets' unique headers (`uniqueGfxHeaders.s`, `$15` entries) have the same format, are loaded one entry per frame with the screen on, and may end with `$00, palette index`. Object headers (`objectGfxHeaders.s`, `m_ObjectGfxHeader file [, continue]`) load 32 blocks, 512 bytes, into a sprite slot, whatever their graphic's size (the load of a smaller graphic reads on past its end); the continuation flag chains the next header for objects with more than 32 tiles. They are 3 bytes: the bank and the mode as above, then the address BE, its bit 15 the continuation flag. The tree headers' table follows the objects' (`objectGfxHeaderTable`, `$e0` headers at `3f:5a8a` in Ages, `$c7` at `3f:5afb` in Seasons; `treeGfxHeaderTable`, `$0b`, at `3f:5d2a` and `3f:5d50`), both named by the code at the same places in both games (`ld hl,objectGfxHeaderTable+1` at `3f:41d4`, `ld hl,treeGfxHeaderTable` at `3f:42f5`, `ld hl,objectGfxHeaderTable` at `3f:42ff`). Animation headers (`animationGfxHeaders.s`, `m_GfxHeaderAnim file, destination, size, source offset`) are 6-byte entries without a continuation bit, transferred by the DMA queue at vblank. Uncompressed headers (`uncmpGfxHeaders.s`) follow the same scheme. Only the first megabyte (banks `00`-`3f`) is reachable from a header's 6-bit bank: `decompressGraphics` maps `bank and $3f`.

The European ROMs (section 8.2) have the same `$bb` headers, their table at `17:451e` in Ages and `16:4000` in Seasons (`loadGfxHeader` at `00:0626` and `00:0602`, as in the US ROMs), with one more kind of entry: a first byte `$00`, then five sources of 3 bytes (bank and mode, address BE), one per language, then the destination (2 bytes) and the size byte; `loadGfxHeader` takes the source of `wActiveLanguage` (`$c62a`). These entries carry the graphics with text: in each game the file select and its screens (copy, erase, new file, secret, link, name entry, message speed), the save menu, the game over and "to be continued" screens, the secrets' screens (their list, the hero's secret, the linked game's secret, the error), the dungeons' names and a label of the inventory. Some are split there: the European `gfx_fileselect` loads its first 16 blocks by language and the rest from one source. The title screen, the icons and the credits have one version (the credits and Seasons' caravan sprite were redrawn for every language alike). `engine/language/language_gfx.c` compares the loads of a header, US and European in each language, byte by byte, to find which US graphic carries what text (section 16).

### 4.2 Palettes

`paletteHeaderTable`: `$cb` pointers to lists of `m_PaletteHeaderBg` or `Spr` entries: a control byte (bits 0-2 number of palettes minus 1, bits 4-6 first palette, bit 3 background or sprites, bit 7 another entry follows), then a 16-bit pointer to the colours. Colours are little-endian RGB555 words (`m_RGB16 r, g, b`, 5-bit components), four per palette. Some headers point to RAM instead of ROM.

## 5. A room's objects

### 5.1 Object stream

For each group, a table of 256 pointers (`objects/ages/pointers.s`) gives the room's object stream, read by `parseObjectData`. An opcode stays active for the following entries until the next opcode (`objects/macros.s`, `M_LASTOPCODE`), which packs the lists.

| Opcode | Entry | Bytes | Fields |
| --- | --- | --- | --- |
| `$f0` | condition | 1 | bits 0-3 the seasons the following entries apply in (Seasons); in Ages, a room property |
| `$f1` | interaction without position | 2 | id, subid |
| `$f2` | interaction | 4 | id, subid, y, x |
| `$f3` | pointer | 2 | includes a list ended by `$fe` |
| `$f4` | "before event" pointer | 2 | included if bit 7 of the room flags is 0 |
| `$f5` | "after event" pointer | 2 | included if bit 7 is 1 |
| `$f6` | random enemies | 3 | flags: bit 0 always respawns, bit 1 not counted in `wNumEnemies`, bit 2 anywhere, bits 5-7 quantity; id, subid |
| `$f7` | placed enemy A | 5 | flags: bit 0 respawns, bit 1 not counted; id, subid, y, x; the following entries omit the flags |
| `$f8` | part | 3 | id, subid, yx in two nibbles; blocks random placement at that position |
| `$f9` | object with parameter | 6 | type (0 interaction, 1 enemy B, 2 part), id, subid, var03, y, x |
| `$fa` | item drop | 3 | flags: bit 0 respawns; item; yx in nibbles; the following entries omit the flags |
| `$fe` | end of an included list | 1 | |
| `$ff` | end | 1 | |

Y and X are in pixels, at the metatile's centre; LynnaLab packs a position `(y−8, x−8)` that is a multiple of 16 into the short form.

### 5.2 Data by identifier

- `interactionData`: 3 bytes per id, object graphics header index, OAM tile base (bits 0-6), then default animation (bits 0-3), palette (bits 4-6), VRAM bank (bit 7); or `$80` as second byte and a pointer to a list by subid (`m_InteractionSubidData`, with a continuation bit).
- `enemyData`: 4 bytes per id, graphics header, `enemyCollisionMode` (bit 7 collisions on), index into `extraEnemyData`, palette and tile base; or a pointer to a list by subid.
- `partData`: 8 bytes per id, graphics header, collision mode, Y and X radii, damage, health, tile base, OAM flags, reserved.
- `objectGfxHeaderTable`: section 4.1.
- Animations: `interactionAnimationTable`, `enemyAnimationTable`, `partAnimationTable`, `specialObjectAnimation*`; per id, a list of animation pointers; each animation is a series of pairs `duration, OAM index` with an `m_AnimationLoop` loop (16-bit relative offset).
- OAM blocks: `interactionOamData`, `enemyOamData`, `partOamData`, `specialObjectOamData`; a count, then per sprite `y, x, tile, attributes`; the game adds the object's tile base and flags; the origin is the object's corner (LynnaLab subtracts 16 in Y and 8 in X to display it).

### 5.3 Static dungeon objects

`staticDungeonObjects`: per dungeon, 6-byte entries `type (3 interaction, 4 enemy, 5 part), room, id high, id low with bit 7 → bit 1 of enabled, y, x`, loaded by `parseStaticObjects`.

### 5.4 Treasures

`treasureObjectData`: per treasure identifier, either 4 bytes (`m_TreasureSubid`) or an `m_TreasurePointer` to a list of subids:

| Byte | Meaning |
| --- | --- |
| 0 | bits 4-6 spawn mode (`treasureSpawnModes.s`: instant, cloud, falls, from a chest, underwater, buried...), bits 0-2 grab mode, bit 7 pointer |
| 1 | parameter passed to `giveTreasure` (level, quantity) |
| 2 | text shown (`TX_00XX`, `$ff` none) |
| 3 | graphics: subid of interaction `$60` in `interactionData` |

`treasureObjectData` holds one 4-byte entry per treasure identifier, from 0, as many as its symbol's size divided by 4 (`$63` in both games). An entry whose byte 0 has bit 7 set is a pointer: bytes 1-2 are the address, in the same bank, of the list of that treasure's subids, 4-byte entries in the format above, and byte 3 is `$00`; a null address is no list. A list has no count and no terminator (the game indexes it by subid): it ends where the next list begins, the lists following one another after the table, and the last one ends with the section, at the end of the last `treasureObjectDataXX` label. The call transaction reads there whether the game itself gives a treasure with a parameter (byte 1 of the entry, or of one of its subids).

`treasureCollectionBehaviourTable`: 3 bytes per treasure identifier, from 0, as many as its symbol's size divided by 3 (`$68` in both games), read by `giveTreasure`:

| Byte | Meaning |
| --- | --- |
| 0 | low address, in the `$c6xx` block, of the variable the treasure acts on (`$00`: none) |
| 1 | bit 7: no sound; bits 0-3: the action with the parameter: 0 nothing more, 1 set bit `param`, 2 increment, 3 increment in BCD, 4 add `param` in BCD, 5 set to `param`, 6 set the dungeon's bit, 7 increment the dungeon's key count, 8 set to `param` if greater (a level, a companion), 9 add ring `param` unappraised, `$a` add `param`, `$b` set upgrade bit `param`, `$c` add `param` capped by the next byte (health), `$d` add `param` in BCD capped by the next byte, `$e` add rupee value `param`, `$f` add `param` in BCD capped by the satchel's level |
| 2 | sound played |

`getRupeeValue@rupeeValues` (bank 0): one 16-bit little-endian word in BCD per rupee value, the amount it stands for (`$0010`: 10 rupees), `RUPEEVAL_COUNT` of them.

Chests (`chestData.s`) name a treasure by its 16-bit index `id << 8 | subid`.

## 6. Warps

### 6.1 Sources

`warpSourcesTable`: per group, a list of 4-byte entries:

| Form | Byte 0 | Bytes 1-3 |
| --- | --- | --- |
| standard | bits 0-3 active corners (0 the whole room; bit 0 top-left, 1 top-right, 2 bottom-left, 3 bottom-right), bit 7 continuation | room, destination index, `group << 4 \| source transition` |
| pointer | `$40` | room, 16-bit pointer to a list of position warps |
| position | position `yx` in nibbles | destination index, `group << 4 \| source transition` |

End of list: a last entry marked as default (`m_WarpListEndWithDefault`), or `$ff $00 $00 $00` without a default (Ages only, automatic dungeon stairs). Screen-edge warps are found by `findScreenEdgeWarpSource`; `treeWarps.s` (Ages) handles the trees.

### 6.2 Destinations

`warpDestTable`: per group, 3-byte entries: room, position `yx` in nibbles, `parameter << 4 | destination transition`. The transition types are in `constants/common/transitions.s`: basic, with a respawn point, entering from the edge (`$3`, with `yx = $ff` to centre), without respawn, falling, portal (Ages).

## 7. Dungeons

`dungeonDataTable`: 8 bytes per dungeon: high byte of the flags' address, the room Wallmasters send back to, layout index, number of floors, base floor plus 3, floors the compass reveals, two unused bytes. `dungeonLayoutDataStart`: per floor, 64 bytes, an 8x8 grid of room indices; a dungeon's floors follow one another. The per-room properties are in section 1.

## 8. Text

A text index is `group << 8 | index` (`TX_GGII`). The text is encoded with a dictionary of fragments (`text/ages/dict.yaml`) referenced by codes, and commands prefixed by a control byte. The disassembly exposes it as YAML (`text/ages/text.yaml`) with the commands `\call`, `\jump`, `\col`, `\pos`, `\opt`, `\stop`, `\wait`, `\speed`, `\sfx`, `\num1`, `\num2`, `\Link`, `\Child`, `\item`, `\sym`, `\heartpiece`, `\secret1/2`, and symbols.

### 8.1 The US text

`textTableTable` picks, per language, a table such as `textTableENG` through a `Pointer3Byte`; `initTextboxStuff` keeps its address and bank. `getTextAddress` then reads two levels of words: the group's table offset from the language table, then the text's offset from one of two bases chosen by `textOffset1Table` or `textOffset2Table`, by language and by comparing the internal group with `TEXT_OFFSET_SPLIT_INDEX` (`code/textbox.s`). The internal groups include the dictionary's; `tools/build/parseText.py` subtracts four from the group number when it names the `TX_…` identifiers, so an internal group is not the high byte of that identifier. The two bases are data (`textOffset1Table`, `textOffset2Table`, a 4-byte entry per language: bank, address in the bank, zero); each covers `$ffff` bytes from its base, carry into the next banks included; only the split index is compiled into an instruction.

In the US ROMs the font has a fixed advance of 8 pixels (the disassembly compiles the text without `--vwf`): 16 characters per line, accented ones included; the box shows two lines, and past them an arrow waits for a button and the text scrolls. What the disassembly's encoder writes for the US version (`US_available`) is ASCII and `ÀÂÄÆÇÈÉÊËÎÏÑÖŒÙÛÜàâäæçèéêëîïñöœùûü`, at bytes `$80`-`$90` and `$a0`-`$b0`; `ô`, `Ô`, `«»`, `’` and `…` are not in it. In the dialogue box every text byte `≥ $10` is a character (`drawLineOfText`) and every byte below a control code; a character's tile is `gfx_font_start + 16 x byte`, `gfx_font_start` being `1c:4720` in both games, read from the ROM as each character is drawn. The US font's slots `$91`-`$9f` and `$b1`-`$ff` hold filler tiles (three patterns, repeated), which no US text emits.

The control codes take one byte of parameter from `$06` to `$0f`: `$06` a symbol or an item's icon, `$07` `\jump` (the text goes on at another index of its group), `$08` (the shops': the text ends, and the game shows another box after it), `$09` a colour, `$0a` a name (`\Link`, `\Child`, the secrets), `$0b` a character's sound, `$0c` a command by its bits 3-7 (0 the speed, 1 `\num1`, 2 `\opt`, 3 `\stop`, which waits for a button and opens the next box, 4 `\pos`, read only as a text's first command, by `checkInitialTextCommands`, 5 `\heartpiece`, drawn apart from the line, 6 `\num2`, 7 `\slow`), `$0d` a wait, `$0e` a sound, `$0f` `\call` (another text inserted). `$02`-`$05` insert a fragment of dictionary group 0 to 3, `$01` breaks the line, `$00` ends the text.

### 8.2 The European text

The European ROMs (`AZ8P`, `AZ7P`, 2 MiB) hold five languages under the US texts' identifiers, in the same format: index 0 English, 1 French, 2 German, 3 Italian, 4 Spanish. Their code is not the US code: the places come from the disassembly's dumper (`tools/dump/dumpText.py`), pinned by the ROM's SHA-1 (`engine/language/language_rom.c`):

| | Ages (`9f2dff3c…`) | Seasons (`360b9408…`) |
| --- | --- | --- |
| language table (a `Pointer3Byte` per language) | `3f:5015` | `3f:5044` |
| three bases (4 bytes per language: bank, address in the bank, 0) | `3f:4fd9`, `3f:4fed`, `3f:5001` | `3f:5008`, `3f:501c`, `3f:5030` |
| first internal group of the second, the third base | `$1a`, `$34` | `$1a`, `$34` |
| font (`gfx_font_start`) | `1b:4720` | `1b:4720` |

A group's list ends where the next text group's begins, the last where the first base begins; a group that shares group 0's list is empty. Some languages leave dictionary groups 1 to 3 pointing into texts they never insert from. Ages has 2,824 texts in each language; Seasons 1,884 in each non-English language, the US 1,885: a group has one text more in Europe, and two US texts have none. The European font differs from the US one on 35 glyphs: 22 in the US filler slots (`$91`, `$98`, `$99`, `$b1`, `$c0`-`$c8`, `$d0`-`$d8`: the sharp s, the inverted marks, an acute accent alone, a degree sign, a feminine ordinal, and accented capitals and small letters) and 13 redrawn (`$17`, `$18`, `$26`, `$32`, `$33`, `$35`, `$36`, `$43`, `$47`, `$7f`, `$a4`, `$a9`, `$aa`). The European English equals the US text but on 70 texts in Ages and 42 in Seasons; it is served as a language of its own, English (EU), as the four translations are (section 8.3).

### 8.3 The European text on the US code

The European version is a revision: most of its English differs from the US by a fix or a colour, and the four other languages translate it; a few texts moved or were rewritten. Measured on the two European ROMs above (`config/language_exceptions_ages.tsv`, `config/language_exceptions_seasons.tsv`, pinned by their SHA-1):

- moved: Ages `TX_0a53` (the Wild Tokay's question) is a secret's text in Europe, the question also being at `TX_0a51` and `TX_0a54`-`TX_0a5f`; Ages `TX_302e` is another text in four languages, `TX_302f` being the same as the US `TX_302e` in all five; the two Seasons texts the four translations lack (`TX_0400`, `TX_2d00`) are empty, as `TX_0900` is in every language, the European English included;
- rewritten: the lines of group `$2f` that the Buzz Blob turned Cukeman says at random (`TX_2f1e` + 0 to 7 in both games; Seasons also has `TX_2f19`-`TX_2f1d` with the first line) are hints in Europe, where the US has jokes: no translation of the US lines exists, and a language serves the European hints, official; Seasons `TX_2e0d`, a sign, is rewritten as `TX_2c00` is, which every language translates as rewritten;
- laid out for the European code: the European engine ends a text at a `\pos` past its start, where the US engine does nothing and would print the next text's words that follow it (German Ages `TX_2815`, Italian and Spanish `TX_2f0c`, Spanish `TX_2803`, `TX_2f10`-`TX_2f12`); a `\pos` placed after a sound, where the US engine reads it only first (Seasons `TX_0b4d`, `TX_0b4e`, `TX_0b50` in all four languages); the German shops print their prices and their choice themselves where the US texts print `\num1` and go on at the shop's choice with a `\jump`; the Ring Box shows the box's capacity with a `\num1` (`TX_0034`, German, Italian, Spanish) the US code does not set; a contribution's last choice is 1 Rupee where the US code takes 0 (Ages `TX_4b02`); German calls another text than the US one (`\call`, Ages `TX_0116`, `TX_3150`, `TX_3152`); a few texts place their box or play their sound otherwise (`\pos`, `\sfx`).

What the US engine reads of a text ends at its first `\jump` or `$08`: the bytes the decoder gives after them belong to the texts that follow it in the ROM. Compared that way, a European text serves a US one when it gives the US engine the same commands, the layout's aside (line breaks, `\stop`, `\Link`, `\Child`, colours): 2,789 to 2,812 of Ages' 2,824 texts per translation, 1,864 to 1,865 of Seasons' 1,885; in English (EU), 2,820 and 1,883, the others being the moved texts, the Ring Box's count (`number-as-more`, "more": the US text) and the contribution's sums (Seasons' three boxes placed after a sound, adapted in the translations, are the US text there). The others are served by the table: a moved text (`eu:`), a rule that adapts the European text to the US code at extraction (`rule:`, `engine/language/language_rules.c`: `lead`, `end-at-pos`, `us-call`, `shop-price`, `join-next`, `number-as-more`, `option-numbers`, `unshown-number`, `symbols`), or the port's own translation (`own:`, `config/language_own.tsv`). An adapted text must give the US engine the US text's commands (a `\pos` counting only first), fit sixteen characters a line and not end on a line break.

The port's own texts are written in UTF-8 with these characters past ASCII (the European font draws all of them; `?` where a byte is none of a language's letters):

| | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | a | b | c | d | e | f |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `$8x` | À | Â | Ä | Æ | Ç | È | É | Ê | Ë | Î | Ï | Ñ | Ö | Œ | Ù | Û |
| `$9x` | Ü | ß | ? | ? | ? | ? | ? | ? | ¡ | ¿ | ? | ? | ? | ? | ? | ? |
| `$ax` | à | â | ä | æ | ç | è | é | ê | ë | î | ï | ñ | ö | œ | ù | û |
| `$bx` | ü | ´ | ? | ? | ? | ? | ? | ? | ? | ? | ? | ? | ? | ? | ? | ? |
| `$cx` | Ô | ° | Á | Í | Ó | Ú | Ì | Ò | Å | ? | ? | ? | ? | ? | ? | ? |
| `$dx` | ô | ª | á | í | ó | ú | ì | ò | å | ? | ? | ? | ? | ? | ? | ? |

### 8.4 The texts laid out for the compact text

The game breaks no line: a text's line breaks are in its bytes, made for sixteen cells of eight pixels, and a box shows two lines. The compact text draws a line in the font's own widths (`docs/GAME_HOOKS.md`, section 6), so that 128 pixels hold about 18 characters; the texts are laid out again for it when a language is composed (`engine/language/language_wrap.c`), English (US) included, whose index then serves the US texts laid out again and keeps the others in English (section 16); a fan game's English the same way, its texts read in its image (its own and those it shares with the US ROM), its index in the banks it leaves to a language; its translations are not laid out.

- **Pages.** A text is cut where the game opens a box: after a `\stop` (`$0c $18`), always followed by a line break or the text's end, or a `\heartpiece`. Each page is laid out alone: its line breaks become spaces and its words go back on the fewest lines the width allows, or one more when the page's last box holds it; among those layouts, the one whose breaks cost least: a line's empty pixels squared, a break within a colour (a name, an item) 4096, at a hyphen 2500, not after a punctuation mark 900, a line more than the fewest 1600.
- **Hyphens.** A word a line break cut after a hyphen is joined again, with the hyphen when a capital follows, when the language writes the whole word with its hyphen inside a line elsewhere, or writes its second part after a hyphen (the French `-vous`, `-ce`). Before a small letter, German and Italian, which break their words by syllables at a line's end, join it without the hyphen; in English, French and Spanish a hyphen at a line's end is a compound's (`lava-`/`like`, `grand-`/`chose`, `pensent-`/`ils`) and stays, inside a line too, but for a word the language writes whole elsewhere (`some-`/`thing`, `don-`/`neront`) or neither of whose parts it writes alone (`appara-`/`tront`), joined without it. A word joined without its hyphen keeps its place as a break the layout may take, hyphen shown; a dash of two hyphens joins without a space. Measured: Ages' German breaks a word 955 times at a line's end, Italian 135, French and English 17, Spanish never; the layout joins 1,125 hyphens in Ages' German, 129 in Italian, 18 in English, 10 in French.
- **The measure** is the transaction's, its rule shared (`oracles_text_place`): a character's ink and a column, a space 5 pixels, a character whose ink reaches its cell's right edge its ink alone (the halves of the A and B buttons, `$b8 $b9` and `$ba $bb`, stay joined), a symbol or an item's icon on its whole tile from the next tile's edge, a character with ink starting the next tile when the tile it would share holds ink of another attribute; a name (`\Link`, `\Child`, 5 letters at most) as five of the widest letters of the US name screen, a number (`\num1`, `\num2`) as three of the widest digits; the attributes as `\col` sets them (`$80` white and red, `$81` red behind the sprites, blue and white of palette 1, the parameter itself with bit 7), from either attribute a box opens with (`$80`, `$81` with `TEXTBOXFLAG_ALTPALETTE1`). A line holds 64 characters at most, two pixels each.
- **Kept as the game lays them out.** A page that lays out a choice (`\opt`, whose cursor the game draws on the box's bottom row), shows a secret (`$0a` 2 or 3), calls another text (`\call`), shows the piece of heart, holds a dictionary code or aligns its lines with spaces (a line starting with one, two in a row, an empty line); a whole text that shows a single box, and a text from its first `\jump` or `$08` on, what follows being another text's. A text another text calls or jumps to within a line (the call not alone on its line), whose first line goes on a line the caller started; the inventory's texts (`TX_09xx`), which scroll on a line of their own; the texts `config/vwf_keep_ages.tsv` and `config/vwf_keep_seasons.tsv` name by identifier and language (the songs, a verse a line; a word broken at a line's end the hyphen rules would get wrong: a syllable break one of whose parts the language writes alone and never the word whole, a compound neither of whose parts it writes alone), and for a fan game its own table (`config/vwf_keep_moonrise.tsv`, `vwf_keep_kinomi.tsv`, `vwf_keep_temple.tsv`: the songs of its Oracle it keeps, Kinomi's credits, which put the game's title on a line of its own, a sign of Temple's whose arrows each start a line, the same broken words).
- **Checks.** A text laid out again gives the same commands as before (`oracles_text_same_commands`), the same characters, its hyphens included, but its spaces, line breaks and the hyphens of the words it joined, every line within the width from either opening attribute, no empty line the layout made (a page kept as it is keeps its own) and no more boxes; one that does not keeps the game's layout, and is counted (none does in the user's ROMs and fan games).

Measured on the user's ROMs, the boxes of all the texts and, between brackets, of the box's texts without a choice, a call, a secret or a jump (the study's measure): Ages 7,911 to 6,318 in English (US), -20.1 % (-23.3 %); 7,922 to 6,326 in English (EU), -20.1 % (-23.3 %); French 8,481 to 6,431, -24.2 % (-27.9 %); German 8,875 to 7,244, -18.4 % (-21.3 %); Italian 7,806 to 6,106, -21.8 % (-25.2 %); Spanish 8,595 to 6,733, -21.7 % (-25.0 %). Seasons 4,833 to 4,038 in English (US), -16.4 % (-19.6 %); 4,853 to 4,053 in English (EU), -16.5 % (-19.6 %); French 5,391 to 4,212, -21.9 % (-26.3 %); German 5,487 to 4,532, -17.4 % (-20.9 %); Italian 4,946 to 3,985, -19.4 % (-23.1 %); Spanish 5,241 to 4,269, -18.5 % (-22.2 %). From 929 (Seasons, English) to 1,764 texts (Ages, German) are laid out again; 16 to 24 are kept by the tables or a call within a line. The fan games, in their English: Moonrise Regalia 8,075 to 6,474, -19.8 % (-22.8 %), 1,637 texts laid out again, 18 kept; Gifts of Kinomi 8,918 to 7,074, -20.7 % (-23.7 %), 1,726 laid out again, 24 kept; Temple of Seasons 4,927 to 4,120, -16.4 % (-19.4 %), 919 laid out again, 24 kept.

### 8.5 The Japanese text

The Japanese ROMs (`AZ8J`, `AZ7J`, 1 MiB) hold the text the US engine was made from: the same control codes, the same box of 16 cells and two lines, the same font format, under the US identifiers. Their `getTextAddress` has no table of languages: it reads its table of groups in a fixed bank, its first base from a table and its second from its own operands, the second counting from a later internal group than the US one's. The places come from the disassembly's dumper (`tools/dump/dumpText.py`), pinned by the ROM's SHA-1 (`engine/language/language_rom.c`):

| | Ages (`596aa066…`) | Seasons (`08bf49d7…`) |
| --- | --- | --- |
| table of groups | `1e:4000` | `1d:4000` |
| first base (bank, address in the bank) | at `3f:4f63` | at `3f:4f92` |
| second base | `22:49f5` (`ld hl,$09f5 ; ld e,$22`) | `1f:61df` (`ld hl,$21df ; ld e,$1f`) |
| first internal group of the second base | `$34` | `$34` |
| font (`gfx_font`, from character `$0e`) | `1c:4000` | `1c:4000` |

The font is the US font's size and format, 242 glyphs from `$0e`: `$20`-`$5e` ASCII's characters at full width (`$2d` the katakana's long mark, `$5c` a wave dash), `$5f` a middle dot (three make the ellipsis), `$1a` `“`, `$1b` `「`, `$1c` `」`, `$1e` `、`, `$1f` `。`, `$14` a heart, `$60`-`$af` the hiragana and `$b0`-`$ff` the katakana, each small kana and each kana with its voicing marks a glyph of its own, in the order of the table of `engine/language/language_own.c`. It has no lower-case letter, no accent and no A or B button: what the US code draws in Latin outside the texts (the names, the name entry, the secrets) would show as kana with it, which the composition and the language transaction mend (below). The kanji are `\sym` (`$06 xx`, `xx` below `$60`), drawn from the kanji font (`gfx_font_jp`), which the US ROMs keep unchanged at `1c:4000` (the Japanese ROMs at `1c:4f20`); 76 of them serve in Ages, 82 in Seasons.

Both editions pad a group's unused identifiers with a copy of a text, the US one with the text before, the Japanese one with the text after: a US identifier takes the Japanese text of its representative, the first identifier of its group whose US text lies where its own does. A Japanese text then serves the US one when it gives the US engine the same commands, its `\sym` (its kanji, and the item icons, which it orders otherwise in a line) and the text's speed (`$0c` 0 and 7) aside: 2,786 of Ages' 2,824 texts, 1,869 of Seasons' 1,885. The others, by `config/language_exceptions_ages_ja.tsv` and `config/language_exceptions_seasons_ja.tsv`: where the Japanese ROM pads a group a text earlier than the US one, the text one identifier later (`jp:`; Ages `TX_302c`-`TX_302f`, `TX_5414`, `TX_5415`; Seasons `TX_2f19`-`TX_2f1e`, `TX_3d0b`, `TX_3d0c`, `TX_3d16`, `TX_3f03`, `TX_3f04`), and in Ages `TX_032c` and its padding `TX_032d`, a map's name the game does not show, which the Japanese ROM keeps one identifier later behind a placeholder; the rules `lead` (a `\pos` the US text places first, a sound before the `\pos`) `number-as-more` (the Ring Box's count, `\num1コまで`, becomes `　もっと`) and `one-digit` (Seasons `TX_1f04`, served as the Japanese ROM lays it out: its last line holds 16 cells with the count of golden beasts slain, four at most, in one digit, 17 as the US measure counts a number; the rule measures that `\num1` as one cell, every other text keeping the strict measure); and the port's own Japanese (`config/language_own_ja.tsv`) for the 24 texts of Ages' Goron fortune teller (`TX_3142`-`TX_3159`), which the US edition added.

Two texts without commands could change places unseen by that comparison: the tests check the structure too, by the texts' addresses, every Japanese text of a group the US ROM fills served, each for one US text, but Ages' placeholder `TX_032c` and `TX_1208`, whose Japanese also says `TX_1209`. Japanese takes no correction (`config/language_corrections.tsv` refuses a row naming `ja`). Neither the compact text nor the wide text box lays Japanese out: the wide box shows the game's own lines (`JAPANESE_LAID_OUT_WIDE` in `engine/language/language_compose.c`). The layout of section 8.4 has a Japanese mode all the same, without its hyphen rules (`$2d` is the long mark and the kana have the Latin letters' codes), which the tests run on every text: a line break it joins is a space, and every character stays.

The graphics headers are the US ones (section 4.1), the same 187 headers with the same entries, destinations and sizes, at `01:69dc` in Ages and `01:6920` in Seasons (`loadGfxHeader` maps them at `0:0636` and `0:0612`, the US routine's places); the palette headers at `01:6334` and `01:6290` (`loadPaletteHeader`, `0:0520` and `0:04fc`), their colours in bank `$17` and `$16` as in the US ROMs. The Japanese graphics differ from the US ones in screens without text too, or drawn otherwise (the credits' fonts, the DMG screen, "to be continued", which the US edition added, Seasons' pirate ship), so only the headers of the screens drawn in Japanese are read: the title and the end of the intro that scrolls to it (`$02`, `$9f`), `$03`, the secrets' screens (`$05`; the Hero's Secret, `$06` in Ages, `$84` in Seasons), the error (`$07`, and `$06` in Seasons), the inventory (`$08`), Ages' maps (`$0d`, `$0e`, their label of the present and the past), the dungeons' names (`$10`-`$1f` in Ages, `$10`-`$1b` in Seasons), the secret for the linked game (`$97`), the file select and its screens and the save menu (`$a0`-`$af`, `$ba`). Each is loaded as the US game and as the Japanese ROM load it, and a US graphic that is the last to write bytes the Japanese ROM loads otherwise takes the Japanese bytes, as for the Polish ROM (section 8.6). One keeps the US bytes: the layout of the secret entry's grid (`map_secret_entry_middle` and its attributes), from which the US code takes the character at the cursor where the Japanese grid has kana that the Japanese code picks, which is made for Japanese instead (below). The name entry's grid and last row (`$a5`'s `map_name_entry_middle`, `map_name_entry_bottom` and their attributes) are the Japanese ROM's, which the Japanese routines read (below). That leaves 57 graphics in Ages, 50 in Seasons.

The inventory's symbols of the present and the past (`spr_present_past_symbols`, `2a:48a4`, 16 blocks in header `$08`) and of the seasons (`spr_season_symbols`, `29:42b0`, 32 blocks), kanji in the Japanese ROM, are the Japanese ROM's too. An object's graphics header also loads them (`$70` in Ages, `$55` in Seasons, section 4.1), 32 blocks from the same place, for the popup the game shows on entering a time or a season (`INTERAC_ERA_OR_SEASON_INFO`, `$e0`; its tiles 0-15 in Ages, 0-31 in Seasons). A graphic found that a US object header names is made the 32 blocks that header loads, as the Japanese ROM's object header of the same index loads them (the Japanese tables are the US ones at another place, `3f:5a14` in Ages, `3f:5a79` in Seasons, the trees' after the objects'), its first bytes the graphic found, else the extraction fails: in Ages the graphic grows to 32 blocks, header `$08` loading its first 16, the Japanese `$08` graphic, the popup all 32, the Japanese `$70` load. The composition repoints the object header with the graphic's other headers (section 16). Three object headers read on into places Japanese graphics replace, and keep reading the US bytes there, as every object header but the symbols' does: `$76` in Ages and `$5b` in Seasons, two bytes past their graphic into the symbols' US place; the intro's clouds (`spr_obj_intro_clouds`, `31:7001` in Ages, `31:669f` in Seasons, object `$86` and `$69`), 448 bytes, whose header's 512 read the first four bytes of `gfx_titlescreen_5`'s place after them (`31:7163`, `31:6801`). The Japanese ROM's loads of those objects differ there, in tiles those objects do not draw. On the core, both intros composed in Japanese are the US game's frame for frame up to the tree's scroll, and the Japanese ROM's from there to the title; in Enhanced, Ages' intro up to that scroll is the US one's, surface for surface. The popups of the present, the past and Seasons' spring, and the inventory's page of the symbol, composed in Japanese, are the Japanese ROM's pixel for pixel on the core (the popup's sprites; the page, its line of text too with the language's text transaction armed).

The title has two more tables, which no graphics header names. Its colours, `PALH_03`'s eight background and eight sprite palettes, 128 bytes at `17:4018` in Ages and `16:4018` in Seasons in both editions, read by no other palette header, are written over the US ones. Its sprites (`titlescreenMakuSeedSprite`) are 25 in the Japanese ROM (`3f:58cf`, `03:4e8e`), 19 and 18 in the US ones (`3f:595d`, `03:4e1c`): the logo's two more and one shown, and the furigana over the title's kanji, じくう and だいち, in four sprites. The Japanese table, 101 bytes, does not fit where the US one lies (PRESS START's table follows it, its address an operand of the code): it goes into the free tail of the bank the title screen reads it from (section 15), `3f:7d0a` in Ages, `03:7dd7` in Seasons, and the operand of `intro_titlescreen`'s `ld hl,titlescreenMakuSeedSprite` (`03:4d92` in both games, followed in Ages by `ld e,$3f`, the tail's bank) is set to it: the one byte pair of code a language changes. Each table is written only where the image still has the US bytes, pinned by their SHA-1, and the operand only where it still names the US table; else the language is refused. Run on the core beside the Japanese ROMs, the composed titles of both games, and the file select, copy, erase, link, new file and save screens of Ages, are the Japanese ROM's pixel for pixel.

The secrets are the Japanese edition's too. The Japanese ROMs' secret code is the US one byte for byte (`03:481b`-`03:4ad9`, but for the two `ld hl,secretSymbols`); their cipher (`secretXorCipher`, `03:4ada`, 48 values of 6 bits, the US values in another order) differs, and their 64 symbols, which follow it (`03:4b0a`, without a terminator), are 54 hiragana (ten of them voiced, neither ぬ nor ろ) and the ten digits, where the US ROMs' (`secretSymbols`, `0:00a1`, a terminator after them) are Latin letters, digits and signs. Both are written over the US ones (48 and 64 bytes, the terminator kept): a secret made in Japanese is the one the Japanese game makes from the same file, and one the Japanese game gives is accepted; a secret of the US game is not, nor one made in Japanese in an English game, so the two games exchange secrets when both play in Japanese. The US code reads the symbols to write a secret, to read one typed and to draw the secret entry's grid: `textInput_loadCharacterGfx` copies their glyphs, in their order, to the grid's tiles (`$80` + 2 i, two tiles a glyph), and the character at the cursor is `secretSymbols[tile / 2 & $3f]` of its cell's tile (`bank2.s`). The Japanese grid cannot serve: its tiles are kana in their own order, which the Japanese code picks, with its buttons for the voicing marks. The US grid is made for Japanese instead, on the user's machine (`map_secret_entry_middle` and its attributes, in the pack): its 65 cells, 13 columns and 5 rows of the screen's first 20 columns, show the 64 symbols in the order of the font, the kana and then the digits, its blank between them, each cell's tiles and attributes moved together. The names of the secrets' list (`secretTextTable`, `02:4e2e` in Ages, `02:4dee` in Seasons: 26 pointers, then the names, 233 and 234 bytes), Latin in the US ROMs, are the Japanese ROM's (`02:4e7f`, `02:4e3f`, the place name before `の　あいことば`, as the Japanese game prints them), made for the US place: the first, which only the Japanese ROM's DMG screen prints, set to the second, the dashes, as in Ages' US ROM, the others after the pointers, 222 bytes (224 written, whole blocks). Each table is written only where the image still holds the US bytes (their SHA-1; the symbols' terminator, which `textInput_loadCharacterGfx` copies up to, included). The symbols' table is a pack's one graphic in bank 0 (a raw table, below `$4000`). Measured on the core: Seasons in Japanese makes the Japanese ROM's secret for the linked game from the same file, Ages in Japanese accepts it typed on its grid and makes the linked file, the Japanese ROM accepts it, the US ROM refuses it; the same the other way.

The name entry. The US code of the name entry (`runTextInput` to `textInput_getOutputAddressOffset`, bank 2) takes a name's character from the grid as `$40` + its index, answers SELECT with a `ret` and offers three options below the grid; the Japanese ROMs' code, at about the same place with the same variables (`wFileSelect`, `kanaMode` at `$cbb9`, the US `wTmpcbb9`, cleared as the entry opens), takes a kana in the font's order, hiragana from `$60` or katakana from `$b0` (index < `$37`), ー (`$37`, character `$2d`), the space (`$38`), and ゛ or ゜ (`$39`, `$3a`) on the character at the cursor, else on the one before it, the cursor going back, else the error sound (`func_02_494a`, its two tables of voiced kana, in the US ROMs too, never called there); SELECT and the bottom row's カナ and かな set `kanaMode` and load the glyphs again (`textInput_loadCharacterGfx`, `UNCMP_GFXH_0b`, with the screen on); its cursor moves on 12 columns in groups of 5, its bottom row has five options (← → カナ かな fin). The composition writes the Japanese routines into the free tail of bank 2 (section 15) and points the US code to them; nothing is written for the routines by hand but a few joining bytes (`engine/language/language_kana.c`):

| | Ages | Seasons |
| --- | --- | --- |
| the US code of the name entry, its SHA-1 (884 bytes) | `02:46d6`-`4a49`, `0877e9f6…` | `02:4696`-`4a09`, `7fcdce12…` |
| `copyTextCharactersFromHlUntilNull`, which the routines call (32 bytes) | `02:410e`, `ef322c23…` | `02:40ce`, `7fdc3aad…` |
| the routines, 223 bytes in the free tail | `02:7e95` (363 bytes of `$00`) | `02:75bb` (2,629 bytes of `$02`) |

The blocks copied from the Japanese ROM (Ages' addresses; Seasons' `$40` lower), each pinned by its SHA-1: `@aButton`'s `ld a,(hl) / rrca / and $3f / ld c,a` (`02:4727`, 5 bytes), `@notEnteringSecret` up to `@gotCharacter` (`473e`, 61), `textInput_getCursorPosition` after its first load (`4858`, 22), `@selectButton`, `@selectKatakana` and `@selectHiragana` up to their path of a secret (`47bb`, 29), the start of `textInput_loadCharacterGfx`'s copies of a name's glyphs (`49f4`, 19), the bottom row's cursor places (`48b0`, 5), `textInput_mapUpperXToLowerX`'s table of a name (`4957`, 26) and the last glyphs, ー, the space, ゛ and ゜ (`4a28`, 5): 172 bytes. Six addresses in them are set to the US routines they stand for, each checked first: `textInput_getOutputAddress` (Japanese `4a8a`, US `4a37`), `func_02_494a` twice (`498b`, `494a`), `textInput_loadCharacterGfx` (`49e6`, `49a5`), `copyTextCharacters` (`4a1b`, `49cd`) and the last glyphs' table, in the tail; `playSound` and `loadUncompressedGfxHeader`, in bank 0, are at the same places in both ROMs, and their relative jumps stay within their block or land on the byte after it. The port's 51 bytes join them: a routine at each of the character, the cursor's place and SELECT, which in a secret's entry (`textInputMode`'s bit 7) does what the US code did (its bytes copied from the site) and goes back to it, so that a secret is typed on the US code, SELECT a `ret`; the bottom row's jump table of five entries; the glyphs' two calls and the jumps back to `@gotCharacter` and to `textInput_loadCharacterGfx`'s end. The nine sites, 20 bytes of US code (Ages; Seasons `$40` lower): SELECT's entry in `runTextInput`'s table (`02:46f2`), `@aButton`'s `ld c,$20 / ld a,(hl)` (`4720`, a `jp`), `@nameTable` (`4754`, a `jp` to the jump table), the bottom row's count in `@leftOrRight` (`47a1`, 3 to 5), `@startButton`'s option (`47f0`, 2 to 4), `textInput_getCursorPosition`'s first load (`47fb`, a `jp`), the operands of `drawNameInputCursors`' `ld hl,@nameInputOffsets` (`4842`) and `textInput_mapUpperXToLowerX`'s `ld hl,@nameTable` (`4900`), and `textInput_loadCharacterGfx`'s `ldbc $3b,$40` (`49b9`, a `jp`). The US code and the tail are two raw tables of the pack (880 bytes from the code's start, whole blocks past the last site; 224 bytes), written only where the image holds the US code, the routine it calls and the whole tail's fill, by their SHA-1, else the language is refused, as when a block of the Japanese ROM differs. Measured on both cores, key by key from the entry of Link's name and of the child's, the composed image (its guest armed) and the Japanese ROM keep the same name, cursors, `kanaMode`, VRAM shown, OAM and picture after each key, the reload of SELECT included, though not frame for frame: the composed image now and then skips an iteration of the main loop the Japanese ROM runs, a phase effect of the screen's setup with the Japanese `$a5` graphics against the timer's interrupt, deterministic, the cursor moving at most a frame later; a kana name's secret for the linked game is the Japanese ROM's, which Ages in Japanese and the Japanese ROM accept.

The names. A name is kept as it was typed, in the save and in the secrets: in kana under Japanese, in Latin letters in another language, whose lower-case letters the Japanese font has as kana. Where the game prints a name, in a text (`\Link`, `\Child`) or on the file select and the name entry, the language transaction takes the lower-case letters of a name that holds a Latin capital (`$41`-`$5a`, which the Japanese name entry never types) into capitals, and leaves a name without one as it is, kana (`docs/GAME_HOOKS.md`); nothing marks a name, so a Latin name typed all in lower case prints as hiragana, and a kana name prints badly in English or a European language, whose fonts draw `$60`-`$ff` as letters, signs and filler. The pack holds 66 graphics in Ages, 59 in Seasons.

### 8.6 The Polish text

Kaxus's Polish fan translation is a BPS patch of each US ROM (`5173a7aa…` for Ages, `b8cac23d…` for Seasons); the player gives the patch or the ROM it makes, which the port recognises by its SHA-1 and never ships. The image is rebuilt from the disassembly (a later revision of it, with the item changes it brings: Ages 2 MiB, Seasons 4 MiB), its code moved, but its `getTextAddress` is the US one, its text format, dictionary and identifiers the US ones: every US identifier gives the US engine the same commands (2,824 of 2,824 in Ages, 1,885 of 1,885 in Seasons). Its own identifiers past the US ones (Ages `TX_0081`-`TX_0087`, `TX_0967`-`TX_096d`; Seasons `TX_0073`-`TX_007c`, `TX_095a`-`TX_0963`: the texts of items the US games do not have) stand for no US text and are not read. The places, pinned by the ROM's SHA-1 (`engine/language/language_rom.c`):

| | Ages (`58da91d0…`) | Seasons (`0255e2c5…`) |
| --- | --- | --- |
| table of groups (a pointer: address, bank) | at `3f:4ff0`, `1d:4000` | at `3f:5a52`, `1c:5c00` |
| first base (bank, address in the bank) | at `3f:4fc0`, `1d:5ef4` | at `3f:5a22`, `1c:73aa` |
| second base | at `3f:4fd8`, `21:498d` | at `3f:5a3a`, `20:6f6f` |
| first internal group of the second base | `$28` | `$34` |
| font (`gfx_font`, character `c` at font + 16 `c`) | `1c:4720` | `1c:4720` |
| graphics headers' table (`gfxHeaderTable`, as `loadGfxHeader` maps it at `0:066e`, `0:064a`) | `01:6dde` | `16:6f15` |
| the title's sprites of PRESS START (`titlescreenPressStartSprites`, named at `03:4295`, `03:4293`) | `3f:59ce` | `03:435b` |

The font is the US one but for nine glyphs: `$80` ą, `$81` ć, `$82` ę, `$83` ś, `$84` ł, `$85` ń, `$86` ó, `$87` ż, `$88` ź, the small Polish letters, where the US font has the accented capitals À to Ë the English texts never print; the translation has no accented capital. The pack takes those nine glyphs, written over the US font. Every text is served as the Polish ROM has it, with no table of exceptions (`config/language_exceptions_ages_pl.tsv` and `config/language_exceptions_seasons_pl.tsv` pin the ROMs alone); five lines of Ages run past the box's sixteen cells, where the game prints nothing and writes the seventeenth character past the line, and `config/language_corrections_pl.tsv` mends them before the texts are checked: `TX_000b` (a word broken at a syllable), `TX_240a` and `TX_242a` (a compound broken at its hyphen), `TX_3306` (a space at a line's end), `TX_5805` (the word Patch's other texts give his work, "naprawiony"). The compact text treats `$80`-`$88` as small letters in Polish: a word broken before one at a line's end is joined again.

The graphics headers are the US ones (section 4.1), the same 187 headers, at another place and pointing elsewhere. The image also redraws graphics that carry no text, its items' (the HUD, the inventory, the rings, tilesets), so only the headers of the screens it translates are read: the title (`$02`, `$9f`), the "DONE" graphic (`$03`, `GFXH_DONE`), the secrets' screens (`$05`; the Hero's Secret, `$06` in Ages, `$84` in Seasons), the error (`$07`, and `$06` in Seasons), the dungeons' names (`$10`-`$1f`), the secret for the linked game (`$97`), the file select and its screens and the save menu (`$a0`-`$af`, `$ba`). Each is loaded as the US game and as the Polish ROM load it, and a US graphic that is the last to write bytes the Polish ROM loads otherwise takes the Polish bytes, as section 8.3 does for the European ROM: 28 graphics in each game, among them the title's, with Kaxus's banner over eight tiles of the logo. `gfx_hud` (`29:5363` in Ages, `28:4eab` in Seasons), which the file select loads too, keeps the US bytes: the HUD loads it, and its Polish version only moves the item icons. Header `$04`, the Japanese intro, which the US games never load, runs on into `$05` (its four entries keep their continue bit) and does not count. The title's PRESS START is drawn in six sprites at other places than the US ten: the Polish table (25 bytes) is written over the US one (`3f:59aa` in Ages, `03:4e65` in Seasons, 41 bytes), the bytes past it left, only where the image still holds the US table (its SHA-1). Its palettes and the title's maps are the US ones.

### 8.7 The Brazilian Portuguese text

Kl3b1nh0's Brazilian Portuguese fan translation 1.0, published by E4T, is an IPS patch of each US ROM (`59885133…` for Ages, `588e386a…` for Seasons); the player gives the patch, the zip E4T distributes it in, or the ROM it makes, which the port recognises by its SHA-1 and never ships. The image is the US ROM grown to 2 MiB, its code the US code but for `getTextAddress`, whose body the patch rewrites in place, and an operand of the title screen; its texts move to the second MiB, from `40:4000`, with a dictionary of their own, under the US identifiers (2,824 in Ages, 1,885 in Seasons, none added). Every language's pointer of the US `textTableTable` names the one table of groups, `40:4000`. Where the US code chooses between its two bases by the group (`cp $2c`), the patch's code counts an internal group's texts from one of seven bases, chosen by the group's high nibble:

| | Ages (`73b40563…`) | Seasons (`bac4adff…`) |
| --- | --- | --- |
| `getTextAddress`'s rewritten bytes, from the operand of its `ld a,(wTextIndexH)` | `3f:4f7e` | `3f:4fad` |
| the code there: `ld a,($cba3)`'s operand, `swap a`, `and $0f`, `add a`, `ld hl,BASES`, `rst $18`, the base's bank and address read, 16 `nop` | `a3 cb cb 37 e6 0f 87 21 b3 4f df 2a 5f 2a 66 6f` | `a3 cb cb 37 e6 0f 87 21 e2 4f df 2a 5f 2a 66 6f` |
| the seven bases (bank, address in the bank, 0 each), BASES, the US `textOffset1Table`'s place | `3f:4fb3` | `3f:4fe2` |
| font (`gfx_font`) | the US one, `1c:4720` | the US one, `1c:4720` |
| graphics headers' table (`gfxHeaderTable`) | the US one, `01:69da` | the US one, `01:6926` |
| the title's sprites of START, which `intro_titlescreen`'s `ld hl,` names (operand at `03:4da0`, `03:4d9e`) | `3f:7e00` | `03:7e00` |

The port reads the text only where those 32 bytes are the patch's. The font is the US one with fourteen glyphs in slots it leaves blank: `$91` Á, `$92` Ã, `$93` Í, `$94` Ó, `$95` Ô, `$96` Õ, `$97` Ú and their small letters from `$b1` to `$b7`; the other accented letters are the US font's (`$80` À, `$81` Â, `$84` Ç, `$86` É, `$87` Ê and their small letters from `$a0`). For the compact text, `$91` to `$97` are capitals and `$b1` to `$b7` small letters of the language's words, where German has its ß at `$91`. Every US identifier gives the US engine the same commands; but 46 texts of Seasons and 37 of Ages have a line of choices one or two cells past the box's sixteen, each choice's cursor taking a cell ("  ▸OK ▸Não, valeu"), where the game prints nothing: `config/language_corrections_pt_br.tsv` mends them before they are checked, dropping a leading space, or the space between two choices, or writing "Sim" for "Claro"; in Ages' `TX_2477` ("▸Esquerda ▸Direita", two cells past, no space to drop) "▸Esq. ▸Dir.". The patch also translates the graphics that carry text. Its graphics headers are the US ones, where they are, the entries of the screens it translates pointed to its own graphics, in the banks the US text leaves free (`22:4000`-`23:48cf` in Ages, `1f:4000`-`20:48db` in Seasons); it redraws nothing else, and no graphic of those screens is loaded by another header too, so the port reads the headers of those screens alone, as section 8.6 does for the Polish ROM:

| Screen | Ages | Seasons |
| --- | --- | --- |
| the title | `$02`, `$9f` | `$02`, `$9f` |
| the secrets' list, the Hero's Secret, the error | `$05`, `$06`, `$07` | `$05`, `$84`, `$07` (and `$06`, an empty header that runs on into `$07`) |
| the inventory's label of the save | `$08` | `$08` |
| the dungeons' names | `$10`-`$1f` | `$10`-`$1b` |
| "to be continued" | `$96` | `$82` (and `$80`, `$81`, empty headers that run on into `$82`) |
| the secret for the linked game, the credits' end of an unlinked game (Fim) | `$97`, `$98` | `$97`, `$98` |
| the file select and its screens (copy, erase, name, new file, secret entry, game link, quit, the message speed), the save menu, game over | `$a1`, `$a3`-`$a5`, `$a7`-`$aa`, `$ae`, `$af`, `$ba` | the same |

Each is loaded as the US game and as the Brazilian Portuguese ROM load it, and a US graphic that is the last to write bytes that ROM loads otherwise takes its bytes: 37 graphics in Ages, 36 in Seasons, every byte of those screens as that ROM loads it, no byte left. Header `$04` does not count, as for the Polish ROM. The patch leaves in English what the European ROM translates in `$03` (`GFXH_DONE`) and in `$46` and `$a0` (the name and secret entries' ABC, abc, OK and BACK), the words GAME LINK of the new file's options, the screen for the DMG, and the end of a linked game: its picture (`$99`) carries no text, and its "The End" is a sprite, in `spr_boat_theend` (object graphics header `$8b` in Ages, `$70` in Seasons), which the patch does not redraw. The title's PRESS START becomes START, five sprites at other places than the US ten, in a table of 21 bytes in a free tail, which the patch's code names by the operand of `intro_titlescreen`'s `ld hl,`: the port writes that table over the US one (`3f:59aa` in Ages, `03:4e65` in Seasons, 41 bytes), the bytes past it left, only where the image still holds the US table (its SHA-1), and the code stays the US code, its operand naming the US table's place. Its palettes and the title's maps are the US ones.

### 8.8 The Chinese text

The Chinese fan translation (by 啪嗒啪嗒, 小笨笨 and 怕淋) is a BPS patch of each Japanese ROM, simplified (`zh-cn`) and traditional (`zh-tw`) Chinese, which makes ROMs of 1.25 MiB; the player gives the ROM, or the patch beside the Japanese ROM, which the port recognises by their SHA-1 and never ships. Its code is the Japanese code with its own text routines, which the port does not run: it reads the texts and the glyphs, the US code prints them. `getTextAddress` is the Japanese one with other constants, the same in both variants:

| | Ages (`9ad2cb57…` simplified, `e00a0ec7…` traditional) | Seasons (`43d19765…`, `cb52d028…`) |
| --- | --- | --- |
| the patches (BPS of the Japanese ROM) | `0f04323a…`, `be7d6243…` | `282ed2d0…`, `d2e0ac6c…` |
| table of groups (`readByteFromW7TextTableBank`'s bank) | `42:4000` | `42:4000` |
| first base (bank, address in the bank) | at `3f:4f63`: `42`, `$1ec8` | at `3f:4f92`: `42`, `$1786` |
| second base | `46:5ec8` (`ld hl,$1ec8 ; ld e,$46`) | `46:5786` (`ld hl,$1786 ; ld e,$46`) |
| first internal group of the second base | `$28` | `$34` |
| glyphs of two bytes | `40:4000`-`41:7fff` | `40:4000`-`41:7fff` |
| one-byte font (`gfx_font`, from character `$0e`) | `1c:4000`, the Japanese one's place | `1c:4000` |

A character is two bytes: a prefix, `$10`-`$13` for glyphs 0 to 1023 or `$23`-`$26` for 1024 to 2047, and the glyph's low byte, which may be any byte, a control code's or the terminator's included; the decoder of a wide source keeps them together (`oracles_text_decode`). A glyph is 11x11 pixels, 16 bytes, a bit a pixel from the least significant, row after row, a clear bit ink. The texts keep the Japanese identifiers (2,816 in Ages, 1,887 in Seasons) and their control codes, the same bytes in both variants; their one-byte characters are the Japanese font's (`$20`-`$5f` ASCII at full width, `$5f` a middle dot, the translation's `。`, `$1b` `「`, `$1c` `」`, `$1e` `、`), its hiragana (`$60`-`$af`) redrawn as a Latin alphabet of the translation's own order. A line is the box's 128 pixels: two characters in three tiles, a glyph every 12 pixels, the second of a pair sharing the first's second tile when their attribute is the same, a character alone in two tiles.

A US text takes what `config/language_exceptions_<game>_zh.tsv` names, which pins the simplified ROM and holds for both variants, else the Chinese text of its Japanese representative (section 8.5), else what `config/language_exceptions_<game>_ja.tsv` names: a moved text by its Japanese identifier, the rules `lead` and `one-digit`; the Japanese table's other rule (`number-as-more`) and the port's own Japanese are Japanese words, which the Chinese table replaces. A text whose translation leaves out the `\pos` the US text opens with takes the rule `lead` too (Ages `TX_1d1d`, Seasons `TX_002d`, `TX_1701`, `TX_171c`, `TX_2600`). A Chinese text serves when it gives the US engine the US text's commands, its `\sym`, its speed and its sounds aside (the translation leaves out or adds a `\sfx` in a few texts), and every line holds 16 tiles as the guest draws it. The Chinese table's rules add no words to the translation's text (`lead`, `one-digit`, `us-jump`, `us-call`). It names, in both games, the Ring Box's count (`TX_0034`), whose Chinese text of its identifier says the box holds more rings, without the count the Japanese one shows (`zh:TX_0034`); in Ages, the rounds of the Goron dance (`TX_2413`, `TX_2433`), whose line holds 16 tiles with its number of rounds, eight at most, in one digit (the rule `one-digit`), `TX_3317`, whose `\jump` goes on with `TX_3301` where the US one goes on with `TX_3316` (the rule `us-jump`), and the 24 texts of the Goron fortune teller, which the US edition added (`TX_3142`-`TX_3159`): the translation has none of them, and they are the port's own Chinese, unofficial (`config/language_own_zh.tsv`). Every text serves: 2,824 of Ages' 2,824, 1,885 of Seasons' 1,885. The port's own Chinese is written in the simplified characters, the same bytes serving both variants: each character is one the translation's fonts of the game hold at the same place, the simplified form in one and the traditional form in the other, and its own texts print (the table of `engine/language/language_own.c`, 107 characters in Ages, none in Seasons, whose texts take none of ours); its marks are the translation's one-byte glyphs (the space, `!`, `,`, `.`, `?`, `:`, parentheses, `-`, `「`, `」`, `、`, quotation marks, `～` and the digits), and the ellipsis its three middle dots (`$5f`), as the translation writes it. The pack holds Chinese alone, its glyphs of two bytes whole (32 KiB), and the one-byte glyphs of the translation that differ from the US font's from `$14` to `$5f`, its punctuation, digits and symbols, but the Latin capitals (38 glyphs): the US font keeps its letters, the names' (a name typed in the US game is in them). The composition writes the texts from bank `$70` up to `$7d`, and the glyphs of two bytes in `$7e`-`$7f`, which the index names (section 16); the guest draws them (`docs/GAME_HOOKS.md`, section 6). The inventory's names and descriptions are drawn too, centred and scrolled as the Chinese ROM shows them. The name entry (Latin letters, as in the Chinese ROM, whose own grid writes codes of its font) and the secrets (the US symbols and cipher; the Chinese ROM keeps the Japanese ones, its Latin letters drawn over the kana's codes, and translates Farore's list) stay the US ones.

The Chinese ROMs' graphics headers are the Japanese ones (section 8.5), where they are, the entries of the screens the translation redraws pointed to its graphics, which it writes into the Japanese graphics' banks (`$29` to `$38`), simplified and traditional each its own; it redraws nothing else, so a screen it leaves keeps the Japanese graphics: the inventory's and the popup's symbols of a time or a season (`$08`'s 16 and 32 blocks, the popup's object header too) stay kana, as the Chinese ROMs show them, and the title keeps the Japanese colours and sprites (`PALH_03`, `titlescreenMakuSeedSprite`), the furigana's tiles blank in its graphics, 時空の章 and 大地の章 kept. The port reads them as it reads the Japanese ROM: the same screens, the same title's colours and sprites and the same symbols' object header, but for the name entry (`$a5`) and the secret entry (`$ab`, and `$ac`), whose grids the translation's own code reads and whose US graphics stay with the US code; nor the secrets' tables nor the kana name entry. A graphic that an entry of the Chinese ROM loads whole keeps that entry's compressed bytes, so that the game takes the Chinese ROM's time to load it (the title and the file select, loaded with the screen off, then appear on the same frame), but for the dungeons' names, loaded in play, which the port compresses. The pack holds 54 graphics in Ages, 47 in Seasons, in each variant. Run on the core beside the Chinese ROMs, the composed titles and file selects are theirs pixel for pixel, but for a name, which the Chinese ROMs print in their own Latin letters.

### 8.9 The Korean text

Herrero and team's Korean fan translation (1.02 for Ages, 1.00 for Seasons) is an IPS patch of each US ROM, which makes ROMs of 2 MiB; the player gives the ROM, or the patch, which the port recognises by their SHA-1 and never ships, and applies to the US ROM in memory, checking the US ROM and the image it makes (the patch has no sum of its own). Its code is the US code with a few routines of its own, which the port does not run: it reads the texts and the glyphs, the US code prints them.

| | Ages | Seasons |
| --- | --- | --- |
| the patch (IPS of the US ROM) | `b00087bf…` | `7787669c…` |
| the ROM it makes | `425348bf…` | `61fa26c4…` (its global sum left wrong, which the Game Boy never checks) |
| table of groups | the US one, in place | the US one |
| a group's list | a number per text, in a table of 4-byte pointers at `4b:4000`: the text's CPU address big-endian, its bank, 0 | the same |
| texts | banks `$4c`-`$59`, no dictionary | `$4c`-`$55` |
| syllables' glyphs | `48:4000`-`4a:7fff` | `48:4000`-`4a:7fff` |

The patch's `checkInitialTextCommands` reads a text group's list entry as that number; `getTextAddress` and the dictionary are the US ones. The texts keep the US identifiers and the US control codes. A character is two bytes: a lead, `$80`-`$89`, and a second byte, `$10` or more (never a control code; a lead before a byte below `$10` would be a byte alone), one syllable of 8x16 pixels in the US font's format, a cell of the line as a one-byte character is; (lead - `$80`) x 240 + second - `$10` is its place in KS X 1001's Hangul, whose 2,350 syllables the font holds, a lead's 256 cells each, from cell `$10`. The one-byte font is the US one, unchanged.

A US text takes the Korean text of its identifier, else what `config/language_exceptions_<game>_ko.tsv` names: a moved text, the rules `lead`, `number-as-more` (`\num1개까지`, so many at most, becomes 더, more) and `us-jump` (Ages `TX_1e0d`, Tingle's, whose `\jump` goes to the text the Japanese edition has there, the US one to the answer it pairs with); Seasons `TX_3f03` is moved, as the Japanese one is. A Korean text serves when it gives the US engine the US text's commands, as a Japanese text is compared (its `\sym` and its speed aside), and every line holds the box's 16 cells: 2,817 of Ages' 2,824 texts as they are, the 7 others by a rule; 1,875 of Seasons' 1,885, 9 by a rule and 1 moved. None stays in English. The pack holds Korean alone and its 2,400 glyphs (the ten leads' 240 cells, 37.5 KiB). The composition writes the texts from bank `$70` up to `$7c`, and the glyphs in `$7d`-`$7f`, which the index names (section 16); the guest draws them (`docs/GAME_HOOKS.md`, section 6). The name entry stays the US one.

The patch translates the graphics that carry text too. Its graphics headers are the US ones, where they are, the entries of the screens it translates pointed to its graphics, in its second megabyte: its `loadGfxHeader` (a `call` to its own code at `0:3fc0`) reads an entry's first byte `$80`-`$9f` as bank `$60`-`$7f`, in mode 2, where a bank has 6 bits. The port reads them so, and the headers of the screens it translates alone, as section 8.7 does: the title (`$02`), "DONE" (`$03`), the secrets' screens (`$05`; the Hero's Secret, `$06` in Ages, `$84` in Seasons), the error (`$07`, and Seasons' `$06`), the inventory's label of the save (`$08`), the dungeons' names (`$10`-`$1f` in Ages, `$10`-`$1b` in Seasons), the secret for the linked game (`$97`), the file select and its screens, the save menu and game over (`$a1`, `$a3`-`$a5`, `$a7`-`$aa`, `$ae`, `$af`, `$ba`). The end of the intro (`$9f`), which scrolls up to the title, loads two of the title's graphics, which the patch leaves in English there: the port shows them in Korean, as the title does, 313 and 312 bytes of that scroll otherwise than the Korean ROM. Where the US ROM shows Nintendo's and Capcom's screen, at the start and at the fake reset, the patch shows its credits (its translators, its graphics' and its title's authors): header `$01`, three entries the US ones' with other destinations and sizes, which the port writes over the US header (its sources pointed to its graphics), and `PALH_01`'s two palettes (`17:4008` in Ages, `16:4008` in Seasons), which only that screen reads. The title's colours, `PALH_03`'s, are its too, written over the US ones (section 8.5). The names of the secrets' list are in Korean: the patch's `secretTextTable` at the US place (`02:4e2e` in Ages, `02:4dee` in Seasons, 240 bytes written, the code after it unchanged), its last three names in the free tail of bank 2 (`02:7f00`, 32 bytes), each a `\sym` (`$06 xx`) that `copyTextCharactersFromHl` draws from the kanji font, whose first 56 glyphs (`1c:4000`, 896 bytes) the patch redraws but `$1c`, the one of them the texts the port serves print (eleven times in Ages, ten in Seasons), which keeps its US glyph. Each table is written only where the image still holds the US bytes, by their SHA-1. A graphic that an entry of the Korean ROM loads whole keeps that entry's compressed bytes (mode 2), the credits' with them: the game loads that screen with the screen on, and loads the title and the file select with it off, and takes the Korean ROM's time to load each, its frames after them in phase with that ROM's; the dungeons' names, loaded in play, are compressed by the port, else Seasons' would not fit. The pack holds 49 graphics in Ages, 48 in Seasons. Run on the core beside the Korean ROM, from the boot to the game (the credits, the title, the file select), the composed image is the Korean ROM pixel for pixel, frame for frame. The patch also changes a script of Seasons (the floodgate keeper's last text, `$2404` read as `$2403`), which the port leaves.

## 9. Compression

### 9.1 Graphics

The mode is in bits 6-7 of byte 0 of the header; the disassembly's `.cmp` file starts with the mode byte and the 16-bit decompressed size.

| Mode | Encoding |
| --- | --- |
| 0 | raw |
| 1 | short LZ: a flag byte then eight items, bits read from bit 7 to bit 0; 0 a literal byte; 1 a reference byte: bits 0-4 distance minus 1 (32 bytes at most), bits 5-7 length minus 1; if those bits are zero, a length byte follows |
| 2 | per 16-byte tile: a 16-bit key, a common byte, then the bytes that differ; a zero key means 16 raw bytes |
| 3 | long LZ: flags as in mode 1; a 16-bit reference, bits 0-10 distance minus 1 (2048 at most), bits 11-15 length minus 2; if zero, a length byte follows |

`decompressGraphics` writes straight to VRAM or WRAM at the header's destination. It reads its source sequentially across banks (`readByteSequential`, `_adjustHLSequential`: past `$7fff`, `$4000` of the next bank), and a reference copies from the bytes already written, byte by byte, so that it may overlap them; it stops when the size is written, in the middle of a reference if need be.

### 9.2 Small room layouts

Section 2.2, `compressData_commonByte`.

### 9.3 Dictionary LZ

Used by the large rooms (section 2.3) and by the tilesets' mappings and collisions: a flag byte then eight items; a set bit is a little-endian word, bits 0-11 offset in a 4096-byte dictionary, bits 12-15 length minus 3. For tilesets the longest copy is 18 in mode 0 and 32 in mode 1 (`compressTilesetLayoutData.py`); the mode byte of the dictionary header (`m_TilesetLayoutDictionaryHeader`, `$00` or `$80`) selects the variant.

## 10. Tile animations

`animationGroupTable`: per group, a byte whose bits 0-3 say which of the four slots are active (`$1`, `$3`, `$7`, `$f`), then as many pointers to animations. An animation is a series of pairs `duration in frames, animation header index` ended by `$ff` and a 16-bit loop offset (`m_AnimationLoop`). `animationGfxHeaders`: 6 bytes per index, the format of section 4.1, transferred at vblank. How the game steps them is in `docs/GAME_HOOKS.md`, section 5.

## 11. Other tables

| Table | File | Meaning |
| --- | --- | --- |
| Rooms where a companion can be called | `companionCallableRooms.s` | lists by companion |
| Seed tree refills | `seedTreeRefillData.s` | `group/room, data position` |
| Maple's places | `mapleLocations.s` | |
| Item data and attributes | `itemData.s`, `itemAttributes.s`, `itemUsageTables.s` | |
| Collisions by object | `objectCollisionTable.s`, `enemyActiveCollisions.s`, `partActiveCollisions.s` | |
| Terrain effects | `terrainEffects.s` | grass, puddle and shadow animations |
| Underwater surface | `underwaterSurfaceData.s` | Ages |
| Moving platforms | `movingPlatformScriptTable.s`, `movingSidescrollPlatform.s` | movement scripts |
| Dungeon properties | `dungeonData.s`, `dungeonLayouts.s`, `dungeonsUsingToggleBlocks.s` | section 7 |
| Vine positions | `defaultVinePositions.s` | Ages |
| Maps and popups | `mapTextAndPopups.s` | the menu's map |
| Signs | `signText.s` | text per sign |
| Music | `audio/ages/groupNIDs.bin` | section 1; the track format is out of scope |

## 12. Seasons' differences

Seasonal tilesets (section 3.1); tile substitutions indexed by group; Subrosia in group 1 (11x8 rooms); an overworld of 16x16 rooms instead of 14x14; eight seed trees; no `treeWarps`; text and scripts in other banks. LynnaLab handles both games with the same code and four layouts per room in Seasons.

## 13. Data overlays

Dropped: the table of what a data overlay would replace per room, tileset, dialogue, dungeon and character. The port's mods run in the game instead (`docs/MODDING.md`).

## 14. Save file

The SRAM of both games is 8 KiB (the raw `.sav`). It holds three game files and their copies, each `$550` bytes, an image of WRAM `$c5b0`-`$caff` (`code/fileManagement.s`, `@saveFileAddresses`):

| File | Copy 1 (SRAM address, offset in the `.sav`) | Copy 2 |
| --- | --- | --- |
| 1 | `$a010`, `$0010` | `$b000`, `$1000` |
| 2 | `$a560`, `$0560` | `$b550`, `$1550` |
| 3 | `$aab0`, `$0ab0` | `$baa0`, `$1aa0` |

`saveFile` writes both copies; `loadFile` reads copy 1 if it is valid, else copy 2, and `verifyFileCopies` rewrites the invalid copy from the valid one. A copy is valid when its first two bytes equal the sum, modulo `$10000`, of the `$2a7` little-endian words that follow (`calculateFileChecksum`, bytes `+2` to `+$54f`), and the next eight bytes are the game's string (`saveVerificationString`: `Z11216-0` in Seasons, `Z21216-0` in Ages).

The language and the fields that name a room, as offsets from the start of the file (WRAM address minus `$c5b0`, the same in both games unless noted):

| Offset | Field | Content |
| --- | --- | --- |
| `+$7a` | `wActiveLanguage` | the language, 0 in the US games: English, French, German, Italian, Spanish (0 to 4) in the European ones |
| `+$7b` | `wDeathRespawnBuffer` (`DeathRespawnStruct`, `include/structs.s`) | group, room, `stateModifier`, direction, y, x of the respawn point |
| `+$81` to `+$83` | same structure | identifier, group and room of the remembered companion |
| `+$8a`, `+$8b` | `wMinimapGroup`, `wMinimapRoom` | the minimap's position |
| `+$11a` (Seasons), `+$120` (Ages) | `wGlobalFlags` | 128 global flags, 16 bytes |
| `+$150` to `+$54f` | room flag pages `$c700`-`$caff` | a byte per room index, pages shared by `flagLocationGroupTable` |

Changing a field of a file means recomputing its sum and writing both copies.

The European ROMs keep the same files, the same sum and the same strings, and add a header: `L_O_C_A_L_I_Z_E` at `$a000`-`$a00e` (offset `$0000`) and the language chosen at `$a00f`, which their `loadFile` copies into `wActiveLanguage` over the file's own, and `saveFile` then writes to `+$7a`. A US save loads in a European game, which asks for the language first, the header being absent. A European save loads in the US game, which ignores the header but reads `+$7a`: its `textOffset2Table` holds the right offsets for 0 and 1 only, and with 2, 3 or 4 every text of a high index `$2c` or more is read at the wrong place (signs, rings' names, many dialogues). Setting `+$7a` to 0 in each valid copy, its sum recomputed, is all such a save needs (`engine/rom/save.c`).

## 15. Room left in the US ROMs

Places nothing that reads the ROM was found to read, measured on the US ROMs and on the `[sections]` map of the pinned symbol tables; none is a reserve of the original game. After the last section of a bank, the bytes are filling: the bank's number in Seasons, `$00` in Ages. The mods' composition writes its warps and object streams there (`engine/game/data/gen_tables.py`, `FREE_TAILS`):

| Bank | Seasons | Ages |
| --- | --- | --- |
| warps (`warpSourcesTable`'s bank) | `04:7e03`-`7fff`, 509 bytes after `Warp_Data` | `04:7ede`-`7fff`, 290 bytes |
| object streams (`parseObjectData`'s bank) | `11:7eb0`-`7fff`, 336 bytes after `Objects_2` | `12:7e8f`-`7fff`, 369 bytes |
| main scripts | `0b:7f6d`-`7fff`, 147 bytes after `Scripts` | `0c:7f93`-`7fff`, 109 bytes |

The graphics are a stream across banks `$1a` to `$38` (`gfxDataMain.s`); after the last file of a bank comes filling. A language's graphics use the tails of the last bank and of Seasons' bank `$1a` (section 16): `38:6aec`-`7fff` in Ages, 5,396 bytes after `oth_twinrova_normal_layout`; `38:7e58`-`7fff` in Seasons, 424 bytes after `spr_caravan`, and `1a:70e0`-`7fff`, 3,872 bytes after `spr_magnet_gloves`. The Japanese title's sprites (section 8.5) take the first 112 bytes of the tail of the bank its code reads them from: `3f:7d0a`-`7fff` in Ages, 758 bytes after the bank's last section, `03:7dd7`-`7fff` in Seasons, 553 bytes. The Japanese name entry's routines (section 8.5) take the first 223 bytes of bank 2's: `02:75bb`-`7fff` in Seasons, 2,629 bytes after the bank's last section; in Ages, `02:7e95`-`7fff`, 363 bytes, after the last section (`02:7de7`) and the 174 bytes of dead code `code/ages/garbage/bank02End.s` repeats there, which nothing calls. The Korean secrets' last names (section 8.9) take `02:7f00`-`7f1f` in both games.

An extended image also writes the header's size byte `$148` and its sums `$14d`-`$14f`.

## 16. The extended image

An image the port composes is 2 MiB, header byte `$148` = `$06` and both sums rewritten. The extension's banks `$40`-`$7f`, which the US code never maps, are shared: the mods' houses take them from `$40` up to `$6f` (`engine/mods/mod_compose.c`), a language from `$70` to the end (`engine/language/language_compose.c`, `ORACLES_IMAGE_LANGUAGE_BANK`); the houses' composition runs first and leaves the language's banks empty.

A language's index starts bank `$70`: the 16 bytes `ORACLES LANGUAGE`, a version byte (2), the number of internal text groups, the language's code (8 bytes: its characters, `fr` or `en-eu`, then zeros), then for a language of characters of two bytes the first of the banks that hold their glyphs (`$7e` for Chinese, `$7d` for Korean) and their scheme (`engine/game/data/oracles_text.h`: 1 Chinese, 2 Korean; 0 and 0 for every other language, whose index is unchanged); from offset `$20`, 4 bytes per internal group, the offset of its entries from the bank's start and their number (16 bits each, 0 for the dictionary's groups); an entry, 3 bytes per text: the bank and the CPU address (`$4000`-`$7fff`) of the language's text, bit 15 of the address set for a text laid out again for the compact text (section 8.4), or bank 0 for a text the game reads in English, address 1 when the language keeps it, 0 when it has none. With the compact text, English (US) has an index too (code `en`): its entries name the US texts laid out again, the others the game's own; and so does a fan game's English, in the banks its profile leaves to a language. The texts follow, each within one bank, identical texts once, decoded: the dictionary expanded, the control codes as they are. They are the language pack's (`engine/language/language_pack.c`, format 7: its European ROM's SHA-1, then the SHA-1 of the image whose texts it translates, then its fingerprint; each language named by its code, preceded by its length; last, the SHA-1 of every byte before it), which holds an entry per US text, with its source: the European text of its identifier, a moved one, one adapted by a rule, the port's own, or none, the US English then being kept (section 8.3), a mistake of the official translation corrected where `config/language_corrections.tsv` names one (a word or a phrase replaced, whole words, both written in `config/language_own.tsv`'s syntax so that a phrase may run over a line break or a colour and its correction break the line again; the text still fitting its lines and keeping the US commands); the pack is extracted on the user's machine and checked there, every text it serves against the US one. The glyphs that differ are written over the US font at `gfx_font_start`; for Japanese, the whole Japanese font from `$0e` (section 8.5), its pack holding Japanese alone, from the Japanese ROM; for Polish, the nine glyphs of its letters (section 8.6), its pack holding Polish alone, from the Polish ROM; for Brazilian Portuguese, the fourteen glyphs its font adds (section 8.7), its pack holding Brazilian Portuguese alone, from the Brazilian Portuguese ROM; for Chinese, 38 of the translation's one-byte glyphs (section 8.8), its pack holding one Chinese alone, from its Chinese ROM, and its glyphs of two bytes, which follow its graphics in the file (32 KiB) and go to the language's last two banks; for Korean, none (section 8.9), its pack holding Korean alone, from its Korean ROM, and its syllables' glyphs, which follow the same way (37.5 KiB) and go to the language's last three banks.

The graphics that carry text are not in the language's banks: a header's 6-bit bank does not reach them (section 4.1). The pack holds, per language, each US graphic that differs in it (34 in Ages, 33 in Seasons, in every translation; 22 and 21 in English (EU), whose dungeons' names and "to be continued" are the US ones, and in Seasons the Hero's Cave's name too), named by the US source its headers point to (bank, address), with its size in blocks and its bytes compressed in the mode that makes them shortest (raw, common byte, or one of the two LZ, section 9.1; an optimal parse, from 14.4 to 14.9 KB a translation, 9.3 to 9.5 KB in English (EU)): made at extraction from the European loads (section 4.1), every byte a US entry is the last to write taken from what the European game writes there in the language. A Chinese or Korean graphic that an entry of its ROM loads whole keeps that ROM's compressed bytes instead, but the dungeons' names (sections 8.8 and 8.9). The composition writes them in place of the US graphics they replace, whose bytes no other header reads, and in the graphics banks' tails (section 15), the longest first, each where it first fits; first the tables written raw at their place (sections 8.5-8.9), the Korean credits' header among them, its destinations and sizes the patch's and its sources the US ones; then every US entry that named a replaced graphic gets its new bank, mode and address, its destination and size unchanged (the Korean credits' as that header now has them). Header `$04`, the Japanese intro, which the US games never load, reads raw from the place of the graphics of Nintendo's and Capcom's screen, which the Korean credits replace: its entries that name a replaced graphic are repointed with the others, but do not say how far that graphic's place reaches unless no other entry names it. The object and tree headers (section 4.1) count too: one that names a replaced graphic of 32 blocks is repointed with it, its continuation flag kept (the Japanese symbols, section 8.5); every other keeps reading the US bytes it read, past its graphic's end included, which the language's graphics then leave alone. A replaced graphic's place is the bytes the largest of the graphics headers' entries that name it reads (header `$04`'s aside), not the size of the pack's graphic (in Ages the Japanese symbols are 32 blocks, header `$08` loading 16). An image whose code no longer names the US objects' and trees' tables where section 4.1 says is refused. In Ages the slots so freed hold 14,643 bytes, in Seasons 14,548, the tails 5,396 and 4,296. A pack's fingerprint is the SHA-1 of the revision of the code that makes it (`ORACLES_LANGUAGE_PACK_REVISION`, raised by hand when that code makes something else from the same ROMs), of the tables it is made from (`config/language_exceptions_<game>.tsv`, `config/language_own.tsv`, `config/language_corrections.tsv`; for Japanese `config/language_exceptions_<game>_ja.tsv` and `config/language_own_ja.tsv`; for Chinese `config/language_exceptions_<game>_ja.tsv`, `config/language_exceptions_<game>_zh.tsv` and `config/language_own_zh.tsv`; embedded at build) and of the text tables and the font its image's profile binds. A Japanese pack's revision is its own (`ORACLES_LANGUAGE_PACK_REVISION_JA`), so that a change of the Japanese extraction never makes the European packs again nor changes their savestates' identity. A pack of an earlier format, of another fingerprint or whose checksum is not its content's is extracted again from the ROM it comes from, the European ROM or the Japanese one.

A fan game made on a US ROM keeps its size (2 MiB for Moonrise Regalia 1.0.6 and Gifts of Kinomi 1.1.2, 4 MiB for Temple of Seasons 1.073) and its code; its profile binds its `getTextAddress` and text tables, found as the US routine with other operands (Moonrise `3f:4f63`, tables `3f:4fbd` and `3f:4fd5`, `textTableTable` `3f:4fed`, split `$2e`; Kinomi `3f:4f7b`, `3f:4fd5`, `3f:4fed`, `3f:5005`, `$28`; Temple `3f:4fa0`, `3f:4ffa`, `3f:5012`, `3f:502a`, `$4e`; `wTextIndexH`/`L` `$cba3`/`$cba2` and `w7ActiveBank` `7:$d0d4` in all three, the font at `1c:4720`), and the first of the banks up to `$7f` it leaves empty, every byte 0: `$71` in Moonrise (its bank `$70` holds data), `$72` in Kinomi (`$70` and `$71`), `$70` in Temple (empty from `$5f`). The index starts that bank, the texts follow it up to `$7f`; the header's size byte stays, its sums are rewritten. A fan game's pack is made from its Oracle's (`engine/language/language_fan.c`): a fan text whose decoded bytes are the US text of the same identifier takes that identifier's entry, one that is the US text of another identifier the first such identifier's (source `moved`), the others stay in the fan game's English (source `fan`); the European glyphs are written where the fan game left the US font's glyph (all 35: the three changed only `$9f`, which none of them is). Its graphics are its own: no header is repointed. Measured: Moonrise 2,838 texts, 2,534 the US text of their identifier, 33 of another, 2,567 translated in each language and 271 in English, from 141,674 (Italian) to 175,111 bytes (German) in 10 to 12 banks; Kinomi 2,953, 2,453 and 4, 2,457 translated and 496 in English, 136,498 to 168,243 bytes in 9 to 11 banks; Temple 1,906, 1,521 and 37, 1,558 translated and 348 in English, 101,815 to 123,018 bytes in 7 or 8 banks.

## 17. A room's tile substitutions

`loadTilesetAndRoomLayout` decodes the room's layout (section 2) into `wRoomLayout`, its 192 bytes cleared first, then `applyAllTileSubstitutions` changes its tiles from the tables below and the RAM; `loadRoomCollisions` maps each of the 176 bytes through `w3TileCollisions`, the tileset layout's collisions (section 3), and writes `$ff` over the sixteenth column and, in groups 0 to 3, the ninth row and the eleventh column. The continuous transitions predict a scroll's room from them while the game loads it (`engine/gameplay/room_predict.c`). In the order of Ages (`code/ages/tileSubstitutions.s`), Seasons doing the same less the pollution and the time warps (`code/seasons/tileSubstitutions.s`):

| Table | Format | Applied |
| --- | --- | --- |
| `replacePollutionWithWaterIfPollutionFixed@aboveWaterReplacement`, `@belowWaterReplacement` | pairs of the tile to put and the tile it replaces everywhere, ended by `$00`: in Ages `$fc` for `$eb`, `$3b` for `$eb` under water | Ages, `GLOBALFLAG_WATER_POLLUTION_FIXED` set, the tileset outdoors |
| `singleTileChangeGroupTable` | a pointer by group to entries of room, mask, position, tile; ended by a mask `$00` | the mask against the room's flags; in Ages' engine `$f0` unlinked, `$f1` linked, `$f2` the game finished (its absence ends the list) |
| `standardTileSubstitutions` | for bits 0, 1, 2, 3 and 7 of the room's flags, a pointer per collision mode (Ages, 6) or per group (Seasons, 8) to pairs of the tile to put and the tile it replaces everywhere, ended by `$00` | the bit set |
| `chestDataGroupTable` | a pointer by group to entries of position, room and contents (2 bytes), ended by a position `$ff` | `ROOMFLAG_ITEM`: `TILEINDEX_CHEST_OPENED` at the chest's position (past the layout for a room without one); where an image has `replaceOpenedChest@exceptionTable` (the rooms' low bytes, ended by `$00`), its rooms of group 0 keep their chest closed while bit 0 of the past's room `$20` is clear |
| `roomTileChangerCodeGroupTable` | a pointer by group to pairs of room and routine, ended by a room `$00` (`findRoomSpecificData`) | the room's own code; Seasons runs it in groups 0, 1 and 3. Replayed in groups 0 to 3, each routine for its own room alone (`room_predict.c`): a few writes under a flag of the room, of another room of its group (`getARoomFlags`), of another page by name (Ages' `wPresentRoomFlags` and `wPastRoomFlags`, the vines' positions at `wPastRoomFlags+$f0`; Seasons' `wSubrosiaRoomFlags`, `wGroup4RoomFlags`), a global flag, the season, or a variable of the game's progress (`hGameboyType`, `wRickyState`, `wEssencesObtained`, `wAnimalCompanion`, `wBoughtShopItems1`, `wSeedTreeRefilledBitset`, `wObtainedTreasureFlags`); a withered vine reads `w3TileCollisions`, loaded before the layout. On the US images alone (their profiles), a byte the image does not have refusing the room; beside a corner, a routine that reads `wSeedTreeRefilledBitset` is refused, which the scroll into its room may change before the load (`updateSeedTreeRefillData`: Seasons' 0:6f) |
| `timewarpEntryTileReplacementDict`, `timewarpReturnTileReplacementDict` | pairs of a tile and its replacement, ended by `$00` (`lookupKey`) | Ages' groups 0 and 1: the tile at `wPortalPos` in the portal's room and at `wWarpDestPos` after a time warp (the first), at `wLinkTimeWarpTile` - 1 for Link sent back (the second) |
| `applyRoomSpecificTileChangesAfterGfxLoad@tileChangesGroupTable` | as `roomTileChangerCodeGroupTable` | after the graphics (`generateVramTilesWithRoomChanges`): routines that draw alone, others that change the layout and the collisions; the Gasha spot's (`$08`) only where something is planted (`gashaSpotRooms`, the rooms' low bytes, the spot's bit in `wGashaSpotsPlantedBitset`) |

Groups 4 and 5 also run the shutters, the switches, the toggle blocks and Jabu-Jabu's water (`replaceShutterForLinkEntering` to `replaceJabuTilesIfUnderwater`), and Seasons' Temple Remains filled with lava take the layout of another room (`@adjustLoadingRoomForTempleRemains`): none of them is predicted.

With the transitions at the line, the room beside the room a scroll enters, across its axis, is predicted the same way before any scroll loads it: its tileset is `loadTilesetData`'s choice made again, the room's byte in `roomTilesetsGroupTable` (in Ages, groups 0 and 1, the group of the layout swapped when bit 0 of the room's flags is set: `getAdjustedRoomGroup`), its 8 bytes in `tilesetData` (Seasons: a seasonal one's entry of the season in `wRoomStateModifier`), from which come its collision mode, its flags, its tileset layout and its layout group. Only on Ages' two overworlds and Seasons' Holodrum and Subrosia, within the group's map (Subrosia's own 11 by 8, `SUBROSIA_WIDTH` and `SUBROSIA_HEIGHT`; from its first column and row where a fan game walls it inside the grid, as Temple of Seasons does), between two rooms of one pack in `roomPackData` (a scroll between two packs fades, or sets the season: `checkRoomPack`; Ages compares their low seven bits, Seasons compares them in Holodrum only, its `checkRoomPack` and `loadScreenMusic` leaving Subrosia's scrolls alone), outdoors, and not where the game's own code chooses the tileset (Ages' Maku Tree, `checkTilesetOverride`, and Nuun Highlands, pack `$7f`; Seasons' Moblin's Keep in Holodrum, `getMoblinKeepSeasonsTilesetData`, its five rooms read from the image's `moblinKeepRooms`, which Temple of Seasons changed). Nor where one of the room entered's objects, live since its load, is one `engine/gameplay/gen_room_scenes.py` marks from the sources (a subid of an interaction where its code chooses by subid).

On an image with expanded tilesets (section 3.5), the tileset's collisions and the room's layout group are read as that section says (a seasonal tileset whose seasons' collisions differ, only where it is loaded again), and so is the room beside, where the image's `checkTilesetOverride` is the one followed: on Ages' engine, Moonrise Regalia's is the base game's (the Maku Tree's screen, Nuun Highlands' pack `$7f`), Gifts of Kinomi's gives every pack from `$7f` a tileset of the season, left to its load, as is a seasonal expanded tileset beside; Temple of Seasons follows Seasons' rules.

## Sources

- disassembly: `data/ages/`, `objects/`, `rooms/`, `tileset_layouts/`, `text/`, `include/macros.s`, `include/gfxDataMacros.s`, `objects/macros.s`, `code/fileManagement.s`, `code/textbox.s`, `tools/common.py`, `tools/build/compressGfx.py`, `tools/build/compressRoomLayout.py`, `tools/build/compressTilesetLayoutData.py`, `tools/build/parseTilesetLayouts.py`, `tools/build/parseText.py`, `files.md`;
- LynnaLab: `LynnaLib/RoomLayout.cs`, `Room.cs`, `Tileset.cs`, `RealTileset.cs`, `TilesetLayoutHeaderData.cs`, `TilesetHeaderGroup.cs`, `ObjectData.cs`, `ObjectGroup.cs`, `WarpSourceData.cs`, `WarpDestData.cs`, `Chest.cs`, `TreasureGroup.cs`, `TreasureObject.cs`, `Dungeon.cs`, `AnimationGroup.cs`, `Animation.cs`, `GfxHeaderData.cs`, `PaletteHeaderData.cs`, `ObjectGfxHeaderData.cs`, `ObjectAnimation.cs`, `ObjectAnimationFrame.cs`.
