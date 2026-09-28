/*
 * o1_comm_pick.c - alien contact: alien babble and the phrase picker (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x9248..0x97BE.  A phrase list (per subject) holds entries with mask words; every entry has a chain of
 * alternatives, each with a usage counter kept in the game state (0x120A + 2 * index by race); the picker takes the least used.
 *
 *   O1:9248  cm_babble      build a seeded random alien word of min..max letters from the race's syllable table (comm_gen_alien_word)
 *   O1:9340  cm_find        first entry from p on that matches the subject and the two masks     (comm_fn_9340_o1)
 *   O1:93AA  cm_usage       usage counter of an alternative                                      (comm_fn_93aa_o1)
 *   O1:9480  cm_use         count one more use                                                   (comm_fn_9480_o1)
 *   O1:9568  cm_pick_used   pick the least used alternative (wrapping round the list)            (comm_fn_9568_o1)
 *   O1:96CA  cm_prep        subject bits, may force subject 5                                    (comm_fn_96ca_o1)
 *   O1:976E  cm_pick_phrase pick the phrase for cm_subject; fatal "no phrases for subject"        (comm_pick_phrase)
 */
#include "sf.h"
#include "comm.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "race.h"

extern BYTE cm_err_none[], cm_err_tab[];	/* D:56C5, D:56DF */

VOID cm_babble(seed, dest, minlen, maxlen)
WORD seed;
BYTE *dest;
WORD minlen, maxlen;
{
	WORD nsyl, i, k, j, len;
	BYTE *p;
	BYTE buf[32];

	buf[0] = 0;
	len = 0;
	memset(dest, maxlen + 1, 0);
	rand2seed(seed);
	nsyl = rand2(comm_alien->cr_nsyl) + 1;
	if (!comm_alien->cr_text)
		return;
	while (len < minlen) {
		for (i = 0; i <= nsyl && len <= maxlen; i++, len += strlen(p)) {
			k = rand2(32);
			p = comm_alien->cr_text;
			for (j = 0; j < k; j++)
				p += strlen(p) + 1;
			strcat(buf, p);
		}
	}
	memmove_src2dest(buf, dest, min(len, maxlen));
}

struct phrase *cm_find(p)
struct phrase *p;
{
	struct phrase *q;

	for (q = p; q && q->ph_subj == cm_subject; q = q->ph_next)
		if ((q->ph_enc_mask & comm_phrase_mask) && (q->ph_mood_or_text_id & cur_mood))
			break;
	if (!q || q->ph_subj != cm_subject)
		return 0;
	return q;
}

WORD cm_usage(alt)
struct phrase *alt;
{
	WORD n;

	n = alt->ph_mood_or_text_id;
	switch (comm_race_id) {
	case COMM_ELOWAN:
		n += 0;
		break;
	case COMM_GAZURTOI:
		n += 0x47;
		break;
	case COMM_MECHAN:
		n += 0x5c;
		break;
	case COMM_MYSTERIO:
		n += 0x47;
		break;
	case COMM_NOMAD:
		n += 0x1cf;
		break;
	case COMM_SPEMIN:
		n += 0xae;
		break;
	case COMM_THRYNN:
		n += 0x111;
		break;
	case COMM_VELOXI:
		n += 0x16b;
		break;
	case COMM_MINSTREL:
		n += 0x1cf;
		break;
	case COMM_OFFICER:
		n += 0x1e0;
		break;
	case COMM_POLICE:
		n += 0x47;
		break;
	}
	n *= 2;
	return *(WORD *) (gsdata + (n + GS_PHRASE_USES));
}

VOID cm_use(alt)
struct phrase *alt;
{
	WORD n;

	n = alt->ph_mood_or_text_id;
	switch (comm_race_id) {
	case COMM_ELOWAN:
		n += 0;
		break;
	case COMM_GAZURTOI:
		n += 0x47;
		break;
	case COMM_MECHAN:
		n += 0x5c;
		break;
	case COMM_MYSTERIO:
		n += 0x47;
		break;
	case COMM_NOMAD:
		n += 0x1cf;
		break;
	case COMM_SPEMIN:
		n += 0xae;
		break;
	case COMM_THRYNN:
		n += 0x111;
		break;
	case COMM_VELOXI:
		n += 0x16b;
		break;
	case COMM_MINSTREL:
		n += 0x1cf;
		break;
	case COMM_OFFICER:
		n += 0x1e0;
		break;
	case COMM_POLICE:
		n += 0x47;
		break;
	}
	n *= 2;
	game_state_set_word(n + GS_PHRASE_USES, *(WORD *) (gsdata + (n + GS_PHRASE_USES)) + 1);
}

BYTE cm_pick_used()
{
	WORD min;
	BYTE wrapped;
	struct phrase *p, *q, *r, *bq, *br;

	min = 30000;
	wrapped = 0;
	if (cm_cur && cm_cur->ph_subj == cm_subject && cm_find(cm_cur) == cm_cur)
		p = cm_cur;
	else {
		if (!(p = cm_find(cm_tab->cr_head[cm_subject]))) {
			cm_cur = 0;
			return 0;
		}
		wrapped = -1;
	}
	q = p;
	bq = 0;
	br = 0;
	for (;;) {
		for (r = q->ph_alt; r; r = r->ph_alt) {
			if (cm_usage(r) < min) {
				bq = q;
				br = r;
				min = cm_usage(r);
				if (!min)
					break;
			}
		}
		q = q->ph_next;
		while (!(q = cm_find(q)) && !wrapped) {
			q = cm_tab->cr_head[cm_subject];
			wrapped = -1;
		}
		if (!q || q == p)
			break;
	}
	if (bq) {
		cm_cur = bq;
		cm_cur->ph_cur = br;
		cm_use(cm_cur->ph_cur);
	} else
		cm_cur = 0;
	if (comm_alien_speaking)
		alien_list = cm_cur;
	else
		player_list = cm_cur;
	return cm_cur ? 1 : 0;
}

VOID cm_prep()
{
	WORD x;

	if (cm_subject == 10 || cm_subject == 11) {
		if (rand(101) < 20)
			comm_subjects_closed |= 1 << cm_subject;
	}
	if ((1 << cm_subject) & comm_subjects_closed || !cm_tab->cr_head[cm_subject])
		x = 1;
	else
		x = 0;
	if (comm_alien_speaking && comm_phrase_mask == 2)
		x |= (cm_subject != 1 && cm_subject != 2 && cm_subject != 5) ? 1 : 0;
	if (comm_alien_speaking && x)
		cm_subject = 5;
}

VOID cm_pick_phrase()
{
	cm_cur = 0;
	if (cm_tab->cr_first) {
		cm_prep();
		if (cm_tab->cr_head[cm_subject]) {
			if (cm_pick_used())
				;
		} else
			Error(cm_err_none, cm_subject);
	} else
		Error(cm_err_tab);
}
