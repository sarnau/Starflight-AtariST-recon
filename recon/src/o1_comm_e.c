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
#include "w16_comm.h"

/* data moved here from the data-only modules of the relink */
/* D:574D 3 bytes - string appended to every phrase text */
BYTE cm_s574d[] = { 10, 0, 0 };

extern WORD strlen(), memchr(), isalpha(), isdigit(), abs(), cargo_hold_amount(), enc_get_race();
extern VOID memset(), strcpy(), strcat(), memmove_src2dest(), setshow(), tw_puts(), tw_redraw_buffer();
extern VOID cm_babble(), comm_set_ended(), comm_change_attitude(), comm_print_speaker_header(), btx_text();

extern BYTE cm_d3ff, cm_d3fc;
extern BYTE cm_esc[];			/* D:56FE the seven escape characters */
extern BYTE cm_s5748[], cm_d3e7[], cm_d3d8[], cm_d3ba[], cm_d3c9[], cm_s574d[];
extern BYTE *cm_topic_names[];		/* D:5706 */
extern WORD cm_d3a4, cm_d3b6, cm_d55b8;
extern struct phrase *cm_9fb4;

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

	garble = (cm_d3ff && cm_d3fc && (enc_get_race() != 2 || !cargo_hold_amount(2, 4))) ? 1 : 0;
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
			rep = cm_d3d8;
			break;
		case 1:
			strcpy(word, cm_s5748);
			strcat(word, cm_d3e7);
			rep = word;
			break;
		case 2:
			rep = cm_d3ba;
			break;
		case 3:
			rep = cm_d3c9;
			break;
		case 4:
			w = -1;
			if (cm_d3a4 == 7)
				w = 0;
			else if (cm_d3a4 == 8)
				w = 1;
			else if (cm_d3a4 == 10)
				w = 2;
			else if (cm_d3a4 == 11)
				w = 3;
			if (w >= 0)
				rep = cm_topic_names[w];
			break;
		case 5:
			if (cm_d3a4 == 9) {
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
			t = (WORD) start;
			if (garble) {
				if (abs(t * len) % 250 > cm_d3b6) {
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
	cm_d55b8 = strlen(buf);
	tw_puts(buf);
	tw_redraw_buffer();
	cm_d55b8 = strlen(buf);
}

VOID cm_speak()
{
	BYTE buf[300];
	WORD x;

	if (cm_cur) {
		x = cm_d3fc ? 1 : 0;
		comm_print_speaker_header(cm_d3fc ? 1 : 0);
		btx_text(x + 8, cm_cur->ph_cur->ph_m2 - 1, buf);
		cm_expand(buf);
		cm_9fb4 = cm_cur->ph_cur;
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
