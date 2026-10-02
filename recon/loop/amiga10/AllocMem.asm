* AllocMem.asm - amiga.lib's AllocMem stub as AmigaDOS 1.0's amiga.lib has it (loop/build.py): the arguments
* (byteSize, requirements: d0, d1) are loaded before SysBase.  Lattice 3.03's amiga.lib loads SysBase first.
	SECTION	exec_lib,CODE
	XDEF	_AllocMem
	XREF	_SysBase
_AllocMem:
	move.l	a6,-(sp)
	movem.l	8(sp),d0/d1
	move.l	_SysBase,a6
	jsr	-198(a6)
	move.l	(sp)+,a6
	rts
	END
