/*
 * am_obj_screen.c - one object of the Amiga starflt.ago: hunk 0, C:0x117B0..0x126C8 (the Amiga build only).
 *
 * The Amiga compiled am_screen.c, ldfont.c and am_draw.c as one source file: am_draw's call of scrflip is pc-relative,
 * which the linker keeps only inside one object (am_obj_dos.c says more).
 */
#include "am_screen.c"
#include "ldfont.c"
#include "am_draw.c"
