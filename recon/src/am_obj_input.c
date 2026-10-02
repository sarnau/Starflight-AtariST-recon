/*
 * am_obj_input.c - one object of the Amiga starflt.ago: hunk 0, C:0x10B4A..0x117B0 (the Amiga build only).
 *
 * The Amiga compiled am_input.c and keyget.c's first part (scalrel) as one source file: scalrel's call of scalexy is
 * pc-relative, which the linker keeps only inside one object (am_obj_dos.c says more).
 */
#include "am_input.c"
#undef AMIGA_PART
#define AMIGA_PART 1
#include "keyget.c"
