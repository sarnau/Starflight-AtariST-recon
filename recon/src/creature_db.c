/*
 * creature_db.c - the creature database arena: species / class tables, the 288-box grid with its bitmap and start index, and the
 * records (6 bytes, or 12 bytes for class 6) stored in box order.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7DB8..0x871C (2404 bytes, 30 functions, inline strings).  Starflight game code
 * (planet surface creature bookkeeping).  creature_box_purge -> creature_record_delete is a `bsr.b' (same source file).
 *
 * Arena layout (offsets from the base, D:92D2):  class table 6 x 28 bytes; class aux 6 x 12 (+0xA8); species 79 x 182 (+0xF0);
 * area D:BEAA (+0x3A1A, 500 bytes, unused here); box bitmap 288 bits = 36 bytes; box index 289 words (start record of each
 * box, index[288] = number of records); records.  The map is 12 x 24 boxes (96 x 48 map units); box = x/96*24 + y/48.
 *
 *   C:07DB8/07DC6 creature_db_get_ready / set_ready    the "allocated" flag D:105E
 *   C:07DD4  creature_db_init      allocate the arena (mem_arena_alloc), clear it in chunks of 0x7D00   (Ghidra: creature_db_init)
 *   C:07ECC  creature_db_fini      clear the bitmap + start of the index, free the arena
 *   C:07F00/07F34/07F6A  creature_box_mark / unmark / is_marked   bit 7 - n%8 of byte n/8 of the bitmap
 *   C:07FA6  creature_box_pick_victim  the occupied box farthest from the current map position (eviction candidate)
 *   C:080E2  creature_mem_move     move records [a, b) up by one or two record slots
 *   C:0813E  creature_index_shift  add +-1/+-2 to the start index of every box above box
 *   C:08198  creature_box_purge    delete the class 6 records of a box (up to 40 tries)
 *   C:08202  creature_record_delete / C:08296 creature_box_clear / C:0834C creature_record_alloc / C:083EA creature_record_add
 *   C:084C4  creature_box_first / C:08506 creature_box_more / C:08520 creature_record_next    record iteration (end in D:92EA)
 *   C:08544  creature_box_from_xy / C:08584 creature_box_to_xy    box <-> map position
 *   C:085B6  creature_species_ptr / C:085CA creature_class_ptr / C:085E2 creature_class_aux_ptr
 *   C:085FA  creature_box_dump     debug dump with "More?" prompt
 */
#include "creature.h"

/* data moved here from the data-only modules of the relink */
/* D:105E 2 bytes - creature database arena allocated */
BYTE creature_db_ready = 0;

/* D:105F 1 bytes */
BYTE creature_db_pad = 0;

extern UBYTE *creature_class_tab;	/* D:92D2 */
extern UBYTE *creature_aux_tab;		/* D:92D6 */
extern UBYTE *creature_species;		/* D:92DA */
extern BYTE *desctext;		/* D:BEAA */
extern BYTE *box_bitmap;		/* D:92DE */
extern WORD *box_index;			/* D:92E2 */
extern UBYTE *box_records;		/* D:92E6 */
extern UBYTE *box_end;			/* D:92EA */
extern BYTE creature_db_ready;		/* D:105E */

extern VOID *arena_alloc();
extern VOID arena_reset(), lmove(), memset(), memmove_src2dest(), tv_get_pos(), tv_get_pos2(), Error(), tw_reset_line_count(), tw_printf();
extern WORD abs(), min();
extern BYTE confirm();

struct acreobj *creature_box_first(), *creature_record_next(), *creature_record_alloc();
BYTE creature_box_more();
WORD creature_box_from_xy();
VOID creature_record_delete(), creature_box_clear(), creature_box_purge(), creature_box_unmark(), creature_index_shift();
WORD creature_box_pick_victim();

BYTE creature_db_get_ready()
{
	return creature_db_ready;
}

VOID creature_db_set_ready(v)
BYTE v;
{
	creature_db_ready = v;
}

VOID creature_db_init()
{
	LONG size;
	WORD chunk;
	UBYTE *p;

	creature_class_tab = arena_alloc(0, "dsinit base");
	creature_aux_tab = creature_class_tab + 0xa8;
	creature_species = creature_aux_tab + 0x48;
	desctext = (BYTE *) (creature_species + 0x382a);
	box_bitmap = (BYTE *) (desctext + 0x1f4);
	box_index = (WORD *) (box_bitmap + 0x24);
	box_records = (UBYTE *) box_index + 0x242;
	size = box_records + 0x2ee0 - creature_class_tab;
	p = creature_class_tab;
	while (size > 0) {
		if (size > 0x7d00)
			chunk = 0x7d00;
		else
			chunk = size;
		memset(p, chunk, 0);
		size -= chunk;
		p += chunk;
		arena_alloc(chunk, "dsinit all");
	}
	creature_db_set_ready(-1);
}

VOID creature_db_fini()
{
	memset(box_bitmap, 0x48, 0);
	arena_reset(creature_class_tab, "dsfini");
	creature_db_set_ready(0);
}

VOID creature_box_mark(n)
WORD n;
{
	BYTE bit;

	bit = 7 - n % 8;
	box_bitmap[n >> 3] |= 1 << bit;
}

VOID creature_box_unmark(n)
WORD n;
{
	BYTE bit;

	bit = 7 - n % 8;
	box_bitmap[n >> 3] &= ~(1 << bit);
}

BYTE creature_box_is_marked(n)
WORD n;
{
	BYTE bit;

	bit = 7 - n % 8;
	return (box_bitmap[n >> 3] >> bit) & 1;
}

WORD creature_box_pick_victim(cur)
WORD cur;
{
	WORD i, ibx, iby, cx, cy, dy, dx, score, best, res, px, py, box;

	tv_get_pos2(&px, &py);
	creature_box_from_xy(px, py, &box);
	cy = cur / 24;
	cx = cur % 24;
	best = 0;
	res = cur;
	for (i = 0; box_index[i] != box_index[288] && i < 288; i++) {
		if (box_index[i] < box_index[i + 1]) {
			iby = i / 24;
			ibx = i % 24;
			dy = abs(cy - iby);
			dx = abs(cx - ibx);
			if (dx >= 12)
				dx = 24 - dx;
			score = (min(dy, dx) >> 1) + dy + dx;
			if (score > best && i != box) {
				res = i;
				best = score;
			}
		}
	}
	return res;
}

VOID creature_mem_move(a, b, big)
WORD a, b;
BYTE big;
{
	WORD unit;

	if (big)
		unit = 2;
	else
		unit = 1;
	lmove(box_records + (LONG) a * 6, box_records + (LONG) a * 6 + (LONG) unit * 6, (LONG) ((UWORD) (b - a) * 6));
}

VOID creature_index_shift(box, up, sign)
WORD box;
BYTE up, sign;
{
	WORD i, delta;

	if (up)
		delta = 2;
	else
		delta = 1;
	if (!sign)
		delta *= -1;
	for (i = box + 1; i <= 288; i++)
		box_index[i] += delta;
}

VOID creature_box_purge(box)
WORD box;
{
	UBYTE *p;
	WORD x, y, n;

	tv_get_pos(&x, &y);
	n = 0;
	do {
		for (p = (UBYTE *) creature_box_first(box); creature_box_more(p); p = (UBYTE *) creature_record_next(p)) {
			if (*p == 6) {
				creature_record_delete(box, p);
				break;
			}
		}
		n++;
	} while (n < 40);
}

VOID creature_record_delete(box, rec)
WORD box;
UBYTE *rec;
{
	WORD total;
	BYTE sign;
	WORD unit;

	if (box < 0)
		return;
	if (*rec == 6) {
		sign = -1;
		unit = 2;
	} else {
		unit = 1;
		sign = 0;
	}
	total = box_index[288];
	lmove(rec + (LONG) unit * 6, rec, (LONG) ((UWORD) ((LONG) (box_records + (LONG) total * 6 - (rec + (LONG) unit * 6)) / 6) * 6));
	creature_index_shift(box, sign, 0);
}

VOID creature_box_clear(box)
WORD box;
{
	WORD total, n, i, next;

	total = box_index[288];
	next = box_index[box + 1];
	n = next - box_index[box];
	lmove(box_records + (LONG) next * 6, box_records + (LONG) box_index[box] * 6, (LONG) ((UWORD) (total - next) * 6));
	for (i = box + 1; i <= 288; i++)
		box_index[i] -= n;
	creature_box_unmark(box);
}

struct acreobj *creature_record_alloc(box, big)
WORD box;
BYTE big;
{
	WORD pos, total, victim;

	total = box_index[288];
	while (total >= 1999) {
		victim = creature_box_pick_victim(box);
		if (victim == box)
			creature_box_purge(box);
		else
			creature_box_clear(victim);
		total = box_index[288];
	}
	pos = box_index[box];
	creature_mem_move(pos, total, big);
	creature_index_shift(box, big, -1);
	return (struct acreobj *) (box_records + (LONG) pos * 6);
}

VOID creature_record_add(box, src, big)
WORD box;
UBYTE *src;
BYTE big;
{
	WORD pos, total, victim;

	total = box_index[288];
	while (total >= 1999) {
		victim = creature_box_pick_victim(box);
		if (victim == box) {
			Error("deleting crts from curr box");
			creature_box_purge(box);
		} else
			creature_box_clear(victim);
		total = box_index[288];
	}
	pos = box_index[box];
	creature_mem_move(pos, total, big);
	creature_index_shift(box, big, -1);
	memmove_src2dest(src, box_records + (LONG) pos * 6, big ? 12 : 6);
}

struct acreobj *creature_box_first(box)
WORD box;
{
	box_end = box_records + (LONG) box_index[box + 1] * 6 - 6;
	return (struct acreobj *) (box_records + (LONG) box_index[box] * 6);
}

BYTE creature_box_more(p)
UBYTE *p;
{
	return p <= box_end;
}

struct acreobj *creature_record_next(p)
register UBYTE *p;
{
	if (*p == 6)
		return (struct acreobj *) (p + 12);
	return (struct acreobj *) (p + 6);
}

WORD creature_box_from_xy(x, y, pbox)
WORD x, y;
WORD *pbox;
{
	*pbox = x / 96 * 24 + y / 48;
	if (*pbox < 0 || *pbox > 288)
		return 0;
	return -1;
}

VOID creature_box_to_xy(idx, px, py)
WORD idx;
WORD *px, *py;
{
	*px = idx / 24 * 96;
	*py = idx % 24 * 48;
}

struct species *creature_species_ptr(i)
WORD i;
{
	return (struct species *) (creature_species + (LONG) i * 182);
}

struct zlife *creature_class_ptr(i)
UBYTE i;
{
	return (struct zlife *) (creature_class_tab + i * 28L);
}

struct zenv *creature_class_aux_ptr(i)
UBYTE i;
{
	return (struct zenv *) (creature_aux_tab + i * 12L);
}

VOID creature_box_dump(box)
WORD box;
{
	UBYTE *p;
	WORD x, y;

	creature_box_to_xy(box, &x, &y);
	tw_reset_line_count();
	tw_printf("\t\tBox %d (%d,%d)\tContains: %d chunks\n", box, x, y, box_index[box + 1] - box_index[box]);
	for (p = (UBYTE *) creature_box_first(box); creature_box_more(p); p = (UBYTE *) creature_record_next(p)) {
		tw_printf("Class:  %d\t\tSpecies: %d\n", p[0], p[1]);
		tw_printf("Y: %d\tX: %d\n", p[3], p[2]);
		if (!confirm("More?"))
			break;
	}
}
