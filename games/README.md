# games

Disk images of Starflight for the Atari ST and the Amiga. The two Atari ST releases are the ones the
reconstruction rebuilds; the others were added on 2026-10-01 from the TOSEC collection (2022-07-10 release), for comparison.
The TOSEC files keep TOSEC's names (in brackets: `[cr X]` cracked by X, `[m]` modified, `[h]` hacked, `[a]`
alternate dump).

| file | SHA-1 | notes |
|---|---|---|
| `Starflight.STX` (Pasti) | `4da0500e31e4b076ddb67b6895dae7bfbeb05713` | Atari ST, EOA release: STARFLT.AGO of 1990-02-21 with `O00..O02.OVL`. Its files are [`STARFLIG.HT/`](../STARFLIG.HT). The reconstruction's default build. |
| `Star Flight - Electronic Arts (USA).stx` (Pasti) | `1e0442c5c0bd3e9c243829c1dc7ba4d83aee54a7` | Atari ST, USA release: STARFLT.AGO of 1990-01-23, overlays inline. Built with `SF_USA 1` ([recon/README.md](../recon/README.md), "Two releases"). |
| `Starflight (1986)(Electronic Arts).st` | `3e9607ec504a6248ddf0df5340ce688508e669db` | Atari ST, TOSEC's dump without flags, 80 tracks x 10 sectors. It is the USA release, but **not clean**: STARFLT.AGO (311,372 bytes) differs from the USA original in 25 bytes, all in the data hunk, each set to a space or a NUL: (1) the code-wheel prompt's format strings (`o1_dock.c`): `Security Code for:` no longer prints the place, the artifact and the race, and `Code Entered:` no longer prints the number; (2) the Thrynn trade offer's `"n"` and `"s"` (`comm_thrynn2.c`: "a"/"an", "unit"/"units"); (3) the low words of three pointers that happen to look like text (`(R`, `)@`, `)k`): `police_msg_assets` and both strings of `police_msg_code` (`comm_police.c`) now point at D:2020, the middle of an Elowan message ("...eal that thou art friends of the evil Thrynn..."). The code is unchanged, so the code wheel is still checked, now without the question. LOADAGO.PRG is the USA one: probably a cracked disk with the original loader put back. |
| `Starflight (1986)(Electronic Arts)[cr Hotline].st` | `e9ea1cbde461cc729dc3163968f8bb5b18c68f7a` | The same STARFLT.AGO; LOADAGO.PRG replaced by a packed `AUTO/STARFLIG.PRG` (an intro and the loader), plus a `CHAOSMAP` folder of Tiny pictures and a slide show. |
| `Starflight (1986)(Electronic Arts)[cr MCA][m EMT].st` | `8044a4f88429b27b1e3a39925eb1108eb246e9e1` | The same STARFLT.AGO; LOADAGO.PRG replaced by a packed `AUTO/STAR.PRG`; a 9-sector disk. The saved games are used: `GAME.DAT` holds a started game (ship "Starship"), `GAME1..4.DAT` differ in the saved mode and the Starport walker's position. |
| `starflight_amiga.zip`: `StarFlight.ipf` | `cf9adba4dffe90778bca405620fa3c7488355945` | Commodore Amiga, the original disk preserved by the Software Preservation Society (SPS 0855). |
| `starflight_amiga.zip`: `Starflight (1989)(Electronic Arts).adf` | `75cb217d15a6bf3504b235e1b199c5bead56df99` | Amiga, plain disk. The same port as the ST: the same `.TLB`, `.BTX` and `.DAT` files, and `starflt.ago` (312,280 bytes, 1989-10-31) is an AmigaDOS load file like the ST's, started by `c/loop.ago`, an earlier build of the same MicroMagic program. Ten cracked and modified variants in TOSEC are not copied. |

Not copied: the IBM PC original (Binary Systems' Forth program) and the Mega Drive port, which share no code with the ST
version; the Commodore 64 version (8-bit); Starflight II (a different game); and unrelated titles of the same name.

## How the Atari ST disks differ

Compared file by file, on the boot sector, and in memory (each disk booted in Hatari to the title screen, the loaded program
compared with STARFLT.AGO and with the USA disk's run, relocations taken out):

* **Data files:** 40 files (`*.TLB`, `*.BTX`, `GALAXY.DAT`, `ENCNTRS.DAT`, `STARFLT.FON` ...) are identical on all five disks.
* **The program:** EOA has STARFLT.AGO of 158,464 bytes plus `O00..O02.OVL` and LOADAGO.PRG of 1,645 bytes; USA has the
  self-contained STARFLT.AGO of 311,372 bytes and LOADAGO.PRG of 1,515 bytes (the code differences: analysis/50, "What the code
  changes between the builds do"). The three TOSEC disks carry the USA STARFLT.AGO with the same 25-byte data patch (above).
* **Saved games:** `GAME1..4.DAT` are the same blank template on EOA, USA, TOSEC and Hotline; `GAME.DAT` is that template on
  USA, TOSEC and Hotline, the developer's game (ISS Explora II) on EOA. MCA's are all used.
* **The loader:** TOSEC keeps the USA LOADAGO.PRG; Hotline and MCA replace it with their own packed program, which shows an
  intro (Hotline: a logo with a greetings scroller, Space to continue) and then loads STARFLT.AGO.
* **Boot sector and format:** EOA 11 sectors per track, 83 tracks in the BPB (82 imaged), an executable boot sector of `4E4E`
  filler; USA 9 sectors, not executable; TOSEC 10 sectors, an executable anti-virus boot sector ("Bootsector Protection
  Version 1.0, WAZ Software Laboratories, Germany"); Hotline 10 sectors on 81 tracks, formatted with FastCopy III, not
  executable; MCA 9 sectors, an executable boot sector that prints "Hi there is Bandit from the E.M.T Team!!" and an address.
* **In memory:** none of the cracks patches the program. At the title screen the resident code equals STARFLT.AGO in all four
  runs (USA, TOSEC, Hotline, MCA) but for the header slots every loader fills; no exception, trap or MFP vector and no VBL
  queue entry differs from the USA run. So the code-wheel check (in overlay O1, read later from the unchanged file) runs as in
  the original; the 25-byte data patch is the only change, and it leaves the player a prompt without the question.

