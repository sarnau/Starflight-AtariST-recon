/*
 * cargo.h - the cargo inventory buffers and record cursor shared by the cargo engine and the cargo / trade UI.
 *
 * An inventory is a buffer: header of three words {cap, used, vol} followed by `used` words of packed, type-sorted records:
 * the first byte of a record is its type (1 mineral, 2 artifact, 3 message, 6 creature, 8 bio data, 9 specimen), the
 * second the item.
 * cap = capacity in words, used = words in use, vol = the used volume (tenths of m^3).
 * Four inventories (INV_*): the ship's hold, the Starport depot, the terrain vehicle, the ground under it.
 */
#ifndef CARGO_H
#define CARGO_H
#include "sf.h"


/* the header of an inventory; the depot's and the hold's lie in the saved game (gs.depot, gs.hold), each followed by its
   records (gs.depot_rec, gs.hold_rec) */
struct cargohdr {
	WORD cl_cap;		/* +0x00 capacity in words */
	WORD cl_used;		/* +0x02 words in use */
	WORD cl_vol;		/* +0x04 the used volume (tenths of m^3) */
};
#define CL_CAP		offsetof(struct cargohdr, cl_cap)
#define CL_USED		offsetof(struct cargohdr, cl_used)
#define CL_VOL		offsetof(struct cargohdr, cl_vol)
#define CH_CAP		0		/* the same header by word index, for the WORD * of cargo_inv[]: capacity, */
#define CH_USED		1		/* words in use, */
#define CH_VOL		2		/* used volume, */
#define CH_WORDS	3		/* and the records after it */
#define DEPOT_ROOM	61		/* the words of records the depot's list has room for (cl_cap) */
#define HOLD_ROOM	689		/* the hold's */
#define CARGO_CAPACITY(bytes)	(((bytes) - (WORD) sizeof(struct cargohdr)) >> 1)	/* cl_cap of an inventory buffer
											   of that size */

extern WORD *cargo_inv[];		/* D:9272 the four inventories by INV_*: each a struct cargohdr (cap, used, vol), then its records */
extern WORD *cargo_cursor;		/* D:926A current record (WORD pointer: the code scales by 2) */
extern WORD *cargo_end;			/* D:926E end of the current inventory's records */
extern BYTE cargo_cur;			/* D:9282 the selected inventory (INV_*) */
#define INV_HOLD	0		/* the ship's hold (GS_HOLD) */
#define INV_DEPOT	1		/* the Starport's depot (GS_DEPOT) */
#define INV_TV		2		/* the terrain vehicle; in space, the debris of an encounter */
#define INV_GROUND	3		/* what lies on the ground under the terrain vehicle */

/* volumes in tenths of m^3 */
#define HOLD_VOLUME	500		/* the ship's hold without cargo pods */
#define POD_VOLUME	500		/* each cargo pod adds this */
#define TV_VOLUME	500		/* the terrain vehicle's hold */
#define SCAN_FEE	500		/* MU: scanning an artifact at the Trade Depot */
#define POD_PRICE	500		/* MU: a cargo pod, bought or sold */
#define MAX_PODS	16		/* cargo pods a ship can carry */
extern BYTE cargo_no_merge;		/* D:9283 flag consulted by cargo_add for types 1 (merge) */

/* layout of the cargo / trade list on the screen (units of the 8000-wide coordinate space) */
extern WORD cargo_rows;		/* D:92BC number of list rows */
extern WORD cargo_cols;		/* D:92BE number of list columns */
extern WORD cargo_top;		/* D:92C0 y of the first row */
extern WORD cargo_bot;		/* D:92C2 y below the last row: rows * 4 + top */
extern WORD cargo_left;		/* D:92C4 x of the list */
extern WORD cargo_right;	/* D:92C6 x right of the list: cols * 4 + left */
extern WORD cargo_btn_y;		/* D:92C8 y of the line under (depot) or above (transfer) the list */
extern BYTE cargo_action;	/* D:BEA0 the cargo screen's mode (CA_*): which two inventories it lists */
#define CARGO_SHIP	1		/* cargo_screen(): opened from the ship, */
#define CARGO_TV	3		/* from the terrain vehicle */
#define CA_CARGO	0		/* the ship's cargo */
#define CA_BUY		1		/* the Trade Depot: buying (the depot), */
#define CA_SELL		2		/* selling (the hold), */
#define CA_ANALYZE	3		/* analysing an artifact */
#define CA_DEBRIS	4		/* picking up the debris of an encounter */
#define CA_GROUND	5		/* the terrain vehicle and the ground */
extern BYTE cargo_dlgmode;	/* D:1057 message goes into a dialog panel instead of the bottom line */
/* items of the cargo / trade dialog (cargo_ui_run_dialog); CGI_SCAN exists only in the transfer screen (cargo_dlgmode) */
#define CGI_EXIT	0		/* "Exit" button, closes the dialog */
#define CGI_PGUP	1		/* up arrow: cargo_ui_page(CGI_PGUP) */
#define CGI_PGDOWN	2		/* down arrow: cargo_ui_page(CGI_PGDOWN) */
#define CGI_LIST	3		/* click area over the list rows: cargo_ui_click */
#define CGI_OPTIONS	4		/* '#' options button (disabled), closes the dialog */
#define CGI_ACTION	5		/* the mode's action: Drop / Take (transfer), Buy, Sell or Scan (trade depot) */
#define CGI_SCAN	6		/* transfer screen only: Scan / Read (cargo_ui_read_item) */
/* the two list panes of the cargo / trade screen; index 2 is the highlighted row's private copy (pane 2) */
#define NLISTS		2		/* the two lists of the screen */
#define NPANES		3		/* the panes: one per list, and */
#define PANE_HILITE	2		/* the highlighted row's private copy */
extern WORD *cargo_first[];	/* D:9290 [list] first record of list 0 / 1 */
extern WORD *cargo_last[];	/* D:9298 [list] end position of list 0 / 1 */
extern WORD *cargo_pcur[];	/* D:92A0 [pane 0..2] cursor of the pane's current row */
#define PANE_CREC(pane)	((struct crec *) cargo_pcur[pane])	/* the pane's current record, read as a struct crec */
extern BYTE cargo_listinv[];	/* D:92AC [list] inventory shown by list 0 / 1 */
extern BYTE cargo_panelist[];	/* D:92AE [pane 0..2] which list the pane shows; [2], the highlighted row's list, also says
				   which way a transfer goes: 1 hold -> TV / drop, 0 TV -> hold / take */
extern WORD cargo_lastrow;		/* D:92B2 index of the last visible row */
extern WORD cargo_nrows;		/* D:92B4 */
extern WORD cargo_ybot;		/* D:92B6 */
extern BYTE cargo_rowkind[];	/* D:92B8 [pane 0..2] what the pane's current row is (ROW_*) */
#define ROW_HEADING	0		/* the inventory heading (only in the modes CA_ANALYZE and up) */
#define ROW_TYPE	1		/* a record type heading */
#define ROW_ITEM	2		/* an item row */
#define ROW_END		3		/* the "[End of Inventory]" marker */
extern BYTE cargo_show[][10];	/* D:101A [mode][record type] type is listed in this mode */
extern WORD cargo_hilrow;	/* D:105A row of the highlighted item (0 = none) */
extern WORD cargo_scroll;	/* D:1058 index of the first visible row */
extern BYTE cargo_onepage;		/* D:1056 every row fits on the page: the scroll buttons are disabled */

/* the 4-byte records: 1 mineral, 3 message */
struct cshort {
	BYTE cs_type;		/* +0x00 */
	BYTE cs_item;		/* +0x01 */
	WORD cs_amount;		/* +0x02 mineral: the amount (its volume); message: the day it was found */
};

/* the creature-derived records: 6 creature, 8 bio data, 9 specimen (record types 8 and 9 hold what was scanned about a
   creature) */
struct crec {
	BYTE cc_type;		/* +0x00 */
	BYTE cc_item;		/* +0x01 */
	UBYTE cc_gy;		/* +0x02 star location y (printed second) */
	UBYTE cc_gx;		/* +0x03 star location x (printed first) */
	UBYTE cc_orbit;		/* +0x04 planetary orbit */
	UBYTE cc_box;		/* +0x05 low byte of the position code on the planet surface */
	BYTE cc_lat;		/* +0x06 latitude part, bit 7 = bit 10 of the position code */
	BYTE cc_lon;		/* +0x07 longitude part, bits 7-6 = bits 9-8 of the position code */
	WORD cc_date;		/* +0x08 date (day count) */
	UWORD cc_value;		/* +0x0A value (bio data: creature's value / 8) */
	BYTE cc_species;		/* +0x0C species index (cargo_cur_shape) */
	BYTE cc_collect;	/* +0x0D can be collected (creature_obj_collectable) */
	WORD cc_volume;		/* +0x0E volume (creature, specimen; not bio data) */
};
/* the position code (the object-database box, 11 bits) spread over cc_box, cc_lon and cc_lat */
#define CC_LON_BOX	0xc0		/* cc_lon: bits 9-8 of the box, shifted down by 2 */
#define CC_LON_POS	63		/* cc_lon: the longitude part */
#define CC_LAT_BOX	0x80		/* cc_lat: bit 10 of the box, shifted down by 3 */
#define CC_LAT_POS	127		/* cc_lat: the latitude part */

/* functions (moved here from the declarations repeated in the C sources) */
/* cargo.c */
extern BYTE cargo_add(), cargo_cur_type(), cargo_cur_item(), cargo_next(), cargo_has_more(), cargo_find(), cargo_prev();
extern VOID cargo_remove_cur(), cargo_remove_volume(), cargo_init_holds(), cargo_init_buffers(), game_noop_hook(),
	cargo_select(), cargo_set_cursor(), cargo_get_cursor(), cargo_set_no_merge();
extern WORD cargo_used_volume(), cargo_free_ship_hold(), cargo_free_tv(), cargo_cur_shape(), cargo_cur_volume(),
	cargo_cur_value(), cargo_hold_amount();
extern BYTE *cargo_cur_name(), *cargo_type_name();
extern WORD cargo_used_volume_cur();		/* C:2FE6 used cargo (inventory 0) */
/* cargo_screen.c */
extern VOID cargo_screen_open(), trade_buy(), trade_sell(), trade_scan_artifact(), artifact_black_egg_arm(), cargo_screen();
extern BYTE artifact_get_egg_armed(), trade_depot_screen();
/* cargo_ui.c */
extern VOID cargo_ui_click(), cargo_move_record(), cargo_ui_draw_row(), cargo_ui_set_view(), cargo_tv_print_percent_full(),
	cargo_ui_select_pane(), cargo_msg_no_room_hold(), cargo_ui_unhilite(), cargo_ui_next_item(), cargo_ui_redraw(),
	cargo_ui_draw_buttons(), cargo_ui_action(), cargo_ui_read_item(), cargo_ui_page(), cargo_ui_set_mode(),
	cargo_ui_layout_depot(), cargo_ui_layout_columns(), cargo_ui_layout_transfer(), trade_msg_insufficient_funds();
extern WORD cargo_prompt_volume(), cargo_xfer_take_surface();

/* variables (moved here from the declarations repeated in the C sources) */
/* cargo.c */
extern BYTE *invname[];		/* D:0FFA */
/* uninitialised (globals.c) */
extern BYTE cargo_datebuf[];	/* D:9284 */
extern BYTE egg_armed;		/* D:92CB */
extern BYTE egg_prompt;		/* D:92CA */

#endif
