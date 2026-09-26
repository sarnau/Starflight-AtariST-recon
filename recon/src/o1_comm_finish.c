/*
 * o1_comm_finish.c - leave a communication session: store the new attitude and release the memory.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x8408..0x851C (276 bytes).
 *
 *   8408  comm_finish   'finicomm': the alien race's attitude in the game state = half the change of this session, ... ;
 *                       free the phrase texts, the comm memory, reset the state
 */
#include "w15_comm.h"

extern UBYTE crewmem[];
extern BYTE flag_AD22;
extern BYTE *commmem2;
extern WORD ov1_027b8();
extern VOID comm_free_text(), game_0885e(), comm_reset_state(), game_01420(), comm_fn_81ce_o1();

VOID comm_finish()
{
	WORD t;
	BYTE u;

	t = crewmem[ov1_027b8() + 0x11f1];
	if (t & 0x80)
		t -= 0x100;
	u = max16(0, comm_alien->ar_4 + t);
	u = min16(100, u);
	u = attitude - u;
	u = u / 2;
	u += t;
	crewmem[ov1_027b8() + 0x11f1] = u;
	if (ov1_027b8() == 15 && flag_AD22)
		crewmem[ov1_027b8() + 0x11f1] = u + 6;
	if (ov1_027b8() == 6 && mood == 16)
		crewmem[ov1_027b8() + 0x11f1] = 100;
	comm_free_text(comm_c366);
	comm_free_text(0x10);
	game_0885e(0);
	comm_reset_state();
	game_01420(commmem2, "finicomm");
	comm_fn_81ce_o1(0);
}
