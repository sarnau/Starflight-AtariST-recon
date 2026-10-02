/*
 * am_snd.c - the Amiga's sound: the four audio channels, programmed directly (the Amiga build only).
 *
 * Original: the Amiga starflt.ago, hunk 0, C:0x016E8..0x01E36 (after ovlload.c's ovl_load and the overlay manager).  The
 * ST's snd.c (the YM2149 layer) in the Amiga's terms, with the same interface: audio.device only allocates the channels
 * (and is kept open); a tone is a short waveform in chip memory looped by the channel's DMA, chosen by the period range
 * (a triangle of 18 samples, saw ramps of 54 and 108), the noise voice 512 random bytes.  The ST's YM tone divisors are
 * the Amiga's periods here (notefrq).
 *
 *   C:016E8  audalloc         one audio request per channel, from the allocating one
 *   C:01826  sndreset         allocate the channels, the waveforms and the noise, silence, DMA on; sound on
 *   C:019CA  snd_all_off      silence, free it all, close audio.device
 *   C:01A6E  snd_keyclick_off empty
 *   C:01A76  snd_mute_all     every channel's volume 0, their DMA off
 *   C:01AA8  snd_enable       the sound flag; off mutes
 *   C:01ABA  snd_is_enabled   the flag
 *   C:01AC8  snd_set_voice_mode  a channel's mode (VOICE_NOISE: the noise waveform)
 *   C:01AEC  sndfrq           a channel at a period and volume (0: silent)
 *   C:01CB6  sndnote          a note number to its period, octave by shifting (two octaves at most), then sndfrq
 *   C:01D94  audplay          a channel's request with data, length, period, volume and cycles, BeginIO   (no caller)
 *   C:01DD8  Bell             a short beep on channel 0 (8 ticks)
 *   C:01E14  stuba            the copy-protection disk check: 0 (passes)
 *   C:01E1E  snd_stub1        empty (where the ST's sndreset turns the key click off)
 *   C:01E26  snd_stub2        empty (where the ST's snd_all_off turns it on again)
 *   C:01E2E  snd_stub3        empty
 */
#include <exec/types.h>
#include <exec/memory.h>
#include <devices/audio.h>
#include <hardware/custom.h>
#include <hardware/dmabits.h>
#include "sf.h"
#include "sys.h"
#include "snd.h"
#include "amiga.h"

#define WAVE0_BYTES	18
#define WAVE1_BYTES	54
#define WAVE2_BYTES	108
#define NOISE_BYTES	512

/* D:0D06 the period of each note of the octave from which sndnote shifts */
WORD notefrq[12] = { 760, 717, 677, 639, 603, 569, 537, 507, 479, 452, 427, 403 };
/* D:0D1E the channels audio.device is to allocate: all four (one byte is passed; the array has two) */
UBYTE chanmap[2] = { 0x0f };
/* D:0D20.. the waveforms, copied into chip memory by sndreset */
BYTE wave0d[WAVE0_BYTES] = { 7, 22, 37, 52, 67, 82, 97, 112, 127, -127, -112, -97, -82, -67, -52, -37, -22, -7 };
BYTE wave1d[WAVE1_BYTES] = {
	-127, -122, -117, -113, -108, -103, -98, -93, -89, -84, -79, -74, -69, -65, -60, -55, -50, -46, -41, -36, -31, -26,
	-22, -17, -12, -7, -2, 2, 7, 12, 17, 22, 26, 31, 36, 41, 46, 50, 55, 60, 65, 69, 74, 79, 84, 89, 93, 98, 103, 108,
	113, 117, 122, 127 };
BYTE wave2d[WAVE2_BYTES] = {
	-127, -125, -122, -120, -118, -115, -113, -110, -108, -106, -103, -101, -99, -96, -94, -91, -89, -87, -84, -82, -80,
	-77, -75, -72, -70, -68, -65, -63, -61, -58, -56, -53, -51, -49, -46, -44, -42, -39, -37, -34, -32, -30, -27, -25,
	-23, -20, -18, -15, -13, -11, -8, -6, -4, -1, 1, 4, 6, 8, 11, 13, 15, 18, 20, 23, 25, 27, 30, 32, 34, 37, 39, 42, 44,
	46, 49, 51, 53, 56, 58, 61, 63, 65, 68, 70, 72, 75, 77, 80, 82, 84, 87, 89, 91, 94, 96, 99, 101, 103, 106, 108, 110,
	113, 115, 118, 120, 122, 125, 127 };


VOID audalloc()
{
	WORD i;

	for (i = 0; i <= 3; i++) {
		audio[i].req = (struct IOAudio *) AllocMem((LONG) sizeof(struct IOAudio), MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
		audio[i].req->ioa_Request.io_Message.mn_ReplyPort = sndreq->ioa_Request.io_Message.mn_ReplyPort;
		audio[i].req->ioa_Request.io_Device = sndreq->ioa_Request.io_Device;
		audio[i].req->ioa_Request.io_Unit = (struct Unit *) (LONG) (1 << i);
		audio[i].req->ioa_Request.io_Command = CMD_WRITE;
		audio[i].req->ioa_Request.io_Flags = ADIOF_PERVOL;
		audio[i].req->ioa_AllocKey = sndreq->ioa_AllocKey;
		audio[i].req->ioa_Data = (UBYTE *) wave0;
		audio[i].req->ioa_Length = 2;
		audio[i].req->ioa_Period = 200;
		audio[i].req->ioa_Volume = 0;
		audio[i].req->ioa_Cycles = 0;
	}
}

VOID sndreset()
{
	WORD i;

	snd_stub1();
	sndreq = (struct IOAudio *) AllocMem((LONG) sizeof(struct IOAudio), MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	sndreq->ioa_Request.io_Message.mn_Node.ln_Pri = 127;
	sndreq->ioa_Request.io_Message.mn_ReplyPort = CreatePort(0L, 0L);
	sndreq->ioa_Request.io_Command = ADCMD_ALLOCATE;
	sndreq->ioa_Request.io_Flags = ADIOF_NOWAIT;
	sndreq->ioa_Data = chanmap;
	sndreq->ioa_Length = 1;
	OpenDevice(AUDIONAME, 0L, sndreq, 0L);
	wave0 = (BYTE *) AllocMem((LONG) WAVE0_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	movmem(wave0d, wave0, WAVE0_BYTES);
	wave1 = (BYTE *) AllocMem((LONG) WAVE1_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	movmem(wave1d, wave1, WAVE1_BYTES);
	wave2 = (BYTE *) AllocMem((LONG) WAVE2_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	movmem(wave2d, wave2, WAVE2_BYTES);
	noise = (BYTE *) AllocMem((LONG) NOISE_BYTES, MEMF_PUBLIC | MEMF_CHIP | MEMF_CLEAR);
	for (i = 0; i < NOISE_BYTES; i++)
		noise[i] = rand(256);
	for (i = 0; i < 4; i++) {
		custom.aud[i].ac_vol = 0;
		custom.aud[i].ac_len = WAVE0_BYTES / 2;
		custom.aud[i].ac_ptr = (UWORD *) wave0;
		custom.aud[i].ac_per = 250;
		vmode[i] = VOICE_NORMAL;
	}
	custom.dmacon = DMAF_SETCLR | DMAF_AUDIO;
	audalloc();
	snd_on = (BYTE) -1;
}

VOID snd_all_off()
{
	WORD i;

	snd_mute_all();
	for (i = 0; i <= 3; i++)
		if (audio[i].req)
			FreeMem(audio[i].req, (LONG) sizeof(struct IOAudio));
	CloseDevice(sndreq);
	FreeMem(wave0, (LONG) WAVE0_BYTES);
	FreeMem(wave1, (LONG) WAVE1_BYTES);
	FreeMem(wave2, (LONG) WAVE2_BYTES);
	FreeMem(noise, (LONG) NOISE_BYTES);
	DeletePort(sndreq->ioa_Request.io_Message.mn_ReplyPort);
	FreeMem(sndreq, (LONG) sizeof(struct IOAudio));
	snd_stub2();
	snd_on = 0;
}

VOID snd_keyclick_off()
{
}

VOID snd_mute_all()
{
	WORD i;

	for (i = 0; i < 4; i++)
		custom.aud[i].ac_vol = 0;
	custom.dmacon = DMAF_AUDIO;
}

VOID snd_enable(flag)
BYTE flag;
{
	if (!(snd_on = flag))
		snd_mute_all();
}

BYTE snd_is_enabled()
{
	return (snd_on);
}

VOID snd_set_voice_mode(voice, mode)
WORD voice, mode;
{
	if (voice >= 0 && voice <= 3)
		vmode[voice] = mode;
}

VOID sndfrq(chan, freq, vol)
BYTE chan;
UWORD freq;
BYTE vol;
{
	if (snd_on && chan >= 0 && chan <= 3) {
		if (!freq || !vol)
			custom.aud[chan].ac_vol = 0;
		else {
			if (vmode[chan] == VOICE_NOISE) {
				custom.aud[chan].ac_ptr = (UWORD *) noise;
				custom.aud[chan].ac_len = NOISE_BYTES / 2;
				custom.aud[chan].ac_per = freq;
			} else if (freq < 375) {
				custom.aud[chan].ac_ptr = (UWORD *) wave0;
				custom.aud[chan].ac_len = WAVE0_BYTES / 2;
				custom.aud[chan].ac_per = freq;
			} else if (freq < 750) {
				custom.aud[chan].ac_ptr = (UWORD *) wave1;
				custom.aud[chan].ac_len = WAVE1_BYTES / 2;
				custom.aud[chan].ac_per = (freq + 1) / 3;
			} else {
				custom.aud[chan].ac_ptr = (UWORD *) wave2;
				custom.aud[chan].ac_len = WAVE2_BYTES / 2;
				custom.aud[chan].ac_per = (freq + 3) / 6;
			}
			custom.aud[chan].ac_vol = (vol >> 3) + 3;
			custom.dmacon = 1 << chan | DMAF_SETCLR;
		}
	}
}

VOID sndnote(chan, note, vol)
WORD chan, note, vol;
{
	WORD freq;

	if (vol < 0) {
		vol = 0;
		freq = 0;
	} else if (vmode[chan] == VOICE_NOISE) {
		freq = 760;
		vol = 0;
	} else {
		if (vmode[chan] == VOICE_LOUD)
			vol = min(127, vol + vol);
		freq = notefrq[note % 12];
		note = note / 12 - 5;
		if (note < 0)
			freq <<= min(2, -note);
		else if (note)
			freq = (UWORD) freq >> min(2, note);
	}
	sndfrq(chan, freq, vol);
}

VOID audplay(req, data, len, period, volume, cycles)
struct IOAudio *req;
UBYTE *data;
ULONG len;
UWORD period;
UWORD volume;
UWORD cycles;
{
	req->ioa_Data = data;
	req->ioa_Length = len;
	req->ioa_Period = period;
	req->ioa_Volume = volume;
	req->ioa_Cycles = cycles;
	BeginIO(req);
}

VOID Bell()
{
	LONG t;

	snd_mute_all();
	sndfrq(0, 760, 127);
	t = timrd();
	while (timrd() < t + 8)
		mouupd();
	snd_mute_all();
}

WORD stuba()
{
	return (0);
}

VOID snd_stub1()
{
}

VOID snd_stub2()
{
}

VOID snd_stub3()
{
}
