/*
 * o1_enc_b.c - fixed encounters at the current star.
 *
 * Original: O01.OVL (unit O1), 0x1F18..0x205C.  This file keeps its string inline in the code (no +Q).
 * Types 0x27..0x32 (rows of the "fixed" zone C of ENCNTRS.DAT) hold objects that sit at one orbit of one star; see o1_enc_a.c
 * for the instance / type tables.
 *
 *   O1:1F18  enc_check_fixed        find a fixed encounter at the current star / orbit; "Scanners Indicate Unidentified Object!"
 */
#include "sf.h"
#include "w14_enc.h"

extern struct encinst *encinst;		/* D:BE98 */
extern struct enctype enctypes[];	/* D:BDCC */
extern WORD enc_cur_type;		/* D:BE9C */
extern WORD enc_cur_inst;		/* D:BE9E */
extern UBYTE gal_x;			/* D:A730 */
extern UBYTE gal_y;			/* D:A731 */
extern BYTE comm_flag_bc2a;			/* D:BC2A */
extern BYTE enc_move_delay;		/* D:5212 */
extern BYTE enc_move_phase;		/* D:5213 */
extern BYTE enc_visible;		/* D:AD22 */
extern VOID tw_printf(), enc_begin(), bridge_refresh_panel_and_menu(), scrcopy(), enc_print_motion_detected();
extern WORD enc_get_race(), rand(), abs16();
extern WORD game_08f60();
extern BYTE enc_fixed_row_orbit_match();

BYTE enc_check_fixed()
{
	struct enctype *q;
	struct encinst *p;
	WORD i, idx, lim, cnt, sx, sy;
	BYTE found;

	found = 0;
	if (enc_get_race() == 5 && comm_flag_bc2a)
		return 0;
	sy = gal_y;
	sx = gal_x;
	p = (struct encinst *) ((BYTE *) encinst + 0x4c8);
	cnt = 0x132;
	i = 0x132;
	q = &enctypes[0x27];
	idx = 0x27;
	lim = 0x33;
	for (; !found && idx < lim; idx++, q++) {
		cnt += q->et_count;
		for (; !found && i < cnt; i++, p++) {
			if (!found && (p->ei_flags & 0x8000) && p->ei_x == sx && p->ei_y == sy && enc_fixed_row_orbit_match(idx)) {
				enc_cur_inst = i;
				enc_cur_type = idx;
				found = -1;
			}
		}
	}
	if (found) {
		tw_printf("Scanners Indicate Unidentified Object!\n");
		enc_begin();
		bridge_refresh_panel_and_menu(-1);
	}
	return found;
}
