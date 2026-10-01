/* sndfrq.h - voices, volumes and note periods of the ST sound driver (YM2149), as used by the game code */
#ifndef SNDFRQ_H
#define SNDFRQ_H
#define SV_A		0	/* tone voices A, B, C */
#define SV_B		1
#define SV_C		2
#define SV_NOISE	3
#define SND_OFF		0	/* volume: silent */
#define SND_FULL	127	/* volume: loudest */
#define NOTE_E5		PLAT(189, 301)	/* 661 Hz, near E5's 659 */
#endif
