/*
 * sys.h - the runtime of the ST toolkit: memory, groups, files and paths, strings, random numbers, min / max, the GEMDOS /
 * BIOS / XBIOS traps, startup and the overlays.
 */
#ifndef SYS_H
#define SYS_H
#include "sf.h"

#define PATH_LEN	79		/* a file name buffer (the toolkit's, as in Omega) */
#define DPATH_LEN	41		/* fileproc's: the drive "X:" and the name */

/* functions (moved here from the declarations repeated in the C sources) */
/* ctype.c */
#ifdef AMIGA
extern BYTE isdigit();			/* the Amiga's classes return a BYTE; its callers know it of isdigit only */
#ifndef CTYPE_C
extern WORD isalpha();
#endif
extern WORD tolower(), toupper();
#else
extern WORD isalpha(), isdigit(), tolower(), toupper();
#endif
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
#ifdef AMIGA
extern WORD Fsize();		/* the Amiga's returns a WORD */
#else
extern LONG Fsize();
#endif
/* fileproc.c */
extern VOID fileproc();
/* fileproc(disk, name, mode, proc): mode (the names of Omega's fileact.h) */
#define FA_READ		0		/* Fopen to read */
#define FA_RECREATE	1		/* Fopen to write (the file must exist), close, Fcreate it afresh */
#define FA_UPDATE	2		/* Fopen to read and write */
#define FA_DELETE	3		/* Fopen to read; after proc, Fdelete the file */
#define FA_CREATE	4		/* Fcreate (no Fopen) */
/* gemdos.c */
#ifdef AMIGA
#define Pterm	exit			/* the Amiga's programs leave through Aztec's exit() */
#endif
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
#ifdef AMIGA
#define memmove_src2dest	movmem		/* the Amiga's is the assembly movmem (the same argument order) */
#endif
extern VOID memmove_src2dest(), memset();
/* minmax.c */
extern WORD abs(), max(), min();
/* ovlmgr.a68 */
#ifdef AMIGA
#define ovunload	freeseg		/* the Amiga unloads an overlay through Aztec's freeseg() */
#endif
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
#ifdef AMIGA
extern VOID movmem();		/* Aztec's c.lib (Amiga): movmem(src, dst, n) */
extern LONG AvailMem();		/* exec.library (Aztec's stubs) */
extern BYTE *AllocMem();
extern VOID FreeMem();
#ifndef EXEC_MEMORY_H			/* the hardware files have <exec/memory.h> */
#define MEMF_CHIP	2L
#define MEMF_LARGEST	0x20000L
#endif
extern VOID ovfclose(), ovfopen();	/* the Amiga's (assembly, before Aztec's segload): the program file's handle at C:0008 */
#endif
/* strspan.c */
#ifdef AMIGA
extern BYTE prefixmatch();		/* the Amiga's (its toolkit, not strspan.c) */
#else
extern WORD prefixmatch();
#endif
/* sysinit.c */
extern VOID bonk(), clrscrn(), txtfgbg(), systerm(), sysinit();
extern WORD rand();
/* (assembly) */
extern LONG _lmul(), bios(), gemdos(), xbios();
/* The TOS bindings of Atari's OSBIND.H (Alcyon C), with WORD for int.  Left out: Physbase, Logbase and Kbdvbase (below, as
 * pointers), and the ones this program defines as functions (Random, keyget.c; Fopen, Fcreate, Fread, Fwrite, Fclose, Fdelete,
 * Fseek, Frename, Pterm, gemdos.c), which call the trap with these numbers.  OSBIND.H casts Getrez, Cconis, Dgetdrv, Tgetdate,
 * Tgettime and Sversion to int; the game uses the LONG result (fsdrive.c: and.l / add.l), so the casts are left out. */
#define G_PTERM		0x4c
#define G_FCREATE	0x3c
#define G_FOPEN		0x3d
#define G_FCLOSE	0x3e
#define G_FREAD		0x3f
#define G_FWRITE	0x40
#define G_FDELETE	0x41
#define G_FSEEK		0x42
#define G_FRENAME	0x56
#define X_PHYSBASE	2
#define X_LOGBASE	3
#define X_RANDOM	17
#define X_CURSCONF	21		/* scrinit.c calls it with one argument, so not through Cursconf(a, b) */
#define X_KBDVBASE	34
/*	BIOS	(trap13)	*/
#define	Bconstat(a)	bios(1,a)
#define	Bconin(a)	bios(2,a)
#define	Bconout(a,b)	bios(3,a,b)
#define	Rwabs(a,b,c,d,e)	bios(4,a,b,c,d,e)
#define	Setexc(a,b)	bios(5,a,b)
#define Getbpb(dev)	bios(7,dev)		/* not in original */
#define	Bcostat(a)	bios(8,a)
#define	Mediach(a)	bios(9,a)
#define	Drvmap()	bios(10)
#define	Kbshift(a)	bios(11,a)		/* was Getshift() */
/*	XBIOS	(trap14)	*/
#define	Initmous(a,b,c)	xbios(0,a,b,c)
#define	Getrez()	xbios(4)
#define	Setscreen(a,b,c)	xbios(5,a,b,c)
#define	Setpallete(a)	xbios(6,a)
#define Setpalette(a)	xbios(6,a)	/* correct spelling */
#define Setcolor(a,b)	xbios(7,a,b)
#define	Floprd(a,b,c,d,e,f,g)	xbios(8,a,b,c,d,e,f,g)
#define	Flopwr(a,b,c,d,e,f,g)	xbios(9,a,b,c,d,e,f,g)
#define	Flopfmt(a,b,c,d,e,f,g,h,i)	xbios(10,a,b,c,d,e,f,g,h,i)
#define	Midiws(a,b)	xbios(12,a,b)
#define	Mfpint(a,b)	xbios(13,a,b)
#define	Iorec(a)	xbios(14,a)
#define	Rsconf(a,b,c,d,e,f)	xbios(15,a,b,c,d,e,f)
#define	Keytbl(a,b,c)	xbios(16,a,b,c)
#define	Protobt(a,b,c,d)	xbios(18,a,b,c,d)
#define	Flopver(a,b,c,d,e,f,g)	xbios(19,a,b,c,d,e,f,g)
#define	Cursconf(a,b)	xbios(21,a,b)
#define	Settime(a)	xbios(22,a)
#define	Gettime()	xbios(23)
#define	Bioskeys()	xbios(24)
#define	Ikbdws(a,b)	xbios(25,a,b)
#define	Jdisint(a)	xbios(26,a)
#define	Jenabint(a)	xbios(27,a)
#define	Giaccess(a,b)	xbios(28,a,b)
#define	Offgibit(a)	xbios(29,a)
#define	Ongibit(a)	xbios(30,a)
#define	Xbtimer(a,b,c,d)	xbios(31,a,b,c,d)
#define	Dosound(a)	xbios(32,a)
#define	Setprt(a)	xbios(33,a)
#define	Kbrate(a,b)	xbios(35,a,b)
#define Prtblk()	xbios(0x24)
#define Vsync()		xbios(0x25)
#define Supexec(fn)	xbios(0x26,fn)	/* not in original */
#define Puntaes()	xbios(0x27)	/* not in original */
/*	GEMDOS	(trap1)		*/
#define	Pterm0()	gemdos(0x0)
#define	Cconin()	gemdos(0x1)
#define	Cconout(a)	gemdos(0x2,a)
#define	Cauxin()	gemdos(0x3)
#define	Cauxout(a)	gemdos(0x4,a)
#define	Cprnout(a)	gemdos(0x5,a)
#define	Crawio(a)	gemdos(0x6,a)
#define	Crawcin()	gemdos(0x7)
#define	Cnecin()	gemdos(0x8)
#define	Cconws(a)	gemdos(0x9,a)
#define	Cconrs(a)	gemdos(0x0a,a)
#define	Cconis()	gemdos(0x0b)
#define	Dsetdrv(a)	gemdos(0x0e,a)
#define	Cconos()	gemdos(0x10)
#define	Cprnos()	gemdos(0x11)
#define	Cauxis()	gemdos(0x12)
#define	Cauxos()	gemdos(0x13)
#define	Dgetdrv()	gemdos(0x19)
#define	Fsetdta(a)	gemdos(0x1a,a)
#define	Super(a)	gemdos(0x20,a)		/* NOTE:This name may change */
#define	Tgetdate()	gemdos(0x2a)
#define	Tsetdate(a)	gemdos(0x2b,a)
#define	Tgettime()	gemdos(0x2c)
#define	Tsettime(a)	gemdos(0x2d,a)
#define	Fgetdta()	gemdos(0x2f)
#define	Sversion()	gemdos(0x30)
#define	Ptermres(a,b)	gemdos(0x31,a,b)
#define	Dfree(a,b)	gemdos(0x36,a,b)
#define	Dcreate(a)	gemdos(0x39,a)
#define	Ddelete(a)	gemdos(0x3a,a)
#define	Dsetpath(a)	gemdos(0x3b,a)
#define	Fattrib(a,b,c)	gemdos(0x43,a,b,c)
#define	Fdup(a)		gemdos(0x45,a)
#define	Fforce(a,b)	gemdos(0x46,a,b)
#define	Dgetpath(a,b)	gemdos(0x47,a,b)
#define	Malloc(a)	gemdos(0x48,a)
#define	Mfree(a)	gemdos(0x49,a)
#define	Mshrink(a,b)	gemdos(0x4a,0,a,b)	/* NOTE:Null parameter added */
#define	Pexec(a,b,c,d)	gemdos(0x4b,a,b,c,d)
#define	Fsfirst(a,b)	gemdos(0x4e,a,b)
#define	Fsnext()	gemdos(0x4f)
#define	Fdatime(a,b,c)	gemdos(0x57,a,b,c)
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
#define NGROUPS		PLAT(16, 30)	/* the loaded file groups (Omega's NGROUPS; the Amiga keeps 30) */
#define GRPNAME_LEN	14		/* grpname[]: a group's file name and its NUL */
extern BYTE *grpaddr[NGROUPS + 1];
extern BYTE grpslot[NGROUPS];
/* startup.c */
extern BYTE *allocTop;
/* uninitialised (globals.c) */
extern WORD _ungotc;
extern WORD nflops;
extern BYTE *glbdest;			/* D:96FE  destination buffer of glb_load */
extern WORD glbpart;			/* D:9702  part number wanted */
extern WORD glbsize;			/* D:9704  size of that part; the bss run ends right before dlgbtn.c's dlgitems
					   (D:9706) */
extern WORD wrslot;
extern BYTE *arenaptr;		/* D:915C */
extern BYTE *grpend;
extern BYTE *ovbuf;		/* D:9160 the overlay buffer */
extern LONG rseed2;
extern BYTE *_sbufp;

/* the group table (mem.c, grpkill.c) and the random seed (sysinit.c, rand2.c) */
extern BYTE grpname[NGROUPS][GRPNAME_LEN];	/* D:95F6 */
extern BYTE grplru[NGROUPS];		/* D:96E6 */
extern WORD grpnum;			/* D:96F6 */
extern LONG rseed;			/* D:C380 */

#endif
