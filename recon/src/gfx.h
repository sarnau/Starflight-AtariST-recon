/*
 * gfx.h - the graphics of the ST toolkit: screens, drawing, blits, tiles, the mouse, palette and fonts.
 */
#ifndef GFX_H
#define GFX_H
#include "sf.h"

/* headings, clockwise from north-east (dirto; the ship's heading, sysenter's edge, the combat moves and frames) */
#define HEAD_NE		1
#define HEAD_E		2
#define HEAD_SE		3
#define HEAD_S		4
#define HEAD_SW		5
#define HEAD_W		6
#define HEAD_NW		7
#define HEAD_N		8


/* the five tile-library groups (TLoad, Tdraw, Tblit, Tfill, Trect, Tmouse, TPallette, Tfree) */
#define TG_ALWAYS	0	/* ALWAYS.TLB: the pointers, buttons and panels of every screen (CREDITS.TLB during the intro) */
#define TG_SCREEN	1	/* the screen's own pictures: STARPORT.TLB in the Starport, SHIP.TLB on the Bridge and
				   the surface */
#define TG_MAP		2	/* the map symbols: STARS.TLB on the Bridge, ICONS.TLB on the surface */
#define TG_LAUNCH	3	/* LAUNCH.TLB: launching and docking */
#define TG_PICTURE	4	/* one large picture at a time: an alien race, a scanned object (SCAN, JUNK, a race), the medal */
/* the memory groups of the other resources (grpload, group_get_ptr, grpfree; btx_load, btx_text, btx_release) */
#define GRP_PHRASES	7	/* PHRSCTRL.DAT while a phrase record is built (comm_load_phrases) */
#define GRP_TEXT	8	/* the BTX text: OPTEXT, ARTTEXT, MSGTEXT, the communications officer's COMMOFF */
#define GRP_ALIEN_TEXT	9	/* the BTX text of the alien in a conversation (GRP_TEXT + 1) */
/* the screen */
#define SCREEN_BYTES	32000	/* one screen page */
#define REZ_MEDIUM	1	/* Getrez(): medium resolution */
#define REZ_HIGH	2	/* Getrez(): high resolution (monochrome) */

/* functions (moved here from the declarations repeated in the C sources) */
/* bltbcpy.c */
extern VOID bltbcpy();
/* bltbmsk.c */
extern VOID bltbmsk();
/* bltstub.c */
extern VOID bltcopy();
extern BYTE blthit();
/* drwaddr.c */
extern WORD *drwaddr();
extern BYTE *drwbyte();
extern VOID blkclr();
/* drwchar.c */
extern WORD drwchar();
/* drwline.c */
extern VOID clprec(), drwline();
/* drwmove.c */
extern VOID drwmove();
/* drwpat.c */
extern VOID drwpat();
/* gfx_edge.c */
extern VOID gfx_edge_trace();
/* gfx_ella.c */
extern VOID gfx_fill_ellipse_v();
/* gfx_ellb.c */
extern VOID gfx_draw_ellipse_v(), lib_order_pair();
/* gfx_eplot.c */
extern VOID gfx_ellipse_span2(), gfx_ellipse_plot4();
/* gfx_fill.c */
extern WORD gfx_fill_scanlines();
/* gfx_fill_scanlines' mode: which edge array is read at the index + off */
#define FS_ALIGNED	0	/* neither: left[i], right[i] */
#define FS_LEFT_OFF	(-1)	/* left[i + off], right[i] */
#define FS_RIGHT_OFF	1	/* left[i], right[i + off] (any other value) */
/* gfx_quad.c */
extern VOID gfx_fill_quad_v();
/* gfx_tri.c */
extern VOID filltri();
/* gfxasm.a68 */
extern WORD dblbits();
extern VOID moustub(), boxfill(), copylines(), dissolv(), bltshift(), unhuff(), blt_copy(), blt_mask(), toplane();
extern BYTE *unrle();
/* keyget.c */
extern VOID scalrel(), scrfull(), setclip(), unscale(), kbd_init(), kbd_term(), scrrect(), chkorig();
extern WORD setvbl();
extern LONG Random();
/* ldfont.c */
extern VOID ldfont();
/* main.c */
extern VOID tickbeep(), screen_title(), palette_reset(), abort_enable();
extern BYTE check_abort();
/* check_abort's argument: what stops the drawing when the abort check is enabled */
#define ABORT_INPUT	2		/* pending input */
#define ABORT_TV	3		/* pending input, or the terrain vehicle busy */
/* mouse.c */
extern BYTE mouclik(), mouflag();
extern VOID moupos(), moudraw(), mouhide(), mourest(), mourimg(), moudef(), mousave(), mouinit(), mouexit();
extern WORD mouschk(), mouscrx(), mouscry();
/* msinput.c */
extern WORD getmous(), kbget();
extern BYTE msclick(), kbstat(), mouchk(), joychk();
extern VOID mspos();
/* plnmask.c */
extern VOID plnmask();
/* rleplot.c */
extern VOID rleplot();
/* screen.c */
extern VOID fillrec(), setplan(), scrcopy(), scrdiss(), setshow(), scrfcpy(), scrflip(), scrlrec(), setpal(), newpal();
#ifdef AMIGA
extern VOID scrfront();		/* the Amiga's: the shown screen to the front (ScreenToFront) */
extern VOID setpen();		/* the Amiga's: the RastPort's pen and drawing mode for a colour (bit 7: XOR) */
#endif
extern WORD numplan(), scrhigh(), scrwide(), pixshft();
extern BYTE scrback();
/* screxit.c */
extern VOID scrquit();
/* scrinit.c */
extern VOID scrinit();
#if SF_MONO
extern BYTE monoout;
extern BYTE *monoscr, *monoshown;
extern BYTE monoany;
extern VOID monoset(), monoupd(), monomark(), monomarky(), monocopy();
#endif
/* scrsave.c */
extern VOID savrect(), resrect();
extern BYTE stubc();
/* tblit.c */
extern BYTE Tblit();
/* tdraw.c */
extern VOID Tdraw(), Tsplit();
extern WORD pixfrac();
/* thuffrd.c */
extern WORD Thuffrd();
extern VOID Tconvgrp();
/* tlbread.c */
extern BYTE Tlbread();
/* tlib.c */
extern BYTE *Tlocate(), *DBaddr(), *Tdim();
extern VOID Tnoclip(), DBInit(), grpinit(), grpterm(), Tclip(), Tconv();
/* tload.c */
extern VOID TLoad();
/* tmouse.c */
extern VOID Tmouse(), TPallette();
/* tplane.c */
extern VOID Tplane(), Trle();
/* trect.c */
extern VOID Trect();
/* trender.c */
extern VOID Trender();
/* tsave.c */
extern VOID Tfree(), Tdrop();
/* vidinit.c */
extern VOID vidinit();
/* wrdfill.c */
extern VOID drwfill();

/* a mouse cursor form (516 bytes): moudef copies one into gmouse; mouplot draws it (mouse.c) */
#define MC_ROWS		16		/* a cursor is 16 by 16 pixels */
struct mcursor {
	BYTE mc_hoty;		/* +0x000 the hotspot, subtracted from the pointer position */
	BYTE mc_hotx;		/* +0x001 */
	BYTE mc_w;		/* +0x002 Tmouse: 16 by 16 (the cursor code does not read them) */
	BYTE mc_h;		/* +0x003 */
	WORD mc_mask[128];	/* +0x004 the mask */
	WORD mc_image[4][32];	/* +0x104 the image; Tmouse fills it by planes of 16 rows, mouplot reads it as one run of words */
};

/* variables (moved here from the declarations repeated in the C sources) */
/* console.c */
extern WORD lastclr;		/* D:37C0 the colours drwchar's plane masks were last made for */
/* mouse.c */
extern WORD fllmask[], flrmask[];	/* D:2F5C D:2F7C the word masks right / left of a pixel (screen.c) */
/* tdraw.c */
extern WORD splitrows;
/* tlbread.c */
/* the header of one tile in a TLB tile library (the tile drawing modules) */
struct tilehdr {
	WORD th_rows;
	WORD th_y;
	WORD th_x;
	UBYTE th_width;
	UBYTE th_type;
};

/* tilehdr.th_type: the bit TT_ONEPLANE and the kind in the low nibble (TT_KIND); by Trender / Tplane / Tdrawp */
#define TT_ONEPLANE	0x80	/* the tile has one plane (else numplan() planes) */
#define TT_KIND		15	/* mask: the kind */
#define TT_PLAIN	0	/* plain planes, word blitter (byte blitter for an odd width) */
#define TT_PLAIN_B	1	/* plain planes, byte blitter */
#define TT_MASKED	2	/* a mask, then the planes, word blitter; also the bit set in both masked kinds */
#define TT_MASKED_B	3	/* a mask, then the planes, byte blitter */
#define TT_RLE		5	/* run-length compressed rows (Trle) */
#define TT_PACKED	7	/* run-length packed: two-word header (Tdim), rleplot per plane */
#define TT_COMPOSITE	8	/* composite: th_y high byte = record count, low byte = row hotspot; records {UBYTE tile;
				   UBYTE dy; WORD dx} of tiles of the same group (Tdraw8; Omega's TY_COMP) */
#define TT_COMPMASK	10	/* mask: (type & TT_COMPMASK) == TT_COMPOSITE picks kinds 8, 9 and 12 for Tdraw8 (13 is
				   tested first) */
#define TT_PALETTE	10	/* a palette: 64 bytes for setpal / newpal (TPallette); one in most libraries */
#define TT_COMPOSITE6	13	/* composite of 6-byte records {UBYTE tile; UBYTE pad; WORD dy; WORD dx} (Tdraw13; Omega's
				   TY_COMP6).  No Starflight library has a composite tile */
#define TT_TALL		14	/* a tall tile: a masked top and a plain bottom of TALL_ROWS rows, one plane each */
#define TALL_ROWS	36	/* the plain bottom of a TT_TALL tile */
#define TT_SPLIT	15	/* a split tile: a masked top and a plain bottom of splitrows rows */

/* Tblit's mode */
#define TB_COPY		0	/* copy the planes (bltcopy) */
#define TB_HIT		1	/* hit-test (blthit, a stub); any other value but TB_COPY and TB_MASKED too */
#define TB_MASKED	2	/* draw the planes through the mask (bltshift) */

/* a corner of the filled triangle / quadrangle (gfx_tri.c, gfx_quad.c) */
struct pt {
	WORD x, y;
};

/* a TLB tile library's file header, one per group (tlbread.c) */
struct tlbh {
	LONG tl_magic;
	LONG tl_len;
	WORD tl_count;
};
#define TLB_MAGIC	0x544c4252L	/* tl_magic: "TLBR" */
#define NTLBGROUPS	8		/* the groups a tile library can be loaded into (tlbhdr, toffset) */
#define TLB_MAXTILES	96		/* the tiles of a library at most (toffset has one offset more: the end) */
extern struct tlbh tlbhdr[NTLBGROUPS];
extern LONG toffset[NTLBGROUPS][TLB_MAXTILES + 1];
/* tlib.c */
extern WORD tcurgrp;
extern WORD lftmask[], rgtmask[];
extern BYTE pixmask[];
extern BYTE *dbbase;
/* uninitialised (globals.c) */
extern WORD clipbot;		/* D:C374 */
extern WORD cliplft;		/* D:C376 */
extern WORD cliprgt;		/* D:C378 */
extern WORD cliptop;		/* D:C372 */
extern WORD curplan;
extern BYTE *drawadr;
extern BYTE fontdat[];
/* the font (fontdat, drwchar.c): glyphs of GLYPH_BYTES (8 x 16 pixels), from ' ' on; FONT.DAT may add FONT_EXT_GLYPHS for
   the codes 0 .. 31 after them (fontext) */
#define GLYPH_BYTES	PLAT(16, 8)	/* the ST's font is 8x16, the Amiga's 8x8 */
#define FONT_GLYPHS	96		/* ' ' .. 0x7F */
#define FONT_EXT_GLYPHS	32
extern BYTE fontext;
extern BYTE gmclick;
extern WORD gmdrawn;
extern WORD gmhide;
extern BYTE gmimage[256];
extern BYTE gmldbl;
extern BYTE gmlup;
extern WORD gmldx;
extern WORD gmldy;
extern BYTE gmleft;
extern WORD gmlpx;
extern WORD gmlpy;
extern WORD gmlrx;
extern WORD gmlry;
extern BYTE gmouok;
extern struct mcursor gmouse;		/* D:9A4C the cursor form in use */
extern WORD gmousex;
extern WORD gmousey;
extern BYTE gmrdbl;
extern BYTE gmrup;
extern WORD gmrdx;
extern WORD gmrdy;
extern BYTE gmright;
extern WORD gmrpx;
extern WORD gmrpy;
extern WORD gmrrx;
extern WORD gmrry;
extern WORD gmsavex;
extern WORD gmsavey;
extern BYTE iscolor;
extern BYTE ismono;
extern VOID (**kbdvbas)();
#ifdef AMIGA
extern WORD linewds;			/* the Amiga's is signed */
#else
extern UWORD linewds;
#endif
extern VOID (*mvfunc)();
extern WORD mvsaved;
extern WORD mvslot;
extern UWORD nplanes;
extern VOID (*oldmvec)();
extern BYTE *scralt;
extern BYTE *scrdraw;
extern BYTE scrgem;
extern WORD scrpal[];
extern WORD scrrez;
extern BYTE scrshow;
extern WORD mask0, xorv0, mask1, xorv1, mask2, xorv2, mask3, xorv3;
extern WORD gmsvcnt;
extern UWORD gmsvofs;
extern BYTE gmbutn;
extern WORD stpal[];
extern WORD svtop, svlft, svbot, svrgt;
extern LONG dbsize;

/* the tile library's work areas (tlib.c, tmouse.c, tsave.c, thuffrd.c) */
extern WORD tsavgrp;			/* D:93A2 */
extern BYTE *tdtable;			/* D:93A4 */
extern struct mcursor tmform;		/* D:93AE the form Tmouse builds from a tile */

#endif
