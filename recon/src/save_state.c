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
 *   C:06BDE  save_clear_state      zero the state block
 *   C:06BF6  save_noop_hook        empty
 *   C:06BFE  save_read_state_cb   fileproc callback: read the block, true when complete
 *   C:06C26  save_load_game      slot 0 = "game.dat", n = "gameN.dat"
 *   C:06C82  save_write_state_cb  fileproc callback: write the block
 *   C:06CAA  save_save_game      same names, FA_UPDATE
 *   C:06D08  game_state_ptr         address of a byte offset in the block
 *   C:06D1C  game_state_set_string      copy a string to an offset, NUL at offset+max-1
 *   C:06D54  game_state_get_long / game_state_set_long / game_state_set_word
 *                                (game_state_get_long ...)
 *   C:06D96  game_state_bit_test / game_state_bit_set / game_state_bit_clear  bit n of the block starting at offset (n
 *                                >= 8 moves the byte)
 *   C:06E3A  game_state_byte_add     block byte += delta, clamped to 0..255
 *
 * The state block itself is gs (D:A1CC, GS_SIZE bytes, struct gamestate in gs.h).
 */
VOID save_clear_state()
{
	memset(&gs, GS_SIZE, 0);
}

VOID save_noop_hook()
{
}

BYTE save_read_state_cb(fh)
WORD fh;
{
	return Fread(fh, &gs, GS_SIZE) == GS_SIZE ? 1 : 0;
}

VOID save_load_game(slot)
WORD slot;
{
	BYTE path[PATH_LEN];

	if (slot)
		sprintf(path, "game%d.dat", slot);
	else
		strcpy(path, "game.dat");
	fileproc('A', path, FA_READ, save_read_state_cb);
}

BYTE save_write_state_cb(fh)
WORD fh;
{
	return Fwrite(fh, &gs, GS_SIZE) == GS_SIZE ? 1 : 0;
}

VOID save_save_game(slot)
WORD slot;
{
	BYTE path[PATH_LEN];

	if (slot)
		sprintf(path, "game%d.dat", slot);
	else
		strcpy(path, "game.dat");
	fileproc('A', path, FA_UPDATE, save_write_state_cb);
}

BYTE *game_state_ptr(off)
WORD off;
{
	return (BYTE *) &GSB(off);
}

VOID game_state_set_string(off, max, s)
WORD off, max;
BYTE *s;
{
	memmove_src2dest(s, &GSB(off), max);
	GSB(off + max - 1) = 0;
}

LONG game_state_get_long(off)
WORD off;
{
	return GSL(off);
}

VOID game_state_set_long(off, v)
WORD off;
LONG v;
{
	GSL(off) = v;
}

VOID game_state_set_word(off, v)
WORD off, v;
{
	GSW(off) = v;
}

WORD game_state_bit_test(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	return GSB(off) & (1 << bit);
}

VOID game_state_bit_set(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	GSB(off) |= 1 << bit;
}

VOID game_state_bit_clear(off, bit)
WORD off, bit;
{
	if (bit >= 8) {
		off += bit >> 3;
		bit &= 7;
	}
	GSB(off) &= ~(1 << bit);
}

VOID game_state_byte_add(off, delta)
WORD off, delta;
{
	delta += GSB(off) & 0xff;
	GSB(off) = min(0xff, max(0, delta));
}

/*
 * crew_bank: delete a crew roster record; the bank (interest and transaction log) in the game state block.
 *
 * Original: STARFLT.AGO hunk 0, C:0x6E7C..0x705A (478 bytes, three functions).  Starflight game code.
 *
 *   C:06E7C  crew_delete_record  crew_delete_record(idx): the roster is gs.crew, NCREW records of CR_SIZE bytes; shift the
 *                                rest down, clear the last one, and fix the six station words at 0x248..0x252 (-1 for the
 *                                deleted record, minus 22 for later ones)
 *   C:06F32  bank_apply_interest 12% per 300-day year on gs.credits for the days since gs.bank_date;
 *                                logged as transaction TRT_INTEREST
 *   C:06FC8  bank_log_transaction bank_log_transaction(type, amount): 8-byte records {byte type, word date, long amount} at
 *                                gs.trans, the count gs.ntrans (max NTRANS: then the log scrolls)
 *
 * bank_apply_interest -> bank_log_transaction is a `bsr.b': one source file.  stardate is gs.game_time,
 * bank_date the word at 0x562 (last interest date), gs.ntrans the byte at 0x29c.
 */


VOID crew_delete_record(idx)
WORD idx;
{
	WORD i, off;

	off = idx * CR_SIZE;
	memmove_src2dest((BYTE *) &gs.crew[1] + off, (BYTE *) &gs.crew[0] + off, (NCREW - idx - 1) * CR_SIZE);
	memset(&gs.crew[NCREW - 1], CR_SIZE, 0);
	for (i = GS_POSTS; i <= GS_POSTS + 2 * POST_DOCTOR; i += 2) {
		if (GSW(i) == off)
			game_state_set_word(i, -1);
		else if (GSW(i) > off)
			game_state_set_word(i, GSW(i) - CR_SIZE);
	}
}

VOID bank_apply_interest()
{
	LONG amount;

	if (gs.game_time > gs.bank_date) {
		amount = game_state_get_long(GS_CREDITS) * 12;	/* 12 % a year */
		amount /= 100;
		amount *= (LONG) (gs.game_time - gs.bank_date);
		amount /= YEAR_DAYS;
		if (amount > 0) {
			bank_log_transaction(TRT_INTEREST, amount);
			game_state_set_word(GS_BANKDATE, gs.game_time);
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
	if (type != TRT_INTEREST)
		bank_apply_interest();
	if (gs.ntrans >= NTRANS)
		memmove_src2dest(&gs.trans[1], &gs.trans[0], (NTRANS - 1) * TR_SIZE);
	else
		game_state_byte_add(GS_NTRANS, 1);
	off = (gs.ntrans - 1) * TR_SIZE;
	GSB(off + (GS_TRANS + TR_TYPE)) = type;
	game_state_set_word(off + (GS_TRANS + TR_DATE), gs.game_time);
	game_state_set_long(off + (GS_TRANS + TR_AMOUNT), amount);
}
