/*
 * pathapp.c - append a name to a directory buffer (MicroMagic ST toolkit; related to Omega's appendsep in fileio.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A23C..0x1A2B0.
 *
 *   C:1A23C  pathapp    pathapp(dir, name): add a backslash to dir unless it is empty or already ends in '/' or
 *                       '\\', then strcpy(name) after it                                   (Ghidra: file_path_append)
 *   C:1A29C  pathapp2   pathapp(dir, name) again, through a bsr.b [dead: no caller]        (file_path_append2)
 *
 * Names are coined.  The bsr.b to pathapp puts both in one module.
 */
#include "sf.h"

WORD strlen();
VOID strcpy();

VOID pathapp(dir, name)
register char *dir;
register char *name;
{
	char *p;

	p = dir + strlen(dir);
	if (p > dir && p[-1] != '/' && p[-1] != '\\')
		*p++ = '\\';
	strcpy(p, name);
}

VOID pathapp2(dir, name)
char *dir;
char *name;
{
	pathapp(dir, name);
}
