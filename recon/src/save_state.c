/*
 * save_state.c - the game state block (0x1C00 bytes, the saved game) and its accessors.
 *
 * Original: STARFLT.AGO hunk 0, C:0x6BDE..0x6E7C (670 bytes, 13 functions, inline strings).  Starflight game code.
 *
 *   C:06BDE  save_clear_state      zero the state block                                             (Ghidra: save_clear_state)
 *   C:06BF6  game_noop_hook_6bf6        empty                                                            (game_noop_hook_6bf6)
 *   C:06BFE  save_read_state_cb   fileproc callback: read the block, true when complete            (save_read_state_cb)
 *   C:06C26  save_load_game      slot 0 = "game.dat", n = "gameN.dat"                              (save_load_game)
 *   C:06C82  save_write_state_cb  fileproc callback: write the block                                (save_write_state_cb)
 *   C:06CAA  save_save_game      same names, mode 2                                                (save_save_game)
 *   C:06D08  game_state_ptr         address of a byte offset in the block                            (game_state_ptr)
 *   C:06D1C  game_state_set_string      copy a string to an offset, NUL at offset+max-1                   (game_state_set_string)
 *   C:06D54  game_state_get_long / game_state_set_long / game_state_set_word                                              (game_state_get_long ...)
 *   C:06D96  game_state_bit_test / game_state_bit_set / game_state_bit_clear  bit n of the block starting at offset (n >= 8 moves the byte)
 *   C:06E3A  game_state_byte_add     block byte += delta, clamped to 0..255
 *
 * The state block itself is D:A1CC (0x1C00 bytes).  Offsets seen so far: 0x1e credits (long).
 */
#include "sf.h"

extern UBYTE gamestate[];	/* D:A1CC, 0x1C00 bytes */

extern WORD Fread(), Fwrite(), min16(), max16();
extern VOID memset(), movmem(), sprintf(), strcpy(), fileproc();

VOID save_clear_state()
{
	memset(gamestate, 0x1c00, 0);
}

VOID game_noop_hook_6bf6()
{
}

BYTE save_read_state_cb(fh)
WORD fh;
{
	return Fread(fh, gamestate, 0x1c00) == 0x1c00 ? 1 : 0;
}

VOID save_load_game(slot)
WORD slot;
{
	BYTE path[79];

	if (slot)
		sprintf(path, "game%d.dat", slot);
	else
		strcpy(path, "game.dat");
	fileproc(0x41, path, 0, save_read_state_cb);
}

BYTE save_write_state_cb(fh)
WORD fh;
{
	return Fwrite(fh, gamestate, 0x1c00) == 0x1c00 ? 1 : 0;
}

VOID save_save_game(slot)
WORD slot;
{
	BYTE path[79];

	if (slot)
		sprintf(path, "game%d.dat", slot);
	else
		strcpy(path, "game.dat");
	fileproc(0x41, path, 2, save_write_state_cb);
}

BYTE *game_state_ptr(off)
WORD off;
{
	return (BYTE *) (gamestate + off);
}

VOID game_state_set_string(off, max, s)
WORD off, max;
BYTE *s;
{
	movmem(s, gamestate + off, max);
	gamestate[off + max - 1] = 0;
}

LONG game_state_get_long(off)
WORD off;
{
	return *(LONG *) (gamestate + off);
}

VOID game_state_set_long(off, v)
WORD off;
LONG v;
{
	*(LONG *) (gamestate + off) = v;
}

VOID game_state_set_word(off, v)
WORD off, v;
{
	*(WORD *) (gamestate + off) = v;
}

WORD game_state_bit_test(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	return gamestate[off] & (1 << bit);
}

VOID game_state_bit_set(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	gamestate[off] |= 1 << bit;
}

VOID game_state_bit_clear(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	gamestate[off] &= ~(1 << bit);
}

VOID game_state_byte_add(off, delta)
WORD off, delta;
{
	delta += gamestate[off] & 0xff;
	gamestate[off] = min16(0xff, max16(0, delta));
}
