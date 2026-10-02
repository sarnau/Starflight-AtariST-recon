/*
 * am_obj_sysinit.c - one object of the Amiga starflt.ago: hunk 0, C:0x0D1EA..0x0D7F0 (the Amiga build only).
 *
 * The Amiga compiled sysinit.c and sndseq.c's first part (sndinit .. idletim) as one source file: sysinit's calls of
 * idle_tick and sndclik are pc-relative, which the linker keeps only inside one object (am_obj_dos.c says more).
 */
#include "sysinit.c"
#undef AMIGA_PART
#define AMIGA_PART 1
#include "sndseq.c"
