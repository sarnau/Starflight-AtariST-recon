/*
 * ldfont.c - loading the 8x16 text font (MicroMagic ST toolkit; Omega's ldfont.c loads OMEGA.FON).
 *
 * Original: STARFLT.AGO hunk 0, C:0x18CDA..0x18D60.
 *
 *   C:18CDA  rdfont   fileproc callback: read 0x600 bytes (96 glyphs of 16), then optionally
 *                     the 0x200-byte extension (32 more glyphs) and set fontext
 *   C:18D1E  ldfont   build "<name>.FON" and hand it to fileproc; main loads "A;starflt"
 *
 * fontdat/fontext belong to the graphics data (initialised font, defined elsewhere).
 */
#include "sf.h"
#include "sys.h"
#include "gfx.h"

BYTE rdfont(fhandle)
WORD fhandle;
{
	if (Fread(fhandle, fontdat, FONT_GLYPHS * GLYPH_BYTES) != FONT_GLYPHS * GLYPH_BYTES)
		return (0);
	if (Fread(fhandle, &fontdat[FONT_GLYPHS * GLYPH_BYTES], FONT_EXT_GLYPHS * GLYPH_BYTES) == FONT_EXT_GLYPHS * GLYPH_BYTES)
		fontext = (BYTE) -1;
	return ((BYTE) -1);
}

VOID ldfont(disk, filename)
BYTE disk;
BYTE *filename;
{
	BYTE path[PATH_LEN];

	strcpy(path, filename);
#ifdef AMIGA
	fontext = 0;
#endif
	addext(path, "FON", (BYTE) -1);
	fileproc(disk, path, FA_READ, rdfont);
}
