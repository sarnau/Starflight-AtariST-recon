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
extern BYTE sndbusy();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (globals.c) */
extern BYTE vblidle;

/* one of the five voice slots of the song sequencer, 14 bytes (sndseq.c); when != 0: the slot is in use */
struct slot {
	LONG when;
	UBYTE *ptr;
	UWORD ticks;
	UWORD frac;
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
