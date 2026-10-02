/*
 * am_globals.c - every uninitialised global of the Amiga program, in its memory order (D:8BDC..CE80, the bss at the end of
 * the data hunk of the Amiga starflt.ago; the Amiga build only).
 *
 * The Amiga's counterpart of globals.c, linked first for the same reason (the linker places an uninitialised global in
 * the order its name first appears in the link).  Mostly the ST's variables in the ST's order, with the Amiga's own (the
 * input handler's, the screens', the music task's, ...) where the ST has its mouse, screen and sound variables, a few
 * groups elsewhere, and Manx's runtime variables (vars.c, wbparse.c, _exit.c) among them.  The addresses come from the
 * code: every a4-relative operand of the Amiga program paired with the same operand of a relink without this file.  Bytes
 * no operand names follow their variable as <name>_pad; on the ST some of them are variables the Amiga does not use.
 * Below this header the file is generated: `amiga.py bss --write` writes it, `amiga.py bss` (check.sh) checks it.
 */
#include <exec/types.h>
#include <exec/interrupts.h>
#include <exec/io.h>
#include <devices/inputevent.h>
#include <devices/timer.h>
#include <devices/audio.h>
#include <graphics/gfx.h>
#include <graphics/rastport.h>
#include <intuition/intuition.h>
#include <libraries/dos.h>
#include "sf.h"

#include "bridge.h"
#include "cargo.h"
#include "colours.h"
#include "comm.h"
#include "creature.h"
#include "dlgitem.h"
#include "enc.h"
#include "gfx.h"
#include "gs.h"
#include "hyper.h"
#include "planet.h"
#include "port.h"
#include "snd.h"
#include "sys.h"
#include "tv.h"
#include "txt.h"
#include "amiga.h"

WORD saveslot;		/* D:8BDC */
WORD fireA;		/* D:8BDE */
WORD fireB;		/* D:8BE0 */
WORD periodA;		/* D:8BE2 */
WORD periodB;		/* D:8BE4 */
WORD limitA;		/* D:8BE6 */
WORD limitB;		/* D:8BE8 */
WORD curstate;		/* D:8BEA */
BYTE *arenaptr;		/* D:8BEC */
BYTE *wave0;		/* D:8BF0 in chip memory */
BYTE *wave1;		/* D:8BF4 in chip memory */
BYTE *wave2;		/* D:8BF8 in chip memory */
BYTE *noise;		/* D:8BFC in chip memory */
BYTE snd_on;		/* D:8C00 */
BYTE snd_on_pad;		/* D:8C01 never referenced */
BYTE vmode[4];		/* D:8C02 voice modes (the Amiga's are bytes) */
WORD twrow;		/* D:8C06 */
WORD twcol;		/* D:8C08 */
WORD winh0;		/* D:8C0A */
WORD twmark;		/* D:8C0C */
WORD winy;		/* D:8C0E */
WORD winx;		/* D:8C10 */
WORD winh;		/* D:8C12 */
WORD winw;		/* D:8C14 */
WORD wincol;		/* D:8C16 */
WORD twclr;		/* D:8C18 */
BYTE twbuf;		/* D:8C1A */
BYTE twbuf_pad;		/* D:8C1B never referenced */
BYTE linebuf[TW_ROWS * TW_LINE];		/* D:8C1C */
WORD twlines;		/* D:8D06 */
WORD prompty;		/* D:8D08 */
WORD promptx;		/* D:8D0A */
WORD *cargo_cursor;		/* D:8D0C */
WORD *cargo_end;		/* D:8D10 */
WORD *cargo_inv[INV_GROUND + 1];		/* D:8D14 */
BYTE cargo_cur;		/* D:8D24 */
BYTE cargo_no_merge;		/* D:8D25 */
BYTE cargo_datebuf[12];		/* D:8D26 */
WORD *cargo_first[NLISTS];		/* D:8D32 */
WORD *cargo_last[NLISTS];		/* D:8D3A */
WORD *cargo_pcur[NPANES];		/* D:8D42 */
BYTE cargo_listinv[NLISTS];		/* D:8D4E */
BYTE cargo_panelist[NPANES];		/* D:8D50 */
BYTE cargo_panelist_pad;		/* D:8D53 never referenced */
WORD cargo_lastrow;		/* D:8D54 */
WORD cargo_nrows;		/* D:8D56 */
WORD cargo_ybot;		/* D:8D58 */
BYTE cargo_rowkind[NPANES];		/* D:8D5A */
BYTE cargo_rowkind_pad;		/* D:8D5D never referenced */
WORD cargo_rows;		/* D:8D5E */
WORD cargo_cols;		/* D:8D60 */
WORD cargo_top;		/* D:8D62 */
WORD cargo_bot;		/* D:8D64 */
WORD cargo_left;		/* D:8D66 */
WORD cargo_right;		/* D:8D68 */
WORD cargo_btn_y;		/* D:8D6A */
BYTE egg_prompt;		/* D:8D6C */
BYTE egg_armed;		/* D:8D6D */
struct artrec *artifact_iter;		/* D:8D6E */
WORD flare_date;		/* D:8D72 */
UBYTE *creature_zone_tab;		/* D:8D74 */
UBYTE *creature_zone_env_tab;		/* D:8D78 */
UBYTE *creature_species;		/* D:8D7C */
BYTE *box_bitmap;		/* D:8D80 */
WORD *box_index;		/* D:8D84 */
UBYTE *box_records;		/* D:8D88 */
UBYTE *box_end;		/* D:8D8C */
WORD planseed;		/* D:8D90 */
UBYTE *acregrid;		/* D:8D92 */
BYTE *palrow;		/* D:8D96 */
WORD scalea;		/* D:8D9A */
WORD scaleb;		/* D:8D9C */
LONG curtime;		/* D:8D9E */
WORD txty;		/* D:8DA2 */
WORD txtx;		/* D:8DA4 */
WORD txtclr;		/* D:8DA6 */
BYTE txtgray;		/* D:8DA8 */
BYTE txtgray_pad;		/* D:8DA9 never referenced */
LONG rseed2;		/* D:8DAA */
BYTE *songbuf;		/* D:8DAE */
struct songhdr songhdr;		/* D:8DB2 */
UWORD songoff[MAXSONGS + 1];		/* D:8DBC */
WORD tcurgrp;		/* D:8E06 */
WORD tsavgrp;		/* D:8E08 */
BYTE *tdtable;		/* D:8E0A */
struct mcursor tmform;		/* D:8E0E */
BYTE *grpaddr[NGROUPS + 1];		/* D:9012 */
BYTE grpname[NGROUPS][GRPNAME_LEN];		/* D:908E */
BYTE grpslot[NGROUPS];		/* D:9232 */
BYTE grplru[NGROUPS];		/* D:9250 */
WORD grpnum;		/* D:926E */
BYTE *grpend;		/* D:9270 */
WORD wrslot;		/* D:9274 */
WORD gmousey;		/* D:9276 */
WORD gmousex;		/* D:9278 */
WORD gmlpx;		/* D:927A */
WORD gmlpy;		/* D:927C */
WORD gmrpx;		/* D:927E */
WORD gmrpy;		/* D:9280 */
WORD gmlrx;		/* D:9282 */
WORD gmlry;		/* D:9284 */
WORD gmldx;		/* D:9286 */
WORD gmldy;		/* D:9288 */
WORD gmrrx;		/* D:928A */
WORD gmrry;		/* D:928C */
WORD gmrdx;		/* D:928E */
WORD gmrdy;		/* D:9290 */
BYTE gmclick;		/* D:9292 */
BYTE gmleft;		/* D:9293 */
BYTE gmright;		/* D:9294 */
BYTE gmlup;		/* D:9295 */
BYTE gmrup;		/* D:9296 */
BYTE gmldbl;		/* D:9297 */
BYTE gmrdbl;		/* D:9298 */
BYTE gmrdbl_pad;		/* D:9299 never referenced */
UWORD *mouimg;		/* D:929A the pointer's sprite data (chip memory, 76 bytes) */
UWORD *mounone;		/* D:929E an empty sprite: the pointer hidden */
WORD mouxoff;		/* D:92A2 the pointer's hotspot as SetPointer offsets (minus mc_hotx / mc_hoty) */
WORD mouyoff;		/* D:92A4 the pointer's hotspot as SetPointer offsets (minus mc_hotx / mc_hoty) */
BYTE mouyoff_pad[10];		/* D:92A6 never referenced */
struct IOStdReq *inreq;		/* D:92B0 input.device: the handler's request */
struct Interrupt inint;		/* D:92B4 the input handler: mouhint (assembly) calls mouhandler */
struct IOStdReq *kbreq[2];		/* D:92CA console.device reads, one per window */
BYTE kbchar[2];		/* D:92D2 the characters they read into (kbchar[1] for kbreq[0]) */
BYTE kbkey;		/* D:92D4 the key kbd_stat took */
BYTE kbhave;		/* D:92D5 kbkey is waiting for keyget */
ULONG *kpmap;		/* D:92D6 kbd_init's copy of the low keymap (256 bytes) */
UBYTE kpsave[10];		/* D:92DA their characters in the system's keymap */
BYTE scrshow;		/* D:92E4 */
BYTE scrvis;		/* D:92E5 the page shown */
BYTE scrpage;		/* D:92E6 the page drawn */
BYTE scrpage_pad;		/* D:92E7 never referenced */
WORD curplan;		/* D:92E8 */
WORD chmask[4][2];		/* D:92EA drwchar's and / xor mask per plane for lastclr */
struct RastPort *drwrp;		/* D:92FA setpen's RastPort (the drawn page's) */
struct timerequest *timreq;		/* D:92FE TR_GETSYSTIME, read by timrd and rhz200 */
ULONG timbase;		/* D:9302 the seconds at timinit */
struct Task *mustask;		/* D:9306 am_music.c: the task, its stack, its timer */
UBYTE *musstack;		/* D:930A */
struct timerequest *mustreq;		/* D:930E */
BYTE musrun;		/* D:9312 the task is to go on */
BYTE musalive;		/* D:9313 the task still runs */
struct IOStdReq *joyreq;		/* D:9314 */
struct InputEvent joyev;		/* D:9318 the event GPD_READEVENT reads into */
BYTE joydir;		/* D:932E the stick's direction (joydirs) */
BYTE joyfire;		/* D:932F the fire button is down */
BYTE joyhit;		/* D:9330 it was pressed */
BYTE joyhit_pad;		/* D:9331 never referenced */
WORD svlft;		/* D:9332 */
WORD svtop;		/* D:9334 */
WORD svrgt;		/* D:9336 */
WORD svbot;		/* D:9338 */
BYTE *_sbufp;		/* D:933A */
LONG prnfh;		/* D:933E PAR: */
WORD prnstat;		/* D:9342 the last character written (1), not (0), none yet (-1) */
BPTR dirlock;		/* D:9344 the directory dirfirst scans */
BYTE fibbuf[264];		/* D:9348 the FileInfoBlock of dirfirst / dirnext, on a long-word boundary in it (fib) */
struct FileInfoBlock *fib;		/* D:9450 in fibbuf, on a long-word boundary */
struct dlgitem dlgitems[NDLGITEM];		/* D:9454 */
WORD ndlg;		/* D:9754 */
BYTE dlglive;		/* D:9756 */
BYTE dlgdrwn;		/* D:9757 */
LONG btntime;		/* D:9758 */
BYTE btntime_pad[8];		/* D:975C never referenced */
WORD panel_list_kind;		/* D:9764 */
WORD list_sel;		/* D:9766 */
WORD list_sel_unused;		/* D:9768 set to -1 by the Bridge, never read */
BYTE want_starmap;		/* D:976A */
BYTE want_starmap_pad;		/* D:976B never referenced */
WORD last_mode;		/* D:976C */
BYTE redraw_sys;		/* D:976E */
BYTE redraw_hyper;		/* D:976F */
BYTE redraw_pass;		/* D:9770 */
BYTE pad_repeat;		/* D:9771 */
WORD pad_item;		/* D:9772 */
BYTE cruise_on;		/* D:9774 */
BYTE cruise_on_pad;		/* D:9775 never referenced */
WORD cruise_dir;		/* D:9776 */
BYTE panel_refresh;		/* D:9778 */
BYTE panel_refresh_pad;		/* D:9779 never referenced */
WORD bridge_ret;		/* D:977A */
WORD alien_race;		/* D:977C */
BYTE alien_present;		/* D:977E */
BYTE bridge_from_surface;		/* D:977F */
UBYTE *tv_inv_buf;		/* D:9780 */
UBYTE *ground_inv_buf;		/* D:9784 */
BYTE cur_menu;		/* D:9788 */
BYTE sensor_target;		/* D:9789 */
BYTE fuel_out;		/* D:978A */
BYTE fuel_out_pad[5];		/* D:978B never referenced */
BYTE reply_yes;		/* D:9790 */
BYTE reply_no;		/* D:9791 */
UBYTE orbit_tries;		/* D:9792 */
BYTE orbit_tries_pad;		/* D:9793 never referenced */
WORD orbit_number;		/* D:9794 */
WORD trade_pay;		/* D:9796 */
WORD ops_curmsg;		/* D:9798 */
WORD bldg_shown;		/* D:979A */
WORD bldg_hover;		/* D:979C */
WORD pers_cur;		/* D:979E */
BYTE pers_tall;		/* D:97A0 */
BYTE pers_tall_pad;		/* D:97A1 never referenced */
WORD skilldone[PTR_SKILL5 + 1];		/* D:97A2 */
BYTE shipbuying;		/* D:97AE */
BYTE shipbuying_pad;		/* D:97AF never referenced */
BYTE scan_valid;		/* D:97B0 */
BYTE scan_valid_pad;		/* D:97B1 never referenced */
WORD fuel_burn;		/* D:97B2 */
WORD saved_mode;		/* D:97B4 */
UBYTE shot_count[SHOT_PLAYER + 1];		/* D:97B6 */
BYTE shots_exchanged;		/* D:97B8 */
BYTE shots_exchanged_pad;		/* D:97B9 never referenced */
WORD fire_time;		/* D:97BA */
UBYTE nshot;		/* D:97BC */
BYTE nshot_pad;		/* D:97BD never referenced */
UWORD cur_shot;		/* D:97BE */
struct shot shots[NSHOTS];		/* D:97C0 */
BYTE player_fire_lock;		/* D:9964 */
BYTE laser_deflect;		/* D:9965 */
BYTE combat_flag_unused;		/* D:9966 */
BYTE combat_flag_unused_pad;		/* D:9967 never referenced */
BYTE *commmem;		/* D:9968 */
BYTE *comm_arena_mark;		/* D:996C */
WORD player_str;		/* D:9970 */
WORD comm_officer_race;		/* D:9972 */
BYTE comm_just_hailed;		/* D:9974 */
BYTE comm_awaiting_posture;		/* D:9975 */
struct cdesc *comm_desc;		/* D:9976 */
struct phrase *comm_last_spoken_alt;		/* D:997A */
UBYTE hy_py;		/* D:997E */
UBYTE hy_px;		/* D:997F */
UBYTE hy_vy;		/* D:9980 */
UBYTE hy_vx;		/* D:9981 */
BYTE hy_mark;		/* D:9982 */
BYTE hy_mark_pad;		/* D:9983 never referenced */
WORD hy_clky;		/* D:9984 */
WORD hy_clkx;		/* D:9986 */
BYTE hy_prev_neb;		/* D:9988 */
BYTE hy_prev_neb_pad;		/* D:9989 never referenced */
UBYTE *mapptr;		/* D:998A */
WORD viewy;		/* D:998E */
WORD viewx;		/* D:9990 */
WORD land_starfield_seed;		/* D:9992 */
WORD backdrop;		/* D:9994 */
LONG land_rot_hx;		/* D:9996 */
LONG land_rot_hy;		/* D:999A */
LONG land_rot_vz;		/* D:999E */
LONG land_rot_dz;		/* D:99A2 */
LONG land_rot_vx;		/* D:99A6 */
LONG land_rot_dx;		/* D:99AA */
LONG land_rot_vy;		/* D:99AE */
LONG land_rot_dy;		/* D:99B2 */
LONG land_eye_dist;		/* D:99B6 */
WORD st[(NSTREAKS + 1) * STREAK_WORDS];		/* D:99BA */
WORD warpspread;		/* D:9A7A */
WORD warplimit;		/* D:9A7C */
WORD warprange;		/* D:9A7E */
WORD wleft;		/* D:9A80 */
WORD wright;		/* D:9A82 */
WORD wtop;		/* D:9A84 */
WORD wbot;		/* D:9A86 */
WORD wcx;		/* D:9A88 */
WORD wcy;		/* D:9A8A */
BYTE (*notepad)[LOG_LINE];		/* D:9A8C */
WORD padrow;		/* D:9A90 */
WORD padcol;		/* D:9A92 */
WORD padline;		/* D:9A94 */
BYTE padblink;		/* D:9A96 */
BYTE padblink_pad;		/* D:9A97 never referenced */
WORD starclass;		/* D:9A98 */
WORD skycolor_var;		/* D:9A9A */
WORD planets[NORBITS];		/* D:9A9C */
WORD orbx[NORBITS];		/* D:9AAC */
WORD orby[NORBITS];		/* D:9ABC */
WORD orba[NORBITS];		/* D:9ACC */
WORD orbb[NORBITS];		/* D:9ADC */
WORD shipx;		/* D:9AEC */
WORD shipy;		/* D:9AEE */
BYTE shipdirty;		/* D:9AF0 */
BYTE sysredraw;		/* D:9AF1 */
WORD shipcx;		/* D:9AF2 */
WORD shipcy;		/* D:9AF4 */
BYTE zoom;		/* D:9AF6 */
BYTE zoom_pad;		/* D:9AF7 never referenced */
UBYTE *debrisbuf;		/* D:9AF8 */
BYTE tv_unused_flag;		/* D:9AFC */
BYTE tv_unused_flag_pad[3];		/* D:9AFD never referenced */
WORD tvexit;		/* D:9B00 */
WORD tvmode;		/* D:9B02 */
BYTE tvrepeat;		/* D:9B04 */
BYTE tvrepeat_pad;		/* D:9B05 never referenced */
WORD tvdir;		/* D:9B06 */
WORD cruisesave;		/* D:9B08 */
WORD curx;		/* D:9B0A */
WORD cury;		/* D:9B0C */
WORD prevx;		/* D:9B0E */
WORD prevy;		/* D:9B10 */
BYTE prevy_pad[2];		/* D:9B12 never referenced */
WORD nspecial;		/* D:9B14 */
WORD shotc;		/* D:9B16 */
WORD shotr;		/* D:9B18 */
WORD tvr;		/* D:9B1A */
WORD tvc;		/* D:9B1C */
WORD crc;		/* D:9B1E */
WORD crr;		/* D:9B20 */
WORD cur_box;		/* D:9B22 */
struct boxobj *curobj;		/* D:9B24 */
struct species *cursp;		/* D:9B28 */
WORD nbbox0;		/* D:9B2C */
WORD nbbox1;		/* D:9B2E */
WORD nbbox2;		/* D:9B30 */
WORD nbbox3;		/* D:9B32 */
WORD nbleft1;		/* D:9B34 the neighbouring boxes: still to run (1), done (0) or none (-1) */
WORD nbleft2;		/* D:9B36 */
WORD nbleft3;		/* D:9B38 */
BYTE nbleft3_pad[2];		/* D:9B3A never referenced */
WORD heal_rate;		/* D:9B3C */
BYTE on_foot;		/* D:9B3E */
BYTE on_foot_pad;		/* D:9B3F never referenced */
WORD tv_fuel;		/* D:9B40 */
BYTE marker_color;		/* D:9B42 */
BYTE marker_color_pad;		/* D:9B43 never referenced */
struct star starrec;		/* D:9B44 the current star (curstar points here) */
struct planet planrec;		/* D:9B50 the current planet (curplanet points here) */
struct star *curstar;		/* D:9B6E */
struct planet *curplanet;		/* D:9B72 */
WORD cur_planet_num;		/* D:9B76 */
WORD cur_planet_orbit;		/* D:9B78 */
struct galplanet curplanet_rec;		/* D:9B7A the current planet's GALAXY.DAT record */
struct star curstar_rec;		/* D:9B86 the current star's record, kept with the saved game */
struct gamestate gs;		/* D:9B92 the saved game (gs.h) */
struct enctype enctypes[ET_END];		/* D:B792 */
struct encinst *encinst;		/* D:B85E */
WORD enc_cur_type;		/* D:B862 */
WORD enc_cur_inst;		/* D:B864 */
struct DosLibrary *DOSBase;		/* D:B866 */
struct IOAudio *sndreq;		/* D:B86A the allocating request, kept open */
struct audchan audio[4];		/* D:B86E */
BYTE cargo_action;		/* D:B88E */
BYTE cargo_action_pad;		/* D:B88F never referenced */
WORD tv_y;		/* D:B890 */
WORD tv_x;		/* D:B892 */
WORD shipmy;		/* D:B894 */
WORD shipmx;		/* D:B896 */
BYTE *desctext;		/* D:B898 */
UBYTE elevmap[(MAP_H + 1) * MAP_W];		/* D:B89C one row more than the map: the fractal's column MAP_W runs past the last row */
BYTE *acrecache;		/* D:BD4C */
BYTE viewmode;		/* D:BD50 */
BYTE viewmode_pad;		/* D:BD51 never referenced */
WORD cliptop;		/* D:BD52 */
WORD clipbot;		/* D:BD54 */
WORD cliplft;		/* D:BD56 */
WORD cliprgt;		/* D:BD58 */
LONG rseed;		/* D:BD5A */
struct slot sndslot[NVOICES];		/* D:BD5E */
WORD cursong;		/* D:BDA4 */
BYTE clickon;		/* D:BDA6 */
BYTE clickon_pad;		/* D:BDA7 never referenced */
LONG (*idleptr)();		/* D:BDA8 */
WORD msgtile;		/* D:BDAC */
struct tlbh tlbhdr[NTLBGROUPS];		/* D:BDAE */
LONG toffset[NTLBGROUPS][TLB_MAXTILES + 1];		/* D:BDFE */
WORD mouvis;		/* D:CA1E moudraw / mourest nesting: the pointer shows while above 0 */
struct Window *gamewin[2];		/* D:CA20 the game's windows (one per page): the pointer is set in both */
BYTE gamewin_pad[12];		/* D:CA28 never referenced */
BYTE *drawadr;		/* D:CA34 */
BYTE iscolor;		/* D:CA38 */
BYTE iscolor_pad;		/* D:CA39 never referenced */
WORD linewds;		/* D:CA3A the Amiga's is signed */
struct Window *wbwin;		/* D:CA3C a backdrop window on Workbench, for its screen */
struct Screen *wbscr;		/* D:CA40 Workbench: its two planes are page 0's four */
struct Screen *gamescr[2];		/* D:CA44 */
PLANEPTR scrplane[2][4];		/* D:CA4C the planes of each page */
BYTE scrplane_pad[8];		/* D:CA6C never referenced */
struct bltregs bltr;		/* D:CA74 */
struct dlgitem *dlgbase;		/* D:CA9C */
LONG _savsp;		/* D:CAA0 the saved stack pointer */
BYTE *SysBase;		/* D:CAA4 Exec's library base */
struct _dev *_devtab;		/* D:CAA8 Manx's runtime */
LONG _stkbase;		/* D:CAAC Manx's runtime */
WORD Enable_Abort;		/* D:CAB0 Manx's runtime */
struct WBStartup *WBenchMsg;		/* D:CAB2 Manx's runtime */
BYTE **_argv;		/* D:CAB6 Manx's runtime */
WORD _argc;		/* D:CABA Manx's runtime */
WORD _arg_len;		/* D:CABC Manx's runtime */
BYTE *_arg_lin;		/* D:CABE Manx's runtime */
VOID *IconBase;		/* D:CAC2 Manx's runtime */
WORD (*cls_)();		/* D:CAC6 Manx's runtime */
VOID (*_cln)();		/* D:CACA Manx's runtime */
VOID **_trapaddr;		/* D:CACE Manx's runtime */
VOID *_oldtrap;		/* D:CAD2 Manx's runtime */
VOID *MathTransBase;		/* D:CAD6 Manx's runtime */
VOID *MathBase;		/* D:CADA Manx's runtime */
VOID *MathIeeeDoubBasBase;		/* D:CADE Manx's runtime */
VOID *MathIeeeDoubTransBase;		/* D:CAE2 Manx's runtime */
WORD errno;		/* D:CAE6 Manx's runtime */
BYTE enc_hyper;		/* D:CAE8 */
BYTE enc_hyper_pad;		/* D:CAE9 never referenced */
WORD bridge_unused_word;		/* D:CAEA */
WORD comm_alien_lines;		/* D:CAEC */
WORD comm_unanswered_calls;		/* D:CAEE */
UBYTE comm_race_id;		/* D:CAF0 */
BYTE comm_state;		/* D:CAF1 */
WORD comm_reply_deadline;		/* D:CAF2 */
WORD mood;		/* D:CAF4 */
struct commrec *comm_alien;		/* D:CAF6 */
WORD attitude;		/* D:CAFA */
struct alien aliens[NSHIPSLOTS];		/* D:CAFC */
struct vessel vtypes[NVTYPES];		/* D:CD54 */
WORD nalien;		/* D:CDAC */
struct star *hy_stars;		/* D:CDAE */
struct nebula *hy_neb;		/* D:CDB2 */
struct flux *hy_flux;		/* D:CDB6 */
BYTE *hyper_planets;		/* D:CDBA */
BYTE ship_cloak;		/* D:CDBE */
BYTE cur_alien;		/* D:CDBF */
BYTE shot_done[SHOT_SLOTS];		/* D:CDC0 */
WORD alien_str;		/* D:CDD4 */
BYTE al_state[NSHIPSLOTS + 1];		/* D:CDD6 (one more than the slots, never used) */
WORD target_slot;		/* D:CDF0 */
WORD player_word;		/* D:CDF2 */
WORD alien_word;		/* D:CDF4 */
WORD comm_asked_topic;		/* D:CDF6 */
WORD comm_player_spoke;		/* D:CDF8 */
WORD comm_alien_line_limit;		/* D:CDFA */
WORD comm_phase;		/* D:CDFC */
WORD comm_phrase_mask;		/* D:CDFE */
WORD comm_talk_pct;		/* D:CE00 */
WORD cm_subject;		/* D:CE02 */
WORD cur_mood;		/* D:CE04 */
WORD comm_subjects_closed;		/* D:CE06 */
WORD comm_translate_skill;		/* D:CE08 */
WORD comm_time;		/* D:CE0A */
BYTE comm_alien_name[COMM_NAME_LEN];		/* D:CE0C */
BYTE comm_alien_ship_name[COMM_NAME_LEN];		/* D:CE1B */
BYTE comm_captain_name[COMM_NAME_LEN];		/* D:CE2A */
BYTE comm_ship_name[COMM_NAME_LEN];		/* D:CE39 */
struct commflags comm_flags;		/* D:CE48 the conversation flags (comm.h) */
struct commrec *player_rec;		/* D:CE52 */
struct commrec *cm_tab;		/* D:CE56 */
struct phrase *player_list;		/* D:CE5A */
struct phrase *alien_list;		/* D:CE5E */
struct phrase *cm_cur;		/* D:CE62 */
BYTE *comm_question_alt;		/* D:CE66 */
BYTE cm_shields_noticed;		/* D:CE6A */
BYTE cm_weapons_noticed;		/* D:CE6B */
BYTE cm_weapons_noticed_pad[2];		/* D:CE6C never referenced */
UBYTE hy_cy;		/* D:CE6E */
UBYTE hy_cx;		/* D:CE6F */
BYTE hy_sy;		/* D:CE70 */
BYTE hy_sx;		/* D:CE71 */
BYTE hy_redraw;		/* D:CE72 */
BYTE hy_redraw_pad;		/* D:CE73 never referenced */
BYTE marker_hidden;		/* D:CE74 */
BYTE marker_hidden_pad;		/* D:CE75 never referenced */
WORD contour_w;		/* D:CE76 */
WORD contour_h;		/* D:CE78 */
WORD oldrow;		/* D:CE7A */
WORD oldcol;		/* D:CE7C */
BYTE pickup_busy;		/* D:CE7E */
BYTE pickup_busy_pad;		/* D:CE7F never referenced */
