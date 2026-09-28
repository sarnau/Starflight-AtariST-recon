/*
 * snd.c - the YM2149 sound layer and the 200 Hz clock of the ST toolkit.
 *
 * Original: STARFLT.AGO hunk 0, C:0x174F2..0x178C6 (980 bytes, 20 functions).  One object file: the calls between the
 * functions are `bsr.b` when the target is within reach and `jsr d(pc)` otherwise (Aztec's assembler shortens jsr inside one
 * object), and all of them are shortened consistently, so the functions are one module.  In Omega the same code is spread over
 * kclick.c (setkclk, set_keyclick, snd_set_register), sndmute.c, sndoff.c, sndfrq.c, sndnote.c, timer.c and timrd.c; Starflight
 * has one source file with a different sound layer (a voice-mode table) and no Omega-style sndnote/sndmute.
 *
 *   C:174F2  setkclk        Supexec callback: bit 0 of conterm ($484) = key click flag   (Ghidra: snd_keyclick_apply)
 *   C:1750E  set_keyclick   store the flag, then apply it in supervisor mode             (snd_set_keyclick)
 *   C:17540  snd_set_register  write a YM register (bit 7 of regno = write)              (snd_set_register)
 *   C:17590  sndreset       key click off, enable sound, mute, mixer $f8, clear modes   (snd_hw_init)
 *   C:175CA  snd_all_off    mute, mixer $ff, key click on                                (snd_all_off)
 *   C:175EA  snd_keyclick_off  empty                                                     (snd_keyclick_off)
 *   C:175F2  snd_set_voice_mode  voice mode word 0..3; mode 7 marks the noise voice      (snd_set_voice_mode)
 *   C:1763A  snd_stub1      empty (two dead stubs)                                       (snd_stub_1763a)
 *   C:17642  snd_stub2      empty                                                        (snd_stub_17642)
 *   C:1764A  snd_mute_all   volume registers 8,9,10 = 0                                  (snd_mute_all)
 *   C:17674  sndfrq         program one voice (voice 3 = noise)                          (snd_freq)
 *   C:17738  sndnote        note number -> tone divisor -> sndfrq                        (snd_note)
 *   C:17826  snd_enable     store the enable flag; disabling mutes                       (snd_hw_enable)
 *   C:1783E  snd_is_enabled returns the flag                                             (snd_hw_is_enabled)
 *   C:1784C  shz200         read _hz_200 ($4ba) (supervisor)                             (lib_shz200)
 *   C:17858  rhz200         read the 200 Hz counter, Supexec unless already privileged   (lib_rhz200)
 *   C:17884  timinit        remember the counter                                         (lib_timinit)
 *   C:17892  timterm        empty                                                        (lib_timterm)
 *   C:1789A  timrd          ticks since timinit at 75 Hz: (t*3)>>3                       (lib_timrd)
 *   C:178BA  tim60s         12000                                                        (lib_tim60s)
 *
 * The privileged/unprivileged test is Omega's: vblidle is set inside the VBL handler, and any other supervisor caller has its
 * stack below the program, so the address of a frame byte is compared with the function's own address.
 */
#include "sf.h"
#include "snd.h"
#include "sys.h"

#define CONTERM	(*(BYTE *) 0x484)
#define HZ_200	(*(LONG *) 0x4ba)

/* data moved here from the data-only modules of the relink */
/* D:2B38 2 bytes */
BYTE vblidle = 0;

/* D:2B39 1 bytes */
BYTE snd_pad = 0;

/* D:2B3A 24 bytes */
WORD notefrq[12] = { 478, 451, 426, 402, 379, 358, 338, 319, 301, 284, 268, 253 };

extern WORD notefrq[12];
VOID sndwreg();

extern BYTE snd_on;			/* enable flag */
extern BYTE kclkflg;			/* key click flag */
extern WORD vmode[4];			/* voice modes */
extern WORD noisev;			/* voice assigned to the noise generator, -1 none */
extern LONG ghz200;			/* counter at timinit */

VOID setkclk()
{
	if (kclkflg)
		CONTERM |= 1;
	else
		CONTERM &= ~1;
}

VOID set_keyclick(flag)
BYTE flag;
{
	kclkflg = flag;
	if (vblidle || (ULONG) &flag < (ULONG) set_keyclick)
		setkclk();
	else
		xbios(0x26, setkclk);
}

VOID snd_set_register(data, regno)
BYTE data;
BYTE regno;
{
	if (vblidle || (ULONG) &data < (ULONG) snd_set_register)
		sndwreg(regno & 15, data);
	else
		xbios(0x1c, data, regno);
}

VOID sndreset()
{
	set_keyclick(0);
	snd_on = -1;
	snd_mute_all();
	snd_set_register(0xf8, 0x87);
	vmode[3] = VOICE_NORMAL;
	vmode[2] = VOICE_NORMAL;
	vmode[1] = VOICE_NORMAL;
	vmode[0] = VOICE_NORMAL;
	noisev = -1;
}

VOID snd_all_off()
{
	snd_mute_all();
	snd_set_register(0xff, 0x87);
	set_keyclick(-1);
}

VOID snd_keyclick_off()
{
}

VOID snd_set_voice_mode(voice, mode)
WORD voice, mode;
{
	if (voice >= 0 && voice <= 3)
		vmode[voice] = mode;
	if (mode == VOICE_NOISE)
		noisev = voice;
	else if (voice == noisev)
		noisev = -1;
}

VOID snd_stub1()
{
}

VOID snd_stub2()
{
}

VOID snd_mute_all()
{
	snd_set_register(0, 0x88);
	snd_set_register(0, 0x89);
	snd_set_register(0, 0x8a);
}

VOID sndfrq(chan, freq, vol)
BYTE chan;
UWORD freq;
BYTE vol;
{
	if (!snd_on)
		return;
	chan &= 3;
	if (!freq)
		vol = 0;
	else
		vol = ((vol >> 4) & 7) + 6;
	if (chan == 3) {
		snd_set_register(0xf1, 0x87);
		snd_set_register(freq, 0x86);
		snd_set_register(vol, 0x88);
	} else {
		snd_set_register(0xf8, 0x87);
		snd_set_register(freq, 0x80 + chan * 2);
		snd_set_register(freq >> 8, 0x81 + chan * 2);
		snd_set_register(vol, 0x88 + chan);
	}
}

VOID sndnote(chan, note, vol)
WORD chan, note, vol;
{
	WORD freq;

	if (vol < 0) {
		vol = 0;
		freq = 0;
	} else {
		freq = notefrq[note % 12];
		note = note / 12 - 5;
		if (note < 0)
			freq <<= max(-note, -3);
		else if (note)
			freq = (UWORD) freq >> note;
	}
	if (vmode[chan] == VOICE_NOISE)
		return;
	if (vmode[chan] == VOICE_LOUD)
		vol = min(127, vol + vol);
	if (chan == 3) {
		if (noisev >= 0 && noisev < 3)
			chan = noisev;
		else
			return;
	}
	sndfrq(chan, freq, vol);
}

VOID snd_enable(flag)
BYTE flag;
{
	snd_on = flag;
	if (!flag)
		snd_mute_all();
}

BYTE snd_is_enabled()
{
	return (snd_on);
}

LONG shz200()
{
	return (HZ_200);
}

LONG rhz200()
{
	BYTE stk[2];

	if (vblidle || (ULONG) &stk[1] < (ULONG) rhz200)
		return (shz200());
	else
		return (xbios(0x26, shz200));
}

VOID timinit()
{
	ghz200 = rhz200();
}

VOID timterm()
{
}

LONG timrd()
{
	LONG t;

	t = rhz200() - ghz200;
	return (t + t + t >> 3);
}

WORD tim60s()
{
	return (12000);
}
