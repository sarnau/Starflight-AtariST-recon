/*
 * loop.c - c/loop.ago, the program the Amiga's startup-sequence runs after starflt.ago: it clears its console window,
 * asks for a reboot and loops (loop.ago's hunks 5..7; build.py).
 *
 * The Amiga's counterpart of LOADAGO.PRG's last words on the ST.  The toolkit linked with it (sysio.c) calls keyget for
 * its console input; loop.ago has no keyboard and defines it empty.
 */
main()
{
	long run;

	printf("\033[t\033[u\033[0;0H\033[J\nPlease re-boot your system.\n");
	run = 1;
	while (run)
		run |= 1;
}

keyget()
{
}
