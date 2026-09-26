/*
 * w11_bridge.h - the Bridge command menu tables (shared by bridge_menu.c and the other bridge modules of w11).
 *
 * A menu is { BYTE count; BYTE pad; struct menurec *rec; } (6 bytes, D:1B1A ...); its records are 12 bytes:
 *   +0 text (LONG ptr), +4 key (BYTE), +6 state (WORD: 0 active, 2 greyed, -1 hidden), +8 callback (LONG ptr).
 * (analysis/tables/menu_command_records.csv lists the records.)
 */
#ifndef W11_BRIDGE_H
#define W11_BRIDGE_H
struct menurec {
	BYTE	*mr_text;		/* +0  */
	BYTE	mr_key;			/* +4  */
	BYTE	mr_pad;			/* +5  */
	WORD	mr_state;		/* +6  */
	WORD	(*mr_call)();		/* +8  */
};
struct menu {
	BYTE	mn_count;		/* +0  */
	BYTE	mn_pad;			/* +1  */
	struct menurec *mn_rec;		/* +2  */
};
#endif
