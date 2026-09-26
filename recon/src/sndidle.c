/*
 * sndidle.c - the sound driver's init/shutdown, the slot bookkeeping and the idle hook.
 *
 * Original: STARFLT.AGO hunk 0, C:0x12642..0x1273C (250 bytes, seven functions).  Omega's sndidle.c has the same
 * functions from sndterm on (there sndinit sits in prntat.c and grpinit/grpterm follow; Starflight's grpinit/grpterm
 * come after the song sequencer, see grpmem.c).  Same MicroMagic ST toolkit.
 *
 *   C:12642  sndinit   hardware init, clear the 5 voice slots, no current song, sound on, no idle hook   (Ghidra: snd_init)
 *   C:1267A  sndterm   stop every sound and switch the chip off                          (snd_term)
 *   C:12688  sndstop   song = -1, clear the 5 slots, mute everything                     (snd_stop)
 *   C:126B6  sndbusy   number of slots in use                                            (snd_busy)
 *   C:126EA  sndclik   sound on/off flag; off mutes, on with more than one voice busy turns the key click off  (snd_set_enable)
 *   C:12710  idle_tick run the idle hook with the 200 Hz count                           (lib_idle_tick)
 *   C:12722  idletim   call the hook at C3D0 (the song sequencer step) if one is installed (lib_idletim)
 *
 * Data (defined in the sequencer module): sndslot[5] (14 bytes each, first long = event pointer / busy), cursong (D:C3CC),
 * clickon (D:C3CE), idleptr (D:C3D0).  The "bsr.b" calls inside this module (sndterm->sndstop, sndclik->sndbusy,
 * idle_tick->idletim) show sndterm..idletim are one compilation unit.
 */
#include "sf.h"

struct slot { LONG size; WORD w[5]; };
extern struct slot sndslot[];
extern WORD cursong;
extern BYTE clickon;
extern LONG (*idleptr)();

VOID sndstop(), idletim();
VOID snd_hw_init(), snd_all_off(), snd_mute_all(), snd_keyclick_off();
LONG rhz200();

VOID sndinit()
{
	register WORD i;

	snd_hw_init();
	for (i = 0; i < 5; i++)
		sndslot[i].size = 0L;
	cursong = -1;
	clickon = -1;
	idleptr = 0L;
}

VOID sndterm()
{
	sndstop();
	snd_all_off();
}

VOID sndstop()
{
	register WORD i;

	cursong = -1;
	for (i = 0; i < 5; i++)
		sndslot[i].size = 0L;
	snd_mute_all();
}

BYTE sndbusy()
{
	register WORD i;
	register WORD n;

	for (i = n = 0; i < 5; i++)
		if (sndslot[i].size)
			n++;
	return n;
}

VOID sndclik(flag)
BYTE flag;
{
	clickon = flag;
	if (!flag)
		snd_mute_all();
	else if (sndbusy() > 1)
		snd_keyclick_off();
}

VOID idle_tick()
{
	idletim(rhz200());
}

VOID idletim(now)
LONG now;
{
	if (idleptr)
		(*idleptr)(now);
}
