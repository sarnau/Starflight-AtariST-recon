/*
 * fileproc.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: fileproc, msg.
 */
#include "sf.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"

/*
 * fileproc: open/create/delete a file with a retry-on-error disk prompt.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11FEC..0x122BA (718 bytes, one function, inline strings).
 * Omega's fileact.c has a function of the same name and role but different code; Starflight's is a single function.
 *
 *   C:11FEC  fileproc(disk, name, mode, proc)
 *
 * disk is a disk letter ('A'..); it indexes drvmap[] (D:2AAA, bytes, 4 entries: which physical drive currently holds
 * that logical disk, 0 = use the name as given, else the drive letter is prefixed as "X:name").
 * mode (FA_*, sys.h): FA_READ read, FA_RECREATE open-then-recreate, FA_UPDATE read/write, FA_DELETE delete, FA_CREATE
 * create.  After Fopen/Fcreate the callback proc(fh) is called (if not NULL) and must return non-zero for success; then
 * the file is closed (and deleted for FA_DELETE).
 * On failure: "Disk read error"/"Disk write error" (msgfront), bonk, kbwait, and after two failed rounds a prompt
 * "Please put disk %c in the drive"; key Q quits (systerm, Pterm(1)), C cancels, ? reports Error("Problem on '%s'");
 * any other key retries with the next drive (drvmap[i] cycles 0,1,2; 2 = drive B only if drive_is_available(1)).
 * The USA build (SF_USA) asks "Please put the disk in the drive" without the letter and leaves the mouse pointer and the
 * screen pages alone around the prompt.
 * The saved scrback() page is restored on the way out.
 */
#ifdef AMIGA
/* the Amiga's (in drvmap's place): never changed, it only sets the phase of the prompt (every second failure) */
BYTE fileretry = 0;
#else
/* D:2AAA 4 bytes */
BYTE drvmap[] = { 0, 0, 0, 0 };
#endif


#ifdef AMIGA
/*
 * The Amiga's: one drive (the name is used as given), the prompt every second failure, Q quits, C cancels without
 * restoring the page.  After a write, the file "spindisk" on disk B is read through (spinread); the exit brings the
 * shown screen to the front.
 */
BYTE spinread(fh)
WORD fh;
{
	BYTE buf[512];

	while (Fread(fh, buf, 512) > 0)
		;
	return -1;
}

VOID fileproc(disk, name, mode, proc)
BYTE disk;
BYTE *name;
WORD mode;
BYTE (*proc)();
{
	WORD fh, key;
	BYTE path[DPATH_LEN];
	BYTE tries, show;

	tries = !fileretry;
	show = scrback();
	for (;;) {
		strcpy(path, name);
		if (mode == FA_CREATE || (fh = Fopen(path, mode == FA_DELETE ? 0 : mode)) >= 0) {
			if (mode == FA_RECREATE) {
				Fclose(fh);
				fh = Fcreate(path, 512);
			} else if (mode == FA_CREATE)
				fh = Fcreate(path, 512);
			if (fh >= 0 && (!proc || (*proc)(fh))) {
				Fclose(fh);
				if (mode == FA_DELETE)
					Fdelete(path);
				setshow(show);
				if (mode)
					fileproc('B', "spindisk", FA_READ, spinread);
				scrfront();
				return;
			}
			Fclose(fh);
			if (mode == FA_READ)
				msgfront("Disk read error");
			else
				msgfront("Disk write error");
			bonk();
			kbwait();
		}
		strcpy(path, "Please put the disk in the drive");
		if (tries == fileretry) {
			msgfront(path);
			bonk();
			abtwait();
			while (!kbchk())
				idle_tick();
			key = 0;
			if (kbd_stat())
				key = keyget();
			else
				abtwait();
			msgfront("");
			if (key == 'Q') {
				systerm();
				Pterm(1);
			} else if (key == 'C')
				return;
			else if (key == '?')
				Error("Problem on '%s'", name);
			tries = !fileretry;
		} else
			tries = fileretry;
	}
}
#else
VOID fileproc(disk, name, mode, proc)
BYTE disk;
BYTE *name;
WORD mode;
BYTE (*proc)();
{
	WORD fh, key;
	BYTE path[DPATH_LEN];
	BYTE tries, show;
	WORD i;

	tries = 0;
	show = scrback();
	i = max(0, min(3, toupper(disk) - 'A'));
	for (;;) {
		if (drvmap[i]) {
			path[0] = drvmap[i] + '@';
			path[1] = ':';
			strcpy(path + 2, name);
		} else
			strcpy(path, name);
		if (mode == FA_CREATE || (fh = Fopen(path, mode == FA_DELETE ? 0 : mode)) >= 0) {
			if (mode == FA_RECREATE) {
				Fclose(fh);
				fh = Fcreate(path, 512);
			} else if (mode == FA_CREATE)
				fh = Fcreate(path, 512);
			if (fh >= 0 && (!proc || (*proc)(fh))) {
				Fclose(fh);
				if (mode == FA_DELETE)
					Fdelete(path);
				setshow(show);
				return;
			}
			if (fh >= 0)
				Fclose(fh);
			if (mode == FA_READ)
				msgfront("Disk read error");
			else
				msgfront("Disk write error");
			bonk();
			kbwait();
		}
		if (tries >= 2) {
#if SF_USA
			msgfront("Please put the disk in the drive");
#else
			mourest();
			scrcopy();
			msgfront("Please put disk %c in the drive", disk);
#endif
			bonk();
			abtwait();
			while (!kbchk())
				idle_tick();
			key = 0;
			if (kbd_stat())
				key = keyget();
			else
				abtwait();
			msgfront("");
#if !SF_USA
			scrfcpy();
			moudraw();
#endif
			if (key == 'Q') {
				systerm();
				Pterm(1);
			} else if (key == 'C') {
				setshow(show);
				return;
			} else if (key == '?')
				Error("Problem on '%s'", name);
			tries = -1;
		}
		if (++drvmap[i] > 2)
			drvmap[i] = 0;
		else if (drvmap[i] == 2 && !drive_is_available(1)) {
			drvmap[i] = 0;
			tries++;
		}
		tries++;
	}
}

#endif

/*
 * msg: the message strip: a text line drawn centred into a strip of the screen, with a nesting level,
 * and a yes/no question on it.  Starflight specific (nothing like it in Omega's toolkit).
 *
 * Original: STARFLT.AGO hunk 0, C:0x122BA..0x12642 (904 bytes, nine functions, inline string "%r").
 *
 *   C:122BA  msgcur    remember (group, tile) of the mouse tile shown while a message waits
 *   C:122CE  msgopen   open a message level (max 5): margins y/x, colour -1
 *   C:12318  msgcolr   colour of the current level
 *   C:12332  msgbeep   flag: beep when a message is shown (dead code)
 *   C:12340  msgclose  pop one level
 *   C:12352  msgdraw   sprintf "%r" into a buffer, clear the strip, draw the text centred
 *   C:12450  msg       show a message without switching to the shown page
 *   C:12466  msgfront  setshow(-1), then msgdraw
 *   C:12486  msgwait   msgfront + optional beep + wait for a key with the message mouse tile (dead)
 *   C:124E0  msgask    message with a Y/N answer or a click test (dead)
 *
 * Data (defined here, D:2AAE..2AD2, and D:C384): msgdepth, msggrp, msgy[5], msgx[5], msgclr[5], msgbeepf, msgtile.
 */
/* D:2AAE 2 bytes */
WORD msgdepth = 0;

/* D:2AB0 2 bytes */
WORD msggrp = -1;

/* D:2AB2 10 bytes */
WORD msgy[5] = { AT_FAR(-4), 0, 0, 0, 0 };

/* D:2ABC 10 bytes */
WORD msgx[5] = { 0, 0, 0, 0, 0 };

/* D:2AC6 10 bytes */
WORD msgclr[5] = { TX_NORMAL, 0, 0, 0, 0 };

/* D:2AD0 2 bytes */
BYTE msgbeepf = -1;

/* D:2AD1 1 byte */
BYTE msg_pad = 0;

VOID msgcur(g, t)
WORD g, t;
{
	msggrp = g;
	msgtile = t;
}

VOID msgopen(y, x)
WORD y, x;
{
	if (msgdepth < 4)
		msgdepth++;
	msgy[msgdepth] = y;
	msgx[msgdepth] = x;
	msgclr[msgdepth] = TX_NORMAL;
}

VOID msgcolr(c)
WORD c;
{
	msgclr[msgdepth] = c;
}

VOID msgbeep(b)
BYTE b;
{
	msgbeepf = b;
}

VOID msgclose()
{
	if (msgdepth > 0)
		msgdepth--;
}

VOID msgdraw(fmt, argp)
BYTE *fmt;
BYTE *argp;
{
	WORD w, h;
	BYTE buf[80];

	scalrel(msgy[msgdepth], CELL_MID(40) - msgx[msgdepth], CELLS(2), 0, &w, &h);
	fillrec(msgy[msgdepth], msgx[msgdepth] + CELL_MID(-40), w, h, msgclr[msgdepth] == TX_NORMAL ? CLR_BLACK : CLR_WHITE);
	sprintf(buf, "%r", fmt, argp);
	buf[40 - msgx[msgdepth]] = 0;
	prntat(msgy[msgdepth], CO_CELLMID - strlen(buf), msgclr[msgdepth], buf);
}

VOID msg(fmt, args)
BYTE *fmt;
WORD args;
{
	msgdraw(fmt, &args);
}

VOID msgfront(fmt, args)
BYTE *fmt;
WORD args;
{
	setshow(-1);
	msgdraw(fmt, &args);
}

VOID msgwait(fmt, args)
BYTE *fmt;
WORD args;
{
	setshow(-1);
	msgdraw(fmt, &args);
	if (msgbeepf)
		bonk();
	if (msggrp >= 0)
		Tmouse(msggrp, msgtile + 1);
	kbwait();
	if (msggrp >= 0)
		Tmouse(msggrp, msgtile);
}

BYTE msgask(fmt, args)
BYTE *fmt;
WORD args;
{
	WORD key, y, x;
	BYTE clicked, inside;

	setshow(-1);
	if (fmt)
		msgdraw(fmt, &args);
	bonk();
	abtwait();
	for (;;) {
		if (kbd_stat()) {
			key = keyget();
			key = tolower(key);
			if (key == K_ESC || key == '`' || key == 'n') {
				key = 0;
				break;
			}
			if (key == 'y') {
				key = -1;
				break;
			}
			bonk();
		}
		clicked = (BYTE) mouschk(7, &y, &x);
		unscale(msgy[msgdepth], msgx[msgdepth] + CELL_MID(-40), y, x, &y, &x);
		inside = y >= 0 && y < PLAT(4, 2) && x >= 0 && x < 80 - 2 * msgx[msgdepth];
		if (clicked) {
			key = inside;
			break;
		}
		if (msggrp >= 0)
			Tmouse(msggrp, msgtile + (inside ? 0 : 1));
	}
	if (msggrp >= 0)
		Tmouse(msggrp, msgtile);
	return key;
}
