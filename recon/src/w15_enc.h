/* w15_enc.h - encounter data shared by the overlay O1 modules of worker w15 (record layouts recovered from the code) */
#ifndef W15_ENC_H
#define W15_ENC_H
#include "sf.h"

/* one encounter ship slot, 24 bytes; slot 0 is the player, 1..nalien the aliens (D:D0AA) */
struct alien {
	UBYTE al_type;		/* +0  index into the encounter's vessel type table */
	BYTE al_1;		/* +1 */
	WORD al_x;		/* +2 */
	WORD al_y;		/* +4 */
	WORD al_6;		/* +6 */
	WORD al_hp;		/* +8  hit points; <= 0 is dead */
	WORD al_shield;		/* +10 shield strength */
	BYTE al_item[3];	/* +12 cargo element ids */
	BYTE al_has[4];		/* +15 [0] has fuel, [1..3] has al_item[0..2] */
	BYTE al_frame;		/* +19 frame / heading */
	LONG al_time;		/* +20 time of the next action */
};

/* one vessel type record of the encounter race, 22 bytes (vessels.dat, D:D302) */
struct vtype {
	WORD vt_size;		/* +0  */
	WORD vt_2;		/* +2  */
	WORD vt_4;		/* +4  raised by 5 each time an alien of this type is not shot up (ai_all) */
	WORD vt_6;		/* +6  */
	UBYTE vt_8;		/* +8  strength points */
	BYTE vt_9;		/* +9  shot speed */
	BYTE vt_delay;		/* +10 action delay in 0x24 ticks */
	BYTE vt_11;		/* +11 vulnerable to missiles */
	BYTE vt_12;		/* +12 */
	BYTE vt_13;		/* +13 laser class */
	BYTE vt_14[8];
};

/* one shot in flight, 20 bytes; 20 of them (D:9DFA) */
struct shot {
	WORD sh_x, sh_y;	/* +0 position */
	WORD sh_tx, sh_ty;	/* +4 target */
	BYTE sh_owner;		/* +8  0 alien, 1 player */
	BYTE sh_class;		/* +9  weapon class, 0 = slot free */
	WORD sh_sx, sh_sy;	/* +10 step per tick */
	WORD sh_dx, sh_dy;	/* +14 start -> target */
	WORD sh_speed;		/* +18 */
};

/* one record of vessels.dat as read from disk (the same 22 bytes as struct vtype, bytewise view) */
struct vrec {
	WORD vr_0, vr_2;
	BYTE vr_4, vr_5, vr_6, vr_7;	/* +5 flags, +6 race, +7 type */
	UBYTE vr_8;
	BYTE vr_9, vr_a, vr_b, vr_c, vr_d, vr_e;
	BYTE vr_f[7];
};

extern struct alien aliens[];
extern struct vtype vtypes[];
extern WORD nalien;
extern BYTE cur_alien;		/* D:D36D slot the AI is working on */
extern struct shot shots[];	/* D:9DFA */
extern UWORD cur_shot;		/* D:9DF8 shot being processed */
extern UBYTE nshot;		/* D:9DF6 highest used shot slot */
extern UBYTE shot_count[];	/* D:9DF0 live shots per owner */
extern BYTE shot_done[];	/* D:D36E [20] shot has exploded */
extern BYTE laser_flag;		/* D:9F9E */
WORD abs16(), max16();
extern BYTE ship_cloak;		/* D:D36C */
extern BYTE al_state[];		/* D:D384 per slot: 1 fired laser (cloaked miss), 2 laser hit */
extern BYTE fire_flag;		/* D:9DF2 */
extern WORD fire_time;		/* D:9DF4 */
extern WORD alien_str;		/* D:D382 total strength of the aliens */
extern WORD end_code;		/* D:5236 non-zero: the encounter is over (5 ship destroyed, 2 crew dead) */
extern VOID combat_spawn_projectile(), enc_alien_face_player();
extern WORD game_01186();
extern WORD target_slot;	/* D:D39E slot the player has locked, 0 none */
WORD combat_dist_to_player(), combat_laser_damage(), combat_missile_damage();
BYTE enc_slot_alive(), enc_any_alien_alive();
BYTE combat_dir_frame();
WORD combat_cmp_sign();
VOID combat_delete_projectile(), combat_fn_4f66_o1(), combat_shot_advance();
LONG timrd();
#endif
