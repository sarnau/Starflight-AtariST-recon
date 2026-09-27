/*
 * bridge_stat.c - ship condition percentages and the STATUS side panel of the Bridge (damage %, cargo %, shield and power bars,
 * ENERGY line with the fuel warnings, DATE/DAMAGE/CARGO/ENERGY/SHIELDS/WEAP panel).
 *
 * Original: STARFLT.AGO hunk 0, C:0x9970..0x9F08 (1432 bytes).  Starflight game code (nothing to port); strings are in the data hunk (+S).
 *
 *   C:09970  ship_damage_percent            100 - mean condition of armor, engines, sensors, communications and the installed shield / missile / laser
 *   C:099F0  cargo_used_percent             used cargo of the hold in percent of the pod capacity
 *   C:09A18  bridge_draw_shield_bar         14-step bar of the shield energy (0 when down, in a nebula or without shields)
 *   C:09AAC  bridge_draw_power_bar          14-step bar of armor condition and armor points
 *   C:09B24  bridge_shields_up              getter (shields_up)
 *   C:09B32  bridge_weapons_armed           getter (weapons_armed)
 *   C:09B40  bridge_draw_energy_line        ENERGY: fuel amount (%3d.%1d) or NONE; "Fuel Supply Low!/Critical!/You are Out of Fuel!" once each
 *   C:09C92  bridge_draw_status_values      the values of the STATUS panel (date, damage, cargo, energy, shields, weapons, bars)
 *   C:09E10  bridge_draw_status_panel       the STATUS panel labels; sets panel_kind = 0
 *
 * The module defines fuel_low_warned / fuel_crit_warned (D:1549 / D:154A, initialised 0, between the strings of bridge_cmd_cruise_toggle
 * and those of bridge_draw_energy_line).  The date decoder (date_decode) fills three words; the print order is day.hour-month-year.
 */
#include "sf.h"
#include "w10_ext.h"

extern UWORD cargo_used_volume_cur();			/* C:2FE6 used cargo (inventory 0) */
extern WORD ship_get_fuel_burn();			/* ov1_0146c */

WORD ship_damage_percent()
{
	WORD sum, count;

	sum = gs_armor_cond + gs_engine_cond + gs_sensor_cond + gs_comm_cond;
	count = 4;
	if (gs_shield) {
		sum += gs_shield_cond;
		count++;
	}
	if (gs_missile) {
		sum += gs_missile_cond;
		count++;
	}
	if (gs_laser) {
		sum += gs_laser_cond;
		count++;
	}
	sum = sum / count;
	return 100 - sum;
}

WORD cargo_used_percent()
{
	cargo_select(0);
	return cargo_used_volume_cur() / (gs_pods * 5 + 5);
}

VOID bridge_draw_shield_bar()
{
	LONG t;
	WORD n;

	if (!in_nebula && bridge_shields_up() && gs_shield) {
		t = (LONG) gs_shield_energy * 14;
		t = t / 12500;
		n = t;
		n = min16(n, 14);
	} else
		n = 0;
	fillrec(0x1f51, 0x2ee9, 0x1f5f, 0x2eeb, 1);
	fillrec(0x1f5d - n + 2, 0x2ee9, 0x1f5f, 0x2eeb, 2);
}

VOID bridge_draw_power_bar()
{
	WORD n;

	n = (gs_armor_cond * 2 * 14 + gs_armor_pts * 14) / 0x6a4;
	n = min16(n, 14);
	fillrec(0x1f51, 0x2ef4, 0x1f5f, 0x2ef6, 1);
	fillrec(0x1f5d - n + 2, 0x2ef4, 0x1f5f, 0x2ef6, 2);
}

BYTE bridge_shields_up()
{
	return shields_up;
}

BYTE bridge_weapons_armed()
{
	return weapons_armed;
}

BYTE fuel_low_warned = 0;		/* D:1549 */
BYTE fuel_crit_warned = 0;		/* D:154A */

VOID bridge_draw_energy_line(y, x)
WORD y, x;
{
	WORD fuel2, fuel, colour, cap;

	cap = ship_get_fuel_burn();
	cargo_select(0);
	fuel = cargo_hold_amount(1, 6);
	if (fuel < cap / 9)
		colour = 0x12;
	else
		colour = -2;
	if (fuel) {
		fuel_out = 0;
		txt_printf_at(y, x, colour, "%3d.%1d", fuel / 10, fuel % 10);
		fuel2 = cargo_hold_amount(1, 6);
		if (!fuel_low_warned && fuel2 < cap * 19) {
			delay_or_key();
			fuel_low_warned = -1;
			msg_printf("Fuel Supply Low!\n");
			tw_redraw_buffer();
		} else if (!fuel_crit_warned && fuel2 < cap * 9) {
			delay_or_key();
			fuel_crit_warned = -1;
			msg_printf("Fuel Supply Critical!\n");
			tw_redraw_buffer();
		} else {
			if (fuel2 > cap * 19)
				fuel_low_warned = 0;
			if (fuel2 > cap * 9)
				fuel_crit_warned = 0;
		}
	} else {
		txt_printf_at(y, x, colour, "NONE ");
		if (!fuel_out) {
			msg_printf("You are Out of Fuel!\n");
			tw_redraw_buffer();
			fuel_out = -1;
		}
	}
}

VOID bridge_draw_status_values(flip)
BYTE flip;
{
	WORD year, month, day;

	if (flip) {
		scrcopy();
		setshow(0);
	}
	date_decode(-1, &year, &month, &day);
	txt_printf_at(0x1f4a, 0x2ef8, -2, "%02d.%02d-%02d-%04d", day, clock_hour, month, year);
	txt_printf_at(0x1f50, 0x2f18, -2, "%3d%%", ship_damage_percent());
	txt_printf_at(0x1f54, 0x2f18, -2, "%3d%%", cargo_used_percent());
	bridge_draw_energy_line(0x1f58, 0x2f18);
	if (gs_shield) {
		if (bridge_shields_up())
			txt_printf_at(0x1f5c, 0x2f1c, -2, "UP  ");
		else
			txt_printf_at(0x1f5c, 0x2f1c, -2, "DOWN");
	} else
		txt_printf_at(0x1f5c, 0x2f1c, -2, "NONE");
	if ((gs_laser && !weapon_b) || (gs_missile && !weapon_a)) {
		if (bridge_weapons_armed())
			txt_printf_at(0x1f60, 0x2f10, -2, "ARMED  ");
		else
			txt_printf_at(0x1f60, 0x2f10, -2, "UNARMED");
	} else
		txt_printf_at(0x1f60, 0x2f10, -2, "NONE");
	bridge_draw_shield_bar();
	bridge_draw_power_bar();
	if (flip) {
		scrflip();
		setshow(-1);
	}
}

VOID bridge_draw_status_panel(flip)
BYTE flip;
{
	if (flip) {
		scrcopy();
		setshow(0);
	}
	fillrec(0x1f43, 0x2ee4, 0x1f65, 0x2f2c, 1);
	Tdim(0x1f42, 0x2ee2, 1, 14);
	txt_printf_at(0x1f44, 0x2efc, -2, "STATUS");
	txt_printf_at(0x1f4a, 0x2ee4, -2, "DATE:");
	txt_printf_at(0x1f50, 0x2efc, -2, "DAMAGE:");
	txt_printf_at(0x1f54, 0x2efc, -2, "CARGO:");
	txt_printf_at(0x1f58, 0x2efc, -2, "ENERGY:");
	txt_printf_at(0x1f5c, 0x2efc, -2, "SHIELDS:");
	txt_printf_at(0x1f60, 0x2efc, -2, "WEAP:");
	bridge_draw_status_values(0);
	if (flip) {
		scrflip();
		setshow(-1);
	}
	panel_kind = 0;
}
