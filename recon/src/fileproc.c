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
 *   C:11FEC  fileproc(disk, name, mode, proc)   (Ghidra: file_proc)
 *
 * disk is a disk letter ('A'..); it indexes drvmap[] (D:2AAA, bytes, 4 entries: which physical drive currently holds
 * that logical disk, 0 = use the name as given, else the drive letter is prefixed as "X:name").
 * mode (FA_*, sys.h): FA_READ read, FA_RECREATE open-then-recreate, FA_UPDATE read/write, FA_DELETE delete, FA_CREATE
 * create.  After Fopen/Fcreate the callback proc(fh) is called (if not NULL) and must return non-zero for success; then
 * the file is closed (and deleted for FA_DELETE).
 * On failure: "Disk read error"/"Disk write error" (msgfront), bonk, kbwait, and after two failed rounds a prompt
 * "Please put disk %c in the drive"; key Q quits (systerm, Pterm(1)), C cancels, ? reports Error("Problem on '%s'");
 * any other key retries with the next drive (drvmap[i] cycles 0,1,2; 2 = drive B only if drive_is_available(1)).
 * The saved scrback() page is restored on the way out.
 */
/* data moved here from the data-only modules of the relink */
/* D:2AAA 4 bytes */
BYTE drvmap[] = { 0, 0, 0, 0 };

extern BYTE drvmap[];

WORD drive_is_available();
WORD Fcreate(), Fclose(), Fdelete();

VOID fileproc(disk, name, mode, proc)
BYTE disk;
BYTE *name;
WORD mode;
BYTE (*proc)();
{
	WORD fh, key;
	BYTE path[41];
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
		if (mode != FA_CREATE) {
			if ((fh = Fopen(path, mode == FA_DELETE ? 0 : mode)) < 0)
				goto fail;
		}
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
fail:
		if (tries >= 2) {
			mourest();
			scrcopy();
			msgfront("Please put disk %c in the drive", disk);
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
			scrfcpy();
			moudraw();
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

/*
 * msg: the message strip: a text line drawn centred into a strip of the screen, with a nesting level,
 * and a yes/no question on it.  Starflight specific (nothing like it in Omega's toolkit).
 *
 * Original: STARFLT.AGO hunk 0, C:0x122BA..0x12642 (904 bytes, nine functions, inline string "%r").
 *
 *   C:122BA  msgcur    remember (group, tile) of the mouse tile shown while a message waits  (Ghidra: ui_msg_set_cursor)
 *   C:122CE  msgopen   open a message level (max 5): margins y/x, colour -1                  (txt_msg_open)
 *   C:12318  msgcolr   colour of the current level                                           (txt_msg_set_colour)
 *   C:12332  msgbeep   flag: beep when a message is shown (dead code)                        (txt_msg_set_beep)
 *   C:12340  msgclose  pop one level                                                          (txt_msg_close)
 *   C:12352  msgdraw   sprintf "%r" into a buffer, clear the strip, draw the text centred     (txt_msg_draw)
 *   C:12450  msg       show a message (dead code)                                            (txt_msg_show)
 *   C:12466  msgfront  setshow(-1), then msgdraw                                             (txt_msg_show_front)
 *   C:12486  msgwait   msgfront + optional beep + wait for a key with the message mouse tile (txt_msg_wait, dead)
 *   C:124E0  msgask    message with a Y/N answer or a click test (dead)                      (txt_msg_yesno)
 *
 * Data (defined here, D:2AAE..2AD2, and D:C384): msgdepth, msggrp, msgy[5], msgx[5], msgclr[5], msgbeepf, msgtile.
 */
/* data moved here from the data-only modules of the relink */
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

/* D:2AD1 1 bytes */
BYTE msg_pad = 0;

extern WORD msggrp;
extern BYTE msgbeepf;
extern WORD msgtile;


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
		inside = y >= 0 && y < 4 && x >= 0 && x < 80 - 2 * msgx[msgdepth];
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
