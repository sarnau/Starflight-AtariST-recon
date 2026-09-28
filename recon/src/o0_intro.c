/*
 * o0_intro.c - the game's opening sequence: credit slides, title animation and the Interstel police warning.
 *
 * Original: O00.OVL code hunk, O0:0x0000..0x075A (1882 bytes, five functions, inline strings after the legal notice).
 *
 *   O0:0000  ovl0_load_trigger        empty; the main program calls it (entry ov0_start) only to pull the overlay in   (Ghidra: ovl0_load_trigger)
 *   O0:0008  credits_slides           three credit slides (TLB "credits", tiles 2..4) over the starfield (tile 1) with waits;
 *                                     leaves at the first key or click                                  (starport_credits_slides)
 *   O0:016E  title_animation          eight animation frames (tiles 7..14) every 40 ticks for 4500 ticks or until a key
 *                                                                                                       (starport_title_animation)
 *   O0:023C  legal_notice             prints the INTERSTEL POLICE WARNING page and waits              (starport_legal_notice)
 *   O0:071A  intro_screens            load "credits", slides, animation, free, warning; entry ov0_intro   (starport_intro_screens)
 */
#include "sf.h"
#include "gfx.h"
#include "snd.h"
#include "sys.h"
#include "txt.h"
#include "coords.h"
#include "colours.h"
#include "tiles.h"

VOID play_song();

VOID ovl0_load_trigger()
{
}

VOID credits_slides()
{
	if (kbchk())
		return;
	play_song(SONG_TITLE);
	setshow(0);
	Tdraw(AT(0), AT(0), TG_ALWAYS, CRED_STARS);
	TPallette(TG_ALWAYS, CRED_PALETTE, -1, 0);
	kbtime(5);
	if (kbchk())
		return;
	Tdraw(AT(0), AT(0), TG_ALWAYS, CRED_STARS);
	Tdraw(AT_MID(-6), AT_MID(0), TG_ALWAYS, CRED_EA);
	scrflip();
	kbtime(50);
	if (kbchk())
		return;
	Tdraw(AT(0), AT(0), TG_ALWAYS, CRED_STARS);
	scrflip();
	kbtime(5);
	if (kbchk())
		return;
	Tdraw(AT(0), AT(0), TG_ALWAYS, CRED_STARS);
	Tdraw(AT_MID(-6), AT_MID(0), TG_ALWAYS, CRED_MICROMAGIC);
	scrflip();
	kbtime(50);
	if (kbchk())
		return;
	Tdraw(AT(0), AT(0), TG_ALWAYS, CRED_STARS);
	scrflip();
	kbtime(5);
	if (kbchk())
		return;
	Tdraw(AT(0), AT(0), TG_ALWAYS, CRED_STARS);
	Tdraw(AT_MID(-6), AT_MID(0), TG_ALWAYS, CRED_BINARY);
	scrflip();
	kbtime(50);
}

VOID title_animation()
{
	LONG t, end;
	WORD frame;

	setshow(0);
	Tdraw(AT(0), AT(0), TG_ALWAYS, CRED_TITLE);
	Tdraw(AT_MID(0), AT_MID(-60), TG_ALWAYS, CRED_PLANET + 7);
	TPallette(TG_ALWAYS, CRED_TITLE_PALETTE, -1, 0);
	scrcopy();
	t = timrd();
	end = t + 4500;
	frame = 0;
	setshow(0);
	while (!kbchk() && t < end) {
		Tdraw(AT_MID(0), AT_MID(-60), TG_ALWAYS, frame + CRED_PLANET);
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
	prntat(AT_MID(-50), AT_MID(-48), TX_NORMAL, "INTERSTEL POLICE WARNING");
	prntat(AT_MID(-42), AT_MID(-76), TX_NORMAL, "As  provided by the Galactic Treaty of");
	prntat(AT_MID(-38), AT_MID(-76), TX_NORMAL, "4410,  this  computer software product");
	prntat(AT_MID(-34), AT_MID(-76), TX_NORMAL, "is  hereby  declared  the Intellectual");
	prntat(AT_MID(-30), AT_MID(-76), TX_NORMAL, "Property of the Human authors,  Binary");
	prntat(AT_MID(-26), AT_MID(-76), TX_NORMAL, "Systems.   All  rights  are henceforth");
	prntat(AT_MID(-22), AT_MID(-76), TX_NORMAL, "reserved in space and time.");
	prntat(AT_MID(-14), AT_MID(-76), TX_NORMAL, "Provision   for   the   protection  of");
	prntat(AT_MID(-10), AT_MID(-76), TX_NORMAL, "Intellectual Property is covered under");
	prntat(AT_MID(-6), AT_MID(-76), TX_NORMAL, "Section  8.9.1A-F  of  the  Intangible");
	prntat(AT_MID(-2), AT_MID(-76), TX_NORMAL, "Property Act of 4506,  ratified by all");
	prntat(AT_MID(2), AT_MID(-76), TX_NORMAL, "beings except the Gazurtoid.");
	prntat(AT_MID(10), AT_MID(-76), TX_NORMAL, "Included in  Section  8.9.1A-C  is the");
	prntat(AT_MID(14), AT_MID(-76), TX_NORMAL, "provision   for   Interstel  Corporate");
	prntat(AT_MID(18), AT_MID(-76), TX_NORMAL, "Police to enforce the law.");
	prntat(AT_MID(26), AT_MID(-76), TX_NORMAL, "WARNING:   Any   being   caught   with");
	prntat(AT_MID(30), AT_MID(-76), TX_NORMAL, "an   unauthorized   copy   or  version");
	prntat(AT_MID(34), AT_MID(-76), TX_NORMAL, "of  this   software  product  will  be");
	prntat(AT_MID(38), AT_MID(-76), TX_NORMAL, "punished   by    Interstel   Corporate");
	prntat(AT_MID(42), AT_MID(-76), TX_NORMAL, "Police.   Punishment  may  include the");
	prntat(AT_MID(46), AT_MID(-76), TX_NORMAL, "destruction of the offending being.");
	scrflip();
	abtwait();
	sndstop();
	kbtime(450);
}

VOID intro_screens()
{
	TLoad('A', "credits", TG_ALWAYS);
	credits_slides();
	if (!kbchk())
		title_animation();
	Tfree(TG_ALWAYS);
	legal_notice();
	abtwait();
}
