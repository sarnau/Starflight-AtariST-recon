/*
 * o1_comm_phrases.c - load the phrase controller of an originator from PHRSCTRL.DAT and its text file.
 * Compiled with +S (string constants in the data segment); owns the data comm_text (D:54BC, the text pointer),
 * comm_names (D:54C0, the name table),
 * the names after it and the strings up to D:55B8.
 *
 * Original: O01.OVL hunk 4 (O1), offsets 0x851C..0x88DE (962 bytes).
 *
 *   851C  comm_load_phrases  comm_load_phrases(id, ppool): find originator id in PHRSCTRL.DAT (group GRP_PHRASES),
 *                            build the record
 *                            (13 header bytes, strings, phrase lists and their entries) in the memory at *ppool; returns the
 *                            record or 0 ('Orig #%d not found!'); then loads the BTX text file of the originator
 *   88B2  comm_free_text     free that text
 *
 * File layout as read: byte n, then n x (byte id, long offset); at the offset: 16 header bytes (13 name/parameter bytes,
 * has-strings flag, number of lists, ...), 224 bytes of 32 strings, then per list 6 bytes + count entries (4 bytes for kind
 * 14, else 1 byte).
 */
#include "comm.h"
#include "gfx.h"
#include "race.h"
#include "sys.h"
#include "txt.h"

#define NSTRINGS	32		/* the strings of an originator's record */
#define STRINGS_MAX	224		/* the bytes read for them (the most they take) */
#define PH_FILE_BYTES	offsetof(struct phrase, ph_alt)	/* the bytes of a list entry in the file: its fields up to ph_alt */

/* data moved here from the data-only modules of the relink */
/* D:54BC 4 bytes - name of the loaded text file */
BYTE *comm_text = 0;

/* D:54C0 192 bytes - names of the BTX text files by originator (initialised) */
BYTE *comm_names[] = {
	"ELOWAN",
	"GAZRTOID",
	"MECHAN",
	"GAZRTOID",
	"MINSTREL",
	"SPEMIN",
	"THRYNN",
	"VELOX",
	"",
	"GAZRTOID",
	"MINSTREL",
	"",
	"",
	"",
	"",
	"COMMOFF",
	"",
	"",
	"GAZRTOID",
	"GAZRTOID"
};

struct commrec *comm_load_phrases(id, ppool)
UBYTE id;
BYTE **ppool;
{
	struct {
		BYTE name[13];
		BYTE hastr;
		UBYTE nlists;
		BYTE unused;	/* the 16th byte: read, never used */
	} hdr;
	struct commrec *rec;
	BYTE *s;
	struct phrase *lst, *prev;
	struct phrase *s2, *prevs;
	WORD j;
	UBYTE k, m;
	BYTE cur;
	UBYTE i, n;
	LONG len;
	UBYTE rid;
	WORD sz;
	BYTE buf[256];
	BYTE *q, *p;

	cur = -1;
	grpload('B', "PHRSCTRL.DAT", GRP_PHRASES);
	p = group_get_ptr(GRP_PHRASES);
	if (!p)
		Error("FCBase==0 in loadcomm");
	memmove_src2dest(p, buf, sizeof(buf));
	q = buf;
	n = *q++;
	i = 0;
	len = 0;
	for (; i < n; i++) {
		rid = *q++;
		memmove_src2dest(q, &len, sizeof(len));
		q += sizeof(len);
		if (rid == id)
			break;
	}
	if (i >= n) {
		Error("Orig #%d not found!", id);
		return 0;
	}
	p += len;
	rec = (struct commrec *) *ppool;
	*ppool += sizeof(struct commrec);
	memset(rec, sizeof(struct commrec), 0);
	memmove_src2dest(p, &hdr, sizeof(hdr));
	memmove_src2dest(&hdr, rec, sizeof(hdr.name));
	p += sizeof(hdr);
	if (hdr.hastr) {
		memmove_src2dest(p, buf, STRINGS_MAX);
		j = 0;
		s = buf;
		for (; j < NSTRINGS; j++)
			s += strlen(s) + 1;
		sz = s - buf;
		if (sz & 1)
			sz++;
		rec->cr_text = *ppool;
		*ppool += sz;
		memmove_src2dest(buf, rec->cr_text, sz);
		p += sz;
	}
	if (hdr.nlists) {
		k = 0;
		prev = 0;
		for (; k < hdr.nlists; k++) {
			lst = (struct phrase *) *ppool;
			*ppool += sizeof(struct phrase);
			memset(lst, sizeof(struct phrase), 0);
			memmove_src2dest(p, lst, PH_FILE_BYTES);
			p += PH_FILE_BYTES;
			if (!k)
				rec->cr_first = lst;
			if (prev)
				prev->ph_next = lst;
			prev = lst;
			if (lst->ph_subj != cur) {
				cur = lst->ph_subj;
				rec->cr_head[cur] = lst;
			}
			m = 0;
			prevs = 0;
			for (; m < lst->ph_count; m++) {
				s2 = (struct phrase *) *ppool;
				*ppool += PH_ALT_SIZE;
				memset(s2, PH_ALT_SIZE, 0);
				if (!m) {
					lst->ph_cur = s2;
					lst->ph_alt = s2;
				}
				if (prevs)
					prevs->ph_alt = s2;
				prevs = s2;
				if (lst->ph_subj == SUBJ_QUESTION) {
					sz = 4;
					memmove_src2dest(p, s2, sz);
				} else {
					sz = 1;
					memmove_src2dest(p, &s2->ph_mood_or_text_id, 1);
				}
				p += sz;
			}
		}
	}
	grpfree(GRP_PHRASES);
	if (hdr.nlists) {
		btx_load('B', comm_names[id - 1], (id == COMM_OFFICER ? 0 : 1) + GRP_TEXT);
		if (id != COMM_OFFICER)
			comm_text = comm_names[id - 1];
	}
	return rec;
}

VOID comm_free_text(id)
UBYTE id;
{
	btx_release((id == COMM_OFFICER ? 0 : 1) + GRP_TEXT);
	if (id != COMM_OFFICER)
		comm_text = 0;
}

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:55B7 1 bytes */
BYTE comm_phrases_pad = 0;

/* data moved here from the data-only modules of the relink (it follows the data of this file) */
/* D:55B8 2 bytes - length of the last line */
WORD comm_line_len = 0;

/* D:55BA 16 bytes - mood table: numerator of the talk chance */
WORD comm_talk_pct_numer[8] = { 2, 3, 3, 1, 1, 1, 5, 2 };

/* D:55CA 16 bytes - mood table: divisor (see comm_talk_pct_calc) */
WORD comm_talk_pct_denom[8] = { 1, 2, 2, 1, 1, 2, 2, 1 };

/* D:55DA 213 bytes - officer announcement texts */
BYTE *cm_ann_txt[] = {
	"raised their shields.",
	"lowered their shields.",
	"armed their weapons.",
	"dis-armed their weapons.",
	"I'm picking up an alien distress call.",
	"more alien ships have warped in.",
	" we're being scanned."
};

/* D:56AF 10 bytes - announcement prefix string */
BYTE cm_ann_pre[] = "Captain, ";

/* D:56B9 9 bytes - second prefix (events 1..4) */
BYTE cm_ann_pre2[] = "they've ";

/* D:56C2 2 bytes - announcement suffix */
BYTE cm_ann_post[2] = { 10, 0 };

/* D:56C4 1 bytes - attitude byte last displayed */
BYTE cm_att_shown = 0;

/* D:56C5 26 bytes - Error format: no phrases for subject %d */
BYTE cm_err_none[] = "no phrases for subject %d";

/* D:56DF 31 bytes - Error text: no phrase table */
BYTE cm_err_tab[] = "no phrases for this originator";

/* D:56FE 8 bytes - the seven escape characters of a phrase text */
BYTE cm_esc[] = "*&%+/()";

/* D:5706 66 bytes - names of the topics SUBJ_THEMSELVES, _OTHER_RACES, _OLD_EMPIRE, _ANCIENTS (4 pointers) */
BYTE *cm_topic_names[] = {
	"your race",
	"other races",
	"the Old Empire",
	"the Ancients"
};

/* D:5748 5 bytes - string (prefix of the ship name escape) */
BYTE cm_s5748[] = "ISS ";
