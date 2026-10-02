/*
 * am_music.c - the Amiga's music: the song sequencer as a task of its own (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x133BA..0x1359C.  On the ST the sequencer step (idletim, sndseq.c) runs from
 * the VBL; here a task ("Music.task", priority 1) wakes every 10 ms on its own timer.device request and calls it with the
 * 200 Hz clock.  timinit starts it, timterm stops it (am_timer.c).
 *
 *   C:133BA  musictask  the task: open a timer, then sleep 10 ms and step the sequencer while musrun; then close, lower
 *                       its priority and wait to be removed
 *   C:134CA  musstart   the task's structure and its 768-byte stack, AddTask
 *   C:13564  musstop    tell the task to stop, wait until it has, RemTask, free its memory
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <exec/tasks.h>
#include <devices/timer.h>
#include "sf.h"
#include "sys.h"
#include "snd.h"
#include "amiga.h"

#define STACK_BYTES	768


VOID musictask()
{
	int_start();
	mustreq = (struct timerequest *) AllocMem((LONG) sizeof(struct timerequest), MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	mustreq->tr_node.io_Message.mn_Node.ln_Type = NT_MESSAGE;
	mustreq->tr_node.io_Message.mn_Node.ln_Pri = 0;
	mustreq->tr_node.io_Message.mn_ReplyPort = CreatePort(0L, 0L);
	OpenDevice(TIMERNAME, (LONG) UNIT_MICROHZ, mustreq, 0L);
	while (musrun) {
		mustreq->tr_node.io_Command = TR_ADDREQUEST;
		mustreq->tr_time.tv_secs = 0;
		mustreq->tr_time.tv_micro = 10000;
		DoIO(mustreq);
		mustreq->tr_node.io_Command = TR_GETSYSTIME;
		DoIO(mustreq);
		idletim((mustreq->tr_time.tv_secs - timbase) * 200 + mustreq->tr_time.tv_micro / 5000);
	}
	CloseDevice(mustreq);
	DeletePort(mustreq->tr_node.io_Message.mn_ReplyPort);
	FreeMem(mustreq, (LONG) sizeof(struct timerequest));
	musalive = 0;
	SetTaskPri(mustask, -1L);
	for (;;)
		;
}

VOID musstart()
{
	musstack = (UBYTE *) AllocMem((LONG) STACK_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	mustask = (struct Task *) AllocMem((LONG) sizeof(struct Task), MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	mustask->tc_SPLower = (APTR) musstack;
	mustask->tc_SPReg = mustask->tc_SPUpper = (APTR) (musstack + STACK_BYTES);
	mustask->tc_Node.ln_Type = NT_TASK;
	mustask->tc_Node.ln_Pri = 1;
	mustask->tc_Node.ln_Name = "Music.task";
	musalive = (BYTE) -1;
	musrun = (BYTE) -1;
	AddTask(mustask, musictask, 0L);
}

VOID musstop()
{
	musrun = 0;
	while (musalive)
		;
	RemTask(mustask);
	FreeMem(musstack, (LONG) STACK_BYTES);
	FreeMem(mustask, (LONG) sizeof(struct Task));
}
