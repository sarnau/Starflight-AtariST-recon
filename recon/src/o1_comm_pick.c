/*
 * o1_comm_pick.c - alien contact: alien babble and the phrase picker (Starflight overlay O1).
 *
 * Original: O01.OVL O1:0x9248..0x97BE.  A phrase list (per subject) holds entries with mask words; every entry has a chain of
 * alternatives, each with a usage counter kept in the game state (0x120A + 2 * index by race); the picker takes the least used.
 *
 *   O1:9248  cm_babble      build a seeded random alien word of min..max letters from the race's syllable table
 *   O1:9340  cm_find        first entry from p on that matches the subject and the two masks
 *   O1:93AA  cm_usage       usage counter of an alternative
 *   O1:9480  cm_use         count one more use
 *   O1:9568  cm_pick_used   pick the least used alternative (wrapping round the list)
 *   O1:96CA  cm_prep        subject bits, may force subject 5
 *   O1:976E  cm_pick_phrase pick the phrase for cm_subject; fatal "no phrases for subject"
 */
#include "sf.h"
#include "comm.h"
#include "gs.h"
#include "sys.h"
#include "txt.h"
#include "race.h"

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
	switch (comm_race_id) {		/* + the index of the race's first counter */
	case COMM_ELOWAN:
		n += 0;
		break;
	case COMM_GAZURTOI:
		n += 71;
		break;
	case COMM_MECHAN:
		n += 92;
		break;
	case COMM_MYSTERIO:
		n += 71;
		break;
	case COMM_NOMAD:
		n += 463;
		break;
	case COMM_SPEMIN:
		n += 174;
		break;
	case COMM_THRYNN:
		n += 273;
		break;
	case COMM_VELOXI:
		n += 363;
		break;
	case COMM_MINSTREL:
		n += 463;
		break;
	case COMM_OFFICER:
		n += 480;
		break;
	case COMM_POLICE:
		n += 71;
		break;
	}
	n *= 2;
	return GSW(n + GS_PHRASE_USES);
}

VOID cm_use(alt)
struct phrase *alt;
{
	WORD n;

	n = alt->ph_mood_or_text_id;
	switch (comm_race_id) {		/* + the index of the race's first counter */
	case COMM_ELOWAN:
		n += 0;
		break;
	case COMM_GAZURTOI:
		n += 71;
		break;
	case COMM_MECHAN:
		n += 92;
		break;
	case COMM_MYSTERIO:
		n += 71;
		break;
	case COMM_NOMAD:
		n += 463;
		break;
	case COMM_SPEMIN:
		n += 174;
		break;
	case COMM_THRYNN:
		n += 273;
		break;
	case COMM_VELOXI:
		n += 363;
		break;
	case COMM_MINSTREL:
		n += 463;
		break;
	case COMM_OFFICER:
		n += 480;
		break;
	case COMM_POLICE:
		n += 71;
		break;
	}
	n *= 2;
	game_state_set_word(n + GS_PHRASE_USES, GSW(n + GS_PHRASE_USES) + 1);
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
	if (comm_flags.alien_speaking)
		alien_list = cm_cur;
	else
		player_list = cm_cur;
	return cm_cur ? 1 : 0;
}

VOID cm_prep()
{
	WORD x;

	if (cm_subject == SUBJ_OLD_EMPIRE || cm_subject == SUBJ_ANCIENTS) {
		if (rand(101) < 20)
			comm_subjects_closed |= 1 << cm_subject;
	}
	if ((1 << cm_subject) & comm_subjects_closed || !cm_tab->cr_head[cm_subject])
		x = 1;
	else
		x = 0;
	if (comm_flags.alien_speaking && comm_phrase_mask == PM_SPECIAL)
		x |= (cm_subject != SUBJ_GREETING && cm_subject != SUBJ_HAIL_ANSWER && cm_subject != SUBJ_FALLBACK) ? 1 : 0;
	if (comm_flags.alien_speaking && x)
		cm_subject = SUBJ_FALLBACK;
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
