/*
 * am_joy.c - the Amiga's joystick on gameport.device unit 1 (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x1359C..0x1386A.  What the ST's scrsave.c keeps as empty stubs (stubb,
 * stubc, stubcl): on the Amiga they read the joystick.  Only stubc is called (msinput.c's joychk), and it answers 0 until
 * joyinit has opened the port, which nothing calls: the game has no joystick.
 *
 *   C:1359C  joyread   start the next event read
 *   C:135D0  joypoll   take the events read: the fire button, the stick's direction (joydirs)
 *   C:13630  joyclose  no controller, close the port
 *   C:13698  joyinit   open the port as an absolute joystick, then wait for fire (-1) or a key (0, the port closed again)
 *   C:137CA  stubc     the fire button
 *   C:137F8  stubcl    the stick as two offsets (joydx, joydy), and the fire button
 *   C:1384E  stubb     the stick's direction
 */
#include <exec/types.h>
#include <devices/gameport.h>
#include <devices/inputevent.h>
#include "sf.h"
#include "gfx.h"
#include "txt.h"
#include "amiga.h"

/* D:186E.. */
BYTE joyopen = 0;
BYTE joyopen_pad = 0;		/* D:186F never referenced */
/* the stick (x, y each -1, 0, 1) as a direction: 0 centre, 1 .. 8 from north-east on the right-hand side */
BYTE joydirs[9] = { 7, 8, 1, 6, 0, 2, 5, 4, 3 };
BYTE joydx[9] = { 0, -2, 0, 2, 2, 2, 0, -2, -2 };	/* by direction */
BYTE joydy[9] = { 0, 2, 2, 2, 0, -2, -2, -2, 0 };
BYTE joydy_pad = 0;		/* D:188B never referenced */


VOID joyread()
{
	joyreq->io_Command = GPD_READEVENT;
	joyreq->io_Data = (APTR) &joyev;
	joyreq->io_Length = sizeof(struct InputEvent);
	SendIO(joyreq);
}

VOID joypoll()
{
	while ((WORD) GetMsg(joyreq->io_Message.mn_ReplyPort)) {	/* tested as an int: the file did not declare it */
		if (joyev.ie_Code == IECODE_LBUTTON) {
			joyhit = -1;
			joyfire = -1;
		} else if (joyev.ie_Code == (IECODE_LBUTTON | IECODE_UP_PREFIX))
			joyfire = 0;
		joydir = joydirs[(joyev.ie_Y + 1) * 3L + (joyev.ie_X + 1)];
		joyread();
	}
}

VOID joyclose()
{
	BYTE type;

	if (joyopen) {
		AbortIO(joyreq);
		joyreq->io_Command = GPD_SETCTYPE;
		joyreq->io_Length = 1;
		type = GPCT_NOCONTROLLER;
		joyreq->io_Data = (APTR) &type;
		DoIO(joyreq);
		CloseDevice(joyreq);
		DeletePort(joyreq->io_Message.mn_ReplyPort);
		DeleteStdIO(joyreq);
		joyopen = 0;
	}
}

WORD joyinit()
{
	struct MsgPort *port;
	struct GamePortTrigger trig;
	BYTE type;

	if (!joyopen) {
		joydir = joyfire = joyhit = 0;
		if (!(port = CreatePort(0L, 0L)))
			return (0);
		if (!(joyreq = CreateStdIO(port))) {
			DeletePort(port);
			return (0);
		}
		if ((WORD) OpenDevice("gameport.device", 1L, joyreq, 0L)) {
			DeletePort(joyreq->io_Message.mn_ReplyPort);
			DeleteStdIO(joyreq);
			return (0);
		}
		joyreq->io_Command = GPD_SETCTYPE;
		joyreq->io_Length = 1;
		type = GPCT_ABSJOYSTICK;
		joyreq->io_Data = (APTR) &type;
		DoIO(joyreq);
		joyreq->io_Command = GPD_SETTRIGGER;
		joyreq->io_Length = sizeof(struct GamePortTrigger);
		joyreq->io_Data = (APTR) &trig;
		trig.gpt_Keys = GPTF_UPKEYS | GPTF_DOWNKEYS;
		trig.gpt_Timeout = 600;
		trig.gpt_XDelta = 1;
		trig.gpt_YDelta = 1;
		DoIO(joyreq);
		joyread();
		joyopen = -1;
	}
	while (!kbd_stat())
		if (stubc())
			return (-1);
	keyget();
	joyclose();
	return (0);
}

BYTE stubc()
{
	if (joyopen) {
		joypoll();
		joyhit = 0;
		return (joyfire || joyhit);
	}
	return (0);
}

WORD stubcl(p, q)
WORD *p;
WORD *q;
{
	if (joyopen) {
		joypoll();
		*p = joydx[joydir];
		*q = joydy[joydir];
		return (stubc());
	}
	*p = *q = 0;
	return (0);
}

WORD stubb()
{
	if (joyopen) {
		joypoll();
		return (joydir);
	}
	return (0);
}
