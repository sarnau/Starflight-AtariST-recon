/*
 * snd.h - the sound driver.
 */
#ifndef SND_H
#define SND_H
#include "sf.h"

/* the YM2149 sound chip: its registers, and the bit that makes Giaccess write one */
#define YM_TONE		0		/* 0 / 1, 2 / 3, 4 / 5: fine and coarse tone period of channel A / B / C */
#define YM_NOISE	6		/* the noise period */
#define YM_MIXER	7		/* bits 0..2 tone off, 3..5 noise off, for A / B / C (0 = on) */
#define YM_VOL		8		/* 8, 9, 10: volume of A, B, C */
#define YM_WRITE	0x80
#define YM_MIX_TONES	0xf8		/* the YM mixer: the three tones on, no noise */
#define YM_MIX_NOISE_A	0xf1		/* tone B and C, noise A */
#define YM_MIX_OFF	0xff		/* all off */

/* a song event's first byte (below SE_REST: a note), and its length code */
#define SE_REST		0x80
#define SE_VOICE	0x81		/* the voice mode (snd_set_voice_mode) */
#define SE_VOLUME	0x84
#define SE_END		0xff		/* the end of the voice's events */
#define SL_HALVINGS	7		/* a length code: how often the whole note is halved */
#define SL_DOTTED	8		/* dotted: the length * 3 / 2 */
#define SL_TUPLET	0x30		/* a tuplet: x = (code & SL_TUPLET) >> 3 (2, 4 or 6), the length * x / (x + 1) */
#define SL_TIE		0x40		/* a length code: the note is tied to the next one */
#define WHOLE_NOTE	26880		/* the length units of a whole note; a length code halves it (notelen) */

/* functions (moved here from the declarations repeated in the C sources) */
/* console.c */
extern VOID conout();
/* gfxasm.a68 */
extern VOID sndwreg();
/* snd.c */
extern VOID snd_keyclick_off(), snd_mute_all(), sndfrq(), snd_enable(), sndreset(), snd_all_off(), sndnote(),
	snd_set_voice_mode(), timinit(), timterm();
#define TICKS_SECOND	72		/* the game's second in timrd() ticks (75 Hz) */
extern LONG rhz200(), timrd(), shz200();
extern WORD tim60s();
/* sndseq.c */
extern VOID sndstop(), sndclik(), idle_tick(), idletim(), start_song(), MLoad(), play_song(), sndinit(), sndterm();

/* the songs of STARFLT.SLB (start_song, play_song) */
#define SONG_NONE	(-1)		/* cursong: none playing */
#define SONG_TITLE	0
#define SONG_MEDAL	1		/* the end of the game */
#define SONG_MINSTREL	2
#define SONG_POLICE	3
#define SONG_NOMAD	4
#define SONG_FANFARE	5		/* the probe's music, and an optimal planet found */
#define SONG_GAME_OVER	6
#define SONG_THRYNN	7
#define SONG_VELOXI	8
#define SONG_MYSTERIO	9
#define SONG_ELOWAN	10
#define SONG_GAZURTOI	11
#define SONG_MECHAN	12
#define SONG_SPEMIN	13
extern BYTE sndbusy();

/* variables (moved here from the declarations repeated in the C sources) */
/* console.c */
extern BYTE sndtab[];
/* uninitialised (globals.c) */
extern BYTE vblidle;
extern BYTE snd_on;			/* enable flag */
extern BYTE kclkflg;			/* key click flag */
#ifdef AMIGA
extern BYTE vmode[4];			/* voice modes (the Amiga's are bytes) */
#else
extern WORD vmode[4];			/* voice modes */
#endif
extern WORD noisev;			/* voice assigned to the noise generator, -1 none */
extern LONG ghz200;			/* counter at timinit */
extern ULONG snd_size;
extern BYTE *snd_data;
extern BYTE snd_period;
extern WORD cursong;
extern BYTE clickon;
extern LONG (*idleptr)();
extern BYTE *songbuf;
#define MAXSONGS	36		/* the songs of a song library at most */
extern UWORD songoff[MAXSONGS + 1];	/* the songs' offsets and the end */

/* one of the five voice slots of the song sequencer, 14 bytes (sndseq.c); when != 0: the slot is in use */
struct slot {
	LONG when;
	UBYTE *ptr;
	UWORD rate;		/* note-length units per 200 Hz tick (from the tempo) */
	UWORD frac;		/* length units short of a whole tick, carried to the next note */
	UBYTE vol;
	BYTE state;
};

#define NVOICES		5
extern struct slot sndslot[];		/* the NVOICES voice slots (sndseq.c) */

/* slot.state: what the voice is doing (sndstep) */
#define VS_GAP		0		/* the one-tick gap before a repeated note: the note is cut one tick early */
#define VS_SOUNDING	1		/* a note sounds */
#define VS_TIED		2		/* a note tied to the next one: the next note is not struck again */
#define VS_SILENT	3		/* nothing sounds (a rest, a voice mode change, the end of the voice); <
					   VS_SILENT: must be cut */

/* vmode[voice]: a voice's mode, set by the song event SE_VOICE (snd_set_voice_mode); other values have no effect */
#define VOICE_NORMAL	0		/* as it is (sndreset) */
#define VOICE_LOUD	4		/* the note volume doubled, at most 127 (sndnote) */
#define VOICE_NOISE	7		/* the voice's channel carries voice 3, the noise voice (noisev); its own notes
					   are dropped */

/* the header of the song library file, 10 bytes (sndseq.c) */
struct songhdr {
	WORD sh_unused[4];	/* the first 8 bytes of the header: not read */
	UBYTE nsongs;
	BYTE pad;
};
extern struct songhdr songhdr;		/* read from the song library file (sndseq.c) */

#endif
