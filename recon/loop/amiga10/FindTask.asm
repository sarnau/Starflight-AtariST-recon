* FindTask.asm - amiga.lib's FindTask stub as AmigaDOS 1.0's amiga.lib has it (loop/build.py): the arguments
* (name: a1) are loaded before SysBase.  Lattice 3.03's amiga.lib loads SysBase first.
	SECTION	exec_lib,CODE
	XDEF	_FindTask
	XREF	_SysBase
_FindTask:
	move.l	a6,-(sp)
	move.l	8(sp),a1
	move.l	_SysBase,a6
	jsr	-294(a6)
	move.l	(sp)+,a6
	rts
	END
