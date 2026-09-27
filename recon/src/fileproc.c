/*
 * fileproc.c - open/create/delete a file with a retry-on-error disk prompt.
 *
 * Original: STARFLT.AGO hunk 0, C:0x11FEC..0x122BA (718 bytes, one function, inline strings).
 * Omega's fileact.c has a function of the same name and role but different code; Starflight's is a single function.
 *
 *   C:11FEC  fileproc(disk, name, mode, proc)   (Ghidra: file_proc)
 *
 * disk is a disk letter ('A'..); it indexes drvmap[] (D:2AAA, bytes, 4 entries: which physical drive currently holds
 * that logical disk, 0 = use the name as given, else the drive letter is prefixed as "X:name").
 * mode: 0 read, 1 open-then-recreate, 2 read/write, 3 delete, 4 create.  After Fopen/Fcreate the callback proc(fh)
 * is called (if not NULL) and must return non-zero for success; then the file is closed (and deleted for mode 3).
 * On failure: "Disk read error"/"Disk write error" (msgfront), bonk, kbwait, and after two failed rounds a prompt
 * "Please put disk %c in the drive"; key Q quits (systerm, Pterm(1)), C cancels, ? reports Error("Problem on '%s'");
 * any other key retries with the next drive (drvmap[i] cycles 0,1,2; 2 = drive B only if drvavail(1)).
 * The saved getshow() page is restored on the way out.
 */
#include "sf.h"

/* data moved here from the data-only modules of the relink */
/* D:2AAA 4 bytes */
BYTE drvmap[] = { 0, 0, 0, 0 };

extern BYTE drvmap[];

BYTE getshow();
WORD toupper(), min16(), max16(), keyget(), drvavail();
BYTE kbd_stat(), kbchk();
WORD Fopen(), Fcreate(), Fclose(), Fdelete();
VOID setshow(), strcpy(), msgfront(), bonk(), kbwait(), mouse_restore(), scrcopy(), abtwait(),
	idle_tick(), scrflipcopy(), mouse_show(), systerm(), Pterm_exit(), Error();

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
	show = getshow();
	i = max16(0, min16(3, toupper(disk) - 'A'));
	for (;;) {
		if (drvmap[i]) {
			path[0] = drvmap[i] + '@';
			path[1] = ':';
			strcpy(path + 2, name);
		} else
			strcpy(path, name);
		if (mode != 4) {
			if ((fh = Fopen(path, mode == 3 ? 0 : mode)) < 0)
				goto fail;
		}
		if (mode == 1) {
			Fclose(fh);
			fh = Fcreate(path, 512);
		} else if (mode == 4)
			fh = Fcreate(path, 512);
		if (fh >= 0 && (!proc || (*proc)(fh))) {
			Fclose(fh);
			if (mode == 3)
				Fdelete(path);
			setshow(show);
			return;
		}
		if (fh >= 0)
			Fclose(fh);
		if (mode == 0)
			msgfront("Disk read error");
		else
			msgfront("Disk write error");
		bonk();
		kbwait();
fail:
		if (tries >= 2) {
			mouse_restore();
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
			scrflipcopy();
			mouse_show();
			if (key == 'Q') {
				systerm();
				Pterm_exit(1);
			} else if (key == 'C') {
				setshow(show);
				return;
			} else if (key == '?')
				Error("Problem on '%s'", name);
			tries = -1;
		}
		if (++drvmap[i] > 2)
			drvmap[i] = 0;
		else if (drvmap[i] == 2 && !drvavail(1)) {
			drvmap[i] = 0;
			tries++;
		}
		tries++;
	}
}
