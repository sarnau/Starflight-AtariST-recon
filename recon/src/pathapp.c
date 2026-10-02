/*
 * pathapp.c - append a name to a directory buffer (MicroMagic ST toolkit; related to Omega's appendsep in fileio.c).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1A23C..0x1A2B0.
 *
 *   C:1A23C  fs_replace_filename    fs_replace_filename(dir, name): add a backslash to dir unless it is empty or
 *                                   already ends in '/' or
 *                       '\\', then strcpy(name) after it
 *   C:1A29C  fs_internal_replace_filename   fs_replace_filename(dir, name) again, through a bsr.b [dead: no caller]
 *
 * Names are coined.  The bsr.b to fs_replace_filename puts both in one module.
 */
#include "sf.h"
#include "sys.h"

#ifdef ATARI				/* the ST's alone; the Amiga's counterpart: am_path.c */

VOID fs_replace_filename(dir, name)
register BYTE *dir;
register BYTE *name;
{
	BYTE *p;

	p = dir + strlen(dir);
	if (p > dir && p[-1] != '/' && p[-1] != '\\')
		*p++ = '\\';
	strcpy(p, name);
}

VOID fs_internal_replace_filename(dir, name)
BYTE *dir;
BYTE *name;
{
	fs_replace_filename(dir, name);
}
#endif
