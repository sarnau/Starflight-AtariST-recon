/*
 * sndseq.c - one source file of the original (one object: the calls between its parts are short branches,
 * its data one block).  Its parts, in address order: sndidle, sndseq.
 */
#include "sf.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"

#if PART(1)				/* the Amiga links this file in two places (sf.h: PART) */

/*
 * sndidle: the sound driver's init/shutdown, the slot bookkeeping and the idle hook.
 *
 * Original: STARFLT.AGO hunk 0, C:0x12642..0x1273C (250 bytes, seven functions).  Omega's sndidle.c has the same
 * functions from sndterm on (there sndinit sits in prntat.c and grpinit/grpterm follow; Starflight's grpinit/grpterm
 * come after the song sequencer, see tlib.c).  Same MicroMagic ST toolkit.
 *
 *   C:12642  sndinit   hardware init, clear the 5 voice slots, no current song, sound on, no idle hook
 *   C:1267A  sndterm   stop every sound and switch the chip off
 *   C:12688  sndstop   song = -1, clear the 5 slots, mute everything
 *   C:126B6  sndbusy   number of slots in use
 *   C:126EA  sndclik   sound on/off flag; off mutes, on with more than one voice busy turns the key click off
 *   C:12710  idle_tick run the idle hook with the 200 Hz count
 *   C:12722  idletim   call the hook at C3D0 (the song sequencer step) if one is installed
 *
 * Data (defined in the sequencer module): sndslot[5] (struct slot in snd.h; when != 0: busy), cursong (D:C3CC),
 * clickon (D:C3CE), idleptr (D:C3D0).  The "bsr.b" calls inside this module (sndterm->sndstop, sndclik->sndbusy,
 * idle_tick->idletim) show sndterm..idletim are one compilation unit.
 */


VOID sndinit()
{
	register WORD i;

	sndreset();
	for (i = 0; i < NVOICES; i++)
		sndslot[i].when = 0L;
	cursong = SONG_NONE;
	clickon = -1;
	idleptr = NULL;
}

VOID sndterm()
{
	sndstop();
	snd_all_off();
}

VOID sndstop()
{
	register WORD i;

	cursong = SONG_NONE;
	for (i = 0; i < NVOICES; i++)
		sndslot[i].when = 0L;
	snd_mute_all();
}

BYTE sndbusy()
{
	register WORD i;
	register WORD n;

	for (i = n = 0; i < NVOICES; i++)
		if (sndslot[i].when)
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

#endif

#if PART(2)
/*
 * sndseq: the song sequencer: song library loader and the idle-hook step that plays the five voice slots.
 * Starflight specific (Omega's ST toolkit has no song files).
 *
 * Original: STARFLT.AGO hunk 0, C:0x1273C..0x12CC6 (1418 bytes, eight functions, inline strings).
 *
 *   C:1273C  tempo2rate  tempo*105/(2*tim60s): song tempo (bpm * 128) -> note-length units per 200 Hz tick
 *   C:1275E  notelen     length of a note code in note-length units (whole note 0x6900): 0x6900>>(c&7), dotted *3/2 (bit 3),
 *                       tuplet *2/3, *4/5, *6/7 (bits 4-5)
 *   C:127B2  mlibread    fileproc callback: read 10-byte header, offset table, all song data
 *   C:12876  MLoad       MLoad(disk, name): load name.slb, install sndstep as idle hook
 *   C:128C0  play_song   switch to song n (stop the old one) and start it if nothing plays
 *   C:128F4  setup_song  fill the voice slots for song n, first event due at time `when`
 *   C:129FA  start_song  range check ("Song out of range (%d/%d)"), stop, setup
 *   C:12A64  sndstep     sequencer step, called through idletim with the 200 Hz count
 *
 * The song library (STARFLT.SLB): 10-byte header (byte 8 = number of songs), (n+1) word offsets, the song data.  A song is
 * struct song { WORD tempo (bpm * 128); BYTE vol; UBYTE nvoice; WORD voiceoff[NVOICES]; } (14 bytes) followed by the voices'
 * event streams, two bytes per event (note or command, argument): SE_REST, SE_VOICE (the voice mode), SE_VOLUME, SE_END (the
 * end of the voice); bit 6 of the argument = tie.
 * A voice slot (14 bytes): due time (200 Hz count; 0 = free), event pointer, rate (note-length units per tick), frac,
 * volume, state (VS_GAP the one-tick gap before a repeated note, VS_SOUNDING, VS_TIED, VS_SILENT; snd.h).
 * sndstep is guarded by the byte counter sndguard (D:2AD2) against reentrancy.  The slot array and
 * cursong/clickon/idleptr are used by
 * sndseq.c and defined here.
 */
/* D:2AD2 2 bytes */
BYTE sndguard = 2;

/* D:2AD3 1 byte */
BYTE sndseq_pad = 0;

struct song {
	WORD tempo;
	BYTE vol;
	UBYTE nvoice;
	UWORD voiceoff[NVOICES];
};

VOID sndstep();

LONG tempo2rate(tempo)
UWORD tempo;
{
	return (LONG) tempo * 105 / (2 * tim60s());
}

UWORD notelen(code)
WORD code;
{
	register WORD c;
	register UWORD len;
	WORD x;

	c = code;
	len = WHOLE_NOTE;
	len >>= c & SL_HALVINGS;
	if (c & SL_DOTTED) {
		len >>= 1;
		len *= 3;
	}
	if (c & SL_TUPLET) {
		x = (c & SL_TUPLET) >> 3;
		len /= x + 1;
		len *= x;
	}
	return len;
}

BYTE mlibread(fh)
WORD fh;
{
	Fread(fh, &songhdr, sizeof(songhdr));
	Fread(fh, songoff, (songhdr.nsongs + 1) * sizeof(WORD));
	if (!songbuf) {
		if (!(songbuf = alloc(songoff[songhdr.nsongs]))) {
			Error("Insufficient memory in MLoad");
			return 0;
		}
	}
	return songoff[songhdr.nsongs] == Fread(fh, songbuf, songoff[songhdr.nsongs]);
}

VOID MLoad(disk, name)
BYTE disk;
BYTE *name;
{
	BYTE path[PATH_LEN];

	strcpy(path, name);
	addext(path, "slb", -1);
	fileproc(disk, path, FA_READ, mlibread);
	idleptr = (LONG (*)()) sndstep;
}

VOID play_song(n)
WORD n;
{
	if (n != cursong)
		sndstop();
	if (!sndbusy() && n >= 0)
		start_song(n);
	cursong = n;
}

VOID setup_song(n, when)
WORD n;
LONG when;
{
	register struct song *p;
	register UBYTE *q;
	WORD rate, i;

	p = (struct song *) (songbuf + songoff[n]);
	q = (UBYTE *) (songbuf + songoff[n] + sizeof(struct song));
	rate = tempo2rate(p->tempo);
	if (p->nvoice > 1)
		snd_keyclick_off();
	while (!when)
		when = rhz200();
	for (i = 0; i < p->nvoice; i++) {
		sndslot[i].vol = p->vol;
		sndslot[i].state = VS_SILENT;
		sndslot[i].rate = rate;
		sndslot[i].ptr = q + p->voiceoff[i];
		sndslot[i].frac = 0;
		sndslot[i].when = when;
	}
}

VOID start_song(n)
WORD n;
{
	WORD save;

	save = cursong;
	sndstop();
	if (n >= songhdr.nsongs || n < 0)
		Error("Song out of range (%d/%d)", n, songhdr.nsongs);
	else
		setup_song(n, 0L);
	cursong = save;
}

VOID sndstep(now)
LONG now;
{
	register UBYTE *ev;
	register struct slot *s;
	BYTE v, done;

	if (--sndguard <= 0) {
		sndguard++;
		return;
	}
	done = 0;
	for (v = 0, s = sndslot; v < NVOICES; v++, s++) {
		if (s->when && s->when <= now) {
			if (s->state == VS_GAP) {
				if (clickon)
					sndnote(v, 0, -1);
				s->state = VS_SILENT;
				s->when++;
			} else {
				ev = s->ptr;
				while (ev[0] > SE_REST && ev[0] != SE_END) {
					switch (ev[0]) {
					case SE_VOICE:
						if (clickon && s->state < VS_SILENT)
							sndnote(v, 0, -1);
						s->state = VS_SILENT;
						snd_set_voice_mode(v, ev[1]);
						break;
					case SE_VOLUME:
						s->vol = ev[1];
						break;
					}
					s->ptr += 2;
					ev += 2;
				}
				if (ev[0] != SE_END) {
					s->when += notelen(ev[1]) / s->rate;
					s->frac += notelen(ev[1]) % s->rate;
					if (s->frac >= s->rate) {
						s->when++;
						s->frac -= s->rate;
					}
					if (ev[0] == SE_REST) {
						if (clickon && s->state < VS_SILENT)
							sndnote(v, 0, -1);
						s->state = VS_SILENT;
					} else {
						if (s->state != VS_TIED && clickon) {
							if (s->state < VS_SILENT)
								sndnote(v, 0, -1);
							sndnote(v, ev[0], s->vol);
						}
						if (ev[1] & SL_TIE)
							s->state = VS_TIED;
						else if (*s->ptr == s->ptr[2]) {
							s->when--;
							s->state = VS_GAP;
						} else
							s->state = VS_SOUNDING;
					}
					s->ptr += 2;
				} else {
					s->when = 0;
					if (clickon && s->state < VS_SILENT)
						sndnote(v, 0, -1);
					s->state = VS_SILENT;
					done = -1;
				}
			}
		}
	}
	if (done && !sndbusy()) {
		if (cursong >= 0)
			setup_song(cursong, now);
		else
			snd_mute_all();
	}
	sndguard++;
}
#endif
