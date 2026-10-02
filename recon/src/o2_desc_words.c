/*
 * o2_desc_words.c - word classes and text builders of the creature description (article, plural, count).
 *
 * Original: O02.OVL (hunk 5) code offsets 0x6210..0x65DE (1038 bytes, 12 functions).  Strings are in the data hunk (+S).
 * Data: adjtbl[20] (D:7AE2, the slang adjectives " bitchin'" ... " grotesque") is defined here between
 * desc_article_upper and desc_append_count (its strings follow it in the data hunk); creature_describe_species uses it.
 *
 *   O2:06210  creature_weapon_uncounted   is the word thorns / teeth / claws / quills
 *   O2:06266  creature_part_is_single     is the word mane / crest / shell / head / snout / bazwango / tail / stem / head
 *   O2:06314  creature_part_is_plural     teeth / cilia / feet
 *   O2:06358  creature_cover_is_mass_noun          skin / armor / fur / hair
 *   O2:063AE  creature_part_needs_no_s    ends in s or is a plural word
 *   O2:063EC  desc_append_plural_s        add "s" unless already plural or count 1
 *   O2:06416  desc_append_separator       strcat(buf, "")
 *   O2:0642C  desc_append_part            separator and word when the word is not empty
 *   O2:06458  desc_article_lower          " a" / " an" by the first letter of the word
 *   O2:064E8  desc_article_upper          " A" / " An"
 *   O2:06578  desc_append_count           count: article for 1, " %d", " many" for 255
 */
#include "sf.h"
#include "sys.h"
#include "creature.h"


BYTE creature_weapon_uncounted(w)
BYTE *w;
{
	if (stricmp(w, " thorns") || stricmp(w, " teeth") || stricmp(w, " claws") || stricmp(w, " quills"))
		return -1;
	return 0;
}

BYTE creature_part_is_single(w)
BYTE *w;
{
	if (stricmp(w, " mane") || stricmp(w, " crest") || stricmp(w, " shell") || stricmp(" head") ||
	    stricmp(w, " snout") || stricmp(w, " bazwango") || stricmp(w, " tail") || stricmp(w, " stem") ||
	    stricmp(w, " head"))
		return -1;
	return 0;
}

BYTE creature_part_is_plural(w)
BYTE *w;
{
	if (stricmp(" teeth", w) || stricmp(" cilia", w) || stricmp(" feet", w))
		return -1;
	return 0;
}

BYTE creature_cover_is_mass_noun(w)
BYTE *w;
{
	if (stricmp(" skin", w) || stricmp(" armor", w) || stricmp(" fur", w) || stricmp(" hair", w))
		return -1;
	return 0;
}

BYTE creature_part_needs_no_s(w)
BYTE *w;
{
	BYTE *p;

	p = w;
	p += strlen(w) - 1;
	if (*p == 's' || creature_part_is_plural(w))
		return -1;
	return 0;
}

#if SF_FIX_PLURAL_S
/*
 * sf.h: the word is shared (a species' part names point into the word tables), so a plural "s" is taken off again when the
 * word is next used for one: the words made plural are remembered.
 */
#define NPLURAL	40
BYTE *plural_word[NPLURAL];
WORD nplural = 0;

VOID desc_append_plural_s(w, n)
BYTE *w;
UBYTE n;
{
	WORD i;

	for (i = 0; i < nplural && plural_word[i] != w; i++)
		;
	if (i < nplural) {			/* made plural before: it ends in that "s" */
		if (n == 1) {
			w[strlen(w) - 1] = 0;
			plural_word[i] = plural_word[--nplural];
		}
	} else if (!creature_part_needs_no_s(w) && n != 1 && nplural < NPLURAL) {
		strcat(w, "s");
		plural_word[nplural++] = w;
	}
}
#else
VOID desc_append_plural_s(w, n)
BYTE *w;
UBYTE n;
{
	if (!creature_part_needs_no_s(w) && n != 1)
		strcat(w, "s");
}
#endif

VOID desc_append_separator(buf)
BYTE *buf;
{
	strcat(buf, "");
}

VOID desc_append_part(buf, w)
BYTE *buf, *w;
{
	if (w && *w) {
		desc_append_separator(buf);
		strcat(buf, w);
	}
}

VOID desc_article_lower(buf, w)
BYTE *buf, *w;
{
	switch (w[1]) {
	case 'a':
		strcat(buf, " an");
		break;
	case 'e':
		strcat(buf, " an");
		break;
	case 'i':
		strcat(buf, " an");
		break;
	case 'o':
		strcat(buf, " an");
		break;
	case 'u':
		strcat(buf, " an");
		break;
	default:
		strcat(buf, " a");
	}
}

VOID desc_article_upper(buf, w)
BYTE *buf, *w;
{
	switch (w[1]) {
	case 'a':
		strcat(buf, " An");
		break;
	case 'e':
		strcat(buf, " An");
		break;
	case 'i':
		strcat(buf, " An");
		break;
	case 'o':
		strcat(buf, " An");
		break;
	case 'u':
		strcat(buf, " An");
		break;
	default:
		strcat(buf, " A");
	}
}

BYTE *adjtbl[NADJ] = {
	" bitchin'", " mondo", " groovy", " grody", " nauseating", " outrageous", " totally radical",
	" wicked excellent", " awesome", " edifying", " uplifting", " bodacious", " funkadelic",
	" gorgeous", " seductive", " beautiful", " incredible", " righteous", " mod", " grotesque"
};

VOID desc_append_count(n, buf, w)
UBYTE n;
BYTE *buf, *w;
{
	BYTE tmp[10];

	if (n < 255) {
		if (n == 1)
			desc_article_lower(buf, w);
		else if (n) {
			sprintf(tmp, " %d", n);
			strcat(buf, tmp);
		}
	} else
		strcat(buf, " many");
}
