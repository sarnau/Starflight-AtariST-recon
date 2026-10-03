# Starflight for the Atari ST — reverse engineered

This repository takes apart the Atari ST version of **Starflight** (Binary Systems / Electronic Arts, 1986; the ST adaptation by
MicroMagic, released in 1990) and puts it back together:

* **A complete C reconstruction** of the game program. [`recon/src`](recon/src) holds C and assembly source that the original
  compiler, **Aztec C 3.6a**, builds into `STARFLT.AGO` and the three overlays `O00.OVL`, `O01.OVL`, `O02.OVL` **byte for byte
  identical** to the shipped files. One `#define` switches it to the earlier USA release, whose `STARFLT.AGO` (overlays inline)
  and `LOADAGO.PRG` it also rebuilds byte for byte ([recon/README.md](recon/README.md), "Two releases"). The same source,
  with `#ifdef AMIGA` and the Amiga's own hardware files, also builds the **Amiga version** (1989) byte for byte: its
  `starflt.ago` with Aztec C and the disk's `c/loop.ago` with Lattice C 3.03 ([docs/amiga-version.md](docs/amiga-version.md)).
  Every function, global, struct field and constant has a name checked against what the code
  does, the game's own texts, the manuals and the PC version's data.
* **Documentation of the game**: its architecture, file formats, copy protection, and how space flight, the planets and the
  Starport work, down to the formulas. Start at [docs/README.md](docs/README.md).
* **The game's own output**, made by running the shipped program in a 68000 emulator: the galaxy and planets
  ([gallery](docs/gallery.md)), all 811 planets and the colonizable ones ([planet survey](docs/planet-survey.md)), the
  creatures ([bestiary](docs/bestiary.md)), encounters and prices ([encounters and trade](docs/encounters-and-trade.md)),
  every tile ([assets](docs/assets.md)) and the music as MP3s ([music](docs/music.md)).
* **Guides for players**, checked against the code: the basics for a new captain ([Captain's Primer](docs/captains-primer.html)),
  the fastest way to win and fly home ([Crystal Planet Run](docs/crystal-planet-run.html)), and a video of that run played in
  the Hatari emulator, real time and uncut ([crystal-planet-run.mp4](docs/video/crystal-planet-run.mp4), 25 minutes).
* **A Ghidra project** (`StarflightST.gpr`) that [`recon/tools/ghidra_sync.py`](recon/tools/ghidra_sync.py) keeps in step with the
  reconstruction: names, types, globals, overlays and function signatures.

## What is in the repository

| Path | Contents |
|---|---|
| [`docs/`](docs) | The documentation of the game ([index](docs/README.md)), the game's texts as plain text ([`docs/text`](docs/text)), the manual, an alternative manual edition, the cluebook and a data spreadsheet of the PC version (PDF / XLS). |
| [`recon/`](recon) | The reconstruction: [`src/`](recon/src) (the C and assembly source, one file per original source file, and the subsystem headers), [`tools/`](recon/tools) (build, verification and naming tools), [`relink.sh`](recon/relink.sh), [`setup.sh`](recon/setup.sh). How it works: [recon/README.md](recon/README.md); the relink: [recon/RELINK.md](recon/RELINK.md); every naming decision: [recon/HISTORY.md](recon/HISTORY.md). |
| [`analysis/`](analysis) | The research notes written before and during the reconstruction: foundation, data formats, runtime, architecture, disk and protection, the overlay system, how the compiler was identified. Their names predate the reconstruction; the docs and the source are current. |
| [`games/`](games) | Disk images: the two Atari ST releases the reconstruction builds (`Starflight.STX`, whose files are `STARFLIG.HT/`, and `Star Flight - Electronic Arts (USA).stx`; `recon/tools/disk_image.py` writes the rebuilt files into a bootable copy), and the Amiga version, which it builds too ([games/README.md](games/README.md)). |
| [`STARFLIG.HT/`](STARFLIG.HT) | The game's files as shipped: the loader `AUTO/LOADAGO.PRG`, the program `STARFLT.AGO`, the overlays, the galaxy, encounter, vessel and artifact data, text resources (`*.BTX`), tile libraries (`*.TLB`), the song library, the saved games. |
| [`tools/`](tools) | The analysis tools used before the reconstruction: a loader model of the AGO format, disassembly workbenches, disk-image readers, asset extractors. |
| `Amiga Compiler/` | The disks of Aztec C 3.6a, the compiler that built Starflight, and of Lattice C 3.03 (with Lattice 4.00's first disk for its assembler), which built the Amiga's `c/loop.ago`; `recon/setup.sh` installs them. |
| `StarflightST.gpr`, `StarflightST.rep/` | The Ghidra project. |

## The game in one paragraph

The ST version is a C program built with an Amiga compiler: `STARFLT.AGO` is an AmigaDOS load file that the small
`LOADAGO.PRG` loads and relocates on the ST. About 115 KB of resident code hold the main state machine, the Bridge, the
cargo and trade screens, the planet generator and MicroMagic's ST toolkit (the same library Origin's *Omega* was built
from). Three overlays hold the game's modes, one at a time: **O0** the Starport, **O1** space flight (hyperspace, star
systems, orbit, landing, encounters, combat, communication) and **O2** the planet surface (the terrain vehicle,
creatures, weather). All game state lives in one 7 KB block that is also the saved game. More in
[docs/architecture.md](docs/architecture.md).

## Building and verifying

The toolchain runs on macOS (and other Unix systems) through the `vamos` Amiga emulator:

```bash
recon/setup.sh
```

sets up a Python environment with amitools / vamos and installs Aztec C 3.6a (and Lattice C 3.03, for the Amiga's
`c/loop.ago`) from the compiler disks. Then

```bash
cd recon && ./relink.sh
```

compiles every source, links with the original linker and compares the result with the shipped files:

```
STARFLT.AGO   158464 bytes  IDENTICAL to the original
O00.OVL        18768 bytes  IDENTICAL to the original
O01.OVL        70480 bytes  IDENTICAL to the original
O02.OVL        63796 bytes  IDENTICAL to the original
```

```bash
python3 recon/tools/verify.py --all
```

checks each of the 204 modules against the original code, and `recon/tools/asmcheck.py` compares a module's compiler
output against a baseline, the check behind every rename. The rule of the project: no change may alter a single byte of the
result. `recon/check.sh` runs all of these checks for both releases and the Amiga version and prints one line per step.
The Amiga build has its own commands (`recon/tools/amiga_link.py`, `recon/loop/build.py`, `recon/tools/amiga_disk.py`:
[recon/README.md](recon/README.md), "The Amiga version"). `relink.sh nowheel` builds the optional version without the
code-wheel question, which is not the original ([docs/copy-protection.md](docs/copy-protection.md)), and `relink.sh fixed`
the one with thirteen of the original's bugs fixed ([docs/bugs.md](docs/bugs.md), "Fixes"; `relink.sh extra` adds the
further fixes, which `fixed` leaves off), and `relink.sh mono` one that
also runs on the monochrome monitor, which the original does not ([docs/toolkit.md](docs/toolkit.md), §4.1).

## Updating Ghidra

With Ghidra running the [GhidraMCP](https://github.com/LaurieWired/GhidraMCP) plugin and `STARFLT.AGO` open:

```bash
python3 recon/tools/ghidra_sync.py
```

It reads the relink's symbol file and the C sources and then:
- adds the data segment and the overlays as memory blocks, and sets A4 so that globals resolve;
- names every function and global and applies the reconstruction's structs and enums;
- sets the function signatures with the Aztec argument layout;
- turns the jump-table and overlay calls into direct calls.

Save the program in Ghidra afterwards.

## Status

* The whole program is reconstructed: resident code, data and all three overlays, with no gaps left.
* It relinks byte-identical to the originals.
* The boot loader `AUTO/LOADAGO.PRG` is reconstructed too ([`recon/loader`](recon/loader)): C built with Alcyon C, the
  Atari kit's compiler, byte-identical to the shipped file.
* The Amiga version (1989) builds from the same source byte for byte: `starflt.ago` with Aztec C 3.6a (the shared files
  with `#ifdef AMIGA`, the Amiga's hardware layer in `recon/src/am_*`) and `c/loop.ago` with Lattice C 3.03
  ([`recon/loop`](recon/loop)).
* Names were checked against the code more than once, and against the manuals, the cluebook, the PC version's data and
  the game's own texts.
* Bugs of the original game found along the way are listed in [docs/bugs.md](docs/bugs.md).

## Related

* The sister project for Origin's *Omega* on the Atari ST, built from the same MicroMagic toolkit, provided most toolkit
  names.
* [Starflight Resource Pages](http://www.starflt.com/tables/index.php/starflight1/): an unofficial fan site with maps,
  tables and tips for the PC version.

Starflight is © 1986 Binary Systems / Electronic Arts. This repository is a research project; the game's files are
included for study.
