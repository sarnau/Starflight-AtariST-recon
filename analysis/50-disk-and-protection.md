# Starflight (Atari ST): disk images and copy protection

> Research note of 25–26 September, written before the reconstruction. The disk-image and STX parts are still valid;
> the copy-protection part is superseded by [docs/copy-protection.md](../docs/copy-protection.md) (see its "Corrections
> to the older notes") and `recon/src`. Where this note and docs/ disagree, docs/ is right.

Preservation research. Nothing here modifies the game or produces a cracked binary. "VERIFIED" = reproduced from the
bytes with the scripts named below; "INFERRED" = reasoned from evidence but not executed/decoded to the end.

Tools written for this note (both read-only on the images):

* `tools/stx.py`   - Pasti STX parser: `map` (per-track table + anomaly list), `dump` (track image + address marks), `toST` (flat .ST).
* `tools/stxfs.py` - FAT12 view on top of it: `boot`, `ls`, `extract`, `cmp` (byte-for-byte against a tree).
* `tools/build_diff.py` - the two builds' code compared function by function (added 2026-10-01, see "What the code changes between the builds do").

## 1. The two images

| | `games/star_flight_electronic_arts_usa.zip` | `games/starflight_eoa.zip` |
|---|---|---|
| file | `Star Flight - Electronic Arts (USA).stx`, 1,538,056 B, sha1 `1e0442c5...` | `Starflight.STX`, 1,983,074 B, sha1 `4da0500e...` |
| zip date | 2023-05-21 | 2006-11-02 |
| STX header | version 3, tool field `0xAF`, rev 2, 166 track records | version 3, tool field `0x01`, rev 2, 164 track records |
| geometry | 83 cylinders x 2 sides: tracks 0-79 formatted **9 sectors x 512**, tracks 80-82 unformatted | 82 cylinders x 2 sides: **11 sectors x 512**, interleaved (see below) |
| BPB | 720 KB standard: 1440 sec, 2 sec/cluster, 112 root entries, 5 sec/FAT | 1826 sec, 2 sec/cluster, 144 root entries, 5 sec/FAT, 11 sec/track |
| boot sector | **not executable** (word sum `$1235`, not `$1234`) | **executable** (word sum `$1234`), see section 3 |
| volume label | `STARFLIG.HT` (directory entry attr 08) | same |

VERIFIED (`stx.py map`, `stxfs.py boot/ls`). The Omega image (`Omega.stx`) uses the same tool field `0xAF` and the same layout as the
USA image (9 spt, 80 cylinders + 4 unformatted tracks 80-83); the EOA image is the odd one out (different tool field, 11 spt).

### Which image is STARFLIG.HT?

`stxfs.py Starflight.STX cmp STARFLIG.HT` reports **every one of the 50 files identical (byte-for-byte)** and no file present on only one
side (VERIFIED). STARFLIG.HT is therefore the extracted file tree of **`starflight_eoa.zip` / `Starflight.STX`**, including AUTO/LOADAGO.PRG
(1645 bytes on disk; the 1456 quoted in 00-foundation.md is the TEXT segment size). The tree's Finder dates equal the FAT dates
(STARFLT.AGO/O00.OVL 1990-02-21, LOADAGO 1989-12-07, GAME.DAT 1989-10-04, ...). Nothing on the disk is missing from the folder except
what is listed below. `.DS_Store` in the folder is a macOS artefact.

## 2. Filesystem contents and the differences between the two releases

Both disks: FAT1 == FAT2, no orphan clusters, no bad-cluster marks, one subdirectory (`AUTO/`), volume label entry. VERIFIED.

| item | USA image | EOA image (= STARFLIG.HT) |
|---|---|---|
| files | 47 | 50 |
| `AUTO/LOADAGO.PRG` | 1515 B, 1989-12-07 14:28:56 | 1645 B, 14:28:58 (+130 B) |
| `STARFLT.AGO` | **311,372 B**, 1990-01-23 - the Amiga-style overlay executable with the three overlays **inline** (hunk file 0x3F3 headers for overlay hunks 3,4,5 at file offsets 0x269F8, 0x2B368, 0x3C6F8; overlay table lists offsets 158200/177000/247544) | **158,464 B**, 1990-02-21 - overlays split out, trailer `ABCDEF67 00011348` |
| `O00/O01/O02.OVL` | absent | 18,768 / 70,480 / 63,796 B (bodies = the inline segments; O01 is 32 B smaller in EOA) |
| game code hunk | 115,248 B | 115,504 B (+256): newer build; O00 differs in 219 bytes, O02 in 677, O01 by a 32-byte shift, all resident/overlay code; what the changes do: see the end of this section |
| `GAME.DAT` | blank template = identical to `GAME1.DAT` | **used save game**: header text `explora ii`, captain `peter`, crew `shinoby, yoda, marcus, Z6PO, D2R2` (a developer leftover) - 1316 bytes differ from USA |
| other 44 data files (`*.TLB *.BTX *.DAT *.SLB *.FON`) | identical content in both | |
| dates of resource files | all 1988-12-29 22:2x | 31 of them 1987-04-22 00:0x (incl. O01/O02.OVL), rest 1988-12-29 or 1989-90; same bytes except GAME.DAT |
| free clusters | filled `E5` (TOS/duplicator format fill) | filled `00` |
| deleted dir entry | - | `AUTO/?OADAGO.PRG`, 1645 B, 14:28:56 (an earlier copy of the loader; its clusters were reused by ENCNTRS.DAT) |
| FAT[0] | `FF7` (media byte F7, an artefact) | `FF9` |
| boot serial | `AF CD 2C` | `F6 F6 AD` |

Interpretation:
* VERIFIED: the USA release is an **earlier build** (AGO 1990-01-23) that loads overlays out of `STARFLT.AGO` itself; the EOA release is a
  **later build** (1990-02-21) in which the overlays live in `O0n.OVL`. The string `O%02d.OVL` exists in the EOA code hunk (0x161D) and does
  not exist anywhere in the USA `STARFLT.AGO`. LOADAGO is what differs to support this (the trailer/overlay-buffer size in the EOA one).
* VERIFIED: `STARFLT.AGO` in the folder therefore must be used with the OVL files; the USA `STARFLT.AGO` is self-contained. The two
  are different hunk layouts of the same program family (algorithm below is byte-identical in both, shifted by 0x2A within O01).
* INFERRED: the USA disk was mass-duplicated with the same process as Omega's disk (same non-executable boot sector with format-buffer
  garbage, `FF7`, zero label date, `E5` free space). The EOA disk was made differently (executable RTS boot sector, zero fill, 11 spt).

### What the code changes between the builds do

Added 2026-10-01, from `tools/build_diff.py` (VERIFIED). It masks relocations, aligns the segments word by word, matches every
EOA function (names from `recon/build/ghidra/syms.tsv`) to its USA counterpart, and compares the two disassemblies after
normalising what only moves with the layout. **Nothing in the game itself changed**: no rule, number, text or bug differs, so
everything the reconstruction finds applies to the USA build too. Of 2,397 raw differences almost all are layout:

* one 4-byte global was inserted (the overlay buffer pointer `ovbuf`), so every A4-relative global after it sits 4 bytes later (the
  BSS is 4 bytes larger, `a4leave` clears one long more); a check of every instruction pair that matches after normalisation finds
  no global whose offset moved by anything else, so no code reads a different variable;
* PC-relative calls, `lea`s, branch targets and switch jump tables moved with the code;
* in the initialised data only the overlay entry table differs: 81 offsets moved by +42 and 14 by -34, the size changes in O01 below.

The real changes, which account exactly for the size differences (code hunk +256, O01 -32, O00 and O02 unchanged in size):

| change | where | bytes |
|---|---|---|
| **Overlays from separate files.** The USA build seeks into its own open `STARFLT.AGO` and reads each overlay from the hunk headers there; the EOA build reads `O%02d.OVL` (new `ovl_read_cb`, a new branch in `ovl_load`, `ovmgr` passes the overlay number, `ovbuf` became a global). | `ovl_read_cb`, `ovl_load`, `ovmgr` | +194 |
| **Two logical disks.** `fileproc(disk, ...)` gets a disk letter; a file that is not found makes it ask for that disk. The USA build loads the game files from disk `A` (only `PHRSCTRL.DAT` and the races' conversation texts, read by `o1_comm_phrases`, are on `B` in both builds) and the saved games from disk `B`. The EOA build turns that round: overlay 0 and the Mysterion and police pictures (`MYSTERIO.TLB`, `POLICE.TLB`) come from `A`, the saved games too; overlays 1-2 and the other resources from `B`: the tiles `STARS`, `SHIP`, `ICONS`, `LAUNCH`, `SCAN`, `JUNK` and the other alien pictures, the texts (`ARTTEXT`, `MSGTEXT`, the races' `.BTX`, `COMMOFF`), `VESSELS.DAT`, `GALAXY.DAT` and `EARTH.DAT`. The calls that are the same in both builds all name `A`: `ALWAYS`, `CREDITS`, `STARPORT`, `MEDAL`, `OPTEXT`, `ARTIFAX.DAT`, `ENCNTRS.DAT`. So the EOA disk A is the boot and Starport disk (loader, program, overlay 0, the Starport's files, the saved games), disk B the space-flight disk. The two picture loaders gained the test for those two races. | `bridge_reload_alien_tiles`, `bridge_load_alien_race`, `scan_alien_screen`, and the letter in 21 more calls | +42 code, +42 O01 |
| **The disk prompt names the disk.** USA: "Please put the disk in the drive"; EOA: "Please put disk %c in the drive", and it now restores the mouse pointer and the screen around the prompt (`mourest`, `scrcopy` before, `scrfcpy`, `moudraw` after). | `fileproc` | +22 |
| **Dead code removed.** The USA O01 has two `fileproc` callbacks after `paddraw` that Fread / Fwrite the 1,092-byte (28 x 39) Ship's Log notepad as a file of its own. Nothing calls them (the notepad lives in the saved game); the EOA build drops them. | after `paddraw` | -76 O01 |

The rest of the size table is not a change. `artifact_table_find_simple` -24 / `ship_get_map_pos` +24 is an alignment artifact:
the order `tv_get_pos`, `ship_get_map_pos` is the same in both builds, but with every global after `ovbuf` 4 bytes lower the
USA `ship_get_map_pos` has exactly the operand bytes of the EOA `tv_get_pos`, and the word alignment matched those two.
`geta4` and `encredraw` differ by 2 bytes of padding.

Since 2026-10-01 the reconstruction builds both releases byte for byte from the same source, switched by `SF_USA` in
`recon/include/sf.h` (`recon/relink.sh usa`, `recon/loader/build.py --usa`; see `recon/README.md`, "Two releases").

Interpretation (INFERRED): the EOA build was prepared for the game on two disks, with the game files on disk B and the boot
disk A holding the loader, the program, overlay 0 and the saved games; the single 11-sector EOA disk holds every file, so the
prompt never appears there. The USA layout (everything on one disk, saves on a second) matches a 9-sector 720 KB release.

## 3. Boot sector and layout oddities

* **USA** (VERIFIED): bytes `00 00 4e 4e 4e 4e 4e 4e | AF CD 2C | 0200 02 0100 02 7000 A005 F9 0500 0900 0200 0000`. The BRA word is `0000`, the
  rest of the sector is the residue of the TOS/duplicator *format-track buffer*: `4E` gap bytes, `00`, `F5 F5 F5 FE 4F 01 01 02 F7` (an ID field
  for track 79 side 1 sector 1 - the last track written), `4E`, `F5 F5 F5 FB`, then `E5`. Big-endian word sum `$1235` => TOS will not execute it.
  Omega's boot sector is byte-identical in structure (only the 3 serial bytes differ), so this is the duplication tool's signature, not a protection.
* **EOA** (VERIFIED): `60 38` (bra.s +$3A), OEM `00 1C 4E4E4E4E`, serial `F6 F6 AD`, BPB as in the table, code at `$3A` is a single `4E 75`
  (rts), the same format-buffer residue (`4F 00 01 02` = track 79 side 0), and a checksum fix-up word `1A5B` at the end so the sum is `$1234`.
  TOS therefore *executes* the boot sector but it returns immediately. It exists only to make the disk "bootable" for TOS's AUTO-folder
  handling; the actual startup is `AUTO/LOADAGO.PRG`.
* 11-sector format (EOA), VERIFIED: sector ID order on track 0 side 0 is `1 7 2 8 3 9 4 10 5 11 6` (interleave 2) and each next track/side is
  rotated (skew) - the order on 0/1 is `6 1 7 2 ...`, on 1/0 `10 5 11 6 1 7 ...`. That is a deliberately designed "fast" format.
  The BPB says 1826 sectors (83 tracks), the image holds 1804 (82 tracks); the last 22 logical sectors do not exist, harmless since only 681
  clusters are used. The extra capacity could be used as a light anti-copy measure against 9-sector copiers (INFERRED); no code checks it (section 4).
* USA tracks 80-82 (both sides) and Omega 80-83: records with 0 sectors whose "track image" is pseudo-random noise (unformatted media read
  as flux). VERIFIED: nothing reads them and they are the same phenomenon as in Omega.stx.

## 4. STX-level protection analysis (map of anomalies)

`stx.py map` over all 330 track records of both images. Everything that the format can express as protection was checked:

* fuzzy-mask bytes: **0** on every track (header field and mask length),
* FDC status per sector: **0** (no CRC error, no record-not-found, no deleted-data mark, no lost data, no timing record flag) on all sectors,
* duplicate sector IDs on a track: none; ID track/head fields always equal the physical track/side; sector size code always 2 (512 B);
  no sector numbers above spt (9 resp. 11), no missing sector,
* track flags: only `0x01|0x20|0x40` (= "image present") on every track of both Starflight images *and* of Omega.stx - so they are not
  discriminating; no sync offset flag on any track,
* track length: 6292-6323 bytes (USA), 6256-6279 (EOA) formatted tracks: nominal; one outlier USA 42/0 = 6426 bytes (extra 130 B of splice
  residue; the nine sectors on it are ordinary),
* sector read times 15833-17387 (USA), 16336-16491 (EOA): normal (no intra-sector bit-width timing).

All 1440 + 1804 sectors are consistent with the filesystem: every cluster chain of every file parses (FAT1 == FAT2) and the game files load as
valid AmigaDOS hunk files. (A caveat seen in both images and in Omega: inside the *track image* the bytes after some data marks do not equal the
sector data of the descriptor - about half of the sectors. The descriptor data is the authority: it reproduces valid FAT/files and, for EOA, the exact
extracted tree; the track-image copy is only a gap/splice record. Cause not investigated; not a fuzzy/weak-bit marker since no such flags exist.)

### Comparison with Omega's "protection track 79"

Omega's `OMEGA_PROTECTION_TRACK_79.DAT` is the STX track-image bytes of Omega track 79/0 (6256 of 6258 bytes: same content as `Omega.stx` 79/0 minus
framing). As a sector map it is a perfectly normal 9x512 track (IDs 79/0/1..9, CRC 701D for sector 1, all `E5` data). What makes it "the protection" is
not a sector-level trick but that Omega's code (`copyprot.s`, 1428 bytes at 0x2DECA) drives the WD1772 directly (`$FF8604/$FF8606`, DMA
`$FF8609/B/D`, drive select through the YM `$FF8800`, MFP GPIP `$FFFA01`), reads track 79 raw, checksums it and derives an XOR key that
decrypts part of its own code.
Starflight's track 79 has the *same standard structure* (IDs 79/x/1..9, sector-1 ID CRC `701D`, `E5` data on the USA disk), and the same write-splice
junk at the head of every track (`93 93 ..`, `84 84 ..`, `21 21 ..`); that junk appears on *all* tracks of all three images (measured tracks
0, 1, 40, 78, 79), so track 79 is not special in Starflight. **VERIFIED: no Starflight code exists that could exploit it** (next section).

## 5. Where the code touches the disk (searching for a protection check)

Everything below is VERIFIED unless marked.

Tools: `tools/ago.py` for the hunk images, `m68k-elf-objdump`/capstone on the relocated images (code hunk, data hunk, overlays extracted
from the OVL files; also the USA AGO with its inline overlay segments). The Ghidra database (STARFLT.AGO, hunk 0 at `0x20028 + code offset`)
was used only as reference.

### 5.1 LOADAGO.PRG (both builds, 1645 B and 1515 B)

Only GEMDOS calls: Cconws (9), Super (0x20), Supexec (0x26, clears `memvalid`), Fopen (0x3D), Fclose (0x3E), Fread (0x3F), Fseek (0x42), Pterm (0x4C).
Strings: `Loading...`, `STARFLT.AGO`, `Please re-boot your system.`. No BIOS Rwabs/Getbpb/Mediach, no XBIOS floppy call, no hardware address.

### 5.2 STARFLT.AGO (code hunk) and O00-O02.OVL

* The game reaches TOS through exactly three wrappers at code offsets `0x5A` (trap #1), `0x76` (trap #13), `0x92` (trap #14), reached only through the data-hunk
  stubs at offsets `0x12`, `0x18`, `0x1E` (`jsr -0x7FEC(a4)` etc.). All 60-odd call sites were enumerated together with the pushed function number.
  There are no `trap` instructions and no calls through those stubs in the overlays (`O00-O02` never call TOS directly).
* **GEMDOS used:** 0x02 Cconout, 0x06 Crawio, 0x0A (Cconrs, inferred from the call shape), 0x0E Dsetdrv, 0x19 Dgetdrv, 0x3B Dsetpath, 0x3C Fcreate, 0x3D Fopen, 0x3E Fclose, 0x3F Fread, 0x40 Fwrite,
  0x41 Fdelete, 0x42 Fseek, 0x47 Dgetpath, 0x4C Pterm, 0x56 Frename.
* **BIOS used:** 1 Bconstat / 2 Bconin (console), 0x0A Drvmap (to offer drive B), 0x0B Kbshift.
* **XBIOS used:** 2 Physbase, 3 Logbase, 4 Getrez, 5 Setscreen, 6 Setpalette, 7 Setcolor, 0x11 Random, 0x15 Cursconf, 0x1C Giaccess (YM register writes for sound),
  0x1F Xbtimer (MFP timer A for sample playback), 0x22 Kbdvbase, 0x25 Vsync, 0x26 Supexec.
* **Not used anywhere:** BIOS Rwabs (4), Getbpb (7), Mediach (9); XBIOS Floprd (8), Flopwr (9), Flopfmt (10), Flopver (19), Rwabs-style calls; GEMDOS Fsfirst/Fsnext (0x4E/4F),
  Dfree (0x36), Fattrib, Fdatime; any disk-serial/label/volume-id check.
* **Supexec routines (all five):** conterm bit 0 of `$484` (key click), read `$4BA` (200 Hz timer), install/remove a VBL slot in `_vblqueue` (`$454/$456`), read `_nflops` (`$4A6`)
  for the drive prompt, and the sound setup (Timer A data register `$FFFA1F`, YM select `$FF8800`). None touches `$FF8604/6`, DMA registers, `flock ($43E)`, `hdv_*` vectors or `drvbits`.
* **Hardware/system-variable scan** (linear sweep with resync over code, O00-O02 and the USA inline overlays; both `abs.w` and `abs.l` operands):
  the only hardware hits are `$FFFA1F` (timer A) and `$FF8800` (YM) in the sound routine (code-hunk offsets `0x1A1BC` and `0x1A5E6`) and the low-memory variables above. **No `$FF8604`, `$FF8606`, `$FF8609`, `$FF860B`, `$FF860D`.**
  The raw-byte search for `00FF 86xx`, `00FF 88xx`, `00FF FA01` over LOADAGO, AGO, OVLs (both builds) is empty as well.
* **Overlay loader** (code `0x11512`, VERIFIED by disassembly): builds `"O%02d.OVL"` with sprintf, opens it (`Fopen`), `Fread`s the 4-byte hunk length, then the body into the overlay buffer;
  the alternative branch reads from an open file handle (the Amiga/USA path). That is ordinary file I/O.
* **File names the game opens:** overlays `O%02d.OVL`, `game.dat` / `game%d.dat` (save slots), `encntrs.dat`, `artifax.dat`, `earth.dat`, `vessels.dat`, `galaxy.dat`, `PHRSCTRL.DAT`,
  plus the TLB/BTX/SLB/FON resources. Disk errors are handled by a small keyboard-driven prompt (three key codes compared: 'Q', 'C', '?') (`Disk read error`, `Disk write error`, `Please put disk %c in the drive`, `Problem on '%s'`),
  which is a normal save-disk prompt, not a check for an original.

**Conclusion of the code search: there is no disk-based copy protection in the ST version.** No code reads a track, sector, boot sector or FDC status; the game only opens ordinary files.

## 6. The protection that does exist: an in-game "security code" (manual lookup)

Strings `Security Code for:`, `Code Entered:  %l  Confirm?`, `Re-Enter`, `Request`, `Code:`, `Please Use Numbers Only.`, `Are you sure?`, `Verifying`
(data hunk 0x5CE1-0x5D70) are used by code in **O01.OVL** at 0xDDDE-0xE070 (EOA build; in the USA build the same functions are byte-identical but 0x2A lower, e.g. checker at 0xDF80).
Launch sequence entry (O01 0xE87C, VERIFIED): after the "launch"/`Closing Docking Bay Doors` screens the game calls the checker at O01 0xDFAA:

1. picks `A = random(24)`, `B = random(24)`, `C = random(9)`;
2. prints "Security Code for:" and three lines = planet `A` (table at data 0x5B02: Arth, Thoss/Eleran, Harrison's Base, Sphexi, Spewta, Earth, Mardan 2, New Scotland, Koann 3, Heaven,
   Uhlek Brain World, Gaal, Akteron, Nirvana, The Staff, The Cross, Pythagoras, The 4 Seedlings, The Axe, City Of The Ancients, Mars, Crystal Planet, Elan, Votiputox),
   artifact `B` (table at 0x5948: Dodecahedron, Black Box, Mobius Device, Crystal Orb, Frightening Apparatus, Rod Device, Red Cylinder, Rubber Widget, Throbbing Mass, Surprising Utensil,
   Wee Green Blobbie, Tesseract, Whining Orb, Bladed Toy, Nice Thing, Ellipsoid, Humming Gizzy, Glowing Disk, Black Egg, Amazing Artifact, Shimmering Ball, Flat Device, Blue Bauble, Crystal Cone),
   race `C` (0x5C6C: Velox, Thrynn, Elowan, Mechans, Spemin, Gazurtoid, Uhlek, Minstrels, Mysterions);
3. reads up to 6 digits ("Code:"), shows "Code Entered: n. Confirm?" (a "no" re-asks);
4. accepts iff `(entered mod 307) == f(A,B,C)` with (from the disassembly at O01 0xDF40, VERIFIED)

```
t = (A - B) mod 24        # 0..23
f = ( C*(C-1) + t*(t+1) + 37 ) mod 307
```
   (e.g. Earth / Glowing Disk / Velox -> 193). Only 141 distinct codes occur over the 5184 combinations, i.e. the printed manual only needs a small
   lookup table indexed by planet, artifact and race.
5. A wrong first answer leads to "Are you sure?"; answering "no" allows one more entry ("Re-Enter"/"Request Code:"), and a second mismatch (or "yes") returns failure.

Consequence of a failed check (**partly INFERRED**): `O01 0xE8AC` sets the global byte `$2D24(a4)` to -1 (success clears it at 0xE8B4, code hunk 0xCEB0 clears it at start).
This flag is read at O01 0x2152, 0x2350 and 0x84A4 where it gates extra behaviour for objects/cells whose low nibble is 15 (helper at O01 0x27B8) and adds +6 to a generated table value on a
1-in-16 condition - i.e. the game continues but behaves differently. The data hunk also holds the police dialogue at 0x2940 (`All your assets at starport have been
seized ... Do you agree to come along peacefully? CREW ARRESTED. GAME OVER.` / `Okay, buddy. Let's see your security code.` / `Our apologies captain, there's been some kind of mistake. You may go.`),
which is the in-fiction consequence that fits this flag (the starport police asking for the code again). I did not trace the dialogue's use or every consumer of `$2D24`, so the exact penalty is not established.

Type: this is a **manual/lookup-table protection** (like a code wheel, but with a printed table keyed by planet, artifact and race; the manual/reference card is not in the repository). It is independent of the
floppy, of the STX protection flags, and of the file tree.

## 7. Is the extracted file tree self-sufficient? (statement)

**Yes, for the disk: the file tree needs no protection track.** Evidence:

1. STARFLIG.HT == the EOA image's file set, byte for byte (50/50 files) - the only content on the floppy is these files; no orphan or hidden clusters, no non-standard sectors that hold data (section 2, 4).
2. Neither the loader nor the game issues any floppy-level or FDC access; all I/O is GEMDOS file calls, and the "disk error" dialogs are ordinary retry prompts (section 5).
3. Both STX images contain none of the STX-expressible protection features (fuzzy, CRC errors, RNF sectors, duplicate/odd IDs, timing records) (section 4).

Remaining, honest caveats:
* Not run in an emulator when this note was written; the statement was from static analysis. Since then the EOA build has been played through in Hatari (two complete runs, 2026-10-01, see `docs/video/crystal-planet-run.mp4`), with no disk prompt and no protection check.
* The game does need its own directory layout: `AUTO/LOADAGO.PRG` boots, `STARFLT.AGO` + `O00-O02.OVL` + the resource files must sit in the drive's root (Fopen paths are root-relative; the folder is the root of a volume
  labelled `STARFLIG.HT`). The three OVL files are mandatory in the EOA build (not in the USA build).
* The in-game security code is still asked at launch; without the printed table the player cannot answer correctly, but the formula above (with the three name tables) reproduces the expected code.
  A failed answer does not stop the game (see section 6).

## 8. Open items

* Trace the consumers of `$2D24` fully (needs the overlays loaded in Ghidra; only STARFLT.AGO is in the project) and the use of the "security code" police dialogue.
* Understand why the track-image copy of sector data differs from descriptor data in ~50% of sectors (both images and Omega); irrelevant for content since descriptors reproduce the files.
* Identify the meaning of STX tool field `0x01` versus `0xAF` and of track flags `0x01`/`0x20` (constant across all images checked).
