/*
 * crew_bank.c - delete a crew roster record; the bank (interest and transaction log) in the game state block.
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
#include "sf.h"
#include "gs.h"
#include "sys.h"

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
