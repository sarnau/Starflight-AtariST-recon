* AvailMem.asm - amiga.lib's AvailMem stub as AmigaDOS 1.0's amiga.lib has it (loop/build.py): the arguments
* (requirements: d1) are loaded before SysBase.  Lattice 3.03's amiga.lib loads SysBase first.
	SECTION	exec_lib,CODE
	XDEF	_AvailMem
	XREF	_SysBase
_AvailMem:
	move.l	a6,-(sp)
	move.l	8(sp),d1
	move.l	_SysBase,a6
	jsr	-216(a6)
	move.l	(sp)+,a6
	rts
	END
