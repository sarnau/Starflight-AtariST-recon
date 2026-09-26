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

extern UBYTE gamestate[];	/* D:A1CC */
extern WORD stardate;		/* D:A46A = gamestate+0x29e */
extern WORD bank_date;		/* D:A72E = gamestate+0x562 */
extern UBYTE bank_count;	/* D:A468 = gamestate+0x29c */

extern VOID movmem(), memset(), game_state_set_word(), game_state_set_long(), game_state_byte_add();
extern LONG game_state_get_long();
VOID bank_log_transaction();

VOID crew_delete_record(idx)
WORD idx;
{
	WORD i, off;

	off = idx * 22;
	movmem(gamestate + 0x38 + off, gamestate + 0x22 + off, (25 - idx - 1) * 22);
	memset(gamestate + 0x232, 22, 0);
	for (i = 0x248; i <= 0x252; i += 2) {
		if (*(WORD *) (gamestate + i) == off)
			game_state_set_word(i, -1);
		else if (*(WORD *) (gamestate + i) > off)
			game_state_set_word(i, *(WORD *) (gamestate + i) - 22);
	}
}

VOID bank_apply_interest()
{
	LONG amount;

	if (stardate > bank_date) {
		amount = game_state_get_long(0x1e) * 12;
		amount /= 100;
		amount *= (LONG) (stardate - bank_date);
		amount /= 300;
		if (amount > 0) {
			bank_log_transaction(5, amount);
			game_state_set_word(0x562, stardate);
			game_state_set_long(0x1e, game_state_get_long(0x1e) + amount);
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
		movmem(gamestate + 0x25c, gamestate + 0x254, 0x40);
	else
		game_state_byte_add(0x29c, 1);
	off = (bank_count - 1) << 3;
	gamestate[off + 0x254] = type;
	game_state_set_word(off + 0x256, stardate);
	game_state_set_long(off + 0x258, amount);
}
