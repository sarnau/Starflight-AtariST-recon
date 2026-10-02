/*
 * amiga.h - the Amiga's hardware layer (the am_*.c files, compiled with -DAMIGA only): the system calls it makes and its
 * variables.  The system calls are Aztec 3.6a's c.lib glue (recon/amiga_lib.csv); they are declared here rather than
 * through Aztec's <functions.h>, whose `void *AllocMem()` differs from sys.h's.  Include after the Amiga's own headers
 * (<exec/types.h> first) and sf.h.
 */
#ifndef AMIGA_H
#define AMIGA_H
#include <exec/interrupts.h>
#include <exec/io.h>
#include <devices/inputevent.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include <libraries/dos.h>

/* exec, devices (c.lib) */
extern struct MsgPort *CreatePort();
extern VOID DeletePort();
extern struct IOStdReq *CreateStdIO();
extern VOID DeleteStdIO();
extern LONG OpenDevice(), DoIO(), Wait();
extern VOID CloseDevice(), SendIO(), AbortIO();
extern struct Message *GetMsg();
extern VOID int_start(), int_end();	/* intman: a4 and the registers for C code run by the system (an input handler) */
extern struct Library *OpenLibrary();
extern VOID CloseLibrary();
extern struct Task *FindTask();
extern VOID AddTask(), RemTask(), SetTaskPri();
/* dos */
extern struct DosLibrary *DOSBase;
extern LONG Open(), Read(), Write(), Seek(), Output(), DeleteFile(), Examine(), ExNext();
extern BPTR Lock(), CreateDir(), ParentDir();
extern VOID Close(), UnLock();
/* graphics */
extern VOID InitBitMap(), LoadRGB4(), SetAPen(), SetBPen(), SetDrMd(), RectFill(), ScrollRaster();
/* intuition */
extern VOID SetPointer();
extern struct Window *OpenWindow();
extern struct Screen *OpenScreen();
extern VOID CloseWindow(), CloseScreen(), ShowTitle(), ClearMenuStrip(), ScreenToFront(), RethinkDisplay();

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

/* am_screen.c: the two pages are two screens, each with a window */
extern struct GfxBase *GfxBase;
extern struct IntuitionBase *IntuitionBase;
extern struct Window *gamewin[2];	/* the game's windows (one per page): the pointer is set in both */
extern struct Screen *gamescr[2];
extern PLANEPTR scrplane[2][4];		/* the planes of each page */
extern BYTE scrvis;			/* the page shown */
extern BYTE scrpage;			/* the page drawn */
extern struct Window *wbwin;		/* a backdrop window on Workbench, for its screen */
extern struct Screen *wbscr;		/* Workbench: its two planes are page 0's four */
extern struct NewWindow wbwindef, win0def, win1def;
extern struct NewScreen scr0def, scr1def;
extern UWORD gamepal[16], blackpal[16];
extern BYTE cpcheck;			/* chkorig still to run (Omega's gCopyProtCheckDone) */
extern WORD stuba();			/* scrsave.c: the disk check, compiled as return 0 */
extern VOID printf();

/* am_draw.c: characters into the planes, rectangles through the RastPort, the palette */
extern WORD chmask[4][2];		/* drwchar's and / xor mask per plane for lastclr */
extern struct RastPort *drwrp;		/* setpen's RastPort (the drawn page's) */
extern VOID palload(), palconv(), penfill();

/* am_blit.c: an image of the blitter's registers, BLTCON0 .. BLTADAT and BLTSIZE (written last) */
struct bltregs {
	UWORD con0, con1;		/* BLTCON0, BLTCON1 */
	UWORD afwm, alwm;		/* the first and last word masks */
	UWORD *cpt, *bpt, *apt, *dpt;
	WORD cmod, bmod, amod, dmod;
	UWORD cdat, bdat, adat;
	UWORD size;			/* BLTSIZE: rows << 6 | words */
};
extern struct bltregs bltr;
extern VOID bltgo(), OwnBlitter(), DisownBlitter(), WaitBlit();

/* am_joy.c: gameport.device unit 1 */
extern struct IOStdReq *joyreq;
extern struct InputEvent joyev;		/* the event GPD_READEVENT reads into */
extern BYTE joydir;			/* the stick's direction (joydirs) */
extern BYTE joyfire;			/* the fire button is down */
extern BYTE joyhit;			/* it was pressed */
extern BYTE joyopen;
extern BYTE joydirs[9], joydx[9], joydy[9];

/* am_dos.c: the GEMDOS handles */
extern LONG fhtab[8];			/* the AmigaDOS handle of each; -1 free */
extern WORD fhfree();
extern VOID conputc(), conwrite();

/* am_snd.c: audio.device's channels and the waveforms */
struct audchan {
	struct IOAudio *req;		/* the channel's request (audalloc) */
	LONG spare;
};
extern struct IOAudio *sndreq;		/* the allocating request, kept open */
extern struct audchan audio[4];
extern BYTE *wave0, *wave1, *wave2, *noise;	/* in chip memory */
extern VOID audalloc(), snd_stub1(), snd_stub2(), BeginIO();

/* am_path.c: the printer, the directory scan */
extern LONG prnfh;			/* PAR: */
extern WORD prnstat;			/* the last character written (1), not (0), none yet (-1) */
extern BPTR dirlock;			/* the directory dirfirst scans */
extern struct FileInfoBlock *fib;	/* in fibbuf, on a long-word boundary */
extern BYTE fibbuf[];			/* the FileInfoBlock of dirfirst / dirnext, on a long-word boundary in it (fib) */

/* am_timer.c, the music task */
extern struct timerequest *timreq;	/* TR_GETSYSTIME, read by timrd and rhz200 */
extern ULONG timbase;			/* the seconds at timinit */
extern VOID musstart(), musstop();
extern struct Task *mustask;		/* am_music.c: the task, its stack, its timer */
extern UBYTE *musstack;
extern struct timerequest *mustreq;
extern BYTE musrun;			/* the task is to go on */
extern BYTE musalive;			/* the task still runs */

#endif
