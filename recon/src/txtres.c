/*
 * txtres.c - reading a TEXT (BTX) resource into group memory.
 *
 * Original: STARFLT.AGO hunk 0, C:0x155FA..0x156A6 (172 bytes).  Omega counterpart: txtres.c (first two functions).
 *
 *   C:155FA  txt_header    read the 12-byte header (magic "TEXT") and the count longs of offsets, appending both to the
 *                          group memory                  (Ghidra: btx_read_header)
 *   C:1567C  txt_resource  fileproc callback for btx_load: header, then the body; on failure give the reservation back
 *                                                        (btx_read_cb)
 */
#include "sf.h"

typedef struct {
	LONG th_magic;
	LONG th_reserved;
	WORD th_flags;
	WORD th_count;
} TEXTHDR;

extern WORD Fread();
extern BYTE group_add_to_group_memory(), grpappf();
extern VOID group_decr_slot_count();

BYTE txt_header(fhandle)
WORD fhandle;
{
	TEXTHDR hdr;
	BYTE offsets[560];
	WORD n;

	if (Fread(fhandle, &hdr, sizeof(hdr)) != sizeof(hdr) || hdr.th_magic != 0x54455854L)
		return (0);
	if (!group_add_to_group_memory(&hdr, 12))
		return (0);
	n = hdr.th_count << 2;
	if (Fread(fhandle, offsets, n) != n)
		return (0);
	if (!group_add_to_group_memory(offsets, n))
		return (0);
	return ((BYTE) -1);
}

BYTE txt_resource(fhandle)
WORD fhandle;
{
	if (!txt_header(fhandle)) {
		group_decr_slot_count();
		return (0);
	}
	return (grpappf(fhandle));
}
