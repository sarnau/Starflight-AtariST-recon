/*
 * o1_scan_e.c - sensor scan, part 5: the alien scan screen, the planet scan entry, the element list and two slot ratios.
 *
 * Original: O01.OVL (unit O1), 0x0D36..0x133A.  Strings and the race-to-tile-library table in the data hunk (+Q).
 *
 *   O1:0D36  scan_alien_screen         scan screen for an encounter target: picks the tile library by race ("junk" for the
 *                                      wrecks, one per race), draws the SENSORS box and plays the scan sound
 *   O1:1070  scan_planet               planet scan: screen (0C0E) then composition text (007E)
 *   O1:10A2  scan_print_sensor_reading SENSOR READING: alien screen, then ELEMENTS: with up to four item names
 *   O1:11EE  scan_slot_bio_pct         100 * slot hit points / vessel type maximum hit points  (Ghidra: scan_fn_11ee_o1)
 *   O1:125C  scan_slot_energy_pct      100 * (shield + hp) / (type max shield + max hp), 0 for a slot without hit points
 */
#include "sf.h"
#include "w14_enc.h"
#include "w14_planet.h"

extern struct plrec *curplanet;		/* D:A1AC */
extern struct eslot aliens[];		/* D:D0AA */
extern struct vessel vtypes[];		/* D:D302 */

extern VOID scrcopy(), setshow(), panelfill(), fillrec(), Tdraw(), scrflip(), sndfrq(), snd_mute_all(), scrdiss(), Tfree();
extern VOID TLoad(), Error(), tw_printf();
extern VOID scan_split_pow10(), scan_draw_sensor_box(), scan_planet_screen(), scan_print_composition();
extern BYTE bridge_get_sensor_target(), crew_sci_skill_roll();
extern WORD enc_get_race(), enc_alien_type(), enc_alien_size();
extern BYTE *mineral_name();
extern LONG timrd();
extern WORD rand();

BYTE *racetile[] = {
	"VELOXI", "SPEMIN", "THRYNN", "ELOWAN", "MECHAN", "GAZURTOI", "UHLEK", "NOMAD",
	"MYSTERIO", "ENTERPRIZE", "MINSTREL", "VPROBE", "STARPORTS", "DERELICT", "POLICE"
};

VOID scan_alien_screen(bio, val, elems, slot)
WORD bio, val;
BYTE *elems;
BYTE slot;
{
	LONG t;
	WORD race, type;
	UWORD size, exp;
	WORD i, grp, tile, d;

	if (aliens[bridge_get_sensor_target()].es_flag13 == 8) {
		grp = 2;
		tile = 0x4a;
		d = 0;
	} else {
		grp = 4;
		switch (race = enc_get_race()) {
		case 13:
			tw_printf("Can't scan starport!\n");
			return;
		case 7:
			TLoad(0x42, "junk", 4);
			tile = enc_alien_type(bridge_get_sensor_target());
			switch (tile) {
			case 1:
				tile = 0;
				break;
			case 2:
				tile = 2;
				break;
			default:
				Error("bad uhlek tile#");
			}
			d = 3;
			break;
		case 10:
			TLoad(0x42, "junk", 4);
			tile = 8;
			d = 1;
			break;
		case 14:
			TLoad(0x42, "junk", 4);
			tile = 6;
			d = 1;
			break;
		case 1:
		case 2:
		case 3:
		case 4:
		case 5:
		case 6:
			TLoad(race == 9 || race == 15 ? 0x41 : 0x42, racetile[race - 1], 4);
			type = enc_alien_type(bridge_get_sensor_target());
			switch (type) {
			case 0:
				tile = 3;
				break;
			case 1:
				tile = 2;
				break;
			case 2:
				tile = 4;
				break;
			case 3:
				Error("UNKNOWN sensors don't exist");
				break;
			}
			d = 3;
			break;
		case 8:
		case 9:
		case 11:
		case 12:
		case 15:
			TLoad(race == 9 || race == 15 ? 0x41 : 0x42, racetile[race - 1], 4);
			tile = 2;
			d = 1;
			break;
		default:
			Error("bad alien race %d", enc_get_race());
		}
	}
	scrcopy();
	setshow(0);
	panelfill(1);
	fillrec(0x1f4a, 0x2f05, 0x1f65, 0x2f2c, 0);
	Tdraw(0x1f49, 0x2f04, grp, tile);
	size = enc_alien_size(slot);
	scan_split_pow10(&size, &exp);
	scan_draw_sensor_box(0, (BYTE) size, exp, bio, val);
	scrflip();
	scrcopy();
	Tdraw(0x1f49, 0x2f04, grp, tile);
	Tdraw(0x1f49, 0x2f04, grp, tile + d);
	setshow(-1);
	t = timrd();
	i = 0;
	do {
		sndfrq(0, rand(0x354) + 0x11c, 0x7f);
		while (timrd() <= t)
			;
		t++;
		i++;
	} while (i < 0x24);
	snd_mute_all();
	if (race != 14 && grp != 2)
		scrdiss();
	scrcopy();
	if (grp == 4)
		Tfree(4);
}

VOID scan_planet()
{
	scan_planet_screen(curplanet->pr_mass, curplanet->pr_bio, curplanet->pr_min);
	scan_print_composition();
}

VOID scan_print_sensor_reading(bio, val, elems, slot)
WORD bio, val;
BYTE *elems;
BYTE slot;
{
	scan_alien_screen(bio, val, elems, slot);
	setshow(-1);
	tw_printf("SENSOR READING:\n");
	if (!elems[0] && !elems[1] && !elems[2] && !elems[3]) {
		scrcopy();
		return;
	}
	tw_printf("ELEMENTS: \n");
	if (elems[0] > 0)
		tw_printf("  %s\n", crew_sci_skill_roll() ? mineral_name(elems[0]) : "unknown");
	if (elems[1] > 0)
		tw_printf("  %s\n", crew_sci_skill_roll() ? mineral_name(elems[1]) : "unknown");
	if (elems[2] > 0)
		tw_printf("  %s\n", crew_sci_skill_roll() ? mineral_name(elems[2]) : "unknown");
	if (elems[3] > 0)
		tw_printf("  %s\n", crew_sci_skill_roll() ? mineral_name(elems[3]) : "unknown");
	scrcopy();
}

LONG scan_slot_bio_pct(n)
BYTE n;
{
	LONG v;

	v = 100;
	v *= aliens[n].es_hp;
	v /= vtypes[aliens[n].es_type].vs_hp;
	return v;
}

LONG scan_slot_energy_pct(n)
BYTE n;
{
	LONG v;

	if (aliens[n].es_hp == 0)
		return 0;
	v = 100;
	v *= (LONG) aliens[n].es_shield + aliens[n].es_hp;
	v /= (LONG) vtypes[aliens[n].es_type].vs_shield + vtypes[aliens[n].es_type].vs_hp;
	return v;
}
