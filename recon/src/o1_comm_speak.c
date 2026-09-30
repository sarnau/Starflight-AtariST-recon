/*
 * o1_comm_speak.c - alien contact: expanding the phrase text and speaking it (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x97BE..0x9C32.
 *
 *   O1:97BE  cm_expand  copy a phrase text to the message strip, replacing the escape characters "*&%+/()"
 *                       (player / ship / alien names ...), garbling words with alien babble when the
 *                       translator is missing
 *   O1:9B6E  cm_speak   print the chosen alternative, step to the next one, act on the phrase effect
 */
#include "sf.h"
#include "comm.h"
#include "gs.h"
#include "enc.h"
#include "gfx.h"
#include "sys.h"
#include "txt.h"
#include "cargo.h"
#include "planet.h"
#include "race.h"
#include "items.h"

/* data moved here from the data-only modules of the relink */
/* D:574D 3 bytes - string appended to every phrase text */
BYTE cm_s574d[] = { 10, 0, 0 };


VOID cm_expand(text)
BYTE *text;
{
	BYTE buf[420];
	BYTE word[20];
	BYTE garble;
	BYTE *p;
	BYTE *start;
	BYTE *rep;
	BYTE *out;
	WORD len, idx, w, t, sum;

	garble = (comm_flags.alien_has_syllables && comm_flags.alien_speaking && (enc_get_race() != RACE_SPEMIN
	    || !cargo_hold_amount(OBJ_ARTIFACT, ART_WHINING_ORB))) ? 1 : 0;
	memset(buf, sizeof(buf), 0);
	out = buf;
	p = text;
	while (*p == ' ' && *p)
		p++;
	while (*p) {
		start = p;
		rep = 0;
		idx = memchr(cm_esc, NESC, *p);
		switch (idx) {
		case ESC_CAPTAIN:
			rep = comm_captain_name;
			break;
		case ESC_SHIP:
			strcpy(word, cm_s5748);
			strcat(word, comm_ship_name);
			rep = word;
			break;
		case ESC_ALIEN:
			rep = comm_alien_name;
			break;
		case ESC_ALIEN_SHIP:
			rep = comm_alien_ship_name;
			break;
		case ESC_TOPIC:
			w = -1;
			if (comm_asked_topic == SUBJ_THEMSELVES)
				w = 0;
			else if (comm_asked_topic == SUBJ_OTHER_RACES)
				w = 1;
			else if (comm_asked_topic == SUBJ_OLD_EMPIRE)
				w = 2;
			else if (comm_asked_topic == SUBJ_ANCIENTS)
				w = 3;
			if (w >= 0)
				rep = cm_topic_names[w];
			break;
		case ESC_OPEN:
			if (comm_asked_topic == SUBJ_GENERAL) {
				while (*p != ')' && *p)
					p++;
				if (*p)
					p++;
				continue;
			}
		case ESC_CLOSE:
			p++;
			start++;
			break;
		}
		if (rep) {
			p++;
			start = rep;
			len = strlen(rep);
		} else if (!isalpha(*p) && !isdigit(*p)) {
			while (!isalpha(*p) && !isdigit(*p) && *p && memchr(cm_esc, NESC, *p) >= NESC)
				p++;
			len = p - start;
		} else {
			while (isalpha(*p) || isdigit(*p) || (*p == ',' && p > start && isdigit(p[1])))
				p++;
			len = p - start;
			t = (WORD) (LONG) start;
			if (garble) {
				if (abs(t * len) % SKILL_MAX > comm_translate_skill) {
					sum = 0;
					for (idx = 0; idx < len; idx++)
						sum += start[idx];
					cm_babble(sum, word, 2, 19);
					start = word;
					len = strlen(word);
				}
			}
		}
		if (out - buf + len < (WORD) sizeof(buf) - 2) {	/* room for the line end cm_s574d */
			memmove_src2dest(start, out, len);
			out += len;
		}
	}
	strcat(buf, cm_s574d);
	setshow(-1);
	comm_line_len = strlen(buf);
	tw_puts(buf);
	tw_redraw_buffer();
	comm_line_len = strlen(buf);
}

VOID cm_speak()
{
	BYTE buf[300];
	WORD x;

	if (cm_cur) {
		x = comm_flags.alien_speaking ? 1 : 0;
		comm_print_speaker_header(comm_flags.alien_speaking ? SPK_ALIEN : SPK_PLAYER);
		btx_text(x + GRP_TEXT, cm_cur->ph_cur->ph_mood_or_text_id - 1, buf);
		cm_expand(buf);
		comm_last_spoken_alt = cm_cur->ph_cur;
		if (!(cm_cur->ph_cur = cm_cur->ph_cur->ph_alt))
			cm_cur->ph_cur = cm_cur->ph_alt;
		switch (cm_cur->ph_eff) {
		case PE_END_TALK:
			comm_set_ended(-1);
			break;
		case PE_ATTITUDE:
			comm_change_attitude(cm_cur->ph_arg);
			break;
		}
	}
}
