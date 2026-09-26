/*
 * ldfont.c - loading the 8x16 text font (MicroMagic ST toolkit; Omega's ldfont.c loads OMEGA.FON).
 *
 * Original: STARFLT.AGO hunk 0, C:0x18CDA..0x18D60.
 *
 *   C:18CDA  rdfont   fileproc callback: read 0x600 bytes (96 glyphs of 16), then optionally
 *                     the 0x200-byte extension (32 more glyphs) and set fontext          (Ghidra: gfx_font_read_cb)
 *   C:18D1E  ldfont   build "<name>.FON" and hand it to fileproc; main loads "A;starflt"  (gfx_font_load)
 *
 * fontdat/fontext belong to the graphics data (initialised font, defined elsewhere).
 */
#include "sf.h"

extern char fontdat[];
extern BYTE fontext;
WORD Fread();
VOID strcpy(), addext(), fileproc();

BYTE rdfont(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, fontdat, 1536) != 1536)
		return (0);
	if (Fread(fhandle, &fontdat[1536], 512) == 512)
		fontext = (BYTE) -1;
	return ((BYTE) -1);
}

VOID ldfont(disk, filename)
BYTE disk;
char *filename;
{
	char path[79];

	strcpy(path, filename);
	addext(path, "FON", (BYTE) -1);
	fileproc(disk, path, 0, rdfont);
}
