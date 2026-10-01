/*
 * o1_scan_screen.c - sensor scan, part 5: the alien scan screen, the planet scan entry, the element list and two slot ratios.
 *
 * Original: O01.OVL (unit O1), 0x0D36..0x133A.  Strings and the race-to-tile-library table in the data hunk (+Q).
 *
 *   O1:0D36  scan_alien_screen         scan screen for an encounter target: picks the tile library by race ("junk" for the
 *                                      Uhlek, the Enterprize and the derelict, a wreck from STARS), draws the SENSORS
 *                                      box and plays the scan sound
 *   O1:1070  scan_planet               planet scan: screen (0C0E) then composition text (007E)
 *   O1:10A2  scan_print_sensor_reading SENSOR READING: alien screen, then ELEMENTS: with up to four item names
 *   O1:11EE  scan_slot_bio_pct         100 * slot hit points / vessel type maximum hit points
 *   O1:125C  scan_slot_energy_pct      100 * (shield + hp) / (type max shield + max hp), 0 for a slot without hit points
 */
#include "sf.h"
#include "enc.h"
#include "planet.h"
#include "bridge.h"
#include "gfx.h"
#include "gs.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "race.h"
#include "tiles.h"
#include "sndfrq.h"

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

	if (aliens[bridge_get_sensor_target()].al_frame == AL_WRECK) {
		grp = TG_MAP;
		tile = STARS_WRECK;
		d = 0;
	} else {
		grp = TG_PICTURE;
		switch (race = enc_get_race()) {
		case RACE_STARPORT:
			tw_printf("Can't scan starport!\n");
			return;
		case RACE_UHLEK:
			TLoad(DISK_FLIGHT, "junk", TG_PICTURE);
			tile = enc_alien_type(bridge_get_sensor_target());
			switch (tile) {		/* the vessel type */
			case VT_SCOUT:
				tile = JUNK_UHLEK;
				break;
			case VT_WARSHIP:
				tile = JUNK_UHLEK2;
				break;
			default:
				Error("bad uhlek tile#");
			}
			d = 3;
			break;
		case RACE_ENTERPRIZE:
			TLoad(DISK_FLIGHT, "junk", TG_PICTURE);
			tile = JUNK_ENTERPRIZE;
			d = 1;
			break;
		case RACE_DERELICT:
			TLoad(DISK_FLIGHT, "junk", TG_PICTURE);
			tile = JUNK_DERELICT;
			d = 1;
			break;
		case RACE_VELOXI:
		case RACE_SPEMIN:
		case RACE_THRYNN:
		case RACE_ELOWAN:
		case RACE_MECHAN:
		case RACE_GAZURTOI:
			TLoad(ALIEN_PIC_DISK(race == RACE_MYSTERIO || race == RACE_POLICE), racetile[race - 1], TG_PICTURE);
			type = enc_alien_type(bridge_get_sensor_target());
			switch (type) {
			case VT_TRANSPORT:
				tile = PIC_TRANSPORT;
				break;
			case VT_SCOUT:
				tile = PIC_SCOUT;
				break;
			case VT_WARSHIP:
				tile = PIC_WARSHIP;
				break;
			case VT_OTHER:
				Error("UNKNOWN sensors don't exist");
				break;
			}
			d = 3;
			break;
		case RACE_NOMAD:
		case RACE_MYSTERIO:
		case RACE_MINSTREL:
		case RACE_VPROBE:
		case RACE_POLICE:
			TLoad(ALIEN_PIC_DISK(race == RACE_MYSTERIO || race == RACE_POLICE), racetile[race - 1], TG_PICTURE);
			tile = PIC_SHIP;
			d = 1;
			break;
		default:
			Error("bad alien race %d", enc_get_race());
		}
	}
	scrcopy();
	setshow(0);
	panelfill(CLR_WHITE);
	fillrec(AT(10), AT_MID(37), AT(37), AT_MID(76), CLR_BLACK);
	Tdraw(AT(9), AT_MID(36), grp, tile);
	size = enc_alien_mass(slot);
	scan_split_pow10(&size, &exp);
	scan_draw_sensor_box(0, (BYTE) size, exp, bio, val);
	scrflip();
	scrcopy();
	Tdraw(AT(9), AT_MID(36), grp, tile);
	Tdraw(AT(9), AT_MID(36), grp, tile + d);
	setshow(-1);
	t = timrd();
	i = 0;
	do {
		sndfrq(SV_A, rand(PLAT(852, 1356)) + PLAT(284, 452), SND_FULL);
		while (timrd() <= t)
			;
		t++;
		i++;
	} while (i < 36);
	snd_mute_all();
	if (race != RACE_DERELICT && grp != TG_MAP)
		scrdiss();
	scrcopy();
	if (grp == TG_PICTURE)
		Tfree(TG_PICTURE);
}

VOID scan_planet()
{
	scan_planet_screen(curplanet->pl_mass, curplanet->pl_bio, curplanet->pl_min);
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
	v *= aliens[n].al_hp;
	v /= vtypes[aliens[n].al_type].vs_hp;
	return v;
}

LONG scan_slot_energy_pct(n)
BYTE n;
{
	LONG v;

	if (aliens[n].al_hp == 0)
		return 0;
	v = 100;
	v *= (LONG) aliens[n].al_shield + aliens[n].al_hp;
	v /= (LONG) vtypes[aliens[n].al_type].vs_shield + vtypes[aliens[n].al_type].vs_hp;
	return v;
}
