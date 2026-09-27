/*
 * gamecore.c - small game-state helpers at the very start of the game code: state block accessors, ship mass and
 * acceleration, the top-level state number, the ENCNTRS.DAT loader.
 *
 * Original: STARFLT.AGO hunk 0, C:0x00AE..0x029C.  Ghidra names in brackets.
 *
 *   C:000AE  stamp_get      read the long at GS+0x1A56                      (game_get_state_long_1a56)
 *   C:000C0  stamp_clear    clear the long at GS+0x1A56                     (game_set_state_long_1a56)
 *   C:000D4  panelfill      fill the fixed panel rectangle with a colour    (gfx_fill_fixed_panel)
 *   C:000F8  hidecoords     set the "hide galaxy coordinates" flag          (game_set_byte_bc40)
 *   C:00106  galcoords      print the galaxy position "%3d  %3d" (random digits when hidden)  (hyper_print_galaxy_coords)
 *   C:00180  shipmass       ship mass from the equipment                    (ship_calc_mass)
 *   C:001E2  shipaccel      500 * engine class / mass                       (ship_calc_acceleration)
 *   C:00204  setstate       remember the top-level state number             (game_set_state)
 *   C:00212  isplanet       state is 3 or 6 (planet surface)                (game_state_is_planet)
 *   C:00232  encread        file callback: the first 0xCC bytes of ENCNTRS.DAT   (enc_read_encntrs_cb)
 *   C:00266  encload        open ENCNTRS.DAT                                (enc_load_encntrs_dat)
 *
 * shipaccel -> shipmass is a bsr.b (same file).  The two "%3d  %3d" strings of galcoords are not merged by the compiler.
 */
#include "w7_gs.h"

extern BYTE hidecoordsf;	/* D:BC40 */
extern BYTE gal_x, gal_y;		/* D:A730 / A731 galaxy position */
extern WORD armor;		/* D:A732 */
extern WORD curstate;		/* D:915A */
extern LONG encinst;		/* D:BE98 */
extern WORD enc_cur_type, enc_cur_inst;	/* D:BE9C / BE9E */
extern BYTE enctypes[];		/* D:BDCC */

LONG game_state_get_long();
VOID game_state_set_long(), fillrec(), prntat(), fileproc();
WORD rand(), Fread();
LONG game_state_ptr();

LONG stamp_get()
{
	return game_state_get_long(0x1a56);
}

VOID stamp_clear()
{
	game_state_set_long(0x1a56, 0L);
}

VOID panelfill(colour)
WORD colour;
{
	fillrec(0x1f43, 0x2ee4, 0x1f65, 0x2f2c, colour);
}

VOID hidecoords(v)
BYTE v;
{
	hidecoordsf = v;
}

VOID galcoords()
{
	if (!hidecoordsf)
		prntat(0x1f41, 0x1f58, -2, "%3d  %3d", (UBYTE) gal_y, (UBYTE) gal_x);
	else
		prntat(0x1f41, 0x1f58, -2, "%3d  %3d", rand(0xfb), rand(0xdd));
}

WORD shipmass()
{
	WORD mass, n;

	mass = 50;
	if (gs_engine)
		mass += 50;
	n = (armor + 299) / 300;
	mass += n * n * 9;
	mass += (UBYTE) gs_pods * 10;
	if (gs_missile)
		mass += 5;
	if (gs_shield)
		mass += 5;
	return mass;
}

WORD shipaccel()
{
	return (UBYTE) gs_engine * 500 / shipmass();
}

VOID setstate(s)
WORD s;
{
	curstate = s;
}

BYTE isplanet()
{
	return curstate == 3 || curstate == 6;
}

WORD encread(fh)
WORD fh;
{
	if (Fread(fh, enctypes, 0xcc) != 0xcc)
		return 0;
	encinst = game_state_ptr(0xcf6);
	return -1;
}

VOID encload()
{
	fileproc('A', "encntrs.dat", 0, encread);
	enc_cur_type = -1;
	enc_cur_inst = -1;
}
