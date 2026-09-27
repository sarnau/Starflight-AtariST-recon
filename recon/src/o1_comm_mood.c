/*
 * o1_comm_mood.c - the alien's mood and attitude during a conversation.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7172..0x73A0 (558 bytes).
 *
 *   7172  comm_update_mood     derive the mood (1 / 2 / 4 / 8 / 0x10) from the attitude against the alien's three thresholds
 *                              and the balance of strengths; picks the alien's reply delay range
 *   7330  comm_change_attitude attitude += delta, clamped to 0..100, then the mood update
 */
#include "comm.h"

extern WORD player_str, alien_str;
extern WORD mood_range[];
extern WORD comm_alien_line_limit;
extern BYTE cur_alien, comm_mechan_pacified;
extern UBYTE gsdata[];
extern WORD comm_time;
extern WORD enc_get_race(), timer_fires();
extern VOID hidecoords(), enc_delay_next_action();

VOID comm_update_mood()
{
	WORD a, b, c, d;
	WORD *range;

	a = (attitude >= comm_alien->cr_mood[0]) + (attitude >= comm_alien->cr_mood[1]) + (attitude >= comm_alien->cr_mood[2]);
	if (player_str - alien_str > 5 && a == 3)
		b = 1;
	else
		b = 0;
	c = a == 2;
	d = ((player_str - alien_str > 15 && c) || b ? 2 : 0) + a;
	switch (d) {
	case 0:
		mood = 2;
		range = &mood_range[2];
		hidecoords(0);
		break;
	case 1:
		mood = 4;
		range = &mood_range[4];
		break;
	case 2:
		if (rand(100) < 3) {
			mood = 16;
			comm_player_spoke = 0;
			comm_unanswered_calls = 0;
			comm_alien_lines = 0;
			range = 0;
		} else {
			mood = 8;
			range = &mood_range[6];
		}
		break;
	case 3:
		mood = 16;
		comm_player_spoke = 0;
		comm_unanswered_calls = 0;
		comm_alien_lines = 0;
		range = 0;
		comm_set_ended(-1);
		break;
	default:
		mood = 1;
		range = &mood_range[0];
		hidecoords(0);
	}
	comm_alien_line_limit = range ? rand(range[1] - range[0]) + range[0] : 0;
	if (mood == 16)
		for (cur_alien = 1; cur_alien <= 15; cur_alien++)
			enc_delay_next_action();
}

VOID comm_change_attitude(delta)
WORD delta;
{
	attitude = min(max(attitude + delta, 0), 100);
	comm_update_mood();
	if (comm_race_id == 3) {
		if (mood == 2) {
			attitude = 1;
			gsdata[enc_get_race() + 0x11f1] = 0xd1;
			comm_time = timer_fires(-1);
			comm_mechan_pacified = -1;
		} else
			comm_mechan_pacified = 0;
	}
}
