/*
 * o1_game_a.c - the endgame messages: the Interstel medal and the countdown to the Black Egg's shot.
 *
 * Original: O01.OVL (unit O1), 0x1A2A..0x1BDE.  Strings in the data hunk (+Q).
 *
 *   O1:1A2A  game_victory_message      Interstel medal message to the captain (Leigh V. Malone) at game victory
 *   O1:1B1E  game_black_egg_sequence   message from the Black Egg, countdown 5..1; true if the planet was destroyed
 *                                      (then the victory message is shown when the ship's game-state check allows it)
 */
#include "sf.h"

extern BYTE game_won;			/* D:AD41 */
extern WORD game_time;			/* D:A46A */
extern BYTE egg_fired;			/* D:BC41 */
extern VOID bonk(), kbtime(), abtwait(), scrcopy(), setshow(), start_song(), TLoad(), Tfree(), Tdim(), TPallette();
extern VOID msg_printf(), game_02142(), game_02062(), game_01cac(), game_01b38(), game_06d80(), game_07366();
extern BYTE kbchk(), game_06242();
extern WORD game_07940();
extern LONG timrd();

VOID game_victory_message()
{
	bonk();
	bonk();
	bonk();
	game_02142();
	msg_printf("\nIncoming High Priority Message: \n\n");
	kbtime(15);
	TLoad(0x41, "medal", 4);
	start_song(1);
	scrcopy();
	setshow(0);
	Tdim(0x1f46, 0x1f44, 4, 1);
	TPallette(4, 0, -1, 0);
	setshow(-1);
	game_02142();
	msg_printf("It is with the sincerest gratitude from the people of Arth and the stockholders ");
	msg_printf("of Interstel that I present to you and your heroic crew the Interstel medal of sublime ");
	msg_printf("achievement, the highest honor accorded to Interstel contractors.\n");
	game_02062();
	game_02142();
	msg_printf("This award includes a special bonus of 500,000 MU when you return to Starport.  ");
	msg_printf("Thank you for saving everything that we hold dear.\n");
	msg_printf("\t\t-- Leigh V. Malone\n");
	msg_printf("\t\t   Chairman of Interstel\n(End Transmission)\n");
	game_01b38();
	abtwait();
	Tfree(4);
	game_won = -1;
	game_06d80(0xcf4, game_time);
	kbtime(20);
	kbchk();
	game_01cac();
}

BYTE game_black_egg_sequence()
{
	BYTE res;
	LONG t;
	BYTE n;

	kbtime(15);
	game_02142();
	msg_printf("Captain, we're receiving a message from the Black Egg...\n");
	kbtime(12);
	game_01cac();
	kbtime(5);
	for (n = 6; --n >= 1;) {
		bonk();
		msg_printf("%d", n);
		t = timrd() + 0x48;
		while (timrd() < t)
			;
		game_01cac();
	}
	game_07366();
	if (game_07940() == 0x17) {
		if (game_06242()) {
			res = -1;
			game_victory_message();
		} else
			res = 0;
	} else
		res = -1;
	if (game_07940() == 0x25)
		egg_fired = -1;
	return res;
}
