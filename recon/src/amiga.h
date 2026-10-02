/*
 * amiga.h - the Amiga's hardware layer (the am_*.c files, compiled with -DAMIGA only): the system calls it makes and its
 * variables.  The system calls are Aztec 3.6a's c.lib glue (recon/amiga_lib.csv); they are declared here rather than
 * through Aztec's <functions.h>, whose `void *AllocMem()` differs from sys.h's.  Include after the Amiga's own headers
 * (<exec/types.h> first) and sf.h.
 */
#ifndef AMIGA_H
#define AMIGA_H

/* exec, devices (c.lib) */
extern struct MsgPort *CreatePort();
extern VOID DeletePort();
extern struct IOStdReq *CreateStdIO();
extern VOID DeleteStdIO();
extern LONG OpenDevice(), DoIO(), Wait();
extern VOID CloseDevice(), SendIO();
extern struct Message *GetMsg();
extern VOID int_start(), int_end();	/* intman: a4 and the registers for C code run by the system (an input handler) */
/* intuition */
extern VOID SetPointer();

/* am_input.c: the input handler (on input.device), the pointer sprite, the console's keys */
extern struct IOStdReq *inreq;		/* input.device: the handler's request */
extern struct Interrupt inint;		/* the input handler: mouhint (assembly) calls mouhandler */
extern UWORD *mouimg;			/* the pointer's sprite data (chip memory, 76 bytes) */
extern UWORD *mounone;			/* an empty sprite: the pointer hidden */
extern WORD mouxoff, mouyoff;		/* the pointer's hotspot as SetPointer offsets (minus mc_hotx / mc_hoty) */
extern WORD mouvis;			/* moudraw / mourest nesting: the pointer shows while above 0 */
extern UWORD defptr[];			/* the default pointer, 16 rows of two words */
extern struct IOStdReq *kbreq[2];	/* console.device reads, one per window */
extern BYTE kbchar[2];			/* the characters they read into (kbchar[1] for kbreq[0]) */
extern BYTE kbkey;			/* the key kbd_stat took */
extern BYTE kbhave;			/* kbkey is waiting for keyget */
extern VOID mouhint();			/* is_Code: the handler's entry from input.device (assembly) */
extern struct InputEvent *mouhandler();
extern ULONG *kpmap;			/* kbd_init's copy of the low keymap (256 bytes) */
extern BYTE kpcodes[10];		/* the raw key codes of the keypad's 0..9 */
extern UBYTE kpsave[10];		/* their characters in the system's keymap */

#define AM_WIDE		320		/* the Amiga's one screen: 320 by 200, four planes */
#define AM_HIGH		200

/* the game's two windows (one per screen page): the pointer is set in both */
extern struct Window *gamewin[2];

#endif
