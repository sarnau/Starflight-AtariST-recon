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
#define TRUE 1
#define FALSE 0
#endif
