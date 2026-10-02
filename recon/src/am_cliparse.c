/*
 * am_cliparse.c - Manx's _cli_parse as the Amiga starflt.ago has it (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x17728..0x178F0 (456 bytes), between _main and c.lib's strcat.  The
 * runtime's command-line parser (Aztec 3.6a's crt_src/cliparse.c), but from a later Manx compiler, which puts strcpy and
 * strlen inline: a byte loop for strcpy(_arg_lin + c, " ") and a scan for strlen(cp).  Aztec 3.6a calls both, so here
 * the two are assembly in the C (#asm), with the registers the compiler gives the variables (cp a3, c d5, aptr a2).  The
 * first takes the calls around it along: the compiler pops a call's arguments before an #asm, the original only after
 * the loop's start.  The rest is the C of cliparse.c.  The command name and the arguments are copied into one block
 * (_arg_lin, _arg_len bytes, freed by _exit), split at blanks and quotes ("" a quote inside quotes), and _argv points at
 * the pieces.
 *
 *   C:17728  _cli_parse  (pp, alen, aptr): _argc, _argv, _arg_lin, _arg_len from the process and the argument line
 */
#include <libraries/dosextens.h>

extern int _argc, _arg_len;
extern char **_argv, *_arg_lin;
extern char *_detach_name;		/* a detached program's name */

_cli_parse(pp, alen, aptr)
struct Process *pp;
long alen;
register char *aptr;
{
	register char *cp;
	register struct CommandLineInterface *cli;
	register int c;
	void *_AllocMem();

	if (pp->pr_CLI) {
		cli = (struct CommandLineInterface *) ((long)pp->pr_CLI << 2);
		cp = (char *)((long)cli->cli_CommandName << 2);
	}
	else
		cp = _detach_name;
	_arg_len = cp[0]+alen+2;
	if ((_arg_lin = _AllocMem((long)_arg_len, 0L)) == 0)
		return;
	c = cp[0];
#asm
	move.w	d5,-(sp)		; strncpy(_arg_lin, cp+1, c)
	move.l	a3,a0
	add.l	#1,a0
	move.l	a0,-(sp)
	move.l	__arg_lin,-(sp)
	jsr	_strncpy
	move.w	d5,d0			; strcpy(_arg_lin + c, " ")
	ext.l	d0
	move.l	d0,a0
	add.l	__arg_lin,a0
	lea	clspace(pc),a1
clcopy
	move.b	(a1)+,(a0)+
	bne.s	clcopy
	move.w	14(a5),-(sp)		; strncat(_arg_lin, aptr, (int)alen)
	move.l	a2,-(sp)
	move.l	__arg_lin,-(sp)
	jsr	_strncat
#endasm
	_arg_lin[c] = 0;
	_argc = 1, aptr = cp = _arg_lin+c+1;
#asm
	lea	20(sp),sp		; strncpy's and strncat's arguments
#endasm
	for (;;_argc++) {
		while ((c=*cp) == ' ' || c == '\t' || c == '\f' ||
												c == '\r' || c == '\n')
			cp++;
		if (*cp < ' ')
			break;
		if (*cp == '"') {
			cp++;
			while (c = *cp++) {
				*aptr++ = c;
				if (c == '"') {
					if (*cp == '"')
						cp++;
					else {
						aptr[-1] = 0;
						break;
					}
				}
			}
		}
		else {
			while ((c=*cp++) && c != ' ' && c != '\t' && c != '\f' &&
												c != '\r' && c != '\n')
				*aptr++ = c;
			*aptr++ = 0;
		}
		if (c == 0)
			--cp;
	}
	*aptr = 0;
	if ((_argv = _AllocMem((long)(_argc+1)*sizeof(*_argv), 0L)) == 0) {
		_argc = 0;
		return;
	}
	for (c=0,cp=_arg_lin;c<_argc;c++) {
		_argv[c] = cp;
#asm
	move.l	a3,a0			; cp += strlen(cp) + 1
	move.l	a0,d0
cllen
	tst.b	(a0)+
	bne.s	cllen
	sub.l	d0,a0
	sub.l	#1,a0
	move.w	a0,d0
	add.w	#1,d0
	ext.l	d0
	add.l	d0,a3
#endasm
	}
	_argv[c] = 0;
}

#asm
	public	_strncpy,_strncat
clspace
	dc.b	32,0
#endasm
