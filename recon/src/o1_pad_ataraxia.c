/*
 * o1_pad_ataraxia.c - the "ataraxia" easter egg of the bridge notepad: a bouncing wireframe triangle with a colour trail.
 *
 * Original: O01.OVL hunk 3, O1:0xF01E..0xF51A (1276 bytes, two functions, inline strings).  Worker w17.
 * When the first characters of the notepad spell "ataraxia" or "ATARAXIA" (game_0ee7c compares a string with the buffer) the
 * word is wiped and eight triangles are kept: each frame the oldest one is erased, the newest is moved by its per-vertex
 * velocity (bouncing off the screen area) and drawn in a rotating colour, until a key is pressed.  is_ataraxia is called
 * from the screensaver with a bsr.b, which proves that both are one source file.
 *
 *   O1:0F01E  isataraxia   true if the notepad starts with the word              (Ghidra: bridge_notepad_is_ataraxia)
 *   O1:0F062  ataraxia     the animation                                          (bridge_ataraxia_screensaver)
 */
#include "sf.h"

struct tri {
	WORD t_y[3];
	WORD t_x[3];
	WORD t_colour;
};

extern BYTE (*notepad)[39];	/* D:A0C6 */

extern WORD prefixmatch(), rand();
extern BYTE kbchk();
extern LONG timrd();
extern VOID tw_clear(), memset(), scrcopy(), setshow(), mainview_fill(), idle_tick(), drwline(), abtwait(), scrflip();

BYTE isataraxia()
{
	if (prefixmatch("ataraxia", notepad) || prefixmatch("ATARAXIA", notepad))
		return -1;
	else
		return 0;
}

VOID ataraxia()
{
	struct tri tri[8];
	struct tri *cur;
	struct tri *prev;
	LONG t;
	WORD dx[3], dy[3];
	WORD j, i, col;

	if (!isataraxia())
		return;
	tw_clear();
	memset(notepad, 8, 0x20);
	scrcopy();
	setshow(-1);
	col = rand(15) + 1;
	tri[0].t_colour = col;
	for (i = 0; i < 3; i++) {
		tri[0].t_y[i] = rand(60) + 0x1f46;
		tri[0].t_x[i] = rand(72) + 0x1f44;
		do {
			dx[i] = rand(5) - 2;
			dy[i] = rand(5) - 2;
		} while (dx[i] == 0 || dy[i] == 0);
	}
	for (j = 1; j < 8; j++)
		for (i = 0; i < 3; i++) {
			tri[j].t_y[i] = 0x1f46;
			tri[j].t_x[i] = 0x1f44;
		}
	mainview_fill(0);
	prev = tri;
	cur = prev + 1;
	t = timrd();
	while (!kbchk()) {
		while (t + 14 > timrd())
			idle_tick();
		t = timrd();
		drwline(cur->t_y[0], cur->t_x[0], cur->t_y[1], cur->t_x[1], 0);
		drwline(cur->t_y[1], cur->t_x[1], cur->t_y[2], cur->t_x[2], 0);
		drwline(cur->t_y[2], cur->t_x[2], cur->t_y[0], cur->t_x[0], 0);
		if (cur->t_colour == prev->t_colour) {
			col += rand(3) + 1;
			if (col > 15)
				col -= 15;
		}
		cur->t_colour = col;
		for (i = 0; i < 3; i++) {
			if ((dy[i] < 0 && prev->t_y[i] < 0x1f46 - dy[i]) || (dy[i] > 0 && prev->t_y[i] >= 0x1f82 - dy[i]))
				dy[i] = -dy[i];
			if ((dx[i] < 0 && prev->t_x[i] < 0x1f44 - dx[i]) || (dx[i] > 0 && prev->t_x[i] >= 0x1f8c - dx[i]))
				dx[i] = -dx[i];
			cur->t_y[i] = prev->t_y[i] + dy[i];
			cur->t_x[i] = prev->t_x[i] + dx[i];
		}
		drwline(cur->t_y[0], cur->t_x[0], cur->t_y[1], cur->t_x[1], cur->t_colour);
		drwline(cur->t_y[1], cur->t_x[1], cur->t_y[2], cur->t_x[2], cur->t_colour);
		drwline(cur->t_y[2], cur->t_x[2], cur->t_y[0], cur->t_x[0], cur->t_colour);
		prev = cur;
		cur++;
		if (cur >= &tri[8])
			cur = tri;
	}
	abtwait();
	scrflip();
}
