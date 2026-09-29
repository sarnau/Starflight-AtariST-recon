# Music: the songs of STARFLT.SLB

The Atari ST version plays 14 songs on the YM2149 sound chip. The files below are the game's own playback. The notes were
not transcribed: [`recon/tools/song_render.py`](../recon/tools/song_render.py) loads the shipped `STARFLT.AGO` into a
68000 emulator (unicorn, [`sfemu.py`](../recon/tools/sfemu.py)) and calls the sequencer by the reconstruction's names:

* `sndinit` resets the driver, and `MLoad('A', "starflt")` reads `STARFLT.SLB` through GEMDOS, as `main` does;
* `start_song(n)` fills the voice slots;
* `sndstep(now)`, the sequencer step the game runs from its idle hook, is called once per 200 Hz tick until every voice
  has ended.

The driver writes the chip only through `snd_set_register(value, 0x80 | reg)` ([snd.c](../recon/src/snd.c)). The tool
replaces that one function with a hook that records the tick, the register and the value. Everything above it runs as
shipped: `sndstep`, `sndnote`, `sndfrq`, the voice modes and the note table. A small YM2149 model in Python then turns the
recorded register writes into sound.

```bash
python3 recon/tools/song_render.py            # all songs into docs/audio/
python3 recon/tools/song_render.py --list 0   # print the title song's notes as the chip plays them
```

The run takes about 15 seconds. `--wav` keeps the WAV files, `--songs 0,5` renders only some songs, and `--kbps` sets
the MP3 bit rate (96 by default). The files are 44,100 Hz mono MP3s, 2.6 MB in all.

## The songs

Every song is rendered for one pass. The title song loops in the game. All the others play once.

| # | Listen | Constant | Where the game plays it | Voices | Tempo (bpm) | Length |
|---:|---|---|---|---:|---:|---:|
| 0 | [song-00-title.mp3](audio/song-00-title.mp3) | `SONG_TITLE` | the credits slides at start-up (`credits_slides`, [o0_intro.c](../recon/src/o0_intro.c)); loops until the Interstel warning screen stops it | 4 | 110 (108.9) | 44.07 s |
| 1 | [song-01-medal.mp3](audio/song-01-medal.mp3) | `SONG_MEDAL` | the end of the game, with the Interstel medal (`game_victory_message`, [o1_endgame.c](../recon/src/o1_endgame.c)) | 4 | 130 (128.6) | 22.41 s |
| 2 | [song-02-minstrel.mp3](audio/song-02-minstrel.mp3) | `SONG_MINSTREL` | a conversation with the Minstrels | 3 | 55 (53.6) | 9.80 s |
| 3 | [song-03-police.mp3](audio/song-03-police.mp3) | `SONG_POLICE` | a conversation with the Interstel police: a siren of rising and falling semitones | 1 | 240 (239.3) | 10.35 s |
| 4 | [song-04-nomad.mp3](audio/song-04-nomad.mp3) | `SONG_NOMAD` | a conversation with the Nomad | 2 | 120 (119.6) | 12.04 s |
| 5 | [song-05-fanfare.mp3](audio/song-05-fanfare.mp3) | `SONG_FANFARE` | a conversation with the Veloxi probe, and "you have located an optimal planet" in the planet evaluation ([o0_opseval.c](../recon/src/o0_opseval.c)) | 3 | 150 (150.0) | 10.01 s |
| 6 | [song-06-game-over.mp3](audio/song-06-game-over.mp3) | `SONG_GAME_OVER` | the Options screen after the game is lost (`menu_options`, [main.c](../recon/src/main.c)) | 3 | 70 (69.6) | 12.06 s |
| 7 | [song-07-thrynn.mp3](audio/song-07-thrynn.mp3) | `SONG_THRYNN` | a conversation with the Thrynn | 3 | 110 (108.9) | 11.02 s |
| 8 | [song-08-veloxi.mp3](audio/song-08-veloxi.mp3) | `SONG_VELOXI` | a conversation with the Veloxi | 3 | 75 (75.0) | 12.80 s |
| 9 | [song-09-mysterion.mp3](audio/song-09-mysterion.mp3) | `SONG_MYSTERIO` | a conversation with the Mysterion | 2 | 130 (128.6) | 28.36 s |
| 10 | [song-10-elowan.mp3](audio/song-10-elowan.mp3) | `SONG_ELOWAN` | a conversation with the Elowan | 3 | 60 (58.9) | 19.35 s |
| 11 | [song-11-gazurtoid.mp3](audio/song-11-gazurtoid.mp3) | `SONG_GAZURTOI` | a conversation with the Gazurtoid | 3 | 110 (108.9) | 11.02 s |
| 12 | [song-12-mechan.mp3](audio/song-12-mechan.mp3) | `SONG_MECHAN` | a conversation with the Mechans | 3 | 100 (100.0) | 9.61 s |
| 13 | [song-13-spemin.mp3](audio/song-13-spemin.mp3) | `SONG_SPEMIN` | a conversation with the Spemin | 3 | 140 (139.3) | 9.48 s |

The tempo is the song header's (beats per minute × 128); the figure in brackets is the tempo actually played, because
the rate per tick is rounded down (see below). The length is one pass from the first tick to the tick on which the last
voice ends. Each file has a quarter of a second of silence after it.

The race themes start in `bridge_load_alien_race` ([bridge.c](../recon/src/bridge.c)), when the race's portrait comes up
on the Bridge at the start of a conversation. `bridge_end_comm` calls `sndstop`, so a theme stops when the conversation
ends, even if it has not finished. The Uhlek, the Enterprize, the starport and the derelict have no theme. There is no
music in the starport, in space, in combat or on planets. The rest of the game's sound is a handful of effects (the
refusal tone `bonk`, the key click, the docking and launch sounds; [toolkit.md](toolkit.md) §8.2).

While an effect sounds, `sndclik(0)` turns the sequencer's output off. The sequencer keeps counting, but it does not
write the chip, so the notes that fall into the effect are lost, and a note that was sounding stays silent until its
voice's next note.

## How a song is played

The details are in [toolkit.md](toolkit.md) §8.3 and the file layout in [data-files.md](data-files.md) §12. In short
([sndseq.c](../recon/src/sndseq.c)):

* A song is a tempo, a start volume (127 in every song) and up to five voice streams of two-byte events: a note and a
  length code, a rest, a voice mode (`0x81`), a volume (`0x84`) or the end (`0xFF`). The events `0x82`, `0x83` and
  `0x87` are in the file but the ST sequencer skips them.
* A length code is a whole note (`0x6900` units) halved n times, optionally dotted or a tuplet, and bit 6 ties the note
  to the next one. `tempo2rate` turns the tempo into length units per 200 Hz tick, rounded down (110 bpm gives 61
  units, not 61.6, so the song plays at 108.9 bpm). Each slot keeps the remainder of every note in `frac`, so the
  rounding of the note lengths does not drift.
* `sndstep` keeps a due time per voice in 200 Hz ticks. When a voice is due, it runs the voice's mode and volume events,
  then starts the next note or rest. A note followed directly by the same note ends one tick early, so the two are
  heard separately.
* `sndnote` turns the note number into a tone period: `notefrq[note % 12]` (478 for C, down to 253 for B) shifted by
  `note / 12 - 5` octaves. Note 60 is middle C: 2,000,000 / (16 × 478) = 261.5 Hz. `sndfrq` maps the volume 0..127 to
  the YM levels 6..13 (`((vol >> 4) & 7) + 6`), so even the quietest note is not very quiet. The loud mode (4) doubles
  the volume first.
* The chip has three tone channels. Voices 0–2 play on channels A–C. Voice 3 has no channel: its notes go to the channel
  whose voice is in mode 7, and that voice's own notes are dropped. The title and medal songs have four voices and set
  voice 1 to mode 7, so their fourth voice (the bass) is heard on channel B and voice 1's notes are never heard.
* The driver sets the mixer to `$F8` (tones A–C on, the noise generator off) and uses fixed volumes only. It never
  touches the noise period, the envelope registers 0x0B–0x0D or the envelope bit of the volume registers.

## What is exact and what is approximated

**Exact: the game's own code.** The events, the note lengths, the tempo with its rounding, the `frac` carry, the gap
before a repeated note, ties, volume changes, the voice modes, the note table and its octave shifts, the volume
mapping, and the values and order of the register writes all come from the shipped program running in the emulator. The
note lengths agree with an independent count of the length codes in `STARFLT.SLB`, and the measured pitch of the
rendered files agrees with the periods (for example 32.7 Hz for the Mysterion's opening C, period 3,824).

**Timing: close.** The tool calls `sndstep` exactly once per 200 Hz tick. In the game it runs from the vertical blank
and from every keyboard poll, so an event is handled at the first call after it is due: at most one frame late (20 ms
at 50 Hz) while the game only waits for the next frame, and practically on time while it polls the keyboard. The due
times are absolute, so these delays never add up, and a song's length is the same.

**Approximated: the chip.** The YM2149 is modelled in Python, not emulated at gate level:

* Tone channels: square waves at 2,000,000 / (16 × period) Hz, a 12-bit period, period 0 played as 1. A period change
  keeps the channel's counter and output bit, as the chip does. The 17-bit noise generator and the mixer are modelled
  too, but the game never turns the noise on. Envelopes are not modelled, because the game never uses them.
* The volume levels follow the ideal logarithmic curve of 3 dB per level (level 15 = 1, level 13 = 0.5, level 0 =
  silence), not a measured table of a particular chip.
* All register writes of one tick take effect together at the tick's start. On the ST they are a few microseconds
  apart.
* Each 44,100 Hz sample is the exact mean of the square waves over its time (a box filter against aliasing). The three
  channels are added, as on the ST's mono output, and a 10 Hz high-pass takes out the DC. The low-pass filtering of the
  ST's audio output and of a monitor speaker is not modelled.
* All songs are scaled with the same gain, so their loudness relative to each other is the game's. No sample clips; the
  loudest peak is at 89 % of full scale.
* The files are MP3s at 96 kbps.
