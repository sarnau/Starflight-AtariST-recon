/* sf.h - basic types of the Starflight ST reconstruction (Aztec C 3.6a, 16-bit int) */
#ifndef SF_H
#define SF_H
typedef char BYTE;
typedef int WORD;		/* 16 bits: Aztec int */
typedef long LONG;
typedef unsigned char UBYTE;
typedef unsigned int UWORD;
typedef unsigned long ULONG;
#define VOID void
#define NULL 0L		/* as Aztec's stdio.h: a pointer is 4 bytes, an int 2 */
/* a flag is true as -1 (all bits set) and false as 0, the original's convention: no TRUE / FALSE */
/* the offset of member m in struct t; the (LONG) keeps Aztec from folding the address to 0 */
#define offsetof(t, m)	((WORD) (LONG) &((t *) 0)->m)
/* the number of entries of an array */
#define NITEMS(a)	(sizeof(a) / sizeof(a[0]))
#endif
