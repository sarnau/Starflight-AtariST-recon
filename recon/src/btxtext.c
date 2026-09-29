/*
 * btxtext.c - copying one string out of a BTX text resource.
 *
 * Original: STARFLT.AGO hunk 0, C:0x15216..0x15316 (256 bytes).  Omega counterpart: btxtext.c.
 *
 *   C:15216  btx_text   copy text number id of the loaded group into buf and 0-terminate; out of range: Error()
 *                       "invalid text id (%d,%d/%d)"
 *
 * The group holds the 12-byte TEXTHDR, count longs of string offsets, then the strings.  A string runs to the next offset,
 * for the last one to the header's second long.
 */
#include "sf.h"
#include "sys.h"
#include "txt.h"

typedef struct {
	LONG th_magic;
	LONG th_reserved;
	WORD th_flags;
	WORD th_count;
} TEXTHDR;


VOID btx_text(group, id, buf)
WORD group;
WORD id;
BYTE *buf;
{
	TEXTHDR hdr;
	BYTE *p;
	LONG start;
	LONG next;
	WORD len;

	p = group_get_ptr(group);
	memmove_src2dest(p, &hdr, sizeof(hdr));
	if (id < 0 || id >= hdr.th_count) {
		Error("invalid text id (%d,%d/%d)", group, id, hdr.th_count);
		return;
	}
	p += (UWORD) (sizeof(hdr) + (id << 2));
	memmove_src2dest(p, &start, sizeof(start));
	if (id == hdr.th_count - 1)
		len = hdr.th_reserved - start;
	else {
		memmove_src2dest(p + sizeof(start), &next, sizeof(next));
		len = next - start;
	}
	memmove_src2dest((BYTE *) group_get_ptr(group) + start, buf, len);
	buf[len] = 0;
}
