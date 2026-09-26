/*
 * data_1a90.c - initialised data D:1A90..21FE, between two source files of the original (unit C, in front of comm_orbit).
 * Reconstructed from the original bytes; names from the references of the code and the notes/*_data.csv of the workers.
 */
#include "sf.h"

extern VOID bridge_cmd_abort_landing(), bridge_cmd_analysis(), bridge_cmd_arm_weapon(), bridge_cmd_bridge(), bridge_cmd_cargo(), bridge_cmd_descend(), bridge_cmd_disarm_weapon(), bridge_cmd_disembark(), bridge_cmd_fire_weapon(), bridge_cmd_land(), bridge_cmd_launch(), bridge_cmd_leave_orbit(), bridge_cmd_log_planet(), bridge_cmd_lower_shield(), bridge_cmd_raise_shield(), bridge_cmd_select_site(), bridge_cmd_sensors(), bridge_cmd_ships_log(), bridge_cmd_starmap(), bridge_cmd_status(), bridge_station_captain(), bridge_station_comm(), bridge_station_doctor(), bridge_station_engineer(), bridge_station_navigator(), bridge_station_science(), comm_answer_no(), comm_answer_terminate(), comm_answer_yes(), comm_cmd_distress(), comm_cmd_hail(), comm_cmd_posture(), comm_cmd_question(), comm_cmd_respond(), comm_cmd_statement(), comm_cmd_terminate(), comm_posture_friendly(), comm_posture_hostile(), comm_posture_obsequious(), comm_topic_ancients(), comm_topic_general_info(), comm_topic_old_empire(), comm_topic_other_races(), comm_topic_themselves(), ship_heal_begin(), ship_heal_click_select(), ship_heal_select_next(), ship_heal_select_prev(), ship_repair_begin(), ship_repair_click_select(), ship_repair_select_next(), ship_repair_select_prev();
struct rec_1a90 { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1b20 { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1bb4 { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1c0a { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1cca { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1d2a { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1d7e { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1dda { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1e38 { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1e7c { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1efa { BYTE *s0; LONG v1; VOID (*f2)(); };
struct rec_1f40 { BYTE *s0; LONG v1; VOID (*f2)(); };

/* D:1A90 137 bytes */
struct rec_1a90 data_1a90[] = {
	{ "Captain", 1660944384L, bridge_station_captain },
	{ "Science Officer", 1929379840L, bridge_station_science },
	{ "Navigator", 1845493760L, bridge_station_navigator },
	{ "Engineer", 1694498816L, bridge_station_engineer },
	{ "Communications", 1862270976L, bridge_station_comm },
	{ "Doctor", 1677721600L, bridge_station_doctor }
};

/* D:1B19 1 bytes */
BYTE data_1b19 = 0;

/* D:1B1A 2 bytes */
BYTE menu_crew[2] = { 6, 0 };

/* D:1B1C 4 bytes */
BYTE *data_1b1c = (BYTE *) data_1a90;

/* D:1B20 141 bytes */
struct rec_1b20 data_1b20[] = {
	{ "Launch", 1811939328L, bridge_cmd_launch },
	{ "Land", 1812004863L, bridge_cmd_land },
	{ "Disembark", 1677721600L, bridge_cmd_disembark },
	{ "Cargo", 1660944384L, bridge_cmd_cargo },
	{ "Log Planet", 1879048192L, bridge_cmd_log_planet },
	{ "Ship's Log", 1929379840L, bridge_cmd_ships_log },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1BAD 1 bytes */
BYTE data_1bad = 0;

/* D:1BAE 2 bytes */
BYTE menu_captain[2] = { 7, 0 };

/* D:1BB0 4 bytes */
BYTE *data_1bb0 = (BYTE *) data_1b20;

/* D:1BB4 79 bytes */
struct rec_1bb4 data_1bb4[] = {
	{ "Sensors", 1845493760L, bridge_cmd_sensors },
	{ "Analysis", 1627389952L, bridge_cmd_analysis },
	{ "Status", 1929379840L, bridge_cmd_status },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1C03 1 bytes */
BYTE data_1c03 = 0;

/* D:1C04 2 bytes */
BYTE menu_science[2] = { 4, 0 };

/* D:1C06 4 bytes */
BYTE *data_1c06 = (BYTE *) data_1bb4;

/* D:1C0A 186 bytes */
struct rec_1c0a data_1c0a[] = {
	{ "Leave Orbit", 1862270976L, bridge_cmd_leave_orbit },
	{ "StarMap", 1929379840L, bridge_cmd_starmap },
	{ "Raise Shield", 1912602624L, bridge_cmd_raise_shield },
	{ "Lower Shield", 1812004863L, bridge_cmd_lower_shield },
	{ "Arm Weapon", 1627389952L, bridge_cmd_arm_weapon },
	{ "Disarm Weapon", 1677787135L, bridge_cmd_disarm_weapon },
	{ "Fire Weapon", 536870912L, bridge_cmd_fire_weapon },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1CC4 2 bytes */
BYTE menu_navigator[2] = { 8, 0 };

/* D:1CC6 4 bytes */
BYTE *data_1cc6 = (BYTE *) data_1c0a;

/* D:1CCA 89 bytes */
struct rec_1cca data_1cca[] = {
	{ "Up", 1962934272L, ship_repair_select_prev },
	{ "Down", 1677721600L, ship_repair_select_next },
	{ "Select", 1929379840L, ship_repair_click_select },
	{ "Repair", 1912602624L, ship_repair_begin },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1D23 1 bytes */
BYTE data_1d23 = 0;

/* D:1D24 2 bytes */
BYTE menu_engineer[2] = { 5, 0 };

/* D:1D26 4 bytes */
BYTE *data_1d26 = (BYTE *) data_1cca;

/* D:1D2A 77 bytes */
struct rec_1d2a data_1d2a[] = {
	{ "Hail", 1744895999L, comm_cmd_hail },
	{ "Respond", 1912602624L, comm_cmd_respond },
	{ "Distress", 1677721600L, comm_cmd_distress },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1D77 1 bytes */
BYTE data_1d77 = 0;

/* D:1D78 2 bytes - argument block of game_0be5c */
BYTE comm_d1d78[2] = { 4, 0 };

/* D:1D7A 4 bytes */
BYTE *data_1d7a = (BYTE *) data_1d2a;

/* D:1D7E 85 bytes */
struct rec_1d7e data_1d7e[] = {
	{ "Statement", 1929379840L, comm_cmd_statement },
	{ "Question", 1895825408L, comm_cmd_question },
	{ "Posture", 1879048192L, comm_cmd_posture },
	{ "Terminate", 1946157056L, comm_cmd_terminate }
};

/* D:1DD3 1 bytes */
BYTE data_1dd3 = 0;

/* D:1DD4 2 bytes */
BYTE menu_talk[2] = { 4, 0 };

/* D:1DD6 4 bytes */
BYTE *data_1dd6 = (BYTE *) data_1d7e;

/* D:1DDA 88 bytes */
struct rec_1dda data_1dda[] = {
	{ "Up", 1962934272L, ship_heal_select_prev },
	{ "Down", 1677721600L, ship_heal_select_next },
	{ "Select", 1929379840L, ship_heal_click_select },
	{ "Treat", 1946157056L, ship_heal_begin },
	{ "Bridge", 1644167168L, bridge_cmd_bridge }
};

/* D:1E32 2 bytes */
BYTE menu_doctor[2] = { 5, 0 };

/* D:1E34 4 bytes */
BYTE *data_1e34 = (BYTE *) data_1dda;

/* D:1E38 62 bytes */
struct rec_1e38 data_1e38[] = {
	{ "Select Site", 1929379840L, bridge_cmd_select_site },
	{ "Descend", 1677721600L, bridge_cmd_descend },
	{ "Abort", 1627389952L, bridge_cmd_abort_landing }
};

/* D:1E76 2 bytes */
BYTE menu_landing[2] = { 3, 0 };

/* D:1E78 4 bytes */
BYTE *data_1e78 = (BYTE *) data_1e38;

/* D:1E7C 120 bytes */
struct rec_1e7c data_1e7c[] = {
	{ "Themselves", 1946157056L, comm_topic_themselves },
	{ "Other Races", 1912602624L, comm_topic_other_races },
	{ "Old Empire", 1694498816L, comm_topic_old_empire },
	{ "The Ancients", 1627389952L, comm_topic_ancients },
	{ "General Info", 1728053248L, comm_topic_general_info }
};

/* D:1EF4 2 bytes */
BYTE menu_topics[2] = { 5, 0 };

/* D:1EF6 4 bytes */
BYTE *data_1ef6 = (BYTE *) data_1e7c;

/* D:1EFA 64 bytes */
struct rec_1efa data_1efa[] = {
	{ "Friendly", 1711276032L, comm_posture_friendly },
	{ "Hostile", 1744830464L, comm_posture_hostile },
	{ "Obsequious", 1862270976L, comm_posture_obsequious }
};

/* D:1F3A 2 bytes */
BYTE menu_posture[2] = { 3, 0 };

/* D:1F3C 4 bytes */
BYTE *data_1f3c = (BYTE *) data_1efa;

/* D:1F40 53 bytes */
struct rec_1f40 data_1f40[] = {
	{ "Yes", 2030043136L, comm_answer_yes },
	{ "No", 1845493760L, comm_answer_no },
	{ "Terminate", 1946157056L, comm_answer_terminate }
};

/* D:1F75 1 bytes */
BYTE data_1f75 = 0;

/* D:1F76 2 bytes */
BYTE menu_yesno[2] = { 3, 0 };

/* D:1F78 4 bytes */
BYTE *data_1f78 = (BYTE *) data_1f40;

/* D:1F7C 4 bytes */
BYTE comm_handler[4] = { 0, 0, 0, 0 };

/* D:1F80 133 bytes */
BYTE *elowan_msg_thrynn_aboard = "We dost detect the presence of accursed Thrynn aboard thy vessel. We wouldst have no dealings with thee, friends of our enemies.";

/* D:2005 1 bytes */
BYTE data_2005 = 0;

/* D:2006 114 bytes */
BYTE *elowan_msg_thrynn_ally = "Our investigations reveal that thou art friends of the evil Thrynn. Therefore art thou enemies of the Elowan.";

/* D:2078 122 bytes */
BYTE *msg_no_human_aboard = "We do not detect the presence of any human lifeforms aboard your vessel. We therefore conclude you cannot be group 9.";

/* D:20F2 123 bytes */
BYTE *thrynn_msg_elowan_aboard = "Ssso you arrre friendss withh the Elllowann. Ourr scannersss sshow they arre aboarrd yourr sship. Mossst rregrretable.";

/* D:216D 1 bytes */
BYTE data_216d = 0;

/* D:216E 144 bytes */
BYTE *thrynn_msg_elowan_ally = "Our inntelligenccce inndicatess that you havve allied with the Ellowannn. Unlesss you change your minnd we mussst conssider you our ennemy.";
