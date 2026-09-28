/*
 * race.h - the races, in the three numberings the game uses.
 *
 * RACE_*: an alien race, as enc_get_race() returns it (1 .. 15, the encounter type's low nibble); the Bridge's and the
 * tile-library tables (racetlb[], racetile[]) count from 0, RACE_x - 1.  COMM_*: the originator of a conversation
 * (comm_race_id, race_comm_tab[] maps a race to it; comm_names[] gives its text file).  CRACE_*: a crew member's race.
 */
#ifndef RACE_H
#define RACE_H

/* VESSELS.DAT's race byte uses RACE_*; the PC version's vessel data numbers the races like COMM_* instead */

#define RACE_VELOXI	1
#define RACE_SPEMIN	2
#define RACE_THRYNN	3
#define RACE_ELOWAN	4
#define RACE_MECHAN	5
#define RACE_GAZURTOI	6
#define RACE_UHLEK	7
#define RACE_NOMAD	8
#define RACE_MYSTERIO	9		/* the Mysterion */
#define RACE_ENTERPRIZE	10
#define RACE_MINSTREL	11
#define RACE_VPROBE	12		/* the Veloxi probe */
#define RACE_STARPORT	13
#define RACE_DERELICT	14
#define RACE_POLICE	15

#define COMM_ELOWAN	1
#define COMM_GAZURTOI	2
#define COMM_MECHAN	3
#define COMM_MYSTERIO	4
#define COMM_NOMAD	5
#define COMM_SPEMIN	6
#define COMM_THRYNN	7
#define COMM_VELOXI	8
#define COMM_UHLEK	9
#define COMM_VPROBE	10		/* asks the "Permission to orbit" riddle */
#define COMM_MINSTREL	11
#define COMM_OFFICER	16		/* the player's communications officer */
#define COMM_ENTERPRIZE	18
#define COMM_STARPORT	19		/* the Starport and the derelict */
#define COMM_POLICE	20

#define CRACE_HUMAN	0
#define CRACE_VELOX	1
#define CRACE_THRYNN	2
#define CRACE_ELOWAN	3
#define CRACE_ANDROID	4
#define NCRACE		5

#endif
