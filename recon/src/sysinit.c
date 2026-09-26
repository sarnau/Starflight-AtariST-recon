/*
 * sysinit.c - start-up and shutdown of the ST toolkit subsystems.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11582..0x115E6 (100 bytes, two functions).  In Omega these two live at the end of
 * savechg.c (with the selector helpers); Starflight's toolkit has no selector, so the module is just the pair.
 *
 *   C:11582  sysinit  start every subsystem              (Ghidra: init_sysinit)
 *   C:115C6  systerm  shut them down in reverse order    (Ghidra: init_systerm)
 *
 * sysinit(argc, argv): vidinit(argc,argv) [C:18BE8], sndinit(argc,argv) [C:12642], mouinit(argc,argv) [C:17F0E],
 * timinit, kbd_init, rndinit, txtcolr(-1).  Both sndinit and mouinit take the same (argc, argv) pair as vidinit.
 */
#include "sf.h"

VOID vidinit(), sndinit(), mouinit(), timinit(), kbd_init(), rndinit(), txtcolr();
VOID kbd_term(), rndterm(), timterm(), mouexit(), sndterm(), scrquit();

VOID sysinit(argc, argv)
WORD argc;
BYTE **argv;
{
	vidinit(argc, argv);
	sndinit(argc, argv);
	mouinit(argc, argv);
	timinit();
	kbd_init();
	rndinit();
	txtcolr(-1);
}

VOID systerm()
{
	kbd_term();
	rndterm();
	timterm();
	mouexit();
	sndterm();
	scrquit();
}
