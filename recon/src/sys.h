/*
 * sys.h - the runtime of the ST toolkit: memory, groups, files and paths, strings, random numbers, min / max, the GEMDOS /
 * BIOS / XBIOS traps, startup and the overlays.
 */
#ifndef SYS_H
#define SYS_H
#include "sf.h"

/* functions (moved here from the declarations repeated in the C sources) */
/* ctype.c */
extern WORD isalpha(), isdigit(), tolower(), toupper();
#ifndef CTYPE_C
extern WORD stricmp();		/* defined BYTE (ctype.c); its callers use it as a WORD */
extern VOID strupper(), strlower();
#endif
/* doprnt.c */
extern VOID doprnt();
/* drvavail.c */
extern WORD drive_is_available();
/* fileio.c */
extern VOID addext(), appendsep();
/* fopensearch(name, mode, type, resolved): type = where to look after the name as given ("A:" and ...) */
#define FSRCH_ETC	1		/* ... A:\etc */
#define FSRCH_BIN	2		/* ... A:\bin (any other type: A: only) */
extern LONG Fsize();
/* fileproc.c */
extern VOID fileproc();
/* fileproc(disk, name, mode, proc): mode (the names of Omega's fileact.h) */
#define FA_READ		0		/* Fopen to read */
#define FA_RECREATE	1		/* Fopen to write (the file must exist), close, Fcreate it afresh */
#define FA_UPDATE	2		/* Fopen to read and write */
#define FA_DELETE	3		/* Fopen to read; after proc, Fdelete the file */
#define FA_CREATE	4		/* Fcreate (no Fopen) */
/* gemdos.c */
extern VOID Pterm();
extern VOID *alloc();
extern WORD Fopen(), Fread(), Fwrite(), Fcreate(), Fclose(), Fdelete();
extern LONG Fseek();
/* grpkill.c */
extern VOID grpdel(), lmove();
extern BYTE grppurg();
/* init.a68 */
extern VOID ldr_return();
/* keyget.c */
extern VOID Bell();
/* main.c */
extern VOID arena_reset(), over_set(), mainview_clip(), mainview_fill();
/* over_set(cause): the GAME OVER cause menu_options shows (main.c gameover) */
#define OVER_FLARE		1	/* "SHIP INCINERATED IN FLARE" */
#define OVER_CREW_COMBAT	2	/* "CREW DIED IN COMBAT" */
#define OVER_CREW_PLANET	3	/* "CREW DIED ON PLANETSIDE" */
#define OVER_HULL_MELTED	4	/* "HULL MELTED" */
#define OVER_SHIP_DESTROYED	5	/* "SHIP DESTROYED IN COMBAT" */
#define OVER_FUEL		6	/* "OUT OF FUEL" */
#define OVER_CRUSHED		7	/* "SHIP CRUSHED BY HIGH GRAVITY" */
#define OVER_FUEL_UNUSED	8	/* "OUT OF FUEL" again; nothing sets it */
extern VOID *arena_alloc();
extern WORD main();
/* mem.c */
extern BYTE grpresrv(), group_add_to_group_memory(), grpskip(), grpappf();
extern VOID grpfree(), grpdrop(), grpload(), group_decr_slot_count(), grpsetup(), grpclear();
extern VOID *group_get_ptr(), *lalloc();
/* memlib.c */
extern WORD atoi(), memchr();
extern VOID memmove_src2dest(), memset();
/* minmax.c */
extern WORD abs(), max(), min();
/* ovlmgr.a68 */
extern VOID ovunload();
/* path.c */
extern VOID getfilename();
/* rand2.c */
extern VOID rand2seed();
extern WORD rand2();
/* stdio.c */
extern WORD sprintf();
extern VOID putchar();
/* string.c */
extern VOID strcat(), strcpy();
extern WORD strlen();
extern BYTE *strchr();
/* strspan.c */
extern WORD prefixmatch();
/* sysinit.c */
extern VOID bonk(), clrscrn(), txtfgbg(), systerm(), sysinit();
extern WORD rand();
/* (assembly) */
extern LONG _lmul(), bios(), gemdos(), xbios();
/* the TOS system call numbers (gemdos(), bios(), xbios() take them first) */
#define G_CCONIN	0x01
#define G_CCONOUT	0x02
#define G_CRAWIO	0x06
#define G_CCONRS	0x0a
#define G_DSETDRV	0x0e
#define G_DGETDRV	0x19
#define G_DSETPATH	0x3b
#define G_FCREATE	0x3c
#define G_FOPEN		0x3d
#define G_FCLOSE	0x3e
#define G_FREAD		0x3f
#define G_FWRITE	0x40
#define G_FDELETE	0x41
#define G_FSEEK		0x42
#define G_DGETPATH	0x47
#define G_PTERM		0x4c
#define G_FRENAME	0x56
#define B_BCONSTAT	0x01
#define B_BCONIN	0x02
#define B_DRVMAP	0x0a
#define B_KBSHIFT	0x0b
#define X_PHYSBASE	0x02
#define X_LOGBASE	0x03
#define X_GETREZ	0x04
#define X_SETSCREEN	0x05
#define X_SETPALETTE	0x06
#define X_SETCOLOR	0x07
#define X_RANDOM	0x11
#define X_CURSCONF	0x15
#define X_GIACCESS	0x1c
#define X_XBTIMER	0x1f
#define X_KBDVBASE	0x22
#define X_VSYNC		0x25
#define X_SUPEXEC	0x26
/* the xbios calls that return an address: xbios called as a function returning that pointer (a cast of the LONG
 * result would be a ptr/int conversion) */
#define Physbase()	((*(BYTE *(*)()) xbios)(X_PHYSBASE))			/* the physical screen */
#define Logbase()	((*(BYTE *(*)()) xbios)(X_LOGBASE))			/* the logical screen */
#define Kbdvbase()	((*(VOID (**(*)())()) xbios)(X_KBDVBASE))	/* the keyboard / MIDI vector table */
extern VOID a4enter(), a4leave();

/* variables (moved here from the declarations repeated in the C sources) */
/* fileio.c */
extern BYTE fs_sep;
/* init.a68 */
extern BYTE *ldr_freemem;
/* mem.c */
extern BYTE *grpaddr[17];
extern BYTE grpslot[16];
/* startup.c */
extern BYTE *allocTop;
/* uninitialised (globals.c) */
extern WORD _ungotc;
extern WORD nflops;
extern BYTE *glbdest;			/* D:96FE  destination buffer of glb_load */
extern WORD glbpart;			/* D:9702  part number wanted */
extern WORD glbsize;			/* D:9704  size of that part; the bss run ends right before dlgbtn.c's dlgitems (D:9706) */
extern WORD wrslot;
extern BYTE *arenaptr;		/* D:915C */
extern BYTE *grpend;
extern BYTE *ovbuf;		/* D:9160 the overlay buffer */
extern LONG rseed2;
extern BYTE *_sbufp;

/* the group table (mem.c, grpkill.c) and the random seed (sysinit.c, rand2.c) */
extern BYTE grpname[16][14];		/* D:95F6 */
extern BYTE grplru[16];			/* D:96E6 */
extern WORD grpnum;			/* D:96F6 */
extern LONG rseed;			/* D:C380 */

#endif
