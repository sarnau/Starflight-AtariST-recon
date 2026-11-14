/*
 * startup.c - the command-line splitter that calls main.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1B50E..0x1B61E.  Same module as Omega's startup.c (MicroMagic ST toolkit).  The loader's
 * startup code (C:0x1C1EA, Aztec crt0 remnant, see docs/compiler.md §3) ends by calling this.  It terminates the command line, folds
 * it to lower case, walks it into argv (double quotes, backslash escape inside them; at most 32 entries) and calls main.
 * argv[0] is "C" (the string sits after the function).  `allocTop` (D:37F6, zero) is the bump pointer of alloc() in gemdos.c.
 *
 *   C:1B50E  _main   (cmdline, len)
 *
 * Build note: verify.py's stub generator cannot cope with a module that defines `__main` (C name `_main`) and calls `main`
 * (its own dummy `_main` stub clashes, and it does not see names with two leading underscores).  The manifest row therefore
 * compiles with  -D_main=parsecmd -Dmain=umain  purely to keep the test link apart; the code bytes are the same.  For the real
 * link drop both flags.
 */
#include "sf.h"
#include "sys.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: Manx's _main (aztec36/crt_src) */


BYTE *allocTop = NULL;

VOID _main(cmdline, len)
BYTE *cmdline;
WORD len;
{
	WORD argc;
	BYTE *argv[32];
	WORD unused;	/* never used: keeps the stack frame the original allocates */

	cmdline[len] = 0;
	strlower(cmdline);
	argv[0] = "C";
	for (argc = 1; argc < 32 && *cmdline; argc++) {
		while (*cmdline == ' ' || *cmdline == '\t')
			cmdline++;
		if (*cmdline == 0)
			break;
		if (*cmdline == '"') {
			cmdline++;
			argv[argc] = cmdline;
			while (*cmdline && *cmdline != '"')
				if (*cmdline++ == '\\' && *cmdline)
					cmdline++;
		} else {
			argv[argc] = cmdline;
			while (*cmdline && *cmdline != ' ' && *cmdline != '\t')
				cmdline++;
		}
		if (*cmdline)
			*cmdline++ = 0;
	}
	main(argc, argv);
}

/* D:37FA 10 bytes */
BYTE startup_data_tail[10] = { 0, 20, 0, 0, 0, 0, 0, 0, 0, 0 };
#endif
