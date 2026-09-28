/*
 * gfx.h - the graphics of the ST toolkit: screens, drawing, blits, tiles, the mouse, palette and fonts.
 */
#ifndef GFX_H
#define GFX_H
#include "sf.h"

/* drwaddr.c */
extern WORD *drwaddr();
extern BYTE *drwbyte();
/* drwline.c */
extern VOID clprec(), drwline();
/* drwmove.c */
extern VOID drwmove();
/* fillrec.c */
extern VOID fillrec();
/* gfx_edge.c */
extern VOID gfx_edge_trace();
/* gfx_ella.c */
extern VOID gfx_ellipse_v();
/* gfx_ellb.c */
extern VOID gfx_ellipse_v2();
/* gfx_fill.c */
extern WORD gfx_fill_scanlines();
/* mouclik.c */
extern BYTE mouclik();
extern VOID moupos();
/* moudraw.c */
extern VOID moudraw();
/* mouhide.c */
extern VOID mouhide();
/* mouplot.c */
extern VOID mourest();
/* mourimg.c */
extern VOID mourimg();
/* mouschk.c */
extern WORD mouschk();
/* mouse.c */
extern BYTE mouflag();
extern VOID moudef();
/* mouvbl.c */
extern WORD mouscrx(), mouscry();
/* msinput.c */
extern WORD getmous(), kbget();
extern BYTE msclick(), kbstat();
/* numplan.c */
extern WORD numplan();
extern VOID setplan();
/* scalrel.c */
extern VOID scalrel();
/* scrback.c */
extern BYTE scrback();
/* scrcopy.c */
extern VOID scrcopy();
/* scrdiss.c */
extern VOID scrdiss(), setshow();
/* scrflip.c */
extern VOID scrfcpy(), scrflip();
/* scrlrec.c */
extern VOID scrlrec();
/* scrrect.c */
extern VOID scrfull();
/* scrsave.c */
extern VOID savrect(), resrect();
/* scrsize.c */
extern WORD scrhigh();
/* scrwide.c */
extern WORD scrwide(), pixshft();
/* setclip.c */
extern WORD setvbl();
extern VOID setclip();
/* setpal.c */
extern VOID setpal();
/* tblit.c */
extern BYTE Tblit();
/* tdraw.c */
extern VOID Tdraw();
/* tlib.c */
extern BYTE *Tlocate();
extern VOID Tnoclip();
/* tload.c */
extern VOID TLoad();
/* tmouse.c */
extern VOID Tmouse(), TPallette();
/* trect.c */
extern VOID Trect();
/* tsave.c */
extern VOID Tfree();
/* uiutil.c */
extern VOID tickbeep(), screen_title(), palette_reset(), abort_enable();
extern WORD check_abort();
/* unscale.c */
extern VOID unscale();

/* variables (moved here from the declarations repeated in the C sources) */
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
extern struct tlbh tlbhdr[8];
extern LONG toffset[8][97];
/* tlib.c */
extern WORD tcurgrp;
/* uninitialised (bssmaster) */
extern WORD clipbot;		/* D:C374 */
extern WORD cliplft;		/* D:C376 */
extern WORD cliprgt;		/* D:C378 */
extern WORD cliptop;		/* D:C372 */
extern WORD curplan;
extern BYTE *drawadr;
extern BYTE fontdat[];
extern BYTE fontext;
extern BYTE gmclick;
extern WORD gmdrawn;
extern WORD gmhide;
extern BYTE gmimage[256];
extern BYTE gmldbl;
extern BYTE gmldown;
extern WORD gmldx;
extern WORD gmldy;
extern BYTE gmleft;
extern WORD gmlpx;
extern WORD gmlpy;
extern WORD gmlrx;
extern WORD gmlry;
extern BYTE gmouok;
extern BYTE gmouse[516];
extern WORD gmousex;
extern WORD gmousey;
extern BYTE gmrdbl;
extern BYTE gmrdown;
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
extern LONG *kbdvbas;
extern UWORD linewds;
extern LONG mvfunc;
extern WORD mvsaved;
extern WORD mvslot;
extern UWORD nplanes;
extern LONG oldmvec;
extern BYTE *scralt;
extern BYTE *scrdraw;
extern BYTE scrgem;
extern WORD scrpal[];
extern WORD scrrez;
extern BYTE scrshow;

#endif
