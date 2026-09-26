/*
 * path.c - splitting and building file names.
 *
 * Original: STARFLT.AGO hunk 0, C:0x1AD0E..0x1AF18.  Same module as Omega's path.c (MicroMagic ST toolkit; Omega's copy
 * additionally has two empty functions pathinit/pathdone that Starflight's does not).  Paths carry a drive letter, so ':' ends
 * the directory part together with '/' and '\\'; haspath() treats a leading '.' as a path of its own.
 *
 *   C:1AD0E  getdir       directory part of path              (Ghidra: file_getdir, dead)
 *   C:1AD52  getname      base name without extension         (file_getname, dead)
 *   C:1AD82  getext       extension                           (file_getext, dead)
 *   C:1ADBE  getfilename  base name                           (file_getfilename)
 *   C:1ADDC  makepath     dir + separator + name + "." + ext  (file_makepath, dead; the "." lives after the function)
 *   C:1AE2E  forcedir     put dir in front of a bare name     (file_forcedir, dead)
 *   C:1AE82  basename     pointer after the last : / or \     (file_basename)
 *   C:1AED6  haspath      does the name carry a path          (file_haspath)
 */
#include "sf.h"

VOID strcpy(), strcat(), appendsep();
BYTE *strchr(), *basename(), haspath();

VOID getdir(path, dest)
BYTE *path;
BYTE *dest;
{
	BYTE *p;

	strcpy(dest, path);
	p = basename(dest);
	if (p > dest && p[-1] != ':')
		p--;
	*p = '\0';
}

VOID getname(path, dest)
BYTE *path;
BYTE *dest;
{
	strcpy(dest, basename(path));
	*strchr(dest, '.') = '\0';
}

VOID getext(path, dest)
BYTE *path;
BYTE *dest;
{
	BYTE *p;

	p = strchr(basename(path), '.');
	if (*p)
		p++;
	strcpy(dest, p);
}

VOID getfilename(path, dest)
BYTE *path;
BYTE *dest;
{
	strcpy(dest, basename(path));
}

VOID makepath(dir, name, ext, dest)
BYTE *dir;
BYTE *name;
BYTE *ext;
BYTE *dest;
{
	strcpy(dest, dir);
	if (*dir)
		appendsep(dest);
	strcat(dest, name);
	strcat(dest, ".");
	strcat(dest, ext);
}

VOID forcedir(path, dir, force)
BYTE *path;
BYTE *dir;
BYTE force;
{
	BYTE buf[79];

	if (!force && haspath(path))
		return;
	strcpy(buf, dir);
	appendsep(buf);
	strcat(buf, basename(path));
	strcpy(path, buf);
}

BYTE *basename(s)
BYTE *s;
{
	BYTE *p;

	p = s - 1;
	while (*++p)
		;
	while (--p >= s && *p != ':' && *p != '/' && *p != '\\')
		;
	return (p + 1);
}

BYTE haspath(s)
BYTE *s;
{
	return (*s == '/' || *s == '\\' || *s == '.' || (*s && s[1] == ':'));
}
