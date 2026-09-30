/*
 * enc.h - the encounter of overlay O1: ship slots, vessel types, encounter records and shots, and the combat globals.
 * Layouts are recovered from the offsets the code uses.
 *
 * One struct each for the ship slot (struct alien) and the vessel type (struct vtype).  Two further views stay, because the
 * code reads the same bytes through them in a way one struct cannot express: struct ship (arena[], the slots seen from
 * D:D0AC, two
 * bytes in) and struct vrec (a record of vessels.dat as read, whose +5 is read as a byte although +4 is a WORD).
 */
#ifndef ENC_H
#define ENC_H
#include "sf.h"

struct alien {			/* 24 bytes: one encounter ship slot, aliens[] at D:D0AA; slot 0 is the player,
				   1..nalien the aliens */
	UBYTE al_type;		/* +00 index into the encounter's vessel type table vtypes[] */
	BYTE al_race;		/* +01 race (RACE_*), from the vessel type */
	WORD al_x;		/* +02 position */
	WORD al_y;		/* +04 */
	WORD al_spare_after_y;		/* +06 */
	WORD al_hp;		/* +08 hit points now; <= 0 is dead */
	WORD al_shield;		/* +0A shield points now */
	BYTE al_item[3];	/* +0C cargo element ids */
	BYTE al_qty[4];		/* +0F cargo amounts: [0] Endurium, [1..3] of al_item[0..2] */
	BYTE al_frame;		/* +13 heading / sprite frame; AL_WRECK when destroyed */
	LONG al_time;		/* +14 time of the next action */
};

struct ship {			/* 24 bytes: the same slots seen from D:D0AC (arena[] = aliens[] + 2 bytes), as the
				   arena, wreck and
				   salvage code addresses them: every offset here is the struct alien offset - 2 */
	WORD ar_x;		/* +00 (al_x) */
	WORD ar_y;		/* +02 (al_y) */
	WORD ar_spare_after_y;		/* +04 (al_spare_after_y) */
	WORD ar_hp;		/* +06 hit points; 0 = wreck (al_hp) */
	WORD ar_shield;		/* +08 (al_shield) */
	BYTE ar_kind[3];	/* +0A cargo kind of the three cargo slots, 0 = empty (al_item) */
	UBYTE ar_endurium;	/* +0D Endurium carried (al_qty[0]) */
	UBYTE ar_qty[3];	/* +0E quantity of the three cargo slots (al_qty[1..3]) */
	BYTE ar_dir;		/* +11 heading / sprite frame (al_frame) */
	BYTE ar_time_overlap[6];		/* +12 (al_time, and the first two bytes of the next slot) */
};

/* vessel types (vs_type, al_type): a race's records sit in vtypes[] in this order */
#define VT_TRANSPORT	0
#define VT_SCOUT	1
#define VT_WARSHIP	2
#define VT_OTHER	3		/* a special vessel */
#define NVTYPES		4
#define RACE_VESSELS	3		/* a race's records in VESSELS.DAT (the special vessel reuses one: type % RACE_VESSELS) */

struct vessel {			/* 22 bytes: one vessel type of the encounter's race (VESSELS.DAT), vtypes[] at D:D302 */
	WORD vs_mass;		/* +00 mass in metric tons (the scan's MASS; relative size = shipmass() / it) */
	WORD vs_hp;		/* +02 maximum hit points (the PC data sheets: "Armor Points") */
	WORD vs_shield;		/* +04 maximum shield points; grows by 5 per AI step while an alien of the type is below
				   it (the aliens adapt:
				   reinforcements built from vtypes[] arrive stronger; vtypes[] is reloaded from vessels.dat per encounter) */
	BYTE vs_race;		/* +06 race (-> al_race) */
	BYTE vs_type;		/* +07 vessel type (-> al_type), VT_*; also its slot in vtypes[] */
	UBYTE vs_str;		/* +08 strength points (the PC data sheets call +08 "Energy" and +09 "Bio") */
	BYTE vs_speed;		/* +09 movement step; shots fly at speed + 6 */
	BYTE vs_delay;		/* +0A action delay in COMBAT_TICKs */
	BYTE vs_missile_vuln;	/* +0B vulnerable to missiles */
	BYTE vs_laser_vuln;		/* +0C vulnerable to lasers (VESSELS.DAT: 0 only in records whose +0B is 0 too);
					   never tested on the ST */
	BYTE vs_laser;		/* +0D laser class */
	BYTE vs_missile_class;		/* +0E the class of missile the alien fires (0 none) */
	BYTE vs_endurium;		/* +0F Endurium it carries, in tenths of a cubic metre (-> al_qty[0]) */
	BYTE vs_item[3];	/* +10 cargo element ids (-> al_item) */
	BYTE vs_qty[3];		/* +13 amounts of the items it carries, tenths of a cubic metre (-> al_qty[1..3]) */
};

struct vrec {			/* 22 bytes: a record of vessels.dat as read into the buffer (the same bytes as struct vessel, but
				   read bytewise: +5 is read as a flag byte although struct vessel's +4 is a WORD) */
	WORD vr_mass, vr_hp;
	BYTE vr_shield_hi, vr_shield_lo, vr_race, vr_type;	/* +5 the low byte of the shield points, read as a "has
								   shields" flag (no record's
							   shield is a multiple of 256), +6 race (vs_race), +7 type (vs_type) */
	UBYTE vr_str;		/* +08 strength (vs_str) */
	BYTE vr_speed, vr_delay, vr_missile_vuln, vr_laser_vuln, vr_laser, vr_missile_class;	/* +0D laser class (vs_laser), +0E missile class (vs_missile_class) */
	BYTE vr_endurium;	/* +0F (vs_endurium) */
	BYTE vr_item[3];	/* +10 (vs_item) */
	BYTE vr_qty[3];		/* +13 (vs_qty) */
};

struct encinst {		/* 4 bytes: an encounter instance (ENCNTRS.DAT), array at *encinst (D:BE98) */
	UWORD ei_flags;		/* +00 EIF_*: active, the losses so far, the sub-cell offsets */
	UBYTE ei_x;		/* +02 star position x */
	UBYTE ei_y;		/* +03 star position y */
};
#define EIF_ACTIVE	0x8000		/* ei_flags: the instance still exists */
#define EIF_LOSSES	0x7800		/* the ships destroyed so far (enc_count_losses) */
#define EIF_LOSSES_SHIFT 11
#define EIF_SUB_X	0x0700		/* the sub-cell offsets in a star system (enc_scatter_at_star): x */
#define EIF_SUB_X_SHIFT	8
#define EIF_SUB_Y	0x00e0		/* and y */
#define EIF_SUB_Y_SHIFT	5

/* the combat step: 36 ticks of timrd() (75 Hz), about half a second (vs_delay counts in these) */
#define COMBAT_TICK	36

/* the three groups of encounter types (enctypes[]) and the first instance (encinst[]) of each */
#define ET_HYPER	0		/* types 0..26: the roamers of hyperspace, instances 0..176 (type 26, instance 176: the
				   Interstel Police, a 255,255 placeholder; the PC data keep it as their last record) */
#define ET_SYSTEM	27		/* types 27..38: in star systems, instances 177..305 */
#define ET_FIXED	39		/* types 39..50: fixed at one orbit of one star, instances 306.. */
#define ET_END		51
#define EI_SYSTEM	177
#define EI_FIXED	306
#define NENCINST	318		/* the instances in ENCNTRS.DAT (after the ET_END types) */
/* enc_move_and_detect's mode */
#define ENC_MOVE_HYPER	0		/* the roamers of hyperspace, by map cell */
#define ENC_MOVE_SYSTEM	0x9000		/* the encounters of the current star system */

struct enctype {		/* 4 bytes: an encounter type record, array enctypes (D:BDCC, 51 entries) */
	UWORD et_flags;		/* +00 ETF_*: race, the vessel types that come, fleet size class, homeworld, orbit */
	UBYTE et_count;		/* +02 number of instances of this type */
	BYTE et_spare;
};
#define ETF_RACE	0x000f		/* et_flags: the race, RACE_* */
#define ETF_SPECIAL	0x0010		/* one special vessel comes (vtypes[3]) */
#define ETF_TRANSPORTS	0x0020		/* transports (vtypes[0]) */
#define ETF_WARSHIPS	0x0040		/* warships (vtypes[2]) */
#define ETF_SCOUTS	0x0080		/* scouts (vtypes[1]) */
#define ETF_SIZE	0x0700		/* the fleet size class 1..7 (enc_fleet_size) */
#define ETF_SIZE_CLASS(n) ((n) << 8)
#define FLEET_ENDLESS	0x7fff		/* enc_fleet_size's total of the size classes 6 and 7: the fleet never runs out */
#define ETF_HOMEWORLD	0x0800		/* a homeworld fleet (fixed types 44..47) */
#define ETF_ORBIT	0xf000		/* a fixed type's orbit (9 for the system types; enc_fixed_row_orbit_match has
					   them as a table) */

struct shot {			/* 20 bytes: one shot in flight; NSHOTS of them (shots, D:9DFA) */
	WORD sh_x, sh_y;	/* +00 position */
	WORD sh_tx, sh_ty;	/* +04 target */
	BYTE sh_owner;		/* +08 SHOT_ALIEN / SHOT_PLAYER */
	BYTE sh_class;		/* +09 the missile class, MISSILE_PLASMA; 0 = slot free */
	WORD sh_sx, sh_sy;	/* +0A step per tick */
	WORD sh_dx, sh_dy;	/* +0E start -> target */
	WORD sh_speed;		/* +12 */
};

extern WORD end_code;		/* D:5236 non-zero: the encounter is over (5 ship destroyed, 2 crew dead) */
extern UBYTE shot_count[];	/* D:9DF0 live shots per owner */
extern BYTE shots_exchanged;	/* D:9DF2 an alien fired, or the player fired and the alien is hostile */
extern WORD fire_time;		/* D:9DF4 timer_fires(-1) when a shot was last fired */
#define FLEE_FIRINGS	200		/* timer A firings without a shot after which the aliens flee (not the police) */
extern UBYTE nshot;		/* D:9DF6 highest used shot slot */
extern UWORD cur_shot;		/* D:9DF8 shot being processed */
#define NSHOTS		21		/* shots[]: SHOT_SLOTS and one more, which the free-slot search reads at shots[nshot] */
#define SHOT_SLOTS	20		/* the shots in flight at most */
extern struct shot shots[];	/* D:9DFA */
extern BYTE player_fire_lock;	/* D:9F9E the player fired: no new shot until enc_tick clears it */
extern BYTE zoom;		/* D:A130 the arena's scale: arena units per step of the view */
#define ZOOM_NEAR	1		/* the sprites at full size */
#define ZOOM_MID	2		/* half size */
#define ZOOM_FAR	4		/* a quarter */
#define AL_WRECK	8		/* al_frame of a destroyed ship */
#define SHOT_ALIEN	0
#define SHOT_PLAYER	1
#define MISSILE_PLASMA	6		/* the missile class of the Plasma Bolt (drawn as a tile, the others as a dot) */
#define NSHIPSLOTS	25		/* aliens[]: the player and up to 24 aliens */
extern struct alien aliens[];	/* D:D0AA the ship slots */
#define arena	((struct ship *) &aliens[0].al_x)	/* D:D0AC the same slots seen two bytes in, as struct ship */
extern struct vessel vtypes[];	/* D:D302 the vessel types of the encounter's race */
extern WORD nalien;		/* D:D35A number of ships besides the player */
extern BYTE ship_cloak;		/* D:D36C */
extern BYTE cur_alien;		/* D:D36D slot the AI is working on */
extern BYTE shot_done[];	/* D:D36E [SHOT_SLOTS] shot has exploded */
extern WORD alien_str;		/* D:D382 total strength of the aliens */
extern BYTE al_state[];		/* D:D384 [NSHIPSLOTS + 1] per slot: 1 fired its laser at the player, a cloaked miss
				   (the beam is drawn jittered),
				   2 laser hit (drawn without jitter) */
extern WORD target_slot;	/* D:D39E target of the player's last shot; > 0 draws the laser beam */

extern VOID combat_spawn_projectile(), enc_alien_face_motion();
WORD combat_dist_to_player(), combat_laser_damage(), combat_missile_damage();
BYTE enc_slot_alive(), enc_any_alien_alive();
BYTE combat_dir_frame();
WORD combat_cmp_sign();
VOID combat_delete_projectile(), combat_shot_extend_target(), combat_shot_advance();

/* functions (moved here from the declarations repeated in the C sources) */
/* o1_combat.c */
extern VOID combat_apply_hit(), enc_delay_next_action(), enc_stagger_alien_actions(), enc_clear_combat_state(),
	enc_init_combat(), combat_draw_projectiles(), comm_react_if_aliens_alive(), enc_alien_ai_all(),
	combat_step_projectiles(), scan_alien_cargo();
extern WORD enc_alien_mass(), enc_alien_shield_class(), enc_alien_type();
extern BYTE *enc_alien_type_name();
/* o1_enc.c */
extern VOID enc_end(), enc_get_flags(), enc_print_motion_detected(), enc_create_ship(), enc_begin(), enc_clear_race(),
	enc_scatter_at_star();
extern BYTE enc_fixed_row_orbit_match(), enc_move_and_detect(), enc_count_losses(), enc_type_special_flag(),
	enc_spawn_reinforcements();
extern WORD enc_ship_count(), enc_get_race();
/* o1_enc_debris.c */
extern BYTE debristo();
extern VOID debrisfrom(), encredraw();
/* o1_enc_draw.c */
extern VOID drawshot(), eraseshot(), drawships(), beams();
/* o1_enc_target.c */
extern BYTE seltarget();
/* o1_enc_view.c */
extern VOID enc2scr();
extern BYTE inview(), calczoom();

/* variables (moved here from the declarations repeated in the C sources) */
/* uninitialised (globals.c) */
extern WORD enc_cur_inst;		/* D:BE9E */
extern WORD enc_cur_type;		/* D:BE9C */
extern BYTE enc_move_delay;		/* D:5212 */
extern BYTE enc_move_phase;		/* D:5213 */
extern struct encinst *encinst;		/* D:BE98 */
extern struct enctype enctypes[];		/* D:BDCC */
extern BYTE laser_deflect;
extern BYTE combat_flag_unused;
extern WORD saved_mode;			/* D:9DEE */
extern UBYTE *debrisbuf;		/* D:A132 */

#endif
