/* w11_comm.h - shared declarations of the special-alien dialogue scripts (comm_*.c of w11) */
#ifndef W11_COMM_H
#define W11_COMM_H
extern BYTE comm_state;			/* D:C367  0 start 1 waiting 2 run 3 done */
extern WORD comm_timeout;		/* D:C368 */
extern WORD comm_posture;		/* D:C36A  posture / attitude of the alien: 1 friendly, 2 ..., 4 and 8 hostile */
extern BYTE *comm_vessel;		/* D:C36C  the alien vessel record (byte +4 = 100 when appeased) */
extern WORD (*comm_handler)();		/* D:1F7C  answer handler of the pending question */
extern BYTE reply_no;			/* D:9322  ov1_07330 argument for the "no" reply */
extern BYTE reply_yes;			/* D:9323  ... for the "yes" reply */
extern WORD orbit_number;		/* D:9326  also used as scratch quantity by the Thrynn plutonium offer */
extern WORD trade_pay;			/* D:9328  payment of the Thrynn plutonium offer */

extern VOID comm_select_alien_side(), comm_print_speaker_header(), cm_expand(), comm_change_attitude(), comm_set_ended(), ov1_073da(), sprintf();
extern WORD cargo_hold_amount(), min();
extern VOID cargo_add(), bridge_draw_status_values();
extern WORD cargo_free_space();
extern BYTE cargo_have_at_least();
extern VOID comm_script_ask(), comm_alien_say(), comm_after_trade();
#endif
