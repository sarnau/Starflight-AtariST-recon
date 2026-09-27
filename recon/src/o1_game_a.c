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
extern VOID bonk(), kbtime(), abtwait(), scrcopy(), setshow(), start_song(), TLoad(), Tfree(), Tdraw(), TPallette();
extern VOID tw_printf(), tw_reset_line_count(), tw_more(), tw_clear(), tw_redraw_buffer(), game_state_set_word(), sys_flare_flash();
extern BYTE kbchk(), artifact_get_egg_armed();
extern WORD sys_get_planet_num();
extern LONG timrd();

VOID game_victory_message()
{
	bonk();
	bonk();
	bonk();
	tw_reset_line_count();
	tw_printf("\nIncoming High Priority Message: \n\n");
	kbtime(15);
	TLoad(0x41, "medal", 4);
	start_song(1);
	scrcopy();
	setshow(0);
	Tdraw(0x1f46, 0x1f44, 4, 1);
	TPallette(4, 0, -1, 0);
	setshow(-1);
	tw_reset_line_count();
	tw_printf("It is with the sincerest gratitude from the people of Arth and the stockholders ");
	tw_printf("of Interstel that I present to you and your heroic crew the Interstel medal of sublime ");
	tw_printf("achievement, the highest honor accorded to Interstel contractors.\n");
	tw_more();
	tw_reset_line_count();
	tw_printf("This award includes a special bonus of 500,000 MU when you return to Starport.  ");
	tw_printf("Thank you for saving everything that we hold dear.\n");
	tw_printf("\t\t-- Leigh V. Malone\n");
	tw_printf("\t\t   Chairman of Interstel\n(End Transmission)\n");
	tw_redraw_buffer();
	abtwait();
	Tfree(4);
	game_won = -1;
	game_state_set_word(0xcf4, game_time);
	kbtime(20);
	kbchk();
	tw_clear();
}

BYTE game_black_egg_sequence()
{
	BYTE res;
	LONG t;
	BYTE n;

	kbtime(15);
	tw_reset_line_count();
	tw_printf("Captain, we're receiving a message from the Black Egg...\n");
	kbtime(12);
	tw_clear();
	kbtime(5);
	for (n = 6; --n >= 1;) {
		bonk();
		tw_printf("%d", n);
		t = timrd() + 0x48;
		while (timrd() < t)
			;
		tw_clear();
	}
	sys_flare_flash();
	if (sys_get_planet_num() == 0x17) {
		if (artifact_get_egg_armed()) {
			res = -1;
			game_victory_message();
		} else
			res = 0;
	} else
		res = -1;
	if (sys_get_planet_num() == 0x25)
		egg_fired = -1;
	return res;
}
