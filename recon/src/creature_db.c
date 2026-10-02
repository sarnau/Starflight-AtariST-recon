/*
 * creature_db.c - the creature database arena: species / class tables, the 288-box grid with its bitmap and start index, and the
 * records (6 bytes, or 12 bytes for class 6) stored in box order.
 *
 * Original: STARFLT.AGO hunk 0, C:0x7DB8..0x871C (2404 bytes, 30 functions, inline strings).  Starflight game code
 * (planet surface creature bookkeeping).  creature_box_purge -> creature_record_delete is a `bsr.b' (same source file).
 *
 * Arena layout (offsets from the base, creature_zone_tab):  class table 6 x 28 bytes; class aux 6 x 12 (+0xA8); species 79 x 182 (+0xF0);
 * desctext (+0x3A1A, 500 bytes, unused here); box bitmap 288 bits = 36 bytes; box index 289 words (start record of each
 * box, index[288] = number of records); records.  The map is 12 x 24 boxes (96 x 48 map units); box = y/96*24 + x/48
 * (row = latitude, column = longitude).
 *
 *   C:07DB8/07DC6 creature_db_get_ready / set_ready    the "allocated" flag creature_db_ready (D:105E)
 *   C:07DD4  creature_db_init      allocate the arena (arena_alloc), clear it in chunks of 32000 bytes
 *   C:07ECC  creature_db_fini      clear the bitmap + start of the index, free the arena
 *   C:07F00/07F34/07F6A  creature_box_mark / unmark / is_marked   bit 7 - n%8 of byte n/8 of the bitmap
 *   C:07FA6  creature_box_pick_victim  the occupied box farthest from box cur (the one needing room), not the ship's
 *                                      (eviction candidate)
 *   C:080E2  creature_mem_move     move records [a, b) up by one or two record slots
 *   C:0813E  creature_index_shift  add +-1/+-2 to the start index of every box above box
 *   C:08198  creature_box_purge    delete the class 6 records of a box (up to 40 tries)
 *   C:08202  creature_record_delete / C:08296 creature_box_clear / C:0834C creature_record_alloc / C:083EA creature_record_add
 *   C:084C4  creature_box_first / C:08506 creature_box_more / C:08520 creature_record_next    record iteration (end in
 *                               box_end, D:92EA)
 *   C:08544  creature_box_from_xy / C:08584 creature_box_to_xy    box <-> map position
 *   C:085B6  creature_species_ptr / C:085CA creature_zone_ptr / C:085E2 creature_zone_env_ptr
 *   C:085FA  creature_box_dump     debug dump with "More?" prompt
 */
#include "creature.h"
#include "sys.h"
#include "tv.h"
#include "txt.h"

/* D:105E 2 bytes - creature database arena allocated */
BYTE creature_db_ready = 0;

/* D:105F 1 byte */
BYTE creature_db_pad = 0;

VOID creature_box_clear(), creature_box_purge(), creature_box_unmark(), creature_index_shift();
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

	creature_zone_tab = arena_alloc(0, "dsinit base");
	creature_zone_env_tab = creature_zone_tab + NZONES * sizeof(struct zlife);
	creature_species = creature_zone_env_tab + NZONES * sizeof(struct zenv);
	desctext = (BYTE *) (creature_species + NSPECIES * sizeof(struct species));
	box_bitmap = (BYTE *) (desctext + DESCTEXT_SIZE);
	box_index = (WORD *) (box_bitmap + BOX_BITMAP_BYTES);
	box_records = (UBYTE *) box_index + (NBOXES + 1) * sizeof(WORD);	/* the last entry counts the records */
	size = box_records + BOX_UNITS * BOX_UNIT_BYTES - creature_zone_tab;
	p = creature_zone_tab;
	while (size > 0) {
		if (size > 32000)
			chunk = 32000;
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
	memset(box_bitmap, 2 * BOX_BITMAP_BYTES, 0);	/* twice the bitmap: also the first 18 words of box_index after it */
	arena_reset(creature_zone_tab, "dsfini");
	creature_db_set_ready(0);
}

#ifdef AMIGA
VOID creature_box_mark(n)
WORD n;
{
	BYTE bit;

	bit = 7 - n % 8;
	box_bitmap[n >> 3] = (1 << bit) | box_bitmap[n >> 3];
}

VOID creature_box_unmark(n)
WORD n;
{
	BYTE bit;

	bit = 7 - n % 8;
	box_bitmap[n >> 3] = (0 << bit) & box_bitmap[n >> 3];	/* the Amiga's bug: clears all eight boxes of the byte */
}
#else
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
#endif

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
	WORD i, ibx, iby, cx, cy, dy, dx, score, best, res, py, px, box;

	ship_get_map_pos(&py, &px);
	creature_box_from_xy(py, px, &box);
	cy = cur / BOX_COLS;
	cx = cur % BOX_COLS;
	best = 0;
	res = cur;
	for (i = 0; box_index[i] != box_index[NBOXES] && i < NBOXES; i++) {
		if (box_index[i] < box_index[i + 1]) {
			iby = i / BOX_COLS;
			ibx = i % BOX_COLS;
			dy = abs(cy - iby);
			dx = abs(cx - ibx);
#ifdef ATARI				/* the ST added the wrap */
			if (dx >= BOX_COLS / 2)	/* the columns wrap */
				dx = BOX_COLS - dx;
#endif
			score = (min(dy, dx) >> 1) + dy + dx;
			if (score > best && i != box) {
				res = i;
				best = score;
			}
		}
	}
#ifdef AMIGA
	if (res == cur)
		res = -1;
#endif
	return res;
}

VOID creature_mem_move(first, end, big)
WORD first, end;
BYTE big;
{
	WORD unit;

	if (big)
		unit = 2;
	else
		unit = 1;
	lmove(box_records + (LONG) first * BOX_UNIT_BYTES,
	    box_records + (LONG) first * BOX_UNIT_BYTES + (LONG) unit * BOX_UNIT_BYTES,
	    (LONG) ((UWORD) (end - first) * BOX_UNIT_BYTES));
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
	for (i = box + 1; i <= NBOXES; i++)
		box_index[i] += delta;
}

#ifdef ATARI				/* the Amiga's is the last function of the file (below) */
VOID creature_box_purge(box)
WORD box;
{
	UBYTE *p;
	WORD y, x, n;

	tv_get_pos(&y, &x);
	n = 0;
	do {
		for (p = (UBYTE *) creature_box_first(box); creature_box_more(p); p = (UBYTE *) creature_record_next(p)) {
			if (*p == OBJ_CREATURE) {
				creature_record_delete(box, p);
				break;
			}
		}
		n++;
	} while (n < 40);
}
#endif

VOID creature_record_delete(box, rec)
WORD box;
UBYTE *rec;
{
	WORD total;
	BYTE sign;
	WORD unit;

	if (box < 0)
		return;
	if (*rec == OBJ_CREATURE) {
		sign = -1;
		unit = 2;
	} else {
		unit = 1;
		sign = 0;
	}
	total = box_index[NBOXES];
	lmove(rec + (LONG) unit * BOX_UNIT_BYTES, rec, (LONG) ((UWORD) ((LONG) (box_records + (LONG) total * BOX_UNIT_BYTES - (rec + (LONG) unit * BOX_UNIT_BYTES)) / BOX_UNIT_BYTES) * BOX_UNIT_BYTES));
	creature_index_shift(box, sign, 0);
}

VOID creature_box_clear(box)
WORD box;
{
	WORD total, n, i, next;

	total = box_index[NBOXES];
	next = box_index[box + 1];
	n = next - box_index[box];
	lmove(box_records + (LONG) next * BOX_UNIT_BYTES, box_records + (LONG) box_index[box] * BOX_UNIT_BYTES,
	    (LONG) ((UWORD) (total - next) * BOX_UNIT_BYTES));
	for (i = box + 1; i <= NBOXES; i++)
		box_index[i] -= n;
	creature_box_unmark(box);
}

struct boxobj *creature_record_alloc(box, big)
WORD box;
BYTE big;
{
	WORD pos, total, victim;

	total = box_index[NBOXES];
	while (total >= BOX_UNITS - 1) {
		victim = creature_box_pick_victim(box);
#ifdef AMIGA
		creature_box_clear(victim);
#else
		if (victim == box)
			creature_box_purge(box);
		else
			creature_box_clear(victim);
#endif
		total = box_index[NBOXES];
	}
	pos = box_index[box];
	creature_mem_move(pos, total, big);
	creature_index_shift(box, big, -1);
	return (struct boxobj *) (box_records + (LONG) pos * BOX_UNIT_BYTES);
}

VOID creature_record_add(box, src, big)
WORD box;
UBYTE *src;
BYTE big;
{
	WORD pos, total, victim;

	total = box_index[NBOXES];
	while (total >= BOX_UNITS - 1) {
		victim = creature_box_pick_victim(box);
#ifdef AMIGA
		creature_record_delete(victim);	/* sic: the Amiga's passes no record (the ST clears the box) */
#else
		if (victim == box) {
			Error("deleting crts from curr box");
			creature_box_purge(box);
		} else
			creature_box_clear(victim);
#endif
		total = box_index[NBOXES];
	}
	pos = box_index[box];
	creature_mem_move(pos, total, big);
	creature_index_shift(box, big, -1);
	memmove_src2dest(src, box_records + (LONG) pos * BOX_UNIT_BYTES, big ? sizeof(struct boxobj) : BOX_UNIT_BYTES);
}

struct boxobj *creature_box_first(box)
WORD box;
{
	box_end = box_records + (LONG) box_index[box + 1] * BOX_UNIT_BYTES - BOX_UNIT_BYTES;
	return (struct boxobj *) (box_records + (LONG) box_index[box] * BOX_UNIT_BYTES);
}

BYTE creature_box_more(p)
UBYTE *p;
{
	return p <= box_end;
}

struct boxobj *creature_record_next(p)
register UBYTE *p;
{
	if (*p == OBJ_CREATURE)
		return (struct boxobj *) (p + 2 * BOX_UNIT_BYTES);
	return (struct boxobj *) (p + BOX_UNIT_BYTES);
}

BYTE creature_box_from_xy(y, x, pbox)
WORD y, x;
WORD *pbox;
{
	*pbox = y / BOX_H * BOX_COLS + x / BOX_W;
#if SF_FIX_BOX_BOUND
	if (*pbox < 0 || *pbox >= NBOXES)	/* sf.h: boxes 0..287 */
#else
	if (*pbox < 0 || *pbox > NBOXES)	/* lets NBOXES through: one past the last box (bugs.md) */
#endif
		return 0;
	return -1;
}

VOID creature_box_to_xy(idx, py, px)
WORD idx;
WORD *py, *px;
{
	*py = idx / BOX_COLS * BOX_H;
	*px = idx % BOX_COLS * BOX_W;
}

struct species *creature_species_ptr(i)
WORD i;
{
	return (struct species *) (creature_species + (LONG) i * (LONG) sizeof(struct species));
}

struct zlife *creature_zone_ptr(i)
UBYTE i;
{
	return (struct zlife *) (creature_zone_tab + i * (LONG) sizeof(struct zlife));
}

struct zenv *creature_zone_env_ptr(i)
UBYTE i;
{
	return (struct zenv *) (creature_zone_env_tab + i * (LONG) sizeof(struct zenv));
}

VOID creature_box_dump(box)
WORD box;
{
	UBYTE *p;
	WORD y, x;

	creature_box_to_xy(box, &y, &x);
	tw_reset_line_count();
	tw_printf("\t\tBox %d (%d,%d)\tContains: %d chunks\n", box, y, x, box_index[box + 1] - box_index[box]);
	for (p = (UBYTE *) creature_box_first(box); creature_box_more(p); p = (UBYTE *) creature_record_next(p)) {
		tw_printf("Class:  %d\t\tSpecies: %d\n", p[0], p[1]);
		tw_printf("Y: %d\tX: %d\n", p[3], p[2]);
		if (!confirm("More?"))
			break;
	}
}

#ifdef AMIGA
/* the Amiga's: counts the empty records of every box and does nothing with the count (the ST's purge came later) */
VOID creature_box_purge(box)
WORD box;
{
	UBYTE *p;
	WORD c, n;

	for (n = 0; n < NBOXES; n++) {
		c = 0;
		for (p = (UBYTE *) creature_box_first(n); creature_box_more(p); p = (UBYTE *) creature_record_next(p))
			if (*p == OBJ_NONE)
				c++;
	}
}
#endif
