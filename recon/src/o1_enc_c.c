/*
 * o1_enc_c.c - the move delay and the movement / detection of the roaming encounters.
 *
 * Original: O01.OVL (unit O1), 0x205C..0x253E.  No strings.
 * Encounter instances: struct encinst (4 bytes; bits 8..10 = sub-cell "a", bits 5..7 = sub-cell "b" of the position inside
 * a star cell, +2/+3 the cell); see w14_enc.h and o1_enc_a.c.
 *
 *   O1:205C  enc_set_move_delay     byte D:5212 counts down; no encounter moves while it is non-zero
 *   O1:206A  enc_move_and_detect    move every roaming encounter one step toward the ship (mode 0 = hyperspace map cells,
 *                                   mode 0x9000 = inside a star system), report "Motion detected", returns true if one reached
 *                                   the target position (its instance goes to enc_cur_inst)
 */
#include "sf.h"
#include "w14_enc.h"

/* data moved here from the data-only modules of the relink */
/* D:5212 1 bytes */
BYTE enc_move_delay = 0;

/* D:5213 1 bytes */
BYTE enc_move_phase = 0;

extern struct encinst *encinst;		/* D:BE98 */
extern struct enctype enctypes[];	/* D:BDCC */
extern WORD enc_cur_type;		/* D:BE9C */
extern WORD enc_cur_inst;		/* D:BE9E */
extern UBYTE star_x;			/* D:A730 */
extern UBYTE star_y;			/* D:A731 */
extern BYTE enc_landed;			/* D:BC2A */
extern BYTE enc_move_delay;		/* D:5212 */
extern BYTE enc_move_phase;		/* D:5213 */
extern BYTE enc_visible;		/* D:AD22 */
extern VOID msg_printf(), enc_begin(), game_0a40e(), scrcopy(), enc_print_motion_detected();
extern WORD enc_get_race(), rand(), abs();
extern WORD crew_sci_skill_high();
extern BYTE enc_fixed_row_orbit_match();

VOID enc_set_move_delay(n)
BYTE n;
{
	enc_move_delay = n;
}

BYTE enc_move_and_detect(px, py, tb, ta, mode, fast)
WORD px, py;
UWORD tb, ta, mode;
BYTE fast;
{
	struct enctype *q;
	struct encinst *p;
	UWORD a, b, y8, x8;
	WORD idx, found, i, lim, cnt, u, v, mva, mvb;

	found = -1;
	enc_cur_type = -1;
	enc_cur_inst = -1;
	switch (mode) {
	case 0:
		p = encinst;
		cnt = 0;
		i = 0;
		q = enctypes;
		idx = 0;
		lim = 0x1b;
		break;
	case 0x9000:
		p = (struct encinst *) ((BYTE *) encinst + 0x2c4);
		cnt = 0xb1;
		i = 0xb1;
		q = &enctypes[0x1b];
		idx = 0x1b;
		lim = 0x27;
		break;
	default:
		return 0;
	}
	enc_move_phase = !enc_move_phase;
	if (enc_move_delay)
		enc_move_delay--;
	for (; idx < lim; idx++, q++) {
		cnt += q->et_count;
		for (; i < cnt; i++, p++) {
			enc_cur_type = idx;
			if (!(p->ei_flags & 0x8000))
				continue;
			if (!enc_move_phase && mode != 0x9000)
				continue;
			if (enc_move_delay)
				continue;
			if (enc_get_race() == 15 && !enc_visible)
				continue;
			if (mode == 0x9000) {
				if (p->ei_x != px)
					continue;
				if (p->ei_y != py)
					continue;
				a = (p->ei_flags & 0x700) >> 8;
				b = (p->ei_flags & 0xe0) >> 5;
				v = b - tb;
				u = a - ta;
				if (crew_sci_skill_high())
					enc_print_motion_detected(u, -v);
				scrcopy();
				if (a < ta) {
					a++;
					if (fast && a < ta)
						a++;
				} else if (a > ta) {
					a--;
					if (fast && a > ta)
						a--;
				}
				if (b < tb) {
					b++;
					if (fast && b < tb)
						b++;
				} else if (b > tb) {
					b--;
					if (fast && b > tb)
						b--;
				}
				if ((enc_cur_inst == -1 || !rand(3)) && a == ta && b == tb) {
					enc_cur_inst = i;
					found = idx;
				}
				p->ei_flags &= 0xf81f;
				p->ei_flags |= (a << 8) | (b << 5);
			} else {
				a = (p->ei_flags & 0x700) >> 8;
				b = (p->ei_flags & 0xe0) >> 5;
				y8 = p->ei_y << 3;
				x8 = p->ei_x << 3;
				u = y8 - (py << 3) + a - ta;
				v = x8 - (px << 3) + b - tb;
				if (abs(u) > 0x40 || abs(v) > 0x40) {
					if (!enc_visible)
						continue;
					if (enc_get_race() != 15)
						continue;
				}
				if (abs(u) <= 0x40 && abs(v) <= 0x40 && crew_sci_skill_high())
					enc_print_motion_detected(u / 8, v / 8);
				if (fast || enc_get_race() == 15) {
					mva = -u * 4 / 5;
					mvb = -v * 4 / 5;
				} else {
					mva = -u / 2;
					mvb = -v / 2;
				}
				if (abs(u + mva) < 8)
					mva = -u;
				if (abs(v + mvb) < 8)
					mvb = -v;
				y8 = y8 + a + mva;
				x8 = x8 + b + mvb;
				a = y8 & 7;
				b = x8 & 7;
				if ((enc_cur_inst == -1 || !rand(3)) && (py << 3) + ta == y8 && (px << 3) + tb == x8) {
					enc_cur_inst = i;
					found = idx;
				}
				y8 = y8 >> 3;
				x8 = x8 >> 3;
				p->ei_y = y8;
				p->ei_x = x8;
				p->ei_flags &= 0xf81f;
				p->ei_flags |= (a << 8) | (b << 5);
			}
		}
	}
	enc_cur_type = found;
	return (enc_cur_inst >= 0) ? 1 : 0;
}
