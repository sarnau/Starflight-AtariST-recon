/*
 * globals.c - every uninitialised global of the program, in memory order (D:914C..D430, the bss of STARFLT.AGO).
 *
 * The Aztec linker gives an uninitialised global (`global _x,n' in an object) its place in the order the name first appears
 * in the link, by definition or by reference, not in the order of the definitions.  278 of these 474 would come out in the
 * wrong place if each were defined only in a module that uses it: an earlier module mentions them first.  So the original
 * had them defined in memory order before any code, as they are here (this module is linked first).  Sizes are exact: a
 * variable followed by bytes the program never names has its pad or spare bytes after it.  The saved-game block is gs
 * (D:A1CC to D:BDCC, struct gamestate in gs.h), saved and loaded as one block.
 */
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

WORD saveslot;		/* D:914C */
WORD fireA;		/* D:914E */
WORD fireB;		/* D:9150 */
WORD periodA;		/* D:9152 */
WORD periodB;		/* D:9154 */
WORD limitA;		/* D:9156 */
WORD limitB;		/* D:9158 */
WORD curstate;		/* D:915A */
BYTE *arenaptr;		/* D:915C */
#if !SF_USA
BYTE *ovbuf;		/* D:9160 (EOA only: the USA build's ovl_load keeps the buffer in a local) */
#endif
WORD twrow;		/* D:9164 */
WORD twcol;		/* D:9166 */
WORD winh0;		/* D:9168 */
WORD twmark;		/* D:916A */
WORD winy;		/* D:916C */
WORD winx;		/* D:916E */
WORD winh;		/* D:9170 */
WORD winw;		/* D:9172 */
WORD wincol;		/* D:9174 */
WORD twclr;		/* D:9176 */
BYTE twbuf;		/* D:9178 */
BYTE twbuf_pad;		/* D:9179 alignment */
BYTE linebuf[TW_ROWS * TW_LINE];		/* D:917A */
WORD twlines;		/* D:9264 */
WORD prompty;		/* D:9266 */
WORD promptx;		/* D:9268 */
WORD *cargo_cursor;		/* D:926A */
WORD *cargo_end;		/* D:926E */
WORD *cargo_inv[INV_GROUND + 1];		/* D:9272 */
BYTE cargo_cur;		/* D:9282 */
BYTE cargo_no_merge;		/* D:9283 */
BYTE cargo_datebuf[12];		/* D:9284 */
WORD *cargo_first[NLISTS];		/* D:9290 */
WORD *cargo_last[NLISTS];		/* D:9298 */
WORD *cargo_pcur[NPANES];		/* D:92A0 */
BYTE cargo_listinv[NLISTS];		/* D:92AC */
BYTE cargo_panelist[NPANES];		/* D:92AE */
BYTE cargo_panelist_pad;		/* D:92B1 alignment */
WORD cargo_lastrow;		/* D:92B2 */
WORD cargo_nrows;		/* D:92B4 */
WORD cargo_ybot;		/* D:92B6 */
BYTE cargo_rowkind[NPANES];		/* D:92B8 */
BYTE cargo_rowkind_pad;		/* D:92BB alignment */
WORD cargo_rows;		/* D:92BC */
WORD cargo_cols;		/* D:92BE */
WORD cargo_top;		/* D:92C0 */
WORD cargo_bot;		/* D:92C2 */
WORD cargo_left;		/* D:92C4 */
WORD cargo_right;		/* D:92C6 */
WORD cargo_btn_y;		/* D:92C8 */
BYTE egg_prompt;		/* D:92CA */
BYTE egg_armed;		/* D:92CB */
struct artrec *artifact_iter;		/* D:92CC */
WORD flare_date;		/* D:92D0 */
UBYTE *creature_zone_tab;		/* D:92D2 */
UBYTE *creature_zone_env_tab;		/* D:92D6 */
UBYTE *creature_species;		/* D:92DA */
BYTE *box_bitmap;		/* D:92DE */
WORD *box_index;		/* D:92E2 */
UBYTE *box_records;		/* D:92E6 */
UBYTE *box_end;		/* D:92EA */
BYTE box_end_spare[8];		/* D:92EE never referenced */
WORD panel_list_kind;		/* D:92F6 */
WORD list_sel;		/* D:92F8 */
WORD list_sel_unused;		/* D:92FA set to -1 by the Bridge, never read */
BYTE want_starmap;		/* D:92FC */
BYTE want_starmap_pad;		/* D:92FD alignment */
WORD last_mode;		/* D:92FE */
BYTE redraw_sys;		/* D:9300 */
BYTE redraw_hyper;		/* D:9301 */
BYTE redraw_pass;		/* D:9302 */
BYTE pad_repeat;		/* D:9303 */
WORD pad_item;		/* D:9304 */
BYTE cruise_on;		/* D:9306 */
BYTE cruise_on_pad;		/* D:9307 alignment */
WORD cruise_dir;		/* D:9308 */
BYTE panel_refresh;		/* D:930A */
BYTE panel_refresh_pad;		/* D:930B alignment */
WORD bridge_ret;		/* D:930C */
WORD alien_race;		/* D:930E */
BYTE alien_present;		/* D:9310 */
BYTE bridge_from_surface;		/* D:9311 */
UBYTE *tv_inv_buf;		/* D:9312 */
UBYTE *ground_inv_buf;		/* D:9316 */
BYTE cur_menu;		/* D:931A */
BYTE sensor_target;		/* D:931B */
BYTE fuel_out;		/* D:931C */
BYTE fuel_out_spare[5];		/* D:931D never referenced */
BYTE reply_yes;		/* D:9322 */
BYTE reply_no;		/* D:9323 */
UBYTE orbit_tries;		/* D:9324 */
BYTE orbit_tries_pad;		/* D:9325 alignment */
WORD orbit_number;		/* D:9326 */
WORD trade_pay;		/* D:9328 */
WORD planseed;		/* D:932A */
UBYTE *acregrid;		/* D:932C */
BYTE *palrow;		/* D:9330 */
WORD scalea;		/* D:9334 */
WORD scaleb;		/* D:9336 */
LONG curtime;		/* D:9338 */
WORD txty;		/* D:933C */
WORD txtx;		/* D:933E */
WORD txtclr;		/* D:9340 */
BYTE txtgray;		/* D:9342 */
BYTE txtgray_pad;		/* D:9343 alignment */
LONG rseed2;		/* D:9344 */
BYTE *songbuf;		/* D:9348 */
struct songhdr songhdr;		/* D:934C */
UWORD songoff[MAXSONGS + 1];		/* D:9356 */
WORD tcurgrp;		/* D:93A0 */
WORD tsavgrp;		/* D:93A2 */
BYTE *tdtable;		/* D:93A4 */
WORD splitrows;		/* D:93A8 */
LONG dbsize;		/* D:93AA */
struct mcursor tmform;		/* D:93AE */
BYTE *grpaddr[NGROUPS + 1];		/* D:95B2 */
BYTE grpname[NGROUPS][GRPNAME_LEN];		/* D:95F6 */
BYTE grpslot[NGROUPS];		/* D:96D6 */
BYTE grplru[NGROUPS];		/* D:96E6 */
WORD grpnum;		/* D:96F6 */
BYTE *grpend;		/* D:96F8 */
WORD wrslot;		/* D:96FC */
BYTE *glbdest;		/* D:96FE */
WORD glbpart;		/* D:9702 */
WORD glbsize;		/* D:9704 */
struct dlgitem dlgitems[NDLGITEM];		/* D:9706 */
WORD ndlg;		/* D:9A06 */
BYTE dlglive;		/* D:9A08 */
BYTE dlgdrwn;		/* D:9A09 */
LONG btntime;		/* D:9A0A */
BYTE snd_on;		/* D:9A0E */
BYTE kclkflg;		/* D:9A0F */
WORD vmode[4];		/* D:9A10 */
WORD noisev;		/* D:9A18 */
LONG ghz200;		/* D:9A1A */
WORD gmousey;		/* D:9A1E */
WORD gmousex;		/* D:9A20 */
WORD gmlpx;		/* D:9A22 */
WORD gmlpy;		/* D:9A24 */
WORD gmrpx;		/* D:9A26 */
WORD gmrpy;		/* D:9A28 */
WORD gmlrx;		/* D:9A2A */
WORD gmlry;		/* D:9A2C */
WORD gmldx;		/* D:9A2E */
WORD gmldy;		/* D:9A30 */
WORD gmrrx;		/* D:9A32 */
WORD gmrry;		/* D:9A34 */
WORD gmrdx;		/* D:9A36 */
WORD gmrdy;		/* D:9A38 */
BYTE gmbutn;		/* D:9A3A */
BYTE gmclick;		/* D:9A3B */
BYTE gmleft;		/* D:9A3C */
BYTE gmright;		/* D:9A3D */
BYTE gmlup;		/* D:9A3E */
BYTE gmrup;		/* D:9A3F */
BYTE gmldbl;		/* D:9A40 */
BYTE gmrdbl;		/* D:9A41 */
WORD gmsavey;		/* D:9A42 */
WORD gmsavex;		/* D:9A44 */
WORD gmdrawn;		/* D:9A46 */
WORD gmsvcnt;		/* D:9A48 */
WORD gmhide;		/* D:9A4A */
struct mcursor gmouse;		/* D:9A4C */
BYTE gmimage[256];		/* D:9C50 */
UWORD gmsvofs;		/* D:9D50 */
VOID (**kbdvbas)();		/* D:9D52 */
VOID (*oldmvec)();		/* D:9D56 */
WORD mvsaved;		/* D:9D5A */
WORD mvslot;		/* D:9D5C */
VOID (*mvfunc)();		/* D:9D5E */
WORD svlft;		/* D:9D62 */
WORD svtop;		/* D:9D64 */
WORD svrgt;		/* D:9D66 */
WORD svbot;		/* D:9D68 */
WORD curplan;		/* D:9D6A */
BYTE scrshow;		/* D:9D6C */
BYTE scrshow_pad;		/* D:9D6D alignment */
WORD scrrez;		/* D:9D6E */
BYTE scrrez_spare[32];		/* D:9D70 never referenced */
WORD mask0;		/* D:9D90 */
WORD xorv0;		/* D:9D92 */
WORD mask1;		/* D:9D94 */
WORD xorv1;		/* D:9D96 */
WORD mask2;		/* D:9D98 */
WORD xorv2;		/* D:9D9A */
WORD mask3;		/* D:9D9C */
WORD xorv3;		/* D:9D9E */
WORD stpal[NCOLOURS];		/* D:9DA0 */
ULONG snd_size;		/* D:9DC0 */
BYTE *snd_data;		/* D:9DC4 */
BYTE snd_period;		/* D:9DC8 */
BYTE snd_period_pad;		/* D:9DC9 alignment */
WORD nflops;		/* D:9DCA */
BYTE *_sbufp;		/* D:9DCC */
WORD _ungotc;		/* D:9DD0 */
WORD ops_curmsg;		/* D:9DD2 */
WORD bldg_shown;		/* D:9DD4 */
WORD bldg_hover;		/* D:9DD6 */
WORD pers_cur;		/* D:9DD8 */
BYTE pers_tall;		/* D:9DDA */
BYTE pers_tall_pad;		/* D:9DDB alignment */
WORD skilldone[PTR_SKILL5 + 1];		/* D:9DDC */
BYTE shipbuying;		/* D:9DE8 */
BYTE shipbuying_pad;		/* D:9DE9 alignment */
BYTE scan_valid;		/* D:9DEA */
BYTE scan_valid_pad;		/* D:9DEB alignment */
WORD fuel_burn;		/* D:9DEC */
WORD saved_mode;		/* D:9DEE */
UBYTE shot_count[SHOT_PLAYER + 1];		/* D:9DF0 */
BYTE shots_exchanged;		/* D:9DF2 */
BYTE shots_exchanged_pad;		/* D:9DF3 alignment */
WORD fire_time;		/* D:9DF4 */
UBYTE nshot;		/* D:9DF6 */
BYTE nshot_pad;		/* D:9DF7 alignment */
UWORD cur_shot;		/* D:9DF8 */
struct shot shots[NSHOTS];		/* D:9DFA */
BYTE player_fire_lock;		/* D:9F9E */
BYTE laser_deflect;		/* D:9F9F */
BYTE combat_flag_unused;		/* D:9FA0 */
BYTE combat_flag_unused_pad;		/* D:9FA1 alignment */
BYTE *commmem;		/* D:9FA2 */
BYTE *comm_arena_mark;		/* D:9FA6 */
WORD player_str;		/* D:9FAA */
WORD comm_officer_race;		/* D:9FAC */
BYTE comm_just_hailed;		/* D:9FAE */
BYTE comm_awaiting_posture;		/* D:9FAF */
struct cdesc *comm_desc;		/* D:9FB0 */
struct phrase *comm_last_spoken_alt;		/* D:9FB4 */
UBYTE hy_py;		/* D:9FB8 */
UBYTE hy_px;		/* D:9FB9 */
UBYTE hy_vy;		/* D:9FBA */
UBYTE hy_vx;		/* D:9FBB */
BYTE hy_mark;		/* D:9FBC */
BYTE hy_mark_pad;		/* D:9FBD alignment */
WORD hy_clky;		/* D:9FBE */
WORD hy_clkx;		/* D:9FC0 */
BYTE hy_prev_neb;		/* D:9FC2 */
BYTE hy_prev_neb_pad;		/* D:9FC3 alignment */
UBYTE *mapptr;		/* D:9FC4 */
WORD viewy;		/* D:9FC8 */
WORD viewx;		/* D:9FCA */
WORD land_starfield_seed;		/* D:9FCC */
WORD backdrop;		/* D:9FCE */
LONG land_rot_hx;		/* D:9FD0 */
LONG land_rot_hy;		/* D:9FD4 */
LONG land_rot_vz;		/* D:9FD8 */
LONG land_rot_dz;		/* D:9FDC */
LONG land_rot_vx;		/* D:9FE0 */
LONG land_rot_dx;		/* D:9FE4 */
LONG land_rot_vy;		/* D:9FE8 */
LONG land_rot_dy;		/* D:9FEC */
LONG land_eye_dist;		/* D:9FF0 */
WORD st[(NSTREAKS + 1) * STREAK_WORDS];		/* D:9FF4 */
WORD warpspread;		/* D:A0B4 */
WORD warplimit;		/* D:A0B6 */
WORD warprange;		/* D:A0B8 */
WORD wleft;		/* D:A0BA */
WORD wright;		/* D:A0BC */
WORD wtop;		/* D:A0BE */
WORD wbot;		/* D:A0C0 */
WORD wcx;		/* D:A0C2 */
WORD wcy;		/* D:A0C4 */
BYTE (*notepad)[LOG_LINE];		/* D:A0C6 */
WORD padrow;		/* D:A0CA */
WORD padcol;		/* D:A0CC */
WORD padline;		/* D:A0CE */
BYTE padblink;		/* D:A0D0 */
BYTE padblink_pad;		/* D:A0D1 alignment */
WORD starclass;		/* D:A0D2 */
WORD skycolor_var;		/* D:A0D4 */
WORD planets[NORBITS];		/* D:A0D6 */
WORD orbx[NORBITS];		/* D:A0E6 */
WORD orby[NORBITS];		/* D:A0F6 */
WORD orba[NORBITS];		/* D:A106 */
WORD orbb[NORBITS];		/* D:A116 */
WORD shipx;		/* D:A126 */
WORD shipy;		/* D:A128 */
BYTE shipdirty;		/* D:A12A */
BYTE sysredraw;		/* D:A12B */
WORD shipcx;		/* D:A12C */
WORD shipcy;		/* D:A12E */
BYTE zoom;		/* D:A130 */
BYTE zoom_pad;		/* D:A131 alignment */
UBYTE *debrisbuf;		/* D:A132 */
BYTE tv_unused_flag;		/* D:A136 */
BYTE tv_unused_flag_pad;		/* D:A137 alignment */
WORD tv_unused_word;		/* D:A138 never referenced */
WORD tvexit;		/* D:A13A */
WORD tvmode;		/* D:A13C */
BYTE tvrepeat;		/* D:A13E */
BYTE tvrepeat_pad;		/* D:A13F alignment */
WORD tvdir;		/* D:A140 */
WORD cruisesave;		/* D:A142 */
WORD curx;		/* D:A144 */
WORD cury;		/* D:A146 */
WORD prevx;		/* D:A148 */
WORD prevy;		/* D:A14A */
BYTE prevy_spare[2];		/* D:A14C never referenced */
WORD nspecial;		/* D:A14E */
WORD shotc;		/* D:A150 */
WORD shotr;		/* D:A152 */
WORD tvr;		/* D:A154 */
WORD tvc;		/* D:A156 */
WORD crc;		/* D:A158 */
WORD crr;		/* D:A15A */
WORD cur_box;		/* D:A15C */
struct boxobj *curobj;		/* D:A15E */
struct species *cursp;		/* D:A162 */
WORD nbbox0;		/* D:A166 */
WORD nbbox1;		/* D:A168 */
WORD nbbox2;		/* D:A16A */
WORD nbbox3;		/* D:A16C */
WORD nbleft1;		/* D:A16E the neighbouring boxes: still to run (1), done (0) or none (-1) */
WORD nbleft2;		/* D:A170 */
WORD nbleft3;		/* D:A172 */
BYTE nbval3_spare[2];		/* D:A174 never referenced */
WORD heal_rate;		/* D:A176 */
BYTE on_foot;		/* D:A178 */
BYTE on_foot_pad;		/* D:A179 alignment */
WORD tv_fuel;		/* D:A17A */
BYTE marker_color;		/* D:A17C */
BYTE marker_color_pad;		/* D:A17D alignment */
struct star starrec;		/* D:A17E the current star (curstar points here) */
struct planet planrec;		/* D:A18A the current planet (curplanet points here) */
struct star *curstar;		/* D:A1A8 */
struct planet *curplanet;		/* D:A1AC */
WORD cur_planet_num;		/* D:A1B0 */
WORD cur_planet_orbit;		/* D:A1B2 */
struct galplanet curplanet_rec;		/* D:A1B4 the current planet's GALAXY.DAT record */
struct star curstar_rec;		/* D:A1C0 the current star's record, kept with the saved game */
struct gamestate gs;		/* D:A1CC the saved game (gs.h) */
struct enctype enctypes[ET_END];		/* D:BDCC */
struct encinst *encinst;		/* D:BE98 */
WORD enc_cur_type;		/* D:BE9C */
WORD enc_cur_inst;		/* D:BE9E */
BYTE cargo_action;		/* D:BEA0 */
BYTE cargo_action_pad;		/* D:BEA1 alignment */
WORD tv_y;		/* D:BEA2 */
WORD tv_x;		/* D:BEA4 */
WORD shipmy;		/* D:BEA6 */
WORD shipmx;		/* D:BEA8 */
BYTE *desctext;		/* D:BEAA */
BYTE enc_hyper;		/* D:BEAE */
BYTE enc_hyper_pad;		/* D:BEAF alignment */
WORD bridge_unused_word;		/* D:BEB0 */
UBYTE elevmap[(MAP_H + 1) * MAP_W];		/* D:BEB2 one row more than the map: the fractal's column MAP_W runs
						   past the last row */
WORD comm_alien_lines;		/* D:C362 */
WORD comm_unanswered_calls;		/* D:C364 */
UBYTE comm_race_id;		/* D:C366 */
BYTE comm_state;		/* D:C367 */
WORD comm_reply_deadline;		/* D:C368 */
WORD mood;		/* D:C36A */
struct commrec *comm_alien;		/* D:C36C */
WORD attitude;		/* D:C370 */
WORD cliptop;		/* D:C372 */
WORD clipbot;		/* D:C374 */
WORD cliplft;		/* D:C376 */
WORD cliprgt;		/* D:C378 */
BYTE *acrecache;		/* D:C37A */
BYTE viewmode;		/* D:C37E */
BYTE viewmode_pad;		/* D:C37F alignment */
LONG rseed;		/* D:C380 */
WORD msgtile;		/* D:C384 */
struct slot sndslot[NVOICES];		/* D:C386 */
WORD cursong;		/* D:C3CC */
BYTE clickon;		/* D:C3CE */
BYTE clickon_pad;		/* D:C3CF alignment */
LONG (*idleptr)();		/* D:C3D0 */
struct tlbh tlbhdr[NTLBGROUPS];		/* D:C3D4 */
LONG toffset[NTLBGROUPS][TLB_MAXTILES + 1];		/* D:C424 */
struct dlgitem *dlgbase;		/* D:D044 */
BYTE *scrdraw;		/* D:D048 */
BYTE *scralt;		/* D:D04C */
BYTE ismono;		/* D:D050 */
BYTE iscolor;		/* D:D051 */
BYTE *drawadr;		/* D:D052 */
BYTE drawadr_spare[16];		/* D:D056 never referenced */
UWORD nplanes;		/* D:D066 */
UWORD linewds;		/* D:D068 */
/* the dead Aztec startup's variables (crt0.a68): never used by the game */
LONG _savsp;		/* D:D06A the saved stack pointer */
BYTE *SysBase;		/* D:D06E Exec's library base */
BYTE *DOSBase;		/* D:D072 dos.library's base */
BYTE DOSBase_spare[52];		/* D:D076 never referenced */
struct alien aliens[NSHIPSLOTS];		/* D:D0AA */
struct vessel vtypes[NVTYPES];		/* D:D302 */
WORD nalien;		/* D:D35A */
struct star *hy_stars;		/* D:D35C */
struct nebula *hy_neb;		/* D:D360 */
struct flux *hy_flux;		/* D:D364 */
BYTE *hyper_planets;		/* D:D368 */
BYTE ship_cloak;		/* D:D36C */
BYTE cur_alien;		/* D:D36D */
BYTE shot_done[SHOT_SLOTS];		/* D:D36E */
WORD alien_str;		/* D:D382 */
BYTE al_state[NSHIPSLOTS + 1];		/* D:D384 (one more than the slots, never used) */
WORD target_slot;		/* D:D39E */
WORD player_word;		/* D:D3A0 */
WORD alien_word;		/* D:D3A2 */
WORD comm_asked_topic;		/* D:D3A4 */
WORD comm_player_spoke;		/* D:D3A6 */
WORD comm_alien_line_limit;		/* D:D3A8 */
WORD comm_phase;		/* D:D3AA */
WORD comm_phrase_mask;		/* D:D3AC */
WORD comm_talk_pct;		/* D:D3AE */
WORD cm_subject;		/* D:D3B0 */
WORD cur_mood;		/* D:D3B2 */
WORD comm_subjects_closed;		/* D:D3B4 */
WORD comm_translate_skill;		/* D:D3B6 */
WORD comm_time;		/* D:D3B8 */
BYTE comm_alien_name[COMM_NAME_LEN];		/* D:D3BA */
BYTE comm_alien_ship_name[COMM_NAME_LEN];		/* D:D3C9 */
BYTE comm_captain_name[COMM_NAME_LEN];		/* D:D3D8 */
BYTE comm_ship_name[COMM_NAME_LEN];		/* D:D3E7 */
struct commflags comm_flags;		/* D:D3F6 the conversation flags (comm.h) */
struct commrec *player_rec;		/* D:D400 */
struct commrec *cm_tab;		/* D:D404 */
struct phrase *player_list;		/* D:D408 */
struct phrase *alien_list;		/* D:D40C */
struct phrase *cm_cur;		/* D:D410 */
BYTE *comm_question_alt;		/* D:D414 */
BYTE cm_shields_noticed;		/* D:D418 */
BYTE cm_weapons_noticed;		/* D:D419 */
BYTE cm_weapons_noticed_spare[2];		/* D:D41A never referenced */
UBYTE hy_cy;		/* D:D41C */
UBYTE hy_cx;		/* D:D41D */
BYTE hy_sy;		/* D:D41E */
BYTE hy_sx;		/* D:D41F */
BYTE hy_redraw;		/* D:D420 */
BYTE hy_redraw_pad;		/* D:D421 alignment */
BYTE marker_hidden;		/* D:D422 */
BYTE marker_hidden_pad;		/* D:D423 alignment */
WORD contour_w;		/* D:D424 */
WORD contour_h;		/* D:D426 */
WORD oldrow;		/* D:D428 */
WORD oldcol;		/* D:D42A */
BYTE pickup_busy;		/* D:D42C */
BYTE pickup_busy_spare[3];		/* D:D42D never referenced */
