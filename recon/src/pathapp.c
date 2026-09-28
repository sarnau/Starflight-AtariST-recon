/*
 * pathapp.c - append a name to a directory buffer (MicroMagic ST toolkit; related to Omega's appendsep in fileio.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A23C..0x1A2B0.
 *
 *   C:1A23C  fs_replace_filename    fs_replace_filename(dir, name): add a backslash to dir unless it is empty or already ends in '/' or
 *                       '\\', then strcpy(name) after it                                   (Ghidra: file_path_append)
 *   C:1A29C  fs_internal_replace_filename   fs_replace_filename(dir, name) again, through a bsr.b [dead: no caller]        (file_path_append2)
 *
 * Names are coined.  The bsr.b to fs_replace_filename puts both in one module.
 */
#include "sf.h"
#include "sys.h"

VOID fs_replace_filename(dir, name)
register char *dir;
register char *name;
{
	char *p;

	p = dir + strlen(dir);
	if (p > dir && p[-1] != '/' && p[-1] != '\\')
		*p++ = '\\';
	strcpy(p, name);
}

VOID fs_internal_replace_filename(dir, name)
char *dir;
char *name;
{
	fs_replace_filename(dir, name);
}
