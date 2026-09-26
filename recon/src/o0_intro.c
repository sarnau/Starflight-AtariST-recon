/*
 * o0_intro.c - the game's opening sequence: credit slides, title animation and the Interstel police warning.
 *
 * Original: O00.OVL code hunk, O0:0x0000..0x075A (1882 bytes, five functions, inline strings after the legal notice).
 *
 *   O0:0000  ovl0_load_trigger        empty; the main program calls it (entry ov0_start) only to pull the overlay in   (Ghidra: ovl0_load_trigger)
 *   O0:0008  credits_slides           four credit slides (TLB "credits", tiles 1..4) with waits;
 *                                     leaves at the first key or click                                  (starport_credits_slides)
 *   O0:016E  title_animation          eight animation frames (tiles 7..14) every 40 ticks for 4500 ticks or until a key
 *                                                                                                       (starport_title_animation)
 *   O0:023C  legal_notice             prints the INTERSTEL POLICE WARNING page and waits              (starport_legal_notice)
 *   O0:071A  intro_screens            load "credits", slides, animation, free, warning; entry ov0_intro   (starport_intro_screens)
 */
#include "sf.h"

BYTE kbchk();
LONG timrd();
VOID play_song(), setshow(), Tdraw(), TPallette(), kbtime(), scrflip(), scrcopy(), idle_tick();
VOID clrscrn(), prntat(), sndstop(), abtwait(), TLoad(), Tfree();

VOID ovl0_load_trigger()
{
}

VOID credits_slides()
{
	if (kbchk())
		return;
	play_song(0);
	setshow(0);
	Tdraw(8000, 8000, 0, 1);
	TPallette(0, 0, -1, 0);
	kbtime(5);
	if (kbchk())
		return;
	Tdraw(8000, 8000, 0, 1);
	Tdraw(11994, 12000, 0, 2);
	scrflip();
	kbtime(50);
	if (kbchk())
		return;
	Tdraw(8000, 8000, 0, 1);
	scrflip();
	kbtime(5);
	if (kbchk())
		return;
	Tdraw(8000, 8000, 0, 1);
	Tdraw(11994, 12000, 0, 3);
	scrflip();
	kbtime(50);
	if (kbchk())
		return;
	Tdraw(8000, 8000, 0, 1);
	scrflip();
	kbtime(5);
	if (kbchk())
		return;
	Tdraw(8000, 8000, 0, 1);
	Tdraw(11994, 12000, 0, 4);
	scrflip();
	kbtime(50);
}

VOID title_animation()
{
	LONG t, end;
	WORD frame;

	setshow(0);
	Tdraw(8000, 8000, 0, 6);
	Tdraw(12000, 11940, 0, 14);
	TPallette(0, 5, -1, 0);
	scrcopy();
	t = timrd();
	end = t + 4500;
	frame = 0;
	setshow(0);
	while (!kbchk() && t < end) {
		Tdraw(12000, 11940, 0, frame + 7);
		frame++;
		if (frame >= 8)
			frame = 0;
		while (t + 40 > timrd())
			idle_tick();
		t = timrd();
		scrflip();
	}
}

VOID legal_notice()
{
	setshow(0);
	clrscrn(0);
	prntat(11950, 11952, -1, "INTERSTEL POLICE WARNING");
	prntat(11958, 11924, -1, "As  provided by the Galactic Treaty of");
	prntat(11962, 11924, -1, "4410,  this  computer software product");
	prntat(11966, 11924, -1, "is  hereby  declared  the Intellectual");
	prntat(11970, 11924, -1, "Property of the Human authors,  Binary");
	prntat(11974, 11924, -1, "Systems.   All  rights  are henceforth");
	prntat(11978, 11924, -1, "reserved in space and time.");
	prntat(11986, 11924, -1, "Provision   for   the   protection  of");
	prntat(11990, 11924, -1, "Intellectual Property is covered under");
	prntat(11994, 11924, -1, "Section  8.9.1A-F  of  the  Intangible");
	prntat(11998, 11924, -1, "Property Act of 4506,  ratified by all");
	prntat(12002, 11924, -1, "beings except the Gazurtoid.");
	prntat(12010, 11924, -1, "Included in  Section  8.9.1A-C  is the");
	prntat(12014, 11924, -1, "provision   for   Interstel  Corporate");
	prntat(12018, 11924, -1, "Police to enforce the law.");
	prntat(12026, 11924, -1, "WARNING:   Any   being   caught   with");
	prntat(12030, 11924, -1, "an   unauthorized   copy   or  version");
	prntat(12034, 11924, -1, "of  this   software  product  will  be");
	prntat(12038, 11924, -1, "punished   by    Interstel   Corporate");
	prntat(12042, 11924, -1, "Police.   Punishment  may  include the");
	prntat(12046, 11924, -1, "destruction of the offending being.");
	scrflip();
	abtwait();
	sndstop();
	kbtime(450);
}

VOID intro_screens()
{
	TLoad(65, "credits", 0);
	credits_slides();
	if (!kbchk())
		title_animation();
	Tfree(0);
	legal_notice();
	abtwait();
}
