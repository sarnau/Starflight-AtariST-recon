/*
 * artifact_table.c - the artifact placement table (8-byte records in the game state block) with one shared iterator.
 *
 * Original: STARFLT.AGO hunk 0, C:0x705A..0x72AE (596 bytes, five functions).  Starflight game code.
 *
 *   C:0705A  artifact_table_add          append a record to the first free slot (table gamestate+0x2a2..0x55a)   (Ghidra: artifact_table_add)
 *   C:070C2  artifact_table_rewind       iterator = start of the table                                        (artifact_table_rewind)
 *   C:070D2  artifact_table_find         find the next record matching (kind, x, y, sub|0x100 flag), output its fields;
 *                                        returns the kind of the record after the match (0 at the end)        (artifact_table_find)
 *   C:071A0  artifact_table_remove       delete the next record matching (kind, x, y, type) by shifting the rest up
 *                                        (type 3 also matches type 4)                                         (artifact_table_remove)
 *   C:07232  artifact_table_find_simple  like find, matching (kind, x, y, type), output byte +7                  (artifact_table_find_simple)
 *
 * The iterator artifact_iter (D:92CC) is shared: find/find_simple leave it on the record after the match.
 */
#include "sf.h"
#include "artifact.h"
#include "sys.h"
#include "gs.h"

extern struct artrec *artifact_iter;	/* D:92CC */


VOID artifact_table_add(kind, x, y, sub, d, e, f, g)
WORD kind, x, y, sub, d, e, f, g;
{
	register BYTE *p, *end;

	p = (BYTE *) (gsdata + GS_ARTIFACTS);
	end = (BYTE *) (gsdata + GS_ARTIFACTS_END);
	while (*p && p < end)
		p += 8;
	if (p < end) {
		p[0] = kind;
		p[1] = x;
		p[2] = y;
		p[3] = sub;
		p[4] = d;
		if (sub & 0x100)
			e += 0x40;
		p[5] = e;
		p[6] = f;
		p[7] = g;
	}
}

VOID artifact_table_rewind()
{
	artifact_iter = (struct artrec *) (gsdata + GS_ARTIFACTS);
}

BYTE artifact_table_find(kind, x, y, sub, ptype, pdata, pd, pflags)
WORD kind, x, y, sub;
WORD *ptype;
BYTE **pdata;
WORD *pd, *pflags;
{
	while (artifact_iter->ar_kind) {
		if (artifact_iter->ar_kind == kind && artifact_iter->ar_x == x && artifact_iter->ar_y == y
		    && artifact_iter->ar_sub == (sub & 0xff)
		    && ((artifact_iter->ar_flags & 0x40) << 2) == (sub & 0x100))
			break;
		artifact_iter++;
	}
	*ptype = artifact_iter->ar_type;
	*pdata = &artifact_iter->ar_obj_kind;
	*pd = artifact_iter->ar_obj_y;
	*pflags = artifact_iter->ar_flags & 0x3f;
	if (kind = artifact_iter->ar_kind)
		artifact_iter++;
	return kind;
}

VOID artifact_table_remove(kind, x, y, type)
WORD kind, x, y, type;
{
	while (artifact_iter->ar_kind) {
		if (artifact_iter->ar_kind == kind && artifact_iter->ar_x == x && artifact_iter->ar_y == y
		    && (artifact_iter->ar_type == type || (type == 3 && artifact_iter->ar_type == 4)))
			break;
		artifact_iter++;
	}
	if (artifact_iter->ar_kind)
		memmove_src2dest(artifact_iter + 1, artifact_iter, (WORD) ((BYTE *) (gsdata + GS_ARTIFACTS_END) - (BYTE *) (artifact_iter + 1)));
}

BYTE artifact_table_find_simple(kind, x, y, type, pdata)
WORD kind, x, y, type;
WORD *pdata;
{
	while (artifact_iter->ar_kind) {
		if (artifact_iter->ar_kind == kind && artifact_iter->ar_x == x && artifact_iter->ar_y == y
		    && artifact_iter->ar_type == type)
			break;
		artifact_iter++;
	}
	*pdata = artifact_iter->ar_obj_kind;
	if (kind = artifact_iter->ar_kind)
		artifact_iter++;
	return kind;
}
