/* sf.h - basic types of the Starflight ST reconstruction (Aztec C 3.6a, 16-bit int) */
#ifndef SF_H
#define SF_H
#ifndef EXEC_TYPES_H		/* the Amiga's hardware files include <exec/types.h> first: the same types (short = int) */
typedef char BYTE;
typedef int WORD;		/* 16 bits: Aztec int */
typedef long LONG;
typedef unsigned char UBYTE;
typedef unsigned int UWORD;
typedef unsigned long ULONG;
#define VOID void
#define NULL 0L		/* as Aztec's stdio.h: a pointer is 4 bytes, an int 2 */
#endif
/* a flag is true as -1 (all bits set) and false as 0, the original's convention: no TRUE / FALSE */
/* the offset of member m in struct t; the (LONG) keeps Aztec from folding the address to 0 */
#define offsetof(t, m)	((WORD) (LONG) &((t *) 0)->m)
/* the number of entries of an array */
#define NITEMS(a)	(sizeof(a) / sizeof(a[0]))

/*
 * The release this source builds (analysis/50-disk-and-protection.md, "What the code changes between the builds do"):
 *   0  the EOA release, STARFLIG.HT: STARFLT.AGO of 1990-02-21 with the overlays in O00..O02.OVL
 *   1  the USA release, games/Star Flight - Electronic Arts (USA).stx: STARFLT.AGO of 1990-01-23 with the overlays inline
 * `relink.sh usa` builds 1 (it passes -DSF_USA=1); the assembly modules get the same value as an equ.
 */
#ifndef SF_USA
#define SF_USA 0
#endif

/*
 * SF_NO_CODEWHEEL 1 (docs/copy-protection.md): no code-wheel question.  seccheck (o1_dock.c) accepts without asking, so the
 * launch from the Starport never raises a police alert and the police's own check passes.  This is not the original
 * program: O1 changes, the build is no longer byte-identical, and relink.sh / check.sh report the difference.  `relink.sh
 * nowheel` (or `relink.sh usa nowheel`) builds it into build_nowheel (build_usa_nowheel), leaving build/ as it is.
 */
#ifndef SF_NO_CODEWHEEL
#define SF_NO_CODEWHEEL 0
#endif

/*
 * SF_FIXES 1: fixes for bugs of the original game (docs/bugs.md, "Fixes"), each also switchable on its own.  Like
 * SF_NO_CODEWHEEL this is not the original program: never the default.  `relink.sh fixed` (`usa fixed`, `fixed nowheel`;
 * amiga_link.py --fixed) builds it into a directory of its own.
 */
#ifndef SF_FIXES
#define SF_FIXES 0
#endif
#ifndef SF_FIX_REPAIR_TIME		/* o1_ship.c ship_repair_begin: an engineer below skill 25 divided by 0 */
#define SF_FIX_REPAIR_TIME SF_FIXES
#endif
#ifndef SF_FIX_FIRING_ARC		/* o1_enc_target.c inarc: the arcs one heading off, none for north */
#define SF_FIX_FIRING_ARC SF_FIXES
#endif
#ifndef SF_FIX_DOCTOR_DURABILITY	/* o1_ship.c ship_print_crew_status: another crew member's durability */
#define SF_FIX_DOCTOR_DURABILITY SF_FIXES
#endif
#ifndef SF_FIX_COMBAT_CREW		/* o1_combat.c combat_damage_crew: the whole roster hit, record 0 as a Human */
#define SF_FIX_COMBAT_CREW SF_FIXES
#endif
#ifndef SF_FIX_FLEE_STEP		/* o1_combat.c enc_alien_flee: rand(3) for rand(3) - 1 */
#define SF_FIX_FLEE_STEP SF_FIXES
#endif
#ifndef SF_FIX_TAKEOFF_WRAP		/* o1_land.c zoomout: the longitude never wraps */
#define SF_FIX_TAKEOFF_WRAP SF_FIXES
#endif
#ifndef SF_FIX_STUN_RECOVERY		/* o2_ai_act.c creature_regen_if_alive: a stunned creature recovers to 1 stamina */
#define SF_FIX_STUN_RECOVERY SF_FIXES
#endif
#ifndef SF_FIX_GRAVITY_TEXT		/* planet_sys.c planet_print_gravity: hundredths printed as tenths */
#define SF_FIX_GRAVITY_TEXT SF_FIXES
#endif
#ifndef SF_FIX_FUEL_COLOUR		/* bridge.c bridge_draw_energy_line: the red low-fuel read-out never shows */
#define SF_FIX_FUEL_COLOUR SF_FIXES
#endif
#ifndef SF_FIX_CRASH_REPORT		/* o1_land_check.c land_crash_message: one coordinate of two */
#define SF_FIX_CRASH_REPORT SF_FIXES
#endif
#ifndef SF_FIX_PLURAL_S		/* o2_desc_words.c desc_append_plural_s: "a pseudopods" */
#define SF_FIX_PLURAL_S SF_FIXES
#endif
#ifndef SF_FIX_CRYSTAL_TEXT		/* bridge.c planet_artifact_flash: "Crystal Orb" for the Cone */
#define SF_FIX_CRYSTAL_TEXT SF_FIXES
#endif
#ifndef SF_FIX_TYPO			/* o0_opseval.c: "you ship" */
#define SF_FIX_TYPO SF_FIXES
#endif

/*
 * SF_FIXES_EXTRA 1: further fixes (docs/bugs.md, "Further fixes"), off even with SF_FIXES 1.  The artifact price and the
 * alien shields could be the design; four more bugs are fixed here while their fixes are new; the oddities
 * (SF_FIX_ODDITIES) change nothing a player would notice.  Not the
 * original program: `relink.sh extra` (with fixed, usa, nowheel; amiga_link.py --extra) builds them.
 */
#ifndef SF_FIXES_EXTRA
#define SF_FIXES_EXTRA 0
#endif
#ifndef SF_FIX_ARTIFACT_PRICE		/* cargo_screen.c trade_sell: an artifact sells for a quarter of its value */
#define SF_FIX_ARTIFACT_PRICE SF_FIXES_EXTRA
#endif
#ifndef SF_FIX_ALIEN_SHIELDS		/* o1_combat.c enc_alien_ai_all: the vessel type's maximum shield grows */
#define SF_FIX_ALIEN_SHIELDS SF_FIXES_EXTRA
#endif
#ifndef SF_FIX_TESSERACT_BURN		/* o1_hyper_view.c: the Tesseract's halved burn set only by bridge_init */
#define SF_FIX_TESSERACT_BURN SF_FIXES_EXTRA
#endif
#ifndef SF_FIX_OBJECT_REMOVE		/* o2_planet_obj.c planet_object_remove: the first record of the type removed */
#define SF_FIX_OBJECT_REMOVE SF_FIXES_EXTRA
#endif
#ifndef SF_FIX_SURFACE_SEAM		/* o2_terrain.c: cells across column 0 / 1151 out of the view */
#define SF_FIX_SURFACE_SEAM SF_FIXES_EXTRA
#endif
#ifndef SF_FIX_BOTTOM_CONTOUR		/* o2_terrain.c planet_draw_block_borders: the row below the close view */
#define SF_FIX_BOTTOM_CONTOUR SF_FIXES_EXTRA
#endif
#ifndef SF_FIX_ODDITIES			/* the harmless code oddities below */
#define SF_FIX_ODDITIES SF_FIXES_EXTRA
#endif
#ifndef SF_FIX_CREATURE_LAND		/* o2_ai_act.c creature_ai_set_mode: planet_cell_is_land() without its cell */
#define SF_FIX_CREATURE_LAND SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_CONTOUR_ARGS		/* o2_terrain.c: planet_contour_block called with three arguments */
#define SF_FIX_CONTOUR_ARGS SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_SETMAP_COMPARE		/* o1_land.c setmap: `zoomgrav == grav;' */
#define SF_FIX_SETMAP_COMPARE SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_CREW_LAST		/* o0_pers_panel.c, o0_pers_train.c: reading a 26th crew record */
#define SF_FIX_CREW_LAST SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_HYPER_RANGE		/* o1_hyper_view.c: one star past the range, the flux range ignored */
#define SF_FIX_HYPER_RANGE SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_PLANET_INDEX_ARGS	/* o1_planet_log.c planet_global_index: arguments it ignores */
#define SF_FIX_PLANET_INDEX_ARGS SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_GALMAP_ARG		/* o1_galmap_ui.c: the stray 57 in a dlgadd */
#define SF_FIX_GALMAP_ARG SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_GLOBE_ABORT		/* o1_land.c land_globe: check_abort() without its argument */
#define SF_FIX_GLOBE_ABORT SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_LAUNCH_CHECK		/* bridge.c bridge_cmd_launch: dock_launch() without its argument */
#define SF_FIX_LAUNCH_CHECK SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_QUESTION_POSTURE		/* o1_comm.c: Question tests cur_mood, Statement player_posture */
#define SF_FIX_QUESTION_POSTURE SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_LAT_ZONE			/* planet_sys.c planet_lat_zone: one zone past the last near the poles */
#define SF_FIX_LAT_ZONE SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_CARPET_PRODUCERS		/* o2_eco_zones.c: the producer flag unset below a capacity of 15 */
#define SF_FIX_CARPET_PRODUCERS SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_DOCK_POSTS		/* o0_dock.c: seven words tested for six posts */
#define SF_FIX_DOCK_POSTS SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_BOX_BOUND		/* creature_db.c, o2_creature_ai.c: box 288 let through */
#define SF_FIX_BOX_BOUND SF_FIX_ODDITIES
#endif
#ifndef SF_FIX_RACE_TEST		/* bridge.c bridge_load_alien_race: race <= 20 for 15 names */
#define SF_FIX_RACE_TEST SF_FIX_ODDITIES
#endif

/*
 * SF_MONO 1 (docs/toolkit.md, "In mono"): the ST version also runs on the monochrome monitor.  In high resolution the
 * toolkit draws into two low-resolution pages in memory as on a colour monitor, and the VBL shows the page on screen,
 * every colour as a 2 x 2 pattern of its brightness (scrinit.c); the drawing routines mark the rows they change.  The original does not run in mono.  Not the original
 * program: `relink.sh mono` (with usa, fixed, nowheel) builds it into a directory of its own.
 */
#ifndef SF_MONO
#define SF_MONO 0
#endif
#ifdef AMIGA				/* the ST's alone */
#undef SF_MONO
#define SF_MONO 0
#endif

/*
 * The machine (docs/amiga-version.md): ATARI, the default, or AMIGA (`cc -DAMIGA`; relink.sh amiga, verify.py --amiga): the
 * Amiga version of 1989-10-31, an older build of the same source by the same compiler.  The Aztec compiler predefines
 * MCH_AMIGA for both, so it cannot tell them apart.  The Amiga build loads its overlays as the USA release does (inline in
 * starflt.ago), so it builds the SF_USA code paths too.
 */
#ifndef AMIGA
#ifndef ATARI
#define ATARI
#endif
#endif
#ifdef AMIGA
#undef SF_USA
#define SF_USA 1
#endif

/* a value that differs between the machines: PLAT(atari, amiga) (the sound periods, for one: the YM2149's tone period on the
 * ST, Paula's period, 1.59 times as large, on the Amiga) */
#ifdef AMIGA
#define PLAT(atari, amiga)	(amiga)
#else
#define PLAT(atari, amiga)	(atari)
#endif

/* A file whose functions lie in more than one place in the Amiga's program is compiled once per place, with
 * -DAMIGA_PART=n, each part its own object; `#if PART(n)` marks part n.  Without AMIGA_PART (the ST, a check of the
 * whole file) every part is compiled. */
#ifndef AMIGA_PART
#define AMIGA_PART 0
#endif
#define PART(n)		(AMIGA_PART == 0 || AMIGA_PART == (n))

/*
 * The logical disk of a file (fileproc, TLoad, btx_load): a file not found makes fileproc ask for that disk.  The EOA build
 * keeps the boot and Starport files on disk A and the space-flight files on disk B; the USA build loads them from A and the
 * saved games from B.  Files that keep their letter in both builds are written as the letter itself (the conversation files
 * of o1_comm_phrases.c are on B in both).
 */
#if SF_USA
#define DISK_FLIGHT	'A'
#define DISK_SAVE	'B'
#define ALIEN_PIC_DISK(on_a)	'A'
#else
#define DISK_FLIGHT	'B'
#define DISK_SAVE	'A'
#define ALIEN_PIC_DISK(on_a)	((on_a) ? 'A' : 'B')	/* the Mysterion's and the police's pictures stay on disk A */
#endif
#endif
