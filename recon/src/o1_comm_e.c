/*
 * o1_comm_e.c - alien contact: expanding the phrase text and speaking it (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x97BE..0x9C32.
 *
 *   O1:97BE  cm_expand  copy a phrase text to the message strip, replacing the escape characters "*&%+/()"
 *                       (player / ship / alien names ...), garbling words with alien babble when the
 *                       translator is missing                                         (comm_expand_phrase)
 *   O1:9B6E  cm_speak   print the chosen alternative, step to the next one, act on the phrase effect  (comm_speak)
 */
#include "sf.h"
#include "comm.h"

/* data moved here from the data-only modules of the relink */
/* D:574D 3 bytes - string appended to every phrase text */
BYTE cm_s574d[] = { 10, 0, 0 };

extern WORD strlen(), memchr(), isalpha(), isdigit(), abs(), enc_get_race();
extern VOID memset(), strcpy(), strcat(), memmove_src2dest(), setshow(), tw_puts(), tw_redraw_buffer();
extern VOID cm_babble(), btx_text();

extern BYTE comm_alien_has_syllables;
extern BYTE cm_esc[];			/* D:56FE the seven escape characters */
extern BYTE cm_s5748[], comm_ship_name[], comm_captain_name[], comm_alien_name[], comm_alien_ship_name[], cm_s574d[];
extern BYTE *cm_topic_names[];		/* D:5706 */
extern WORD comm_asked_topic, comm_translate_skill, comm_line_len;
extern struct phrase *comm_last_spoken_alt;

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

	garble = (comm_alien_has_syllables && comm_alien_speaking && (enc_get_race() != 2 || !cargo_hold_amount(2, 4))) ? 1 : 0;
	memset(buf, 420, 0);
	out = buf;
	p = text;
	while (*p == ' ' && *p)
		p++;
	while (*p) {
		start = p;
		rep = 0;
		idx = memchr(cm_esc, 7, *p);
		switch (idx) {
		case 0:
			rep = comm_captain_name;
			break;
		case 1:
			strcpy(word, cm_s5748);
			strcat(word, comm_ship_name);
			rep = word;
			break;
		case 2:
			rep = comm_alien_name;
			break;
		case 3:
			rep = comm_alien_ship_name;
			break;
		case 4:
			w = -1;
			if (comm_asked_topic == 7)
				w = 0;
			else if (comm_asked_topic == 8)
				w = 1;
			else if (comm_asked_topic == 10)
				w = 2;
			else if (comm_asked_topic == 11)
				w = 3;
			if (w >= 0)
				rep = cm_topic_names[w];
			break;
		case 5:
			if (comm_asked_topic == 9) {
				while (*p != ')' && *p)
					p++;
				if (*p)
					p++;
				continue;
			}
		case 6:
			p++;
			start++;
			break;
		}
		if (rep) {
			p++;
			start = rep;
			len = strlen(rep);
		} else if (!isalpha(*p) && !isdigit(*p)) {
			while (!isalpha(*p) && !isdigit(*p) && *p && memchr(cm_esc, 7, *p) >= 7)
				p++;
			len = p - start;
		} else {
			while (isalpha(*p) || isdigit(*p) || (*p == ',' && p > start && isdigit(p[1])))
				p++;
			len = p - start;
			t = (WORD) (LONG) start;
			if (garble) {
				if (abs(t * len) % 250 > comm_translate_skill) {
					sum = 0;
					for (idx = 0; idx < len; idx++)
						sum += start[idx];
					cm_babble(sum, word, 2, 19);
					start = word;
					len = strlen(word);
				}
			}
		}
		if (out - buf + len < 0x1a2) {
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
		x = comm_alien_speaking ? 1 : 0;
		comm_print_speaker_header(comm_alien_speaking ? 1 : 0);
		btx_text(x + 8, cm_cur->ph_cur->ph_mood_or_text_id - 1, buf);
		cm_expand(buf);
		comm_last_spoken_alt = cm_cur->ph_cur;
		if (!(cm_cur->ph_cur = cm_cur->ph_cur->ph_alt))
			cm_cur->ph_cur = cm_cur->ph_alt;
		switch (cm_cur->ph_eff) {
		case 1:
			comm_set_ended(-1);
			break;
		case 2:
			comm_change_attitude(cm_cur->ph_arg);
			break;
		}
	}
}
