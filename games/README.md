# games

Disk images of Starflight for the Atari ST and the Amiga, one zip per machine. The two Atari ST releases are the ones the
reconstruction rebuilds; the others were added on 2026-10-01 from the TOSEC collection (2022-07-10 release), for comparison.
The file names inside the zips are TOSEC's (in brackets: `[cr X]` cracked by X, `[m]` modified, `[h]` hacked, `[a]`
alternate dump).

| zip | contents | SHA-1 of the file inside | notes |
|---|---|---|---|
| `starflight_eoa.zip` | `Starflight.STX` (Pasti) | `4da0500e31e4b076ddb67b6895dae7bfbeb05713` | Atari ST, EOA release: STARFLT.AGO of 1990-02-21 with `O00..O02.OVL`. Its files are [`STARFLIG.HT/`](../STARFLIG.HT). The reconstruction's default build. |
| `star_flight_electronic_arts_usa.zip` | `Star Flight - Electronic Arts (USA).stx` (Pasti) | `1e0442c5c0bd3e9c243829c1dc7ba4d83aee54a7` | Atari ST, USA release: STARFLT.AGO of 1990-01-23, overlays inline. Built with `SF_USA 1` ([recon/README.md](../recon/README.md), "Two releases"). |
| `starflight_atari_st_tosec.zip` | `Starflight (1986)(Electronic Arts).st` | `3e9607ec504a6248ddf0df5340ce688508e669db` | Atari ST, TOSEC's dump without flags, 80 tracks x 10 sectors. It is the USA release, but **not clean**: STARFLT.AGO (311,372 bytes) differs from the USA original in 25 bytes, all text. The code-wheel prompt's `Security Code for:` loses its three `%s` lines (place, artifact, race), and two short strings of the police dialogue are blanked; the code is unchanged. LOADAGO.PRG is the USA one. |
| | `Starflight (1986)(Electronic Arts)[cr Hotline].st` | `e9ea1cbde461cc729dc3163968f8bb5b18c68f7a` | The same STARFLT.AGO, a crack group's intro (`AUTO/STARFLIG.PRG`, a `CHAOSMAP` folder). |
| | `Starflight (1986)(Electronic Arts)[cr MCA][m EMT].st` | `8044a4f88429b27b1e3a39925eb1108eb246e9e1` | The same STARFLT.AGO, the loader replaced by `AUTO/STAR.PRG`. |
| `starflight_amiga.zip` | `StarFlight.ipf` | `cf9adba4dffe90778bca405620fa3c7488355945` | Commodore Amiga, the original disk preserved by the Software Preservation Society (SPS 0855). |
| | `Starflight (1989)(Electronic Arts).adf` | `75cb217d15a6bf3504b235e1b199c5bead56df99` | Amiga, plain disk. The same port as the ST: the same `.TLB`, `.BTX` and `.DAT` files, and `starflt.ago` (312,280 bytes, 1989-10-31) is an AmigaDOS load file like the ST's, started by `c/loop.ago`, an earlier build of the same MicroMagic program. Ten cracked and modified variants in TOSEC are not copied. |

Not copied: the IBM PC original (Binary Systems' Forth program) and the Mega Drive port, which share no code with the ST
version; the Commodore 64 version (8-bit); Starflight II (a different game); and unrelated titles of the same name.
