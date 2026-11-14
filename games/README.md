# games

Disk images of Starflight for the Atari ST and the Amiga. The reconstruction rebuilds all three: the two Atari ST
releases, and the Amiga version, which was added on 2026-10-01 from the TOSEC collection (2022-07-10 release), with
TOSEC's file names.

| file | SHA-1 | notes |
|---|---|---|
| `Starflight.STX` (Pasti) | `4da0500e31e4b076ddb67b6895dae7bfbeb05713` | Atari ST, EOA release: STARFLT.AGO of 1990-02-21 with `O00..O02.OVL`. Its files are [`STARFLIG.HT/`](../STARFLIG.HT). The reconstruction's default build. |
| `Star Flight - Electronic Arts (USA).stx` (Pasti) | `1e0442c5c0bd3e9c243829c1dc7ba4d83aee54a7` | Atari ST, USA release: STARFLT.AGO of 1990-01-23, overlays inline. Built with `SF_USA 1` ([recon/README.md](../recon/README.md), "Two releases"). |
| `starflight_amiga.zip`: `StarFlight.ipf` | `cf9adba4dffe90778bca405620fa3c7488355945` | Commodore Amiga, the original disk preserved by the Software Preservation Society (SPS 0855). |
| `starflight_amiga.zip`: `Starflight (1989)(Electronic Arts).adf` | `75cb217d15a6bf3504b235e1b199c5bead56df99` | Amiga, plain disk. The same port as the ST: the same `.TLB`, `.BTX` and `.DAT` files, and `starflt.ago` (312,280 bytes, 1989-10-31) is an AmigaDOS load file like the ST's, an earlier build of the same MicroMagic program, started by `s/startup-sequence` (`c/loop.ago` runs after it) ([docs/amiga-version.md](../docs/amiga-version.md)). The decoded IPF holds the same 53 files. Ten cracked and modified variants in TOSEC are not copied. |

Not copied: the IBM PC original (Binary Systems' Forth program) and the Mega Drive port, which share no code with the ST
version; the Commodore 64 version (8-bit); Starflight II (a different game); and unrelated titles of the same name.

## How the two Atari ST disks differ

* **Data files:** 40 files (`*.TLB`, `*.BTX`, `GALAXY.DAT`, `ENCNTRS.DAT`, `STARFLT.FON` ...) are identical.
* **The program:** EOA has STARFLT.AGO of 158,464 bytes plus `O00..O02.OVL` and LOADAGO.PRG of 1,645 bytes; USA has the
  self-contained STARFLT.AGO of 311,372 bytes and LOADAGO.PRG of 1,515 bytes (what the code changes amount to:
  [recon/README.md](../recon/README.md), "Two releases"). The EOA program is the later build (1990-02-21 against
  1990-01-23); both loaders are dated 1989-12-07.
* **Saved games:** `GAME1..4.DAT` are the same blank template on both; `GAME.DAT` is that template on USA and the developer's
  game (ISS Explora II, captain Peter) on EOA.
* **Format:** USA 80 tracks of 9 sectors (720 KB) plus three unformatted tracks, 112 root entries; EOA 82 tracks of 11
  sectors, interleaved (track 0 side 0 holds sectors `1 7 2 8 3 9 4 10 5 11 6`, and each next track and side is rotated),
  144 root entries. The EOA BPB claims 1,826 sectors (83 tracks) where 1,804 are imaged; the files use 681 clusters, so
  the missing ones are never read. Pasti headers: tool field `0xAF` with 166 track records (USA, the same as the *Omega*
  disk), `0x01` with 164 (EOA).
* **Boot sector:** USA's is not executable (its word sum is `$1235`): a zero branch word, then the duplicator's
  format-track buffer, byte for byte the same structure as *Omega*'s boot sector. EOA's branches to a single `rts` and
  carries a fix-up word that makes the sum `$1234`, so TOS executes it and returns at once. Serial numbers `AF CD 2C` (USA)
  and `F6 F6 AD` (EOA).
* **File system:** both FATs agree on each disk, no cluster is orphaned or marked bad. Free clusters are filled with `E5`
  on USA and `00` on EOA; FAT[0] is `FF7` (USA) and `FF9` (EOA). EOA's AUTO folder keeps a deleted `?OADAGO.PRG` of
  1,645 bytes, an earlier copy of the loader whose clusters `ENCNTRS.DAT` reuses. The resource files are dated 1988-12-29
  on USA; on EOA 31 of them are dated 1987-04-22 and the rest 1988 to 1990, with the same bytes. [`STARFLIG.HT/`](../STARFLIG.HT)
  is the EOA disk's file tree: all 50 files equal the disk's.

## TOSEC's Atari ST images (not kept)

TOSEC (2022-07-10) has three more Atari ST images, all of the USA release and all with a damaged STARFLT.AGO, so they were
removed again: `Starflight (1986)(Electronic Arts).st` (SHA-1 `3e9607ec504a6248ddf0df5340ce688508e669db`), `[cr Hotline].st`
(`e9ea1cbde461cc729dc3163968f8bb5b18c68f7a`) and `[cr MCA][m EMT].st` (`8044a4f88429b27b1e3a39925eb1108eb246e9e1`). Their
STARFLT.AGO differs from the USA original in 25 data bytes, each set to a space or a NUL: the code-wheel prompt's format
strings (`Security Code for:` no longer names the place, the artifact and the race; `Code Entered:` no longer prints the
number), the Thrynn trade offer's "n" and "s", and the low words of three pointers that happen to look like text, so the
police's three lines point into an Elowan message ("...eal that thou art friends of the evil Thrynn..."). The code is
unchanged and nothing patches it at run time (all three booted in Hatari: the resident program equals the file, no vector or
VBL entry differs from the USA disk's run), so the code wheel is still checked, now without the question. The TOSEC image
without flags keeps the USA LOADAGO.PRG on an anti-virus boot sector ("Bootsector Protection Version 1.0, WAZ Software
Laboratories"); Hotline and MCA replace the loader with a packed intro program, MCA also with a boot-sector message from the
E.M.T team and used saved games.
