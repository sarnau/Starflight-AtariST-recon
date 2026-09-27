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

#endif
