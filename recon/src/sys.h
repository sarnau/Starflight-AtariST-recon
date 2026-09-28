/*
 * sys.h - the runtime of the ST toolkit: memory, groups, files and paths, strings, random numbers, min / max, the GEMDOS /
 * BIOS / XBIOS traps, startup and the overlays.
 */
#ifndef SYS_H
#define SYS_H
#include "sf.h"

/* main.c */
extern VOID arena_reset(), over_set(), mainview_clip(), mainview_fill();
extern VOID *arena_alloc();
/* keyget.c */
extern VOID Bell();
/* ctype.c */
extern WORD isalpha(), isdigit(), tolower(), toupper();
/* doprnt.c */
extern VOID doprnt();
/* fileio.c */
extern VOID addext(), appendsep();
/* fileproc.c */
extern VOID fileproc();
/* gemdos.c */
extern VOID Pterm();
extern VOID *alloc();
extern WORD Fopen(), Fread(), Fwrite();
extern LONG Fseek();
/* grpkill.c */
extern VOID grpdel();
/* main.c */
extern WORD main();
/* mem.c */
extern BYTE grpresrv(), group_add_to_group_memory(), grpskip(), grpappf();
extern VOID grpfree(), grpdrop();
extern VOID *group_get_ptr();
/* memlib.c */
extern WORD atoi(), memchr();
extern VOID memmove_src2dest(), memset();
/* minmax.c */
extern WORD abs(), max(), min();
/* sysinit.c */
extern VOID bonk(), clrscrn(), txtfgbg();
extern WORD rand();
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
/* sysinit.c */
extern VOID systerm();
/* (assembly) */
extern LONG _lmul(), bios(), gemdos(), xbios();
extern VOID a4enter(), a4leave();

/* variables (moved here from the declarations repeated in the C sources) */
/* mem.c */
extern BYTE *grpaddr[17];
extern BYTE grpslot[16];

#endif
