/*
 * o1_comm_finish.c - leave a communication session: store the new attitude and release the memory.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x8408..0x851C (276 bytes).
 *
 *   8408  comm_finish   'finicomm': the alien race's attitude in the game state = half the change of this session, ... ;
 *                       free the phrase texts, the comm memory, reset the state
 */
#include "comm.h"

extern UBYTE gsdata[];
extern BYTE enc_visible;
extern BYTE *commmem2;
extern WORD enc_get_race();
extern VOID comm_free_text(), enc_set_alien_present(), comm_reset_state(), arena_reset(), comm_set_mem_active();

VOID comm_finish()
{
	WORD t;
	BYTE u;

	t = gsdata[enc_get_race() + 0x11f1];
	if (t & 0x80)
		t -= 0x100;
	u = max(0, comm_alien->cr_attitude + t);
	u = min(100, u);
	u = attitude - u;
	u = u / 2;
	u += t;
	gsdata[enc_get_race() + 0x11f1] = u;
	if (enc_get_race() == 15 && enc_visible)
		gsdata[enc_get_race() + 0x11f1] = u + 6;
	if (enc_get_race() == 6 && mood == 16)
		gsdata[enc_get_race() + 0x11f1] = 100;
	comm_free_text(comm_race_id);
	comm_free_text(0x10);
	enc_set_alien_present(0);
	comm_reset_state();
	arena_reset(commmem2, "finicomm");
	comm_set_mem_active(0);
}
