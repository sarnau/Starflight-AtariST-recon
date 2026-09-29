/*
 * OSBIND.H - the OS bindings LOADAGO uses, in the style of the Atari Developer's Kit header.
 *
 * The three trap wrappers are the ones of crunts1.s (_gemdos/_trap, _bios/_trap13, _xbios/_trap14).  Only Supexec and
 * Pterm are called as macros; the file calls go through the small wrapper functions of loadago.c.
 */

EXTERN LONG gemdos();			/* GEMDOS, trap #1  */
EXTERN LONG bios();			/* BIOS,   trap #13 */
EXTERN LONG xbios();			/* XBIOS,  trap #14 */

/*	GEMDOS	(trap1)	*/
#define	Pterm(a)	gemdos(0x4c,a)

/*	XBIOS	(trap14)	*/
#define	Supexec(a)	xbios(38,a)
