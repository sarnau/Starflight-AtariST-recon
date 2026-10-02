/*
 * am_timer.c - the Amiga's clocks: timer.device's system time (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x12AFC..0x12C42.  The ST's 200 Hz timer of snd.c in the Amiga's terms: the
 * clocks are the system time since timinit, read on every call (TR_GETSYSTIME); timinit also starts the music task.
 *
 *   C:12AFC  timinit   open timer.device, note the start's seconds, start the music task
 *   C:12B7A  timrd     the game's 72 Hz ticks since timinit (snd.h: TICKS_SECOND)
 *   C:12BB8  timterm   stop the music task, close timer.device
 *   C:12BE8  rhz200    200 Hz ticks since timinit
 *   C:12C2A  tim60s    one minute in 200 Hz ticks (the ST's)
 *   C:12C36  Random    the start's seconds (the ST's is XBIOS Random)
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <devices/timer.h>
#include "sf.h"
#include "sys.h"
#include "snd.h"
#include "amiga.h"

#define MICRO_TICK	13888		/* microseconds per 72 Hz tick */


VOID timinit()
{
	timreq = (struct timerequest *) AllocMem((LONG) sizeof(struct timerequest), MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	timreq->tr_node.io_Message.mn_Node.ln_Type = NT_MESSAGE;
	timreq->tr_node.io_Message.mn_Node.ln_Pri = 0;
	timreq->tr_node.io_Message.mn_ReplyPort = CreatePort(0L, 0L);
	OpenDevice(TIMERNAME, (LONG) UNIT_MICROHZ, timreq, 0L);
	timreq->tr_node.io_Command = TR_GETSYSTIME;
	DoIO(timreq);
	timbase = timreq->tr_time.tv_secs;
	musstart();
}

LONG timrd()
{
	DoIO(timreq);
	return ((timreq->tr_time.tv_secs - timbase) * TICKS_SECOND + timreq->tr_time.tv_micro / MICRO_TICK);
}

VOID timterm()
{
	musstop();
	CloseDevice(timreq);
	DeletePort(timreq->tr_node.io_Message.mn_ReplyPort);
	FreeMem(timreq, (LONG) sizeof(struct timerequest));
}

LONG rhz200()
{
	DoIO(timreq);
	return ((timreq->tr_time.tv_secs - timbase) * 200 + timreq->tr_time.tv_micro / 5000);
}

WORD tim60s()
{
	return (12000);
}

LONG Random()
{
	return (timbase);
}
