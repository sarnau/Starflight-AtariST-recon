* FreeMem.asm - amiga.lib's FreeMem stub as AmigaDOS 1.0's amiga.lib has it (loop/build.py): the arguments
* (memoryBlock, byteSize: a1, d0) are loaded before SysBase.  Lattice 3.03's amiga.lib loads SysBase first.
	SECTION	exec_lib,CODE
	XDEF	_FreeMem
	XREF	_SysBase
_FreeMem:
	move.l	a6,-(sp)
	move.l	8(sp),a1
	move.l	12(sp),d0
	move.l	_SysBase,a6
	jsr	-210(a6)
	move.l	(sp)+,a6
	rts
	END
