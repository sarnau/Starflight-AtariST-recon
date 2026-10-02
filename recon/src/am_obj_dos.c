/*
 * am_obj_dos.c - one object of the Amiga starflt.ago: hunk 0, C:0x13CD2..0x153F0 (the Amiga build only).
 *
 * The Amiga compiled these files' functions as one source file, in this order: am_dos.c's file calls, stdio.c's printf,
 * ctype.c, the rest of am_dos.c, stdio.c's puts, doprnt.c, am_path.c's names, strfind.c, am_path.c's findshort,
 * stricmp.c and the rest of am_path.c.  One object, because the linker sends a call into another object through the
 * jump table when the function has an entry there (a function an overlay calls) and keeps a call inside one object
 * pc-relative: these calls are pc-relative.  sf.h's PART picks each file's part.
 */
#define CTYPE_C				/* sys.h: ctype.c's and stricmp.c's functions as they define them (BYTE) */
#define AMIGA_PART 1
#include "am_dos.c"
#include "stdio.c"
#undef AMIGA_PART
#define AMIGA_PART 0
#include "ctype.c"
#undef AMIGA_PART
#define AMIGA_PART 2
#include "am_dos.c"
#include "stdio.c"
#undef AMIGA_PART
#define AMIGA_PART 0
#include "doprnt.c"
#undef AMIGA_PART
#define AMIGA_PART 1
#include "am_path.c"
#undef AMIGA_PART
#define AMIGA_PART 0
#include "strfind.c"
#undef AMIGA_PART
#define AMIGA_PART 2
#include "am_path.c"
#undef AMIGA_PART
#define AMIGA_PART 0
#include "stricmp.c"
#undef AMIGA_PART
#define AMIGA_PART 3
#include "am_path.c"
