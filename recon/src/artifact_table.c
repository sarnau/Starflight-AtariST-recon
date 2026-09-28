/*
 * artifact_table.c - the artifact placement table (8-byte records in the game state block) with one shared iterator.
 *
 * Original: STARFLT.AGO hunk 0, C:0x705A..0x72AE (596 bytes, five functions).  Starflight game code.
 *
 *   C:0705A  artifact_table_add          append a record to the first free slot (table gamestate+0x2a2..0x55a)   (Ghidra: artifact_table_add)
 *   C:070C2  artifact_table_rewind       iterator = start of the table                                        (artifact_table_rewind)
 *   C:070D2  artifact_table_find         find the next record of (star, orbit, acre), output its type, kind and place;
 *                                        returns its galaxy x (0 at the end of the table)                     (artifact_table_find)
 *   C:071A0  artifact_table_remove       delete the next record of (star, orbit) with that type by shifting the rest up
 *                                        (OBJ_MESSAGE also matches OBJ_SPECIAL)                               (artifact_table_remove)
 *   C:07232  artifact_table_find_simple  like find, matching (star, orbit, type), output the kind              (artifact_table_find_simple)
 *
 * The iterator artifact_iter (D:92CC) is shared: find/find_simple leave it on the record after the match.
 */
#include "sf.h"
#include "artifact.h"
#include "sys.h"
#include "gs.h"

extern struct artrec *artifact_iter;	/* D:92CC */


VOID artifact_table_add(gx, gy, orbit, acre, oy, ox, type, kind)
WORD gx, gy, orbit, acre, oy, ox, type, kind;
{
	register struct artrec *p, *end;

	p = (struct artrec *) (gsdata + GS_ARTIFACTS);
	end = (struct artrec *) (gsdata + GS_ARTIFACTS_END);
	while (p->ar_gx && p < end)
		p++;
	if (p < end) {
		p->ar_gx = gx;
		p->ar_gy = gy;
		p->ar_orbit = orbit;
		p->ar_acre = acre;
		p->ar_oy = oy;
		if (acre & 0x100)
			ox += AR_ACRE8;
		p->ar_ox = ox;
		p->ar_type = type;
		p->ar_kind = kind;
	}
}

VOID artifact_table_rewind()
{
	artifact_iter = (struct artrec *) (gsdata + GS_ARTIFACTS);
}

BYTE artifact_table_find(gx, gy, orbit, acre, ptype, pkind, poy, pox)
WORD gx, gy, orbit, acre;
WORD *ptype;
BYTE **pkind;
WORD *poy, *pox;
{
	while (artifact_iter->ar_gx) {
		if (artifact_iter->ar_gx == gx && artifact_iter->ar_gy == gy && artifact_iter->ar_orbit == orbit
		    && artifact_iter->ar_acre == (acre & 0xff)
		    && ((artifact_iter->ar_ox & AR_ACRE8) << 2) == (acre & 0x100))
			break;
		artifact_iter++;
	}
	*ptype = artifact_iter->ar_type;
	*pkind = &artifact_iter->ar_kind;
	*poy = artifact_iter->ar_oy;
	*pox = artifact_iter->ar_ox & 0x3f;
	if (gx = artifact_iter->ar_gx)
		artifact_iter++;
	return gx;
}

VOID artifact_table_remove(gx, gy, orbit, type)
WORD gx, gy, orbit, type;
{
	while (artifact_iter->ar_gx) {
		if (artifact_iter->ar_gx == gx && artifact_iter->ar_gy == gy && artifact_iter->ar_orbit == orbit
		    && (artifact_iter->ar_type == type || (type == OBJ_MESSAGE && artifact_iter->ar_type == OBJ_SPECIAL)))
			break;
		artifact_iter++;
	}
	if (artifact_iter->ar_gx)
		memmove_src2dest(artifact_iter + 1, artifact_iter, (WORD) ((BYTE *) (gsdata + GS_ARTIFACTS_END) - (BYTE *) (artifact_iter + 1)));
}

BYTE artifact_table_find_simple(gx, gy, orbit, type, pkind)
WORD gx, gy, orbit, type;
WORD *pkind;
{
	while (artifact_iter->ar_gx) {
		if (artifact_iter->ar_gx == gx && artifact_iter->ar_gy == gy && artifact_iter->ar_orbit == orbit
		    && artifact_iter->ar_type == type)
			break;
		artifact_iter++;
	}
	*pkind = artifact_iter->ar_kind;
	if (gx = artifact_iter->ar_gx)
		artifact_iter++;
	return gx;
}
