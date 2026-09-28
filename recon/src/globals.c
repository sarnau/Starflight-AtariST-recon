/*
 * globals.c - every uninitialised global of the program, in memory order (D:914C..D430, the bss of STARFLT.AGO).
 *
 * The Aztec linker gives an uninitialised global (`global _x,n' in an object) its place in the order the name first appears
 * in the link, by definition or by reference, not in the order of the definitions.  278 of these 474 would come out in the
 * wrong place if each were defined only in a module that uses it: an earlier module mentions them first.  So the original
 * had them defined in memory order before any code, as they are here (this module is linked first).  Sizes are exact: a
 * variable followed by bytes the program never names has its pad or spare bytes after it.  The saved-game block is the run
 * from gsdata (D:A1CC) to D:BDCC: separate globals, saved and loaded as one block (gs.h names its layout).
 */
#include "sf.h"

#include "bridge.h"
#include "cargo.h"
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
LONG ovbuf;		/* D:9160 */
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
BYTE linebuf[234];		/* D:917A */
WORD twlines;		/* D:9264 */
WORD prompty;		/* D:9266 */
WORD promptx;		/* D:9268 */
WORD *cargo_cursor;		/* D:926A */
WORD *cargo_end;		/* D:926E */
WORD *cargo_inv[4];		/* D:9272 */
BYTE cargo_cur;		/* D:9282 */
BYTE cargo_no_merge;		/* D:9283 */
BYTE cargo_datebuf[12];		/* D:9284 */
WORD *cargo_first[2];		/* D:9290 */
WORD *cargo_last[2];		/* D:9298 */
WORD *cargo_pcur[3];		/* D:92A0 */
BYTE cargo_listinv[2];		/* D:92AC */
BYTE cargo_panelist[2];		/* D:92AE */
BYTE cargo_to_tv;		/* D:92B0 */
BYTE cargo_to_tv_pad;		/* D:92B1 alignment */
WORD cargo_row;		/* D:92B2 */
WORD cargo_nrows;		/* D:92B4 */
WORD cargo_ybot;		/* D:92B6 */
BYTE cargo_rowkind[2];		/* D:92B8 */
BYTE cargo_active;		/* D:92BA */
BYTE cargo_active_pad;		/* D:92BB alignment */
WORD cargo_rows;		/* D:92BC */
WORD cargo_cols;		/* D:92BE */
WORD cargo_top;		/* D:92C0 */
WORD cargo_bot;		/* D:92C2 */
WORD cargo_left;		/* D:92C4 */
WORD cargo_right;		/* D:92C6 */
WORD cargo_y3;		/* D:92C8 */
BYTE egg_prompt;		/* D:92CA */
BYTE egg_armed;		/* D:92CB */
struct artrec *artifact_iter;		/* D:92CC */
WORD flare_date;		/* D:92D0 */
UBYTE *creature_class_tab;		/* D:92D2 */
UBYTE *creature_aux_tab;		/* D:92D6 */
UBYTE *creature_species;		/* D:92DA */
BYTE *box_bitmap;		/* D:92DE */
WORD *box_index;		/* D:92E2 */
UBYTE *box_records;		/* D:92E6 */
UBYTE *box_end;		/* D:92EA */
BYTE box_end_spare[8];		/* D:92EE never referenced */
WORD panel_list_kind;		/* D:92F6 */
WORD list_sel;		/* D:92F8 */
WORD list_sel2;		/* D:92FA */
BYTE want_starmap;		/* D:92FC */
BYTE want_starmap_pad;		/* D:92FD alignment */
WORD last_mode;		/* D:92FE */
BYTE refresh1302;		/* D:9300 */
BYTE refresh1303;		/* D:9301 */
BYTE refresh1304;		/* D:9302 */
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
UBYTE *tv_buf1;		/* D:9312 */
UBYTE *tv_buf2;		/* D:9316 */
BYTE cur_menu;		/* D:931A */
BYTE sensor_target;		/* D:931B */
BYTE fuel_out;		/* D:931C */
BYTE fuel_out_pad;		/* D:931D alignment */
BYTE fuel_out_spare[4];		/* D:931E never referenced */
BYTE reply_no;		/* D:9322 */
BYTE reply_yes;		/* D:9323 */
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
UWORD songoff[37];		/* D:9356 */
WORD tcurgrp;		/* D:93A0 */
WORD tsavgrp;		/* D:93A2 */
BYTE *tdtable;		/* D:93A4 */
WORD splitrows;		/* D:93A8 */
LONG dbsize;		/* D:93AA */
BYTE tmform[4];		/* D:93AE */
BYTE tmmask[256];		/* D:93B2 */
BYTE tmplane[4][64];		/* D:94B2 */
BYTE *grpaddr[17];		/* D:95B2 */
BYTE grpname[16][14];		/* D:95F6 */
BYTE grpslot[16];		/* D:96D6 */
BYTE grplru[16];		/* D:96E6 */
WORD grpnum;		/* D:96F6 */
BYTE *grpend;		/* D:96F8 */
WORD wrslot;		/* D:96FC */
BYTE *glbdest;		/* D:96FE */
WORD glbpart;		/* D:9702 */
WORD glbsize;		/* D:9704 */
struct dlgitem dlgitems[24];		/* D:9706 */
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
BYTE gmldown;		/* D:9A3E */
BYTE gmrdown;		/* D:9A3F */
BYTE gmldbl;		/* D:9A40 */
BYTE gmrdbl;		/* D:9A41 */
WORD gmsavey;		/* D:9A42 */
WORD gmsavex;		/* D:9A44 */
WORD gmdrawn;		/* D:9A46 */
WORD gmsvcnt;		/* D:9A48 */
WORD gmhide;		/* D:9A4A */
BYTE gmouse[516];		/* D:9A4C */
BYTE gmimage[256];		/* D:9C50 */
UWORD gmsvofs;		/* D:9D50 */
LONG *kbdvbas;		/* D:9D52 */
LONG oldmvec;		/* D:9D56 */
WORD mvsaved;		/* D:9D5A */
WORD mvslot;		/* D:9D5C */
LONG mvfunc;		/* D:9D5E */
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
WORD stpal[16];		/* D:9DA0 */
ULONG snd_size;		/* D:9DC0 */
char *snd_data;		/* D:9DC4 */
BYTE snd_period;		/* D:9DC8 */
BYTE snd_period_pad;		/* D:9DC9 alignment */
WORD nflops;		/* D:9DCA */
BYTE *_sbufp;		/* D:9DCC */
WORD _ungotc;		/* D:9DD0 */
WORD ops_curmsg;		/* D:9DD2 */
WORD bldg_dwell;		/* D:9DD4 */
WORD bldg_hover;		/* D:9DD6 */
WORD pers_cur;		/* D:9DD8 */
BYTE pers_wide;		/* D:9DDA */
BYTE pers_wide_pad;		/* D:9DDB alignment */
WORD skillok[6];		/* D:9DDC */
BYTE shipbuying;		/* D:9DE8 */
BYTE shipbuying_pad;		/* D:9DE9 alignment */
BYTE scan_valid;		/* D:9DEA */
BYTE scan_valid_pad;		/* D:9DEB alignment */
WORD fuel_burn;		/* D:9DEC */
WORD saved_mode;		/* D:9DEE */
UBYTE shot_count[2];		/* D:9DF0 */
BYTE fire_flag;		/* D:9DF2 */
BYTE fire_flag_pad;		/* D:9DF3 alignment */
WORD fire_time;		/* D:9DF4 */
UBYTE nshot;		/* D:9DF6 */
BYTE nshot_pad;		/* D:9DF7 alignment */
UWORD cur_shot;		/* D:9DF8 */
struct shot shots[21];		/* D:9DFA */
BYTE laser_flag;		/* D:9F9E */
BYTE laser_deflect;		/* D:9F9F */
BYTE combat_flag_unused;		/* D:9FA0 */
BYTE combat_flag_unused_pad;		/* D:9FA1 alignment */
BYTE *commmem;		/* D:9FA2 */
BYTE *commmem2;		/* D:9FA6 */
WORD player_str;		/* D:9FAA */
WORD comm_officer_race;		/* D:9FAC */
BYTE comm_just_hailed;		/* D:9FAE */
BYTE comm_awaiting_statement;		/* D:9FAF */
struct cdesc *comm_desc;		/* D:9FB0 */
struct phrase *comm_last_spoken_alt;		/* D:9FB4 */
UBYTE hy_px;		/* D:9FB8 */
UBYTE hy_py;		/* D:9FB9 */
UBYTE hy_vx;		/* D:9FBA */
UBYTE hy_vy;		/* D:9FBB */
BYTE hy_mark;		/* D:9FBC */
BYTE hy_mark_pad;		/* D:9FBD alignment */
WORD hy_clkx;		/* D:9FBE */
WORD hy_clky;		/* D:9FC0 */
BYTE hy_prev_neb;		/* D:9FC2 */
BYTE hy_prev_neb_pad;		/* D:9FC3 alignment */
UBYTE *mapptr;		/* D:9FC4 */
WORD viewx;		/* D:9FC8 */
WORD viewy;		/* D:9FCA */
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
WORD st[96];		/* D:9FF4 */
WORD warpspread;		/* D:A0B4 */
WORD warplimit;		/* D:A0B6 */
WORD warprange;		/* D:A0B8 */
WORD wleft;		/* D:A0BA */
WORD wright;		/* D:A0BC */
WORD wtop;		/* D:A0BE */
WORD wbot;		/* D:A0C0 */
WORD wcx;		/* D:A0C2 */
WORD wcy;		/* D:A0C4 */
BYTE (*notepad)[39];		/* D:A0C6 */
WORD padrow;		/* D:A0CA */
WORD padcol;		/* D:A0CC */
WORD padline;		/* D:A0CE */
BYTE padblink;		/* D:A0D0 */
BYTE padblink_pad;		/* D:A0D1 alignment */
WORD startile;		/* D:A0D2 */
WORD skycolor_var;		/* D:A0D4 */
WORD planets[8];		/* D:A0D6 */
WORD orbx[8];		/* D:A0E6 */
WORD orby[8];		/* D:A0F6 */
WORD orba[8];		/* D:A106 */
WORD orbb[8];		/* D:A116 */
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
BYTE tvwalking;		/* D:A13E */
BYTE tvwalking_pad;		/* D:A13F alignment */
WORD tvdir;		/* D:A140 */
WORD cruisesave;		/* D:A142 */
WORD curx;		/* D:A144 */
WORD cury;		/* D:A146 */
WORD prevx;		/* D:A148 */
WORD prevy;		/* D:A14A */
BYTE prevy_spare[2];		/* D:A14C never referenced */
WORD nspecial;		/* D:A14E */
WORD shotr;		/* D:A150 */
WORD shotc;		/* D:A152 */
WORD tvc;		/* D:A154 */
WORD tvr;		/* D:A156 */
WORD crr;		/* D:A158 */
WORD crc;		/* D:A15A */
WORD curacre;		/* D:A15C */
struct acreobj *curobj;		/* D:A15E */
struct species *cursp;		/* D:A162 */
WORD nbacre0;		/* D:A166 */
WORD nbacre1;		/* D:A168 */
WORD nbacre2;		/* D:A16A */
WORD nbacre3;		/* D:A16C */
WORD nbval1;		/* D:A16E */
WORD nbval2;		/* D:A170 */
WORD nbval3;		/* D:A172 */
BYTE nbval3_spare[2];		/* D:A174 never referenced */
WORD heal_rate;		/* D:A176 */
BYTE on_foot;		/* D:A178 */
BYTE on_foot_pad;		/* D:A179 alignment */
WORD tv_fuel;		/* D:A17A */
BYTE marker_color;		/* D:A17C */
BYTE marker_color_pad;		/* D:A17D alignment */
BYTE starrec[12];		/* D:A17E */
BYTE planrec[30];		/* D:A18A */
struct star *curstar;		/* D:A1A8 */
struct planet *curplanet;		/* D:A1AC */
WORD cur_planet_num;		/* D:A1B0 */
WORD planseed_x;		/* D:A1B2 */
UBYTE curplanet_rec[12];		/* D:A1B4 */
UBYTE curstar_rec[12];		/* D:A1C0 */
UBYTE gsdata[1];		/* D:A1CC */
UBYTE gs_sub;		/* D:A1CD */
BYTE gs_walk_y;		/* D:A1CE */
BYTE gs_walk_x;		/* D:A1CF */
UBYTE gs_engine;		/* D:A1D0 */
UBYTE eng_hp;		/* D:A1D1 */
UBYTE gs_shield;		/* D:A1D2 */
UBYTE gs_shield_cond;		/* D:A1D3 */
UBYTE gs_armor;		/* D:A1D4 */
UBYTE gs_armor_cond;		/* D:A1D5 */
UBYTE gs_missile;		/* D:A1D6 */
UBYTE gs_missile_cond;		/* D:A1D7 */
UBYTE laser_class;		/* D:A1D8 */
UBYTE gs_laser_cond;		/* D:A1D9 */
UBYTE gs_pods;		/* D:A1DA */
UBYTE comm_hp;		/* D:A1DB */
BYTE gs_ship_crew[568];		/* D:A1DC +0x010: ship name (GS_SHIPNAME), credits (GS_CREDITS), the crew records (GS_CREW) */
WORD capt_slot[1];		/* D:A414 */
WORD sci_slot;		/* D:A416 */
WORD crew_nav;		/* D:A418 */
WORD engineer_off;		/* D:A41A */
WORD comm_officer_slot;		/* D:A41C */
WORD doctor_off;		/* D:A41E */
BYTE gs_bank_ledger[72];		/* D:A420 +0x254: the bank ledger (GS_TRANS, NTRANS entries of TR_SIZE) */
UBYTE bank_count;		/* D:A468 */
BYTE gs_tv_lost;		/* D:A469 */
WORD game_time;		/* D:A46A */
BYTE gs_artifact_area[706];		/* D:A46C +0x2A0: Operations message numbers (gs_msgnext, gs_msghigh), the artifact table (GS_ARTIFACTS), the analysed bits (GS_ANALYSED) */
WORD bank_date;		/* D:A72E */
UBYTE gal_x;		/* D:A730 */
UBYTE gal_y;		/* D:A731 */
WORD armor;		/* D:A732 */
WORD shield_energy;		/* D:A734 */
UBYTE gs_sensor_cond;		/* D:A736 */
BYTE colony_free;		/* D:A737 */
BYTE gs_cargo_lists[1512];		/* D:A738 +0x56C: the depot and hold cargo lists (GS_DEPOT, GS_HOLD) */
BYTE weapons_armed;		/* D:AD20 */
BYTE shields_up;		/* D:AD21 */
BYTE enc_visible;		/* D:AD22 */
UBYTE clock_hour;		/* D:AD23 */
UBYTE heading;		/* D:AD24 */
UBYTE planet_orbit;		/* D:AD25 */
WORD savex;		/* D:AD26 */
WORD savey;		/* D:AD28 */
BYTE gs_sys_spare[12];		/* D:AD2A +0xB5E: never addressed */
BYTE in_nebula;		/* D:AD36 */
BYTE gs_dock;		/* D:AD37 */
WORD visit1;		/* D:AD38 */
WORD visit2;		/* D:AD3A */
WORD visit3;		/* D:AD3C */
UBYTE visplan1;		/* D:AD3E */
UBYTE visplan2;		/* D:AD3F */
UBYTE visplan3;		/* D:AD40 */
BYTE game_won;		/* D:AD41 */
BYTE gs_planet_evals[382];		/* D:AD42 +0xB76: the planet evaluation records (GS_EVAL) and their done bits (GS_EVALDONE) */
WORD enddate;		/* D:AEC0 */
BYTE gs_encounter_area[1278];		/* D:AEC2 +0xCF6: the encounter instances (GS_ENCOUNTERS) and the first race attitudes (GS_ATTITUDE) */
UBYTE ally_flags1;		/* D:B3C0 */
UBYTE ally_flags2;		/* D:B3C1 */
BYTE gs_gates_phrases_notes[2148];		/* D:B3C2 +0x11F6: the other race attitudes, the flux gate bits (GS_FLUXGATES), the phrase usage counters (GS_PHRASE_USES), the notepad (GS_NOTEPAD), the debt (GS_DEBT) */
WORD site_lon;		/* D:BC26 */
WORD site_lat;		/* D:BC28 */
BYTE comm_mechan_pacified;		/* D:BC2A */
BYTE comm_orbit_granted;		/* D:BC2B */
BYTE engine_off;		/* D:BC2C */
BYTE shield_off;		/* D:BC2D */
BYTE miss_off;		/* D:BC2E */
BYTE laser_off;		/* D:BC2F */
BYTE comm_off;		/* D:BC30 */
BYTE sens_off;		/* D:BC31 */
BYTE gs_repair_requests[14];		/* D:BC32 +0x1A66: repair requests (GS_REPAIR + 2 * component) */
BYTE hidecoordsf;		/* D:BC40 */
BYTE egg_fired;		/* D:BC41 */
BYTE gs_unused_tail[394];		/* D:BC42 +0x1A76: never addressed (the block is saved whole) */
struct enctype enctypes[51];		/* D:BDCC */
struct encinst *encinst;		/* D:BE98 */
WORD enc_cur_type;		/* D:BE9C */
WORD enc_cur_inst;		/* D:BE9E */
BYTE cargo_action;		/* D:BEA0 */
BYTE cargo_action_pad;		/* D:BEA1 alignment */
WORD tv_x;		/* D:BEA2 */
WORD tv_y;		/* D:BEA4 */
WORD shipmx;		/* D:BEA6 */
WORD shipmy;		/* D:BEA8 */
BYTE *desctext;		/* D:BEAA */
BYTE enc_hyper;		/* D:BEAE */
BYTE enc_hyper_pad;		/* D:BEAF alignment */
WORD bridge_unused_word;		/* D:BEB0 */
UBYTE elevmap[1200];		/* D:BEB2 */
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
struct slot sndslot[5];		/* D:C386 */
WORD cursong;		/* D:C3CC */
BYTE clickon;		/* D:C3CE */
BYTE clickon_pad;		/* D:C3CF alignment */
LONG (*idleptr)();		/* D:C3D0 */
struct tlbh tlbhdr[8];		/* D:C3D4 */
LONG toffset[8][97];		/* D:C424 */
struct dlgitem *dlgbase;		/* D:D044 */
BYTE *scrdraw;		/* D:D048 */
BYTE *scralt;		/* D:D04C */
BYTE ismono;		/* D:D050 */
BYTE iscolor;		/* D:D051 */
BYTE *drawadr;		/* D:D052 */
BYTE drawadr_spare[16];		/* D:D056 never referenced */
UWORD nplanes;		/* D:D066 */
UWORD linewds;		/* D:D068 */
BYTE _savsp[4];		/* D:D06A */
BYTE SysBase[4];		/* D:D06E */
BYTE DOSBase[56];		/* D:D072 */
struct alien aliens[25];		/* D:D0AA */
struct vessel vtypes[4];		/* D:D302 */
WORD nalien;		/* D:D35A */
struct star *hy_stars;		/* D:D35C */
struct nebula *hy_neb;		/* D:D360 */
struct flux *hy_flux;		/* D:D364 */
BYTE *hyper_planets;		/* D:D368 */
BYTE ship_cloak;		/* D:D36C */
BYTE cur_alien;		/* D:D36D */
BYTE shot_done[20];		/* D:D36E */
WORD alien_str;		/* D:D382 */
BYTE al_state[26];		/* D:D384 */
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
BYTE comm_alien_name[15];		/* D:D3BA */
BYTE comm_alien_ship_name[1];		/* D:D3C9 */
BYTE comm_alien_ship_name_spare[14];		/* D:D3CA never referenced */
BYTE comm_captain_name[15];		/* D:D3D8 */
BYTE comm_ship_name[1];		/* D:D3E7 */
BYTE comm_ship_name_spare[14];		/* D:D3E8 never referenced */
BYTE comm_question_react[1];		/* D:D3F6 */
BYTE comm_statement_react;		/* D:D3F7 */
BYTE comm_alien_distress;		/* D:D3F8 */
BYTE comm_scan_announced;		/* D:D3F9 */
BYTE comm_awaiting_answer;		/* D:D3FA */
BYTE comm_flagged_mood1_latch;		/* D:D3FB */
BYTE comm_alien_speaking;		/* D:D3FC */
BYTE comm_aliens_armed;		/* D:D3FD */
BYTE comm_aliens_shielded;		/* D:D3FE */
BYTE comm_alien_has_syllables;		/* D:D3FF */
struct commrec *player_rec;		/* D:D400 */
struct commrec *cm_tab;		/* D:D404 */
struct phrase *player_list;		/* D:D408 */
struct phrase *alien_list;		/* D:D40C */
struct phrase *cm_cur;		/* D:D410 */
BYTE *comm_question_alt;		/* D:D414 */
BYTE cm_shield_warned;		/* D:D418 */
BYTE cm_weapon_warned;		/* D:D419 */
BYTE cm_weapon_warned_spare[2];		/* D:D41A never referenced */
UBYTE hy_cx;		/* D:D41C */
UBYTE hy_cy;		/* D:D41D */
BYTE hy_sx;		/* D:D41E */
BYTE hy_sy;		/* D:D41F */
BYTE hy_redraw;		/* D:D420 */
BYTE hy_redraw_pad;		/* D:D421 alignment */
BYTE marker_hidden;		/* D:D422 */
BYTE marker_hidden_pad;		/* D:D423 alignment */
WORD acrex;		/* D:D424 */
WORD acrey;		/* D:D426 */
WORD oldrow;		/* D:D428 */
WORD oldcol;		/* D:D42A */
BYTE pickup_busy;		/* D:D42C */
BYTE pickup_busy_pad;		/* D:D42D alignment */
BYTE pickup_busy_spare[2];		/* D:D42E never referenced */
