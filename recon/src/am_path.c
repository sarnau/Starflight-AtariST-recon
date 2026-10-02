/*
 * am_path.c - the Amiga's names, directories, devices and printer (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x14AE8..0x153F0 (after doprnt.c), in three parts (sf.h's PART): strfind.c's
 * strfindchar and stricmp.c lie between them.  The ST's path.c, fileio.c's addext, memlib.c's searches, fsdrive.c and the
 * printer stubs of string.c in the Amiga's terms: '/' and ':' separate a path, the devices come from AmigaDOS's device
 * list, the printer is PAR:.
 *
 *   C:14AE8  addext       append ".ext" unless there is one (or forced)
 *   C:14B52  getfilename  the name after the last '/' or ':'
 *   C:14BAC  getext       the extension, or ""
 *   C:14C0C  getname      the name without its extension
 *   C:14C46  getdir       the path without its name ("df0:" keeps its ':')
 *   C:14CAE  fs_replace_filename  dir, a '/' unless dir is empty or ends in '/' or ':', and name
 *   C:14D02  makedir      CreateDir                                                            (no caller)
 *   C:14D24  strchr       the first c, or the terminator
 *   C:14D4C  memchr       the index of c in s[0..n), or n
 *   C:14D7E  strrchr_offset  the same backwards, as a negative offset
 *   (C:14DB2 strfindchar, strfind.c)
 *   C:14DEE  findshort    the index of a word in p[0..n), or n
 *   (C:14E20 stricmp, stricmp.c)
 *   C:14E78  strigt       case-insensitive a > b
 *   C:14EEC  prninit      open PAR:, the status -1
 *   C:14F12  prndone      close it, the game's screen to the front again
 *   C:14F28  prnout       one character; the status 1 written, 0 not (then the screen to the front)
 *   C:14F5E  prnready     the status
 *   C:14F6C  devexists    a device (prefix of name, upper-cased) with a volume in it: 1, without: 0, no device -1
 *   C:1505E  dirfirst     start a directory scan (a device first checked): 0, or -1
 *   C:150DC  dirnext      the scan's next name, or 0 at the end
 *   C:15118  dirisdir     the current entry is a directory
 *   C:15132  devname      the device name of the volume or assign called name (type DLT_*)
 *   C:15210  fs_current_path  the current directory as a full path into buf (at most 78 characters)
 */
#include <exec/types.h>
#include <exec/tasks.h>
#include <libraries/dos.h>
#include <libraries/dosextens.h>
#include "sf.h"
#include "sys.h"
#include "gfx.h"
#include "amiga.h"

#if PART(1)

VOID addext(name, ext, force)
register BYTE *name;
register BYTE *ext;
register BYTE force;
{
	register BYTE *p, *end;

	p = end = name + strlen(name);
	while (p > name && *p != '.' && *p != '/')
		p--;
	if (*p != '.')
		p = end;
	if (force || !*p) {
		*p++ = '.';
		strcpy(p, ext);
	}
}

VOID getfilename(path, out)
register BYTE *path;
register BYTE *out;
{
	register BYTE *p;

	p = path + strlen(path);
	while (p > path && *p != '/' && *p != ':')
		p--;
	if (*p == '/' || *p == ':')
		p++;
	strcpy(out, p);
}

VOID getext(path, out)
register BYTE *path;
register BYTE *out;
{
	register BYTE *p;

	p = path + strlen(path);
	while (p > path && *p != '/' && *p != ':' && *p != '.')
		p--;
	if (*p == '.')
		strcpy(out, p + 1);
	else
		*out = 0;
}

VOID getname(path, out)
register BYTE *path;
register BYTE *out;
{
	register BYTE *p;

	getfilename(path, out);
	for (p = out; *p && *p != '.'; p++)
		;
	*p = 0;
}

VOID getdir(path, out)
register BYTE *path;
register BYTE *out;
{
	register BYTE *p;

	strcpy(out, path);
	p = out + strlen(out);
	while (p > out && *p != '/' && *p != ':')
		p--;
	if (*p == ':')
		p[1] = 0;
	else if (p <= out || *p == '/')
		*p = 0;
}

VOID fs_replace_filename(dir, name)
register BYTE *dir;
register BYTE *name;
{
	register BYTE *p;

	if (*dir) {
		p = dir + strlen(dir) - 1;
		if (*p != '/' && *p != ':')
			strcat(dir, "/");
	}
	strcat(dir, name);
}

VOID makedir(name)
BYTE *name;
{
	BPTR lock;

	if (lock = CreateDir(name))
		UnLock(lock);
}

BYTE *strchr(s, c)
register BYTE *s;
register BYTE c;
{
	while (*s && *s != c)
		s++;
	return (s);
}

WORD memchr(s, n, c)
register BYTE *s;
register WORD n;
register BYTE c;
{
	register WORD i;

	for (i = 0; i < n && *s++ != c; i++)
		;
	return (i);
}

WORD strrchr_offset(s, n, c)
register BYTE *s;
register WORD n;
register BYTE c;
{
	register WORD i;

	for (i = 0; i < n && *s-- != c; i++)
		;
	return (-i);
}

#endif

/* (C:14DB2: strfindchar, strfind.c) */

#if PART(2)

WORD findshort(p, n, v)
register WORD *p;
register WORD n;
register WORD v;
{
	register WORD i;

	for (i = 0; i < n && *p++ != v; i++)
		;
	return (i);
}

#endif

/* (C:14E20: stricmp, stricmp.c) */

#if PART(3)

BYTE strigt(a, b)
register BYTE *a;
register BYTE *b;
{
	while (*a) {
		if (*a != *b && tolower(*a) != tolower(*b))
			return (tolower(*a) > tolower(*b));
		a++;
		b++;
	}
	return (0);
}

VOID prninit()
{
	prnfh = Open("PAR:", (LONG) MODE_NEWFILE);
	prnstat = -1;
}

VOID prndone()
{
	Close(prnfh);
	scrfront();
}

VOID prnout(c)
BYTE c;
{
	if (!(prnstat = Write(prnfh, &c, 1L) == 1))
		scrfront();
}

BYTE prnready()
{
	return (prnstat);
}

WORD devexists(name)
BYTE *name;
{
	struct RootNode *root;
	struct DosInfo *info;
	struct DevInfo *first;
	struct DevInfo *dev;
	BYTE *p;
	LONG task;
	BSTR bname;

	for (p = name; *p; p++)
		*p = toupper(*p);
	root = (struct RootNode *) DOSBase->dl_Root;
	info = (struct DosInfo *) BADDR(root->rn_Info);
	first = (struct DevInfo *) BADDR(info->di_DevInfo);
	for (dev = first; dev; dev = (struct DevInfo *) BADDR(dev->dvi_Next)) {
		bname = dev->dvi_Name;
		p = (BYTE *) BADDR(bname) + 1;
		if (dev->dvi_Type == DLT_DEVICE && prefixmatch(name, p)) {
			task = (LONG) dev->dvi_Task;
			for (dev = first; dev; dev = (struct DevInfo *) BADDR(dev->dvi_Next))
				if (dev->dvi_Type == DLT_VOLUME && (LONG) dev->dvi_Task == task)
					return (1);
			return (0);
		}
	}
	return (-1);
}

WORD dirfirst(path)
BYTE *path;
{
	BYTE buf[PATH_LEN];

	strcpy(buf, path);
	if (buf[3] == ':') {
		buf[3] = 0;
		if (devexists(buf) <= 0)
			return (-1);
	}
	fib = (struct FileInfoBlock *) ((LONG) fibbuf & ~3L);
	if (dirlock = Lock(path, ACCESS_READ)) {
		if (Examine(dirlock, fib))
			return (0);
		UnLock(dirlock);
		dirlock = 0;
	}
	return (-1);
}

BYTE *dirnext()
{
	if (!dirlock)
		return (0);
	if (ExNext(dirlock, fib))
		return (fib->fib_FileName);
	UnLock(dirlock);
	dirlock = 0;
	return (0);
}

WORD dirisdir()
{
	if (fib->fib_EntryType >= 0)
		return (0xff);
	return (0);
}

BYTE *devname(name, type)
BYTE *name;
WORD type;
{
	struct RootNode *root;
	struct DosInfo *info;
	struct DevInfo *first;
	struct DevInfo *dev;
	BYTE *p;
	LONG task;
	BSTR bname;

	root = (struct RootNode *) DOSBase->dl_Root;
	info = (struct DosInfo *) BADDR(root->rn_Info);
	first = (struct DevInfo *) BADDR(info->di_DevInfo);
	for (dev = first; dev; dev = (struct DevInfo *) BADDR(dev->dvi_Next)) {
		bname = dev->dvi_Name;
		p = (BYTE *) BADDR(bname) + 1;
		if (type == dev->dvi_Type && (BYTE) stricmp(name, p)) {
			task = (LONG) dev->dvi_Task;
			for (dev = first; dev; dev = (struct DevInfo *) BADDR(dev->dvi_Next))
				if (dev->dvi_Type == DLT_DEVICE && (LONG) dev->dvi_Task == task) {
					bname = dev->dvi_Name;
					p = (BYTE *) BADDR(bname) + 1;
					return (p);
				}
		}
	}
	return (0);
}

VOID fs_current_path(buf)
BYTE *buf;
{
	struct Process *pr;
	BPTR lock;
	BPTR parent;
	WORD n;
	BYTE *name;

	fib = (struct FileInfoBlock *) ((LONG) fibbuf & ~3L);
	*buf = 0;
	pr = (struct Process *) FindTask(0L);
	if (!pr->pr_CurrentDir) {
		name = devname("SYS", (WORD) DLT_DIRECTORY);
		n = strlen(name);
		movmem(name, buf, n);
		movmem(":", buf + n, 2);
	} else
		for (lock = pr->pr_CurrentDir; lock; lock = parent) {
			if (!Examine(lock, fib))
				printf("Examine failed");
			if (!(parent = (WORD) ParentDir(lock))) {
				name = devname(fib->fib_FileName, (WORD) DLT_VOLUME);
				n = min(PATH_LEN, strlen(name) + 1);
				movmem(buf, buf + n, PATH_LEN - n);
				movmem(name, buf, n);
				buf[n - 1] = ':';
			} else {
				n = min(PATH_LEN, strlen(fib->fib_FileName) + 1);
				movmem(buf, buf + n, PATH_LEN - n);
				movmem(fib->fib_FileName, buf, n);
				if (pr->pr_CurrentDir != lock)
					buf[n - 1] = '/';
			}
			buf[PATH_LEN - 1] = 0;
			if (pr->pr_CurrentDir != lock)
				UnLock(lock);
		}
}
#endif
