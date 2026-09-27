/*
 * o1_enc_vessels.c - load the alien ship types of the encounter race from vessels.dat.
 * Compiled with +S (string constants in the data segment).
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x7E4A..0x812E (740 bytes).
 *
 *   7E4A  enc_read_vessel_records_cb  disk callback: read 22-byte records until the race matches, then the next two
 *   7EB4  enc_load_vessel_types       vessels.dat -> up to 4 ship types (vtypes[]) for the encounter race, creates the ships
 *                                     of the alien slots, sets D:D3FE / D:D3FD flags and the alien strength D:D382
 */
#include "enc.h"

extern struct vrec *vbuf;
extern BYTE comm_aliens_armed, comm_aliens_shielded;
extern WORD rand(), enc_get_race(), Fread();
extern VOID *arena_alloc();
extern VOID fileproc(), enc_get_flags(), enc_create_ship(), Error();

WORD enc_read_vessel_records_cb(fh)
WORD fh;
{
	WORD i;

	i = 0;
	do {
		if (Fread(fh, vbuf, 0x16) != 0x16)
			return 0;
	} while (enc_get_race() != vbuf->vr_race);
	i++;
	while (i <= 2) {
		Fread(fh, vbuf + i, 0x16);
		i++;
	}
	return -1;
}

VOID enc_load_vessel_types()
{
	WORD total;
	struct vrec *recs[3];
	WORD vsum, j;
	BYTE pick, i, count, flags[4];

	count = 0;
	vbuf = arena_alloc(0x42, "iapwr");
	fileproc(0x42, "vessels.dat", 0, enc_read_vessel_records_cb);
	for (i = 0; i < 3; i++)
		recs[i] = 0;
	for (i = 0; i <= 2; i++)
		if (enc_get_race() == vbuf[i].vr_race)
			recs[vbuf[i].vr_type % 3] = &vbuf[i];
	enc_get_flags(&flags[1], &flags[2], &flags[0], &flags[3]);
	for (i = 0; i <= 3; i++)
		if (flags[i])
			count++;
	if (!count)
		Error("no ship types");
	for (i = 0; i <= 3; i++)
		if (recs[i % 3])
			vtypes[i] = *(struct vessel *) recs[i % 3];
	for (j = 0, total = 0; j < nalien; j++) {
		pick = -1;
		do {
			pick = rand(4);
		} while (!flags[pick]);
		pick = pick % 3;
		enc_create_ship(j + 1, recs[pick], 0);
		comm_aliens_shielded |= recs[pick]->vr_shield_lo;
		vsum = recs[pick]->vr_laser + recs[pick]->vr_missile_class;
		comm_aliens_armed |= vsum;
		total += recs[pick]->vr_str;
	}
	alien_str = total;
}
