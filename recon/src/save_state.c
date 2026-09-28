/*
 * save_state.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: save_state, crew_bank.
 */
#include "sf.h"
#include "sys.h"
#include "gs.h"

/*
 * save_state: the game state block (0x1C00 bytes, the saved game) and its accessors.
 *
 * Original: STARFLT.AGO hunk 0, C:0x6BDE..0x6E7C (670 bytes, 13 functions, inline strings).  Starflight game code.
 *
 *   C:06BDE  save_clear_state      zero the state block                                             (Ghidra: save_clear_state)
 *   C:06BF6  save_noop_hook        empty                                                            (game_noop_hook_6bf6)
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
VOID save_clear_state()
{
	memset(gsdata, GS_SIZE, 0);
}

VOID save_noop_hook()
{
}

BYTE save_read_state_cb(fh)
WORD fh;
{
	return Fread(fh, gsdata, GS_SIZE) == GS_SIZE ? 1 : 0;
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
	return Fwrite(fh, gsdata, GS_SIZE) == GS_SIZE ? 1 : 0;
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
	return (BYTE *) (gsdata + off);
}

VOID game_state_set_string(off, max, s)
WORD off, max;
BYTE *s;
{
	memmove_src2dest(s, gsdata + off, max);
	gsdata[off + max - 1] = 0;
}

LONG game_state_get_long(off)
WORD off;
{
	return *(LONG *) (gsdata + off);
}

VOID game_state_set_long(off, v)
WORD off;
LONG v;
{
	*(LONG *) (gsdata + off) = v;
}

VOID game_state_set_word(off, v)
WORD off, v;
{
	*(WORD *) (gsdata + off) = v;
}

WORD game_state_bit_test(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	return gsdata[off] & (1 << bit);
}

VOID game_state_bit_set(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	gsdata[off] |= 1 << bit;
}

VOID game_state_bit_clear(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	gsdata[off] &= ~(1 << bit);
}

VOID game_state_byte_add(off, delta)
WORD off, delta;
{
	delta += gsdata[off] & 0xff;
	gsdata[off] = min(0xff, max(0, delta));
}

/*
 * crew_bank: delete a crew roster record; the bank (interest and transaction log) in the game state block.
 *
 * Original: STARFLT.AGO hunk 0, C:0x6E7C..0x705A (478 bytes, three functions).  Starflight game code.
 *
 *   C:06E7C  crew_delete_record  crew_delete_record(idx): the roster is 25 records of 22 bytes at gamestate+0x22; shift the
 *                                rest down, clear the last one, and fix the six station words at 0x248..0x252 (-1 for the
 *                                deleted record, minus 22 for later ones)                                (Ghidra: crew_delete_record)
 *   C:06F32  bank_apply_interest 12% per 300-day year on the credits (long at 0x1e) for the days since the word at 0x562;
 *                                logged as transaction type 5                                          (bank_apply_interest)
 *   C:06FC8  bank_log_transaction bank_log_transaction(type, amount): 8-byte records {byte type, word date, long amount} at
 *                                gamestate+0x254, count at 0x29c (max 9: then the log scrolls)          (bank_log_transaction)
 *
 * bank_apply_interest -> bank_log_transaction is a `bsr.b': one source file.  stardate is the word at gamestate+0x29e,
 * bank_date the word at 0x562 (last interest date), bank_count the byte at 0x29c.
 */
extern UBYTE bank_count;	/* D:A468 = gamestate+0x29c */


VOID crew_delete_record(idx)
WORD idx;
{
	WORD i, off;

	off = idx * 22;
	memmove_src2dest(gsdata + (GS_CREW + CR_SIZE) + off, gsdata + GS_CREW + off, (NCREW - idx - 1) * CR_SIZE);
	memset(gsdata + (GS_CREW + (NCREW - 1) * CR_SIZE), CR_SIZE, 0);
	for (i = 0x248; i <= 0x252; i += 2) {
		if (*(WORD *) (gsdata + i) == off)
			game_state_set_word(i, -1);
		else if (*(WORD *) (gsdata + i) > off)
			game_state_set_word(i, *(WORD *) (gsdata + i) - 22);
	}
}

VOID bank_apply_interest()
{
	LONG amount;

	if (game_time > bank_date) {
		amount = game_state_get_long(GS_CREDITS) * 12;
		amount /= 100;
		amount *= (LONG) (game_time - bank_date);
		amount /= 300;
		if (amount > 0) {
			bank_log_transaction(5, amount);
			game_state_set_word(GS_BANKDATE, game_time);
			game_state_set_long(GS_CREDITS, game_state_get_long(GS_CREDITS) + amount);
		}
	}
}

VOID bank_log_transaction(type, amount)
WORD type;
LONG amount;
{
	WORD off;

	if (amount == 0)
		return;
	if (type != 5)
		bank_apply_interest();
	if (bank_count >= 9)
		memmove_src2dest(gsdata + (GS_TRANS + TR_SIZE), gsdata + GS_TRANS, (NTRANS - 1) * TR_SIZE);
	else
		game_state_byte_add(GS_NTRANS, 1);
	off = (bank_count - 1) << 3;
	gsdata[off + GS_TRANS] = type;
	game_state_set_word(off + (GS_TRANS + TR_DATE), game_time);
	game_state_set_long(off + (GS_TRANS + TR_AMOUNT), amount);
}
