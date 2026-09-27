/*
 * snd.h - the sound driver.
 */
#ifndef SND_H
#define SND_H
#include "sf.h"

/* snd.c */
extern VOID snd_keyclick_off(), snd_mute_all(), sndfrq();
extern LONG rhz200(), timrd();
/* sndidle.c */
extern VOID sndstop(), sndclik(), idle_tick(), idletim();
extern BYTE sndbusy();
/* sndseq.c */
extern VOID start_song();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (bssmaster) */
extern BYTE vblidle;

#endif
