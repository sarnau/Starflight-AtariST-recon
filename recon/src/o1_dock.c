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
#include "sndfrq.h"

/*
 * o1_dock_code: the security code of the launch procedure (the copy protection: a code-sheet lookup).
 *
 * Original: O01.OVL hunk 3, O1:0xDD56..0xE072 (796 bytes, six functions).  Compiled with +S: the string
 * literals are in the data hunk (D:5CE1..D:5D6E), pooled per source file in order of use.
 *
 * A random place (0..23), artifact (0..23) and race (0..8) are shown from the tables and the player has to type the code
 * printed on the code sheet: ((c-1)*c + n*(n+1) + 0x25) mod 0x133 with n = (a-b) mod 24.
 *
 *   O1:0DD56  parsecode   decimal string to number, -1 if there is a non-digit
 *   O1:0DDDE  codereq     print " Security Code for:" and the three names
 *   O1:0DE3E  codeconf    "Verifying", "Code Entered:", "Confirm?" -> yes/no
 *   O1:0DE9C  readcode    read the code number until it is numeric and confirmed
 *   O1:0DF40  codehash    the expected code for three indices
 *   O1:0DFAA  seccheck    ask twice at most; -1 if the code is right
 */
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

/* the code wheel (docs/copy-protection.md): a place, an artifact and a race give a code, compared modulo CW_MOD */
#define CW_PLACES	24		/* placename[]; the artifact ring has as many (artiname[]) */
#define CW_RACES	9		/* code_racename[] */
#define CW_ADD		37		/* codehash: (c (c - 1) + n (n + 1) + CW_ADD) % CW_MOD */
#define CW_MOD		307
#define CW_DIGITS	6		/* the digits the player may type */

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

VOID readcode(place, artifact, race, out)
WORD place, artifact, race;
LONG *out;
{
	BYTE buf[CW_DIGITS + 1];
	BYTE bad;

	tw_printf("\n");
	tw_printf("Request");
	do {
		do {
			codereq(place, artifact, race);
			tw_reset_line_count();
			tw_printf("\n");
			tw_input("Code:", buf, CW_DIGITS);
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
		n = place - artifact + CW_PLACES;
	else
		n = place - artifact;
	t = n;
	t++;
	t = t * n;
	n = (race - 1) * race + t;
	return (n + CW_ADD) % CW_MOD;
}

#if SF_NO_CODEWHEEL
BYTE seccheck()				/* sf.h: no code wheel; accepted without a question */
{
	return (-1);
}
#else
BYTE seccheck()
{
	WORD place, artifact, race;
	LONG code;

	place = rand(CW_PLACES);
	artifact = rand(CW_PLACES);
	race = rand(CW_RACES);
	readcode(place, artifact, race, &code);
	code = code % CW_MOD;
	if (codehash(place, artifact, race) != code) {
		if (!confirm("Are you sure?")) {
			readcode(place, artifact, race, &code);
			code = code % CW_MOD;
			if (codehash(place, artifact, race) != code)
				return 0;
			else
				return -1;
		} else
			return 0;
	} else
		return -1;
}
#endif

/*
 * o1_dock_gfx: the star streak effect ("warp") of the launch, and the pulsing rectangles.
 *
 * Original: O01.OVL hunk 3, O1:0xE072..0xE4E4 (1138 bytes, five functions, no strings).
 * The streaks are in a table of 4-word records st[i + SK_*] (i = 0, 4 .. 88: NSTREAKS streaks, port.h): the depth (it counts
 * down by the speed each step and the streak restarts at 0), the y / x velocity, the colour.  A streak
 * is drawn as a 2x2 pixel dot at (centre + velocity / depth) and restarts when it leaves the view rectangle (wleft..wright,
 * wtop..wbot) or when its depth runs out.
 *
 *   O1:0E072  streakinit   restart streak i, variant A (fast, at depth 2..18)
 *   O1:0E144  streakinitb  restart streak i, variant B (slow, depth 40 or 60..84)
 *   O1:0E236  streakstep   move and draw one streak; restart it when it left the view
 *   O1:0E346  launch_countdown       the launch countdown 5 .. 1: large digit, small digit, a dot, a beep each
 *   O1:0E42A  warpfx       the warp effect for four seconds: falling tone, streaks
 */
#define LAST_STREAK	((NSTREAKS - 1) * STREAK_WORDS)	/* the index of the last record */


VOID streakinit(i)
WORD i;
{
	register WORD k;

	st[i + SK_DEPTH] = rand(17) + 2;
	if (rand(11) == 1)
		st[i + SK_COLOUR] = rand(16);
	else
		st[i + SK_COLOUR] = 1;
	if (warpspread > warplimit)
		warpspread -= 7;
	k = warpspread << 1;
	st[i + SK_VY] = rand(k) - warpspread;
	st[i + SK_VX] = rand(k) - warpspread;
}

VOID streakinitb(i)
WORD i;
{
	WORD k;

	if (rand(22) >> 1 == 1)
		st[i + SK_DEPTH] = 40;
	else
		st[i + SK_DEPTH] = rand(25) + 60;
	k = warprange << 1;
	st[i + SK_VY] = rand(k) - warprange;
	st[i + SK_VX] = rand(k) - warprange;
	if (rand(22) >> 1 == 1)
		st[i + SK_COLOUR] = rand(16);
	else
		st[i + SK_COLOUR] = 1;
}

VOID streakstep(i, cx, cy, speed)
WORD i, cx, cy, speed;
{
	register WORD *p;
	WORD u, v, v1, u1;
	BYTE clip;

	p = &st[i + SK_DEPTH];
	clip = 0;
	u = st[i + SK_VX] / *p + cx;
	if (u < wleft) {
		u = wleft;
		clip = -1;
	} else if (u > wright) {
		u = wright;
		clip = -1;
	}
	v = st[i + SK_VY] / *p + cy;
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
	fillrec(v, u, v1, u1, st[i + SK_COLOUR]);
	*p -= speed;
	if (*p == 0 || clip)
		streakinit(i);
}

VOID launch_countdown(y, x)
WORD y, x;
{
	WORD i;

	scrcopy();
	setshow(0);
	for (i = 4; i >= 0; i--) {
		Tdraw(y, x, TG_LAUNCH, i + LAUNCH_DIGIT);
		scrflip();
		sndfrq(SV_A, PLAT(536, 854), SND_FULL);
		ticwait(4);
		snd_mute_all();
		Tdraw(y, x, TG_LAUNCH, i + LAUNCH_DIGIT_S);
		scrflip();
		ticwait(3);
		Tdraw(y, x, TG_LAUNCH, LAUNCH_DOT);
		scrflip();
		ticwait(2);
		fillrec(y - 2, x - 2, y + 4, x + 2, CLR_BLACK);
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

	col = gs.in_nebula ? CLR_LTGREEN : CLR_BLACK;
	Tmouse(TG_ALWAYS, AL_BUSY);
	setshow(0);
	mainview_clip();
	f = rand(PLAT(536, 854)) + PLAT(1072, 1708);
	end = timrd() + 360;		/* 4.8 s */
	while (timrd() <= end) {
		sndfrq(SV_A, (WORD) f, SND_FULL);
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
 *   O1:0E4E4  dockanim     Closing Docking Bay Doors: the doors slide together over a star field
 *   O1:0E5E0  doorsopen    the doors slide apart in front of the streak background
 *   O1:0E6A4  streakview   the streak view rectangle (from the main area) and the first streaks
 *   O1:0E73E   streakview_inset the same, after shrinking the rectangle (dead: the call recomputes it)
 *   O1:0E792  doorsclosed  draw both closed doors
 *   O1:0E7CE  prelaunch    "Pre-Launch procedures complete." "Standing by to initiate launch."
 *   O1:0E812  launchdoors  Opening Docking Bay Doors, Commencing Launch Sequence, Leaving Starport
 *   O1:0E874  dock_nop         empty
 *   O1:0E87C  dock_launch  the launch sequence; with the flag it runs the security check first (gs.police_alert set: check failed)
 */
VOID streakview_inset();

VOID dockanim()
{
	LONG t;
	WORD i;

	TLoad(DISK_FLIGHT, "launch", TG_LAUNCH);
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
	sndfrq(SV_A, PLAT(3216, 5112), SND_FULL);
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
	warprange = (wbot - wcy) * 67;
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
	sndfrq(SV_A, PLAT(3216, 5112), SND_FULL);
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
	TLoad(DISK_FLIGHT, "launch", TG_LAUNCH);
	if (check) {
		prelaunch();
		dlghit();
		if (!seccheck()) {
			dlghit();
			gs.police_alert = -1;
		} else
			gs.police_alert = 0;
	}
	launchdoors();
	warpfx();
	kbtime(10);
	tw_printf("Starport Clear.\n");
	kbtime(7);
	tw_printf("Standing By To Leave Orbit.\n");
	Tfree(TG_LAUNCH);
}
