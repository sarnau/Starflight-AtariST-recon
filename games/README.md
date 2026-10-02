# games

Disk images of Starflight for the Atari ST and the Amiga. The two Atari ST releases are the ones the
reconstruction rebuilds; the Amiga version was added on 2026-10-01 from the TOSEC collection (2022-07-10 release), for
comparison, with TOSEC's file names.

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
  self-contained STARFLT.AGO of 311,372 bytes and LOADAGO.PRG of 1,515 bytes (the code differences: analysis/50, "What the code
  changes between the builds do").
* **Saved games:** `GAME1..4.DAT` are the same blank template on both; `GAME.DAT` is that template on USA and the developer's
  game (ISS Explora II, captain Peter) on EOA.
* **Boot sector and format:** EOA 11 sectors per track, 83 tracks in the BPB (82 imaged), an executable boot sector of `4E4E`
  filler; USA 9 sectors, not executable.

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
