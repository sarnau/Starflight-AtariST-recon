# Starflight (Atari ST) — documentation

How the Atari ST version of Starflight works inside, from the executable format to the formulas of combat, trade and
planet generation. Everything here is taken from the reconstructed source in [`recon/src`](../recon/src), which compiles
back to the shipped program byte for byte, so the names used throughout are the source's names and every mechanism
can be followed into the code.

## Contents

| Document | What it covers |
|---|---|
| [architecture.md](architecture.md) | The files on the disk and how the game starts; the executable format and memory map; the Aztec small model (A4, the jump table, the overlay stubs and manager); the main state machine and the Bridge's modes; the game clock; the source files and subsystems. |
| [data-files.md](data-files.md) | Every file of the game disk and its byte layout: the galaxy, encounters, vessels, artifact placements, Earth's map, the saved game, text resources, tile libraries, the song library. |
| [space-flight.md](space-flight.md) | The Bridge and its stations, the galaxy and hyperspace, flux gates, nebulae and flares, star systems, scanning, landing, encounters and combat, communication with aliens, repair and healing, the endgame. |
| [planets-and-surface.md](planets-and-surface.md) | The planet generator and the fractal terrain, the planet surface and the terrain vehicle, weather, the creature generator and ecology, minerals, artifacts, ruins, colonization. |
| [starport.md](starport.md) | The frame of the game (title, Options menu, saving, game over) and the Starport: personnel and training, crew assignment, ship configuration, the Trade Depot, the Bank, Operations, the Docking Bay. |
| [toolkit.md](toolkit.md) | MicroMagic's ST toolkit, shared with Origin's *Omega*: memory and files, screens, drawing, tiles, the mouse and keyboard, dialogs, text windows, the sound driver and the song sequencer; why the original fails in mono, and the optional mono build. |
| [copy-protection.md](copy-protection.md) | The security code check at launch, disk-level protection, and the hidden features; the optional build without the code-wheel question. |
| [code-wheel.html](code-wheel.html) | The security code wheel as an interactive page: pick the place, artifact and race, and it shows the code, computed with the game's own check. |
| [captains-primer.html](captains-primer.html) | A primer for a new captain: whom to hire and which races not to mix, the ship's parts and prices, flying (the clock, flares, gates, fleets), landing and the terrain vehicle, how each race behaves, where the money is, and the mistakes that end a game. |
| [crystal-planet-run.html](crystal-planet-run.html) | The fastest verified way to win and fly home: the crew and purchases, the route over the flux gates, the fuel on board after every leg, what to do at each landing (including two colony logs worth 80,000 MU), and where the Endurium lies at Sphexi and at the Crystal Planet's nexus. Then what counts beyond the win (the day-300 deadline, money from colonies, minerals, creatures and artifacts, upgrades, training), what every artifact actually does, the risks and the fallbacks when fuel runs short. |
| [video/crystal-planet-run.mp4](video/crystal-planet-run.mp4) | The Crystal Planet run played in the Hatari emulator, from boot to the 500,000 MU bonus: real time, uncut, with captions (25 minutes). |
| [bugs.md](bugs.md) | The bugs and oddities of the original game found during the reconstruction, and the optional builds that fix them: thirteen in `fixed`, the rest behind further switches. |
| [compiler.md](compiler.md) | How the compiler was identified as Manx Aztec C 3.6a: the tests that separate Lattice and Aztec, Manx's startup in the program, the overlay header from `ln`, the measurement that dates the release, and a recipe for any Amiga hunk file. |
| [amiga-version.md](amiga-version.md) | The Amiga version: the same port and data, an older build of the same program; what its disk, program and link do differently, and how the reconstruction rebuilds both of its programs byte for byte. |

The pages below show what the game itself produces: the tools run the shipped program in a 68000 emulator
([`sfemu.py`](../recon/tools/sfemu.py)) and call its functions by the reconstruction's names.

| Page | What it shows |
|---|---|
| [gallery.md](gallery.md) | The galaxy map; the maps and surfaces of Arth, Earth, the Crystal Planet and other planets; close-ups of landing sites with their creatures, minerals and ruins. |
| [planet-survey.md](planet-survey.md) | All 811 planets as the generator makes them ([data/planets.csv](data/planets.csv)); the 35 planets with life; the 56 planets that pass the game's colonization rating; where every story object lies. |
| [bestiary.md](bestiary.md) | The species of Arth, Heaven, Elan, Sphexi, the Uhlek Brain World and Koann 3 ([data/species.csv](data/species.csv)); what is fixed and what is rolled on each landing. |
| [encounters-and-trade.md](encounters-and-trade.md) | Where and how often aliens are met, the fleets, and the Trade Depot's prices over time. |
| [assets.md](assets.md) | Every tile of the 21 tile libraries and the font, in the palette the game draws them with, and where the code uses each. |
| [music.md](music.md) | The 14 songs, rendered to MP3 by running the game's sequencer, and where each plays. |

## Reference material

| File | What it is |
|---|---|
| [SF1Manual.pdf](SF1Manual.pdf) | The game manual (OCR). |
| [starflight-alt-manual.pdf](starflight-alt-manual.pdf) | Another edition of the manual; its wording matches the ST version's menus. |
| [sf1cluebook.pdf](sf1cluebook.pdf) | The official cluebook, with the captain's log of a complete game. |
| [text/](text) | The game's texts, dumped from its `*.BTX` files: the alien conversations, the messages found on planets, the Operations notices, the artifact descriptions. |
| [sf1data.xls](sf1data.xls) | A spreadsheet of the PC version's data tables (stars, planets, encounters, vessels, races, artifacts, elements). The ST data files agree with it almost record for record. |

## Conventions

* **Addresses.** `C:xxxx` is an offset in the resident code, `O0:xxxx` / `O1:xxxx` / `O2:xxxx` an offset in an overlay,
  `D:xxxx` an offset in the data segment (globals are reached as `D:xxxx = A4 - 0x7FFE + disp`). In the Ghidra project,
  resident code is at `0x20028 + C`; after [`ghidra_sync.py`](../recon/tools/ghidra_sync.py) the data segment is at
  `0x60000 + D` and the overlays at 0x80000, 0x90000 and 0xB0000.
* **Numbers.** Coordinates, counts and game values are decimal; addresses, offsets, masks and flags are hex.
* **Galaxy coordinates** are written x first, as the game prints them: Arth is at 125 x 100, and y grows upwards. On a
  planet the row is the latitude and the column the longitude, which wraps around.
* **Names** are the reconstruction's. Where the game has its own word for something (the manual, the menus), the name
  follows it.

## How this was made

The reconstruction is described in [recon/README.md](../recon/README.md) and [recon/RELINK.md](../recon/RELINK.md), the long
record of how each name was established in [recon/HISTORY.md](../recon/HISTORY.md). How the compiler was identified is in
[compiler.md](compiler.md). The research notes written before the reconstruction were folded into these pages and removed
on 2026-11-14; they remain in the repository's history.
