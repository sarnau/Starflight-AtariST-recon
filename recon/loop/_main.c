/*
 * _main.c - c/loop.ago's _main (hunks 2..4; build.py): Lattice C 3.03's examples/_main.c, compiled as its TINY form and
 * cut down further: the command line is split at blanks (no quotes), no standard files are opened, and main returns
 * to _exit.  The window name and the process and handle variables stay, unused.
 */
#include "exec/types.h"
#include "lattice/stdio.h"
#include "lattice/ctype.h"
#include "lattice/ios1.h"

#include "workbench/startup.h"
#include "libraries/dos.h"
#include "libraries/dosextens.h"

#define MAXARG 32              /* maximum command line arguments */

int argc;			/* arg count */
char *argv[MAXARG];		/* arg pointers */

#define MAXWINDOW 40
static char window[MAXWINDOW] = "con:10/10/320/80/";
static struct Process *process, *FindTask();
static struct FileHandle *handle;

_main(line)
char *line;
{
char c;
int x;

	argc = 0;
	while (argc < MAXARG)  {
		while (isspace(*line))
			line++;
		if (*line == '\0')
			break;
		argv[argc++] = line;
		while ((*line != '\0') && (!isspace(*line)))
		   line++;
		c = *line;
		*line++ = '\0';
		if (c == '\0')
			break;
	}
	main(argc,argv);
	_exit(0);
}
