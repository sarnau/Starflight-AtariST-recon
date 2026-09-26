/*
 * fsdrive.c - the current drive and directory: getcwd, making a path current, making a name absolute.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1AA16..0x1AD0E.  Omega's fsdrive.c has the last two (fs_set_path, fs_full_path) verbatim;
 * getcwd is Starflight's own (dead code: nobody calls it).  fs_sep (D:37F4, initialised '\\') lives in fileio.
 *
 *   C:1AA16  getcwd     "X:\dir" of the current drive into dest        (Ghidra: file_getcwd, dead)
 *   C:1AAD2  setpath    Dsetdrv/Dsetpath; 1 ok, 0 no such drive, -1    (file_setpath, dead)
 *   C:1AB64  makeabs    absolute path from a relative one, "." ".."    (file_makeabs, dead)
 */
#include "sf.h"

extern BYTE fs_sep;

LONG gemdos();
BYTE *strchr();
WORD strlen(), toupper();
VOID memmove_src2dest(), strcpy();

VOID getcwd(dest)
BYTE *dest;
{
	dest[0] = (gemdos(0x19) & 0xFF) + 'A';
	dest[1] = ':';
	dest[2] = fs_sep;
	gemdos(0x47, dest + 3, dest[0] - 'A' + 1);
	if (*strchr(dest, '/')) {
		dest[2] = '/';
		fs_sep = '/';
	}
	if (dest[3] == '/' || dest[3] == '\\')
		memmove_src2dest(dest + 3, dest + 2, strlen(dest + 3) + 1);
}

BYTE setpath(path)
BYTE *path;
{
	BYTE drive;

	if (*path && path[1] == ':') {
		drive = toupper(*path) - 'A';
		if ((gemdos(0x0e, toupper(*path) - 'A') & 0xFF) <= drive)
			return (0);
		path += 2;
	}
	if (*path)
		return (gemdos(0x3b, path) >= 0);
	else
		return ((BYTE) -1);
}

VOID makeabs(in, out)
BYTE *in;
BYTE *out;
{
	if (*in && in[1] == ':') {
		*out++ = toupper(*in);
		in += 2;
	} else
		*out++ = (gemdos(0x19) & 0xFF) + 'A';
	*out++ = ':';
	if (*strchr(in, '/'))
		fs_sep = '/';
	if (*in != '/' && *in != '\\') {
		*out = fs_sep;
		gemdos(0x47, out + 1, out[-2] - 'A' + 1);
		if (*strchr(out, '/'))
			fs_sep = *out = '/';
		while (*out)
			out++;
		if (out[-1] == fs_sep) {
			out--;
			*out = 0;
		}
		while (*in == '.') {
			if (in[1] == '.' && (in[2] == '/' || in[2] == '\\')) {
				while (*out != '/' && *out != '\\' && out[-1] != ':')
					out--;
				*out = 0;
				in += 3;
			} else if (in[1] == '/' || in[1] == '\\')
				in += 2;
			else
				break;
		}
		*out++ = fs_sep;
	}
	strcpy(out, in);
}
