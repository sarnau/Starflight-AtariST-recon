/*
 * o1_dock.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: o1_dock_code, o1_dock_gfx, o1_dock_launch.
 */
#include "sf.h"
#include "sys.h"
#include "txt.h"
#include "gfx.h"
#include "snd.h"
#include "gs.h"
#include "port.h"
#include "dlgitem.h"
#include "planet.h"
#include "enc.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

/*
 * o1_dock_code: the security code of the launch procedure (the copy protection: a code-sheet lookup).
 *
 * Original: O01.OVL hunk 3, O1:0xDD56..0xE072 (796 bytes, six functions).  Compiled with +S: the string
 * literals are in the data hunk (D:5CE1..D:5D6E), pooled per source file in order of use.
 *
 * A random place (0..23), artifact (0..23) and race (0..8) are shown from the tables and the player has to type the code
 * printed on the code sheet: ((c-1)*c + n*(n+1) + 0x25) mod 0x133 with n = (a-b) mod 24.
 *
 *   O1:0DD56  parsecode   decimal string to number, -1 if there is a non-digit          (Ghidra: dock_parse_code)
 *   O1:0DDDE  codereq     print " Security Code for:" and the three names              (dock_print_code_request)
 *   O1:0DE3E  codeconf    "Verifying", "Code Entered:", "Confirm?" -> yes/no            (dock_confirm_code)
 *   O1:0DE9C  readcode    read the code number until it is numeric and confirmed        (dock_read_code)
 *   O1:0DF40  codehash    the expected code for three indices                           (dock_code_hash)
 *   O1:0DFAA  seccheck    ask twice at most; -1 if the code is right                    (dock_security_check)
 */
/* data moved here from the data-only modules of the relink */
/* D:5948 442 bytes */
BYTE *artiname[] = {
	" Dodecahedron",
	" Black Box",
	" Mobius Device",
	" Crystal Orb",
	" Frightening Apparatus",
	" Rod Device",
	" Red Cylinder",
	" Rubber Widget",
	" Throbbing Mass",
	" Surprising Utensil",
	" Wee Green Blobbie",
	" Tesseract",
	" Whining Orb",
	" Bladed Toy",
	" Nice Thing",
	" Ellipsoid",
	" Humming Gizzy",
	" Glowing Disk",
	" Black Egg",
	" Amazing Artifact",
	" Shimmering Ball",
	" Flat Device",
	" Blue Bauble",
	" Crystal Cone"
};

/* D:5B02 361 bytes */
BYTE *placename[] = {
	" Arth",
	" Thoss/Eleran",
	" Harrison's Base",
	" Sphexi",
	" Spewta",
	" Earth",
	" Mardan 2",
	" New Scotland",
	" Koann 3",
	" Heaven",
	" Uhlek Brain World",
	" Gaal",
	" Akteron",
	" Nirvana",
	" The Staff",
	" The Cross",
	" Pythagoras",
	" The 4 Seedlings",
	" The Axe",
	" City Of The Ancients",
	" Mars",
	" Crystal Planet",
	" Elan",
	" Votiputox"
};

/* data moved here from the data-only modules of the relink */
/* D:5C6C 117 bytes */
BYTE *code_racename[] = {
	" Velox",
	" Thrynn",
	" Elowan",
	" Mechans",
	" Spemin",
	" Gazurtoid",
	" Uhlek",
	" Minstrels",
	" Mysterions"
};

extern BYTE *placename[];		/* D:5B02 */
extern BYTE *artiname[];		/* D:5948 */


LONG parsecode(s)
BYTE *s;
{
	BYTE c;
	BYTE *p;
	BYTE *end;
	LONG v;

	for (end = s; *end; end++)
		;
	v = 0;
	for (p = s; p < end;) {
		c = *p++;
		if (c >= '0' && c <= '9' && c < ':')
			v = c + v * 10 - '0';
		else {
			v = -1;
			break;
		}
	}
	return v;
}

VOID codereq(place, artifact, race)
WORD place, artifact, race;
{
	tw_reset_line_count();
	tw_printf(" Security Code for:\n");
	tw_printf("%s\n", placename[place]);
	tw_printf("%s\n", artiname[artifact]);
	tw_printf("%s\n", code_racename[race]);
}

BYTE codeconf(place, artifact, race, code)
WORD place, artifact, race;
LONG code;
{
	tw_printf("\nVerifying");
	codereq(place, artifact, race);
	tw_reset_line_count();
	tw_printf("\n");
	tw_printf("Code Entered:  %l", code);
	tw_reset_line_count();
	if (!confirm("  Confirm?")) {
		tw_clear();
		tw_printf("Re-Enter");
		return 0;
	}
	return -1;
}

BYTE readcode(place, artifact, race, out)
WORD place, artifact, race;
LONG *out;
{
	BYTE buf[7];
	BYTE bad;

	tw_printf("\n");
	tw_printf("Request");
	do {
		do {
			codereq(place, artifact, race);
			tw_reset_line_count();
			tw_printf("\n");
			tw_input("Code:", buf, 6);
			*out = parsecode(buf);
			if (*out < 0) {
				tw_printf("Please Use Numbers Only.\n");
				kbtime(5);
				bad = -1;
			} else
				bad = 0;
		} while (bad);
	} while (!codeconf(place, artifact, race, *out));
}

LONG codehash(place, artifact, race)
WORD place, artifact, race;
{
	WORD n, t;

	if (place < artifact)
		n = place - artifact + 24;
	else
		n = place - artifact;
	t = n;
	t++;
	t = t * n;
	n = (race - 1) * race + t;
	return (n + 37) % 307;
}

BYTE seccheck()
{
	WORD place, artifact, race;
	LONG code;

	place = rand(24);
	artifact = rand(24);
	race = rand(9);
	readcode(place, artifact, race, &code);
	code = code % 307;
	if (codehash(place, artifact, race) != code) {
		if (!confirm("Are you sure?")) {
			readcode(place, artifact, race, &code);
			code = code % 307;
			if (codehash(place, artifact, race) != code)
				return 0;
			else
				return -1;
		} else
			return 0;
	} else
		return -1;
}

/*
 * o1_dock_gfx: the star streak effect ("warp") of the launch, and the pulsing rectangles.
 *
 * Original: O01.OVL hunk 3, O1:0xE072..0xE4E4 (1138 bytes, five functions, no strings).
 * The streaks are in a table of 4-word records st[i..i+3] (i = 0, 4 .. 0x58: 23 streaks): st[i] the depth (it counts down
 * by the speed each step and the streak restarts at 0), st[i+1] / st[i+2] the y / x velocity, st[i+3] the colour.  A streak
 * is drawn as a 2x2 pixel dot at (centre + velocity / depth) and restarts when it leaves the view rectangle (wleft..wright,
 * wtop..wbot) or when its depth runs out.
 *
 *   O1:0E072  streakinit   restart streak i, variant A (fast, at depth 2..18)              (Ghidra: gfx_fn_e072_o1)
 *   O1:0E144  streakinitb  restart streak i, variant B (slow, depth 40 or 60..84)          (gfx_fn_e144_o1)
 *   O1:0E236  streakstep   move and draw one streak; restart it when it left the view      (gfx_warp_streak_step)
 *   O1:0E346  launch_countdown       the launch countdown 5 .. 1: large digit, small digit, a dot, a beep each        (gfx_fn_e346_o1)
 *   O1:0E42A  warpfx       the warp effect for four seconds: falling tone, streaks         (gfx_warp_effect)
 */
extern WORD st[];		/* D:9FF4 the streak table: NSTREAKS records of STREAK_WORDS words (depth, x, y, colour) */
#define STREAK_WORDS	4
#define NSTREAKS	23
#define LAST_STREAK	((NSTREAKS - 1) * STREAK_WORDS)	/* the index of the last record */


VOID streakinit(i)
WORD i;
{
	register WORD k;

	st[i] = rand(17) + 2;
	if (rand(11) == 1)
		st[i + 3] = rand(16);
	else
		st[i + 3] = 1;
	if (warpspread > warplimit)
		warpspread -= 7;
	k = warpspread << 1;
	st[i + 1] = rand(k) - warpspread;
	st[i + 2] = rand(k) - warpspread;
}

VOID streakinitb(i)
WORD i;
{
	WORD k;

	if (rand(22) >> 1 == 1)
		st[i] = 40;
	else
		st[i] = rand(25) + 60;
	k = warprange << 1;
	st[i + 1] = rand(k) - warprange;
	st[i + 2] = rand(k) - warprange;
	if (rand(22) >> 1 == 1)
		st[i + 3] = rand(16);
	else
		st[i + 3] = 1;
}

VOID streakstep(i, cx, cy, speed)
WORD i, cx, cy, speed;
{
	register WORD *p;
	WORD u, v, v1, u1;
	BYTE clip;

	p = &st[i];
	clip = 0;
	u = st[i + 2] / *p + cx;
	if (u < wleft) {
		u = wleft;
		clip = -1;
	} else if (u > wright) {
		u = wright;
		clip = -1;
	}
	v = st[i + 1] / *p + cy;
	if (v < wtop) {
		v = wtop;
		clip = -1;
	} else if (v > wbot) {
		v = wbot;
		clip = -1;
	}
	v1 = v;
	v1++;
	u1 = u;
	u1++;
	fillrec(v, u, v1, u1, st[i + 3]);
	*p -= speed;
	if (*p == 0 || clip)
		streakinit(i);
}

VOID launch_countdown(a, b)
WORD a, b;
{
	WORD i;

	scrcopy();
	setshow(0);
	for (i = 4; i >= 0; i--) {
		Tdraw(a, b, TG_LAUNCH, i + LAUNCH_DIGIT);
		scrflip();
		sndfrq(0, 0x218, 0x7f);
		ticwait(4);
		snd_mute_all();
		Tdraw(a, b, TG_LAUNCH, i + LAUNCH_DIGIT_S);
		scrflip();
		ticwait(3);
		Tdraw(a, b, TG_LAUNCH, LAUNCH_DOT);
		scrflip();
		ticwait(2);
		fillrec(a - 2, b - 2, a + 4, b + 2, CLR_BLACK);
		scrflip();
		ticwait(5);
	}
	setshow(-1);
	snd_mute_all();
}

VOID warpfx()
{
	register WORD i;
	register LONG f;
	LONG end;
	WORD col;

	col = in_nebula ? 5 : 0;
	Tmouse(TG_ALWAYS, AL_BUSY);
	setshow(0);
	mainview_clip();
	f = rand(0x218) + 0x430;
	end = timrd() + 0x168;
	while (timrd() <= end) {
		sndfrq(0, (WORD) f, 0x7f);
		f = f * 63 >> 6;
		mainview_fill(col);
		for (i = 0; i <= LAST_STREAK; i += STREAK_WORDS)
			streakstep(i, wcx, wcy, 1);
		scrflip();
	}
	snd_mute_all();
	scrfull();
	scrcopy();
	setshow(-1);
}

/*
 * o1_dock_launch: docking and launch of the starport: the bay doors, the pre-launch messages, the launch.
 *
 * Original: O01.OVL hunk 3, O1:0xE4E4..0xE8F0 (1036 bytes, eleven functions).  Compiled with +S: the strings are
 * in the data hunk (D:5D6F..D:5E44), pooled per source file in order of use.  The tile group 3 holds the door tiles
 * (tile file "launch", resource 0x42); Tdraw(y, x, TG_LAUNCH, n) draws the door tile n; the doors move vertically.
 *
 *   O1:0E4E4  dockanim     Closing Docking Bay Doors: the doors slide together over a star field   (Ghidra: dock_docking_anim)
 *   O1:0E5E0  doorsopen    the doors slide apart in front of the streak background                 (dock_fn_e5e0_o1)
 *   O1:0E6A4  streakview   the streak view rectangle (from the main area) and the first streaks    (gfx_fn_e6a4_o1)
 *   O1:0E73E   streakview_inset the same, after shrinking the rectangle (dead: the call recomputes it)   (gfx_fn_e73e_o1)
 *   O1:0E792  doorsclosed  draw both closed doors                                                     (dock_draw_doors_closed)
 *   O1:0E7CE  prelaunch    "Pre-Launch procedures complete." "Standing by to initiate launch."        (dock_prelaunch_done)
 *   O1:0E812  launchdoors  Opening Docking Bay Doors, Commencing Launch Sequence, Leaving Starport   (dock_open_doors_launch)
 *   O1:0E874  dock_nop         empty                                                                        (dock_nop)
 *   O1:0E87C  dock_launch  the launch sequence; with the flag it runs the security check first (D:AD22 = check failed)
 *                                                                                                       (dock_launch)
 */
extern VOID streakinitb(), streakstep(), launch_countdown();
extern VOID streakview_inset(), doorsclosed();

VOID dockanim()
{
	LONG t;
	WORD i;

	TLoad('B', "launch", TG_LAUNCH);
	streakview_inset();
	tw_clear();
	tw_printf("Closing Docking Bay Doors\n");
	setshow(0);
	scrcopy();
	mainview_fill(CLR_BLACK);
	land_starfield(rand());
	scrflip();
	scrcopy();
	scrflip();
	sndfrq(0, 0xc90, 0x7f);
	TPallette(TG_LAUNCH, LAUNCH_PALETTE, 0);
	mainview_clip();
	t = timrd();
	i = 30;
	do {
		Tdraw(AT(36) - i, AT(4), TG_LAUNCH, LAUNCH_WARNING);
		Tdraw(i + AT(36), AT(4), TG_LAUNCH, LAUNCH_AIRLOCK);
		t += 14;
		while (t > timrd())
			idle_tick();
		scrflip();
	} while (--i >= 0);
	scrcopy();
	setshow(-1);
	Tnoclip();
	snd_mute_all();
	Tfree(TG_LAUNCH);
}

VOID doorsopen()
{
	LONG t;
	WORD i, j;

	setshow(0);
	scrcopy();
	mainview_clip();
	t = timrd();
	i = 1;
	do {
		mainview_fill(CLR_BLACK);
		for (j = 0; j <= LAST_STREAK; j += STREAK_WORDS)
			streakstep(j, wcx, wcy, 0);
		Tdraw(AT(36) - i, AT(4), TG_LAUNCH, LAUNCH_WARNING);
		Tdraw(i + AT(36), AT(4), TG_LAUNCH, LAUNCH_AIRLOCK);
		t += 14;
		while (t > timrd())
			idle_tick();
		scrflip();
	} while (++i <= 30);
	scrfull();
	setshow(-1);
}

VOID streakview()
{
	WORD i;

	scalexy(AT(6), AT(4), &wtop, &wleft);
	scalexy(AT(66), AT(76), &wbot, &wright);
	scalexy(AT(36), AT(76), &wcy, &wright);
	wcx = (wleft + wright) >> 1;
	warprange = (wbot - wcy) * 0x43;
	warplimit = (wbot - wcy) * 3;
	warpspread = warprange >> 1;
	for (i = 0; i <= LAST_STREAK; i += STREAK_WORDS)
		streakinitb(i);
}

VOID streakview_inset()
{
	scalexy(AT(6), AT(4), &wtop, &wleft);
	scalexy(AT(66), AT(76), &wbot, &wright);
	scalexy(AT(36), AT(76), &wcy, &wright);
	wright--;
	wbot--;
	streakview();
}

VOID doorsclosed()
{
	mainview_clip();
	Tdraw(AT(36), AT(4), TG_LAUNCH, LAUNCH_WARNING);
	Tdraw(AT(36), AT(4), TG_LAUNCH, LAUNCH_AIRLOCK);
	Tnoclip();
}

VOID prelaunch()
{
	streakview_inset();
	setshow(0);
	scrcopy();
	doorsclosed();
	TPallette(TG_LAUNCH, LAUNCH_PALETTE, -1, 0);
	setshow(-1);
	tw_printf("Pre-Launch procedures complete.\n");
	tw_printf("Standing by to initiate launch.\n");
}

VOID launchdoors()
{
	tw_clear();
	tw_printf("Opening Docking Bay Doors\n");
	sndfrq(0, 0xc90, 0x7f);
	doorsopen();
	snd_mute_all();
	tw_printf("Commencing Launch Sequence\n");
	kbtime(7);
	launch_countdown(AT(36), AT(40));
	tw_printf("Leaving Starport...\n");
	scrcopy();
	TPallette(TG_ALWAYS, AL_PALETTE, -1);
}

VOID dock_nop()
{
}

VOID dock_launch(check)
WORD check;
{
	TLoad('B', "launch", TG_LAUNCH);
	if (check) {
		prelaunch();
		dlghit();
		if (!seccheck()) {
			dlghit();
			police_alert = -1;
		} else
			police_alert = 0;
	}
	launchdoors();
	warpfx();
	kbtime(10);
	tw_printf("Starport Clear.\n");
	kbtime(7);
	tw_printf("Standing By To Leave Orbit.\n");
	Tfree(TG_LAUNCH);
}
