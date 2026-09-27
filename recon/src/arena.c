/*
 * arena.c - the bump-allocator memory arena, the GAME OVER cause word and the main view rectangle helpers.
 *
 * Original: STARFLT.AGO hunk 0, C:0x13F0..0x148C.  Ghidra names in brackets.
 *
 *   C:013F0  arena_init    arena starts at the far-memory pool address (DBaddr); the tag argument is only a label  (mem_arena_init)
 *   C:01404  arena_alloc   take n bytes, return the old pointer; the second argument (a tag string) is ignored   (mem_arena_alloc)
 *   C:01420  arena_reset   set the arena pointer (release everything above it)                                   (mem_arena_reset)
 *   C:0142E  over_set      GAME OVER cause 1..8 shown by the Options menu                                        (game_set_over_reason)
 *   C:0143C  over_get                                                                                            (game_get_over_reason)
 *   C:0144A  mainview_clip set the clip rectangle to the main view (0x1F46, 0x1F44, 0x1F82, 0x1F8C)              (gfx_clear_main_area)
 *   C:01468  mainview_fill fill the main view rectangle with a colour                                            (gfx_fill_main_area)
 */
#include "sf.h"

extern BYTE arenaflag;		/* D:5234 cleared by arena_init */
extern BYTE *arenaptr;		/* D:915C */
extern WORD gameover;		/* D:0C8E */

BYTE *DBaddr();
VOID setclip(), fillrec();

VOID arena_init(tag)
BYTE *tag;
{
	arenaflag = 0;
	arenaptr = DBaddr();
}

VOID *arena_alloc(n, tag)
WORD n;
BYTE *tag;
{
	BYTE *p;

	p = arenaptr;
	arenaptr += n;
	return p;
}

VOID arena_reset(p)
BYTE *p;
{
	arenaptr = p;
}

VOID over_set(v)
WORD v;
{
	gameover = v;
}

BYTE over_get()
{
	return gameover;
}

VOID mainview_clip()
{
	setclip(0x1f46, 0x1f44, 0x1f82, 0x1f8c);
}

VOID mainview_fill(colour)
WORD colour;
{
	fillrec(0x1f46, 0x1f44, 0x1f82, 0x1f8c, colour);
}
