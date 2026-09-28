/*
 * snd.h - the sound driver.
 */
#ifndef SND_H
#define SND_H
#include "sf.h"

/* functions (moved here from the declarations repeated in the C sources) */
/* snd.c */
extern VOID snd_keyclick_off(), snd_mute_all(), sndfrq();
extern LONG rhz200(), timrd();
/* sndseq.c */
extern VOID sndstop(), sndclik(), idle_tick(), idletim(), start_song();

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
/* uninitialised (globals.c) */
extern BYTE vblidle;

/* one of the five voice slots of the song sequencer, 14 bytes (sndseq.c); when != 0: the slot is in use */
struct slot {
	LONG when;
	UBYTE *ptr;
	UWORD rate;		/* note-length units per 200 Hz tick (from the tempo) */
	UWORD frac;		/* length units short of a whole tick, carried to the next note */
	UBYTE vol;
	BYTE state;
};

extern struct slot sndslot[];		/* the five voice slots (sndseq.c) */

/* the header of the song library file, 10 bytes (sndseq.c) */
struct songhdr {
	WORD w[4];
	UBYTE nsongs;
	BYTE pad;
};

#endif
