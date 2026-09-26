/*
 * w14_enc.h - encounter ship slots and vessel type records as the O01 code reads them (worker w14).
 * Layouts from the offsets the code uses (see recon/notes/w14.md); eslots[] = D:D0AA, vessels[] = D:D302.
 */
struct eslot {			/* 24-byte alien ship slot, array at D:D0AA; slot 0 is the player's ship (same as w15's struct alien) */
	UBYTE es_type;		/* +00 vessel type */
	BYTE es_01;
	WORD es_x;		/* +02 position */
	WORD es_y;		/* +04 */
	WORD es_06;
	WORD es_hp;		/* +08 hit points now */
	WORD es_shield;		/* +0A shield points now */
	BYTE es_item[3];	/* +0C cargo element ids */
	BYTE es_has[4];		/* +0F [0] fuel, [1..3] the items */
	UBYTE es_flag13;	/* +13 heading / frame (8 = static object) */
	LONG es_time;		/* +14 time of the next action */
};

struct vessel {			/* 22-byte vessel type record (VESSELS.DAT), array at D:D302 */
	WORD vs_00;
	WORD vs_hp;		/* +02 maximum hit points */
	WORD vs_shield;		/* +04 maximum shield points */
	BYTE vs_6;
	BYTE vs_7;
	BYTE vs_08[7];
	BYTE vs_f;
	BYTE vs_item[3];	/* +10 cargo element ids */
	BYTE vs_has[3];		/* +13 */
};

struct encinst {		/* 4-byte encounter instance (ENCNTRS.DAT), array at *encinst (D:BE98) */
	UWORD ei_flags;		/* +00 bit 15 active; bits 8..10 and 5..7 sub-cell offsets (see enc_scatter_at_star) */
	UBYTE ei_y;		/* +02 star position */
	UBYTE ei_x;		/* +03 star position */
};

struct enctype {		/* 4-byte encounter type record, array at D:BDCC (51 entries) */
	UWORD et_flags;		/* +00 bits 0..3 race, bit 4..7 kind flags (0x10 0x20 0x40 0x80), 0x100..0x700 size class, 0x800 */
	UBYTE et_count;		/* +02 number of instances of this type */
	BYTE et_3;
};
