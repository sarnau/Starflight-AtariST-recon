# Copy protection and hidden features

Starflight (Binary Systems / Electronic Arts, ©1986). The Atari ST version was built by MicroMagic between December 1989 and
February 1990 and released in 1990. This page covers every protection or anti-tamper mechanism in it, plus a few oddities and
hidden features. In short:

* **No disk protection.** The loader and the game only open ordinary files. Omega's copy-protection hook is still called, but it is empty.
* **One in-game check:** the *Interstel Security Access Code Wheel*, asked at every launch from the Starport.
* **The penalty comes later.** A wrong code does not stop the launch. It sets a saved flag that wakes up the Interstel Police.
  They hunt the ship and ask for a code again. If that answer is wrong too, they disable the engines and demand surrender;
  accepting ends the game.

Sources: the reconstructed code in [recon/src](../recon/src), which relinks byte for byte to the shipped files (see
[RELINK.md](../recon/RELINK.md)). Addresses are given as `C:` (resident code of STARFLT.AGO), `O1:` (O01.OVL) and `D:` (the data hunk).
The older notes [50-disk-and-protection.md](../analysis/50-disk-and-protection.md) predate the reconstruction. Where
they disagree with the code, the code is followed (see [the last section](#corrections-to-the-older-notes)).
Related pages: [architecture.md](architecture.md), [data-files.md](data-files.md), [starport.md](starport.md),
[space-flight.md](space-flight.md), [bugs.md](bugs.md).

## 1. The code wheel check at launch

### Where it runs

You leave the Starport by walking onto the Docking Bay, which brings you to the Bridge, docked. There you choose Captain → Launch
and answer "Confirm Launch?". `bridge_cmd_launch` (C:08BF2, [bridge.c](../recon/src/bridge.c)) then calls `dock_launch`
(O1:E87C, [o1_dock.c](../recon/src/o1_dock.c)):

```c
VOID dock_launch(check)
WORD check;
{
	TLoad('B', "launch", TG_LAUNCH);
	if (check) {
		prelaunch();            /* "Pre-Launch procedures complete." "Standing by to initiate launch." */
		dlghit();
		if (!seccheck()) {
			dlghit();
			police_alert = -1;
		} else
			police_alert = 0;
	}
	launchdoors();                  /* the doors open and the countdown runs whatever the answer was */
	warpfx();
	...
```

The launch always goes ahead. A wrong answer prints nothing: the game only sets `gs.police_alert` (D:AD22) and continues.

### How the question is built and checked

`seccheck` (O1:DFAA) picks three random indices and prints one name from each of three tables in `o1_dock.c`:

| index | range | table (D:) | entries |
|---|---|---|---|
| `a` | `rand(24)` | `placename[]` (5B02) | Arth, Thoss/Eleran, Harrison's Base, … Earth, Mars, … Votiputox |
| `b` | `rand(24)` | `artiname[]` (5948) | Dodecahedron, Black Box, … Glowing Disk, Black Egg, … Crystal Cone |
| `c` | `rand(9)` | `code_racename[]` (5C6C) | Velox, Thrynn, Elowan, Mechans, Spemin, Gazurtoid, Uhlek, Minstrels, Mysterions |

The screen shows "Security Code for:" followed by the three names. `readcode` reads up to 6 characters at "Code:"; `parsecode`
turns them into a number, or -1 if a non-digit is present, which gives "Please Use Numbers Only." and asks again. `codeconf` then shows
"Code Entered: n  Confirm?", and answering no asks again. The expected value comes from `codehash`:

```c
LONG codehash(a, b, c)          /* O1:DF40 */
WORD a, b, c;
{
	WORD n, t;

	if (a < b)
		n = a - b + 24;         /* n = (place - artifact) mod 24 */
	else
		n = a - b;
	t = n;
	t++;
	t = t * n;
	n = (c - 1) * c + t;
	return (n + 0x25) % 0x133;  /* (c(c-1) + n(n+1) + 37) mod 307 */
}

BYTE seccheck()                 /* O1:DFAA: -1 = accepted */
{
	...
	readcode(a, b, c, &v);
	v = v % 0x133;
	if (codehash(a, b, c) != v) {
		if (!confirm("Are you sure?")) {
			readcode(a, b, c, &v);          /* one more try */
			v = v % 0x133;
			if (codehash(a, b, c) != v)
				return 0;
			else
				return -1;
		} else
			return 0;
	} else
		return -1;
}
```

The typed number is compared **mod 307**, so any number that leaves the right remainder is accepted. A wrong first answer only
gets the neutral question "Are you sure?". Answering yes fails at once; answering no allows one more entry. The player is never told the code was wrong.

### The wheel itself

The manual calls it the "Security Code Wheel" and says it gives the access code needed to leave Starport. A scan of it is on
page 7 of [SF1Manual.pdf](SF1Manual.pdf), marked ©1986 Electronic Arts. It has an outer ring of the 24 places, an inner ring of the 24
artifacts, and a centre disc with nine race-labelled windows, each showing a number. You turn the artifact named in the question
under the named place and read the number in the named race's window.

The code depends only on the rotation between place and artifact (`n`) and on the race (`c`), and that is exactly what
`codehash` computes. It can be checked against the scan. The wheel is photographed with Arth over Glowing Disk (a = 0, b = 17,
so n = 7). Five windows can be read by eye at 200 dpi:

| window | printed | mod 307 | `codehash` for n = 7 |
|---|---|---|---|
| Elowan (c = 2) | 701897 | 95 | 95 |
| Gazurtoid (c = 5) | 40944 | 113 | 113 |
| Uhlek (c = 6) | 93144 | 123 | 123 |
| Minstrels (c = 7) | 7503 | 135 | 135 |
| Mysterions (c = 8) | 6596 | 149 | 149 |

All five match. The printed numbers have 4 to 6 digits, while the game only keeps the remainder mod 307. This probably
hides how small the code space is (inference).

### Oddities of the check

* **Only 141 distinct answers.** Across all 5184 (place, artifact, race) combinations the expected value takes just 141 of the 307
  residues. The most common one, 79, is the answer for 120 combinations.
* **Velox and Thrynn always share a code.** `c(c-1)` is 0 for both c = 0 and c = 1, so for any wheel setting the two windows must
  hold numbers with the same remainder.
* **Sometimes an empty answer works.** `parsecode` returns 0 for an empty string. For n = 15 and the Uhlek the expected value is
  (30 + 240 + 37) mod 307 = 0, so pressing Return (or typing 0 or 307) is accepted.
* The same routine is used twice: at launch and by the police (§2). Each call picks a new random question.

### Can the check be skipped? The missing argument

`bridge_cmd_launch` calls `dock_launch()` **without** its `check` argument. This is in the shipped code and is listed in
[RELINK.md](../recon/RELINK.md) (bug list) and on [bugs.md](bugs.md). So `check` is whatever word lies on the stack. In this
binary that word is always the same: Aztec C does not pop call arguments after each call but collects them and pops them later. The
compiled call site is below. It comes from `recon/build/asm/bridge.asm`, which the relink generates and which is not in git; the
code is identical to the original in `bridge_cmd_launch` at C:08BF2.

```asm
	move.w	#16,-(sp)       ; DS_DISABLED
	move.w	#8,-(sp)        ; BRI_OPTIONS
	jsr	_DLItem          ; DLItem(BRI_OPTIONS, DS_DISABLED) - arguments left on the stack
	jsr	_dock_launch     ; 4(sp) on entry = the 8 pushed above
```

`dock_launch` tests `8(a5)` after its `link`, which is DLItem's first argument, `BRI_OPTIONS` = 8. **So the check runs on every
launch and cannot be skipped through this path.** That is what the manual intends. This is the only call of `dock_launch`. The
check does not run when launching from a planet surface (the `BM_LANDED` branch).

This result comes from reading the code (the relinked binary is identical), not from running it in an emulator.

The answer for any place, artifact and race is computed interactively, with `codehash`'s formula, by [code-wheel.html](code-wheel.html).

### Building without the check

`include/sf.h` has a switch for it: with `SF_NO_CODEWHEEL` set to 1, `seccheck` is compiled as `return -1;`, an accepted
code without a question. The launch then shows "Pre-Launch procedures complete." and goes ahead with `police_alert` 0, and
should the police ever ask (an alert set in an older saved game), their check passes too. This is not the original
program, so it is never the default:

```
recon/relink.sh nowheel                         # the EOA release into recon/build_nowheel
recon/relink.sh usa nowheel                     # the USA release into recon/build_usa_nowheel
python3 recon/tools/disk_image.py --nowheel     # (or --usa --nowheel) a bootable .ST with that build
python3 recon/tools/amiga_link.py --nowheel     # the Amiga's starflt.ago into recon/build_amiga/link_nowheel
python3 recon/tools/amiga_disk.py --nowheel     # a bootable .adf with it
```

The relink reports the files as different. Compared function by function with the original build, only `seccheck` has
changed, on the ST and on the Amiga alike: O1 is 192 bytes shorter and everything after `seccheck` moves; the root loses
one jump-table stub (`.mods`, the long remainder only the check used), which moves every A4 offset of the jump table.
Played in Hatari with the EOA disk: the developer's save in slot 1, docked at Arth, Captain → Launch → "Confirm Launch?"
yes; the doors open and the ship leaves ("Starport Clear. Standing By To Leave Orbit.") without a code question, with
`gs.police_alert` 0.

## 2. The consequence: the Interstel Police

### The saved flag

`gs.police_alert` (D:AD22) lies inside the saved-game block GS (D:A1CC..D:BDCC, offset +0xB56; see [gs.h](../recon/src/gs.h)), so it is
written to `GAME.DAT` and survives save and reload. A new game clears the whole block. Only four places read or write it:

| where | what |
|---|---|
| `dock_launch` ([o1_dock.c](../recon/src/o1_dock.c)) | set to -1 for a wrong code at launch, cleared for a right one |
| `enc_move_and_detect` ([o1_enc.c](../recon/src/o1_enc.c)) | police encounters move only while it is set |
| `comm_finish` ([o1_comm.c](../recon/src/o1_comm.c)) | while set, each talk with the police adds 6 to their saved attitude (0 friendly .. 100 hostile) |
| `comm_police_security_check` ([comm_police.c](../recon/src/comm_police.c)) | cleared when the police accept a code |

### The hunt

The police are race 15 (`RACE_POLICE`, [race.h](../recon/src/race.h)), one encounter type in `ENCNTRS.DAT` (see
[data-files.md](data-files.md)). The encounter movement code skips them completely while the flag is clear, so they can never be
met. Once it is set, they close in from any distance:

```c
	if (enc_get_race() == RACE_POLICE && !police_alert)
		continue;                               /* frozen and never detected */
	...
	if (abs(u) > 64 || abs(v) > 64) {       /* more than 8 cells away */
		if (!police_alert)
			continue;
		if (enc_get_race() != RACE_POLICE)
			continue;                       /* only alerted police keep coming */
	}
	...
	if (lure || enc_get_race() == RACE_POLICE) {
		mva = -u * 4 / 5;                   /* close 4/5 of the gap per step (others 1/2) */
```

In combat the police are also exempt from the time-out that makes other aliens withdraw (`enc_alien_ai_step`,
[o1_combat.c](../recon/src/o1_combat.c)). They get their own music (`SONG_POLICE`) and tile file (`POLICE.TLB`).

### The conversation

Talking to the police runs the script list `script_police[] = { comm_police_security_check, comm_police_seize_assets }`
([comm_script.c](../recon/src/comm_script.c)). The next entry runs only while the script state is still `CS_RUN`:

```c
WORD comm_police_security_check()          /* C:CE48 */
{
	...
	cm_expand(police_msg_code.challenge);   /* "Okay, buddy. Let's see your security code." */
	ticwait(25);
	comm_state = CS_RUN;
	if (seccheck()) {                       /* a fresh wheel question */
		cm_expand(police_msg_code.ok);  /* "Our apologies captain, ... You may go. ..." */
		comm_state = CS_DONE;
		...
		attitude = 0;
		comm_alien->cr_attitude = 0;
		mood = MOOD_FRIENDLY;
		police_alert = 0;
	}
}
```

If the code is wrong, `comm_police_seize_assets` (C:CDDE) runs next:

* `gs.engine_cond = 0` and `gs.engine_off = -1`: engine condition 0 and the engine marked disabled. `bridge_move_step` refuses to move while
  `gs.engine_off` is set, so the ship cannot flee.
* The police say that all assets at the Starport are seized, the ship will be impounded and the engines have been disabled,
  and ask whether you will come along peacefully.
* **Yes** (`comm_police_arrest_answer`): "CREW ARRESTED." "GAME OVER." and the Options menu is requested
  (`bridge_request_options`).
* **No**: `comm_alien_break_off` ends the talk with attitude +100, which makes the police hostile. They attack a ship that cannot move.

The "seizure" is only text. Neither handler touches the bank balance or the Starport cargo depot. There is no fine anywhere
in the code.

For encounters and combat in general see [space-flight.md](space-flight.md); for `ENCNTRS.DAT` see [data-files.md](data-files.md).

### The warning at start-up

The intro overlay announces all this in fiction. After the credits, `legal_notice` (O0:023C, [o0_intro.c](../recon/src/o0_intro.c))
shows an "INTERSTEL POLICE WARNING" page. It says that Interstel Corporate Police will punish unauthorised copies, and that the
penalty may include the destruction of the offending being.

## 3. No disk protection

**The ST version contains no disk-based copy protection.** Evidence:

* **Omega's hook is gutted.** The MicroMagic toolkit shared with *Omega* has `cprot.c` with `Random`, `Bell` and `chkorig`. In Omega,
  `chkorig` runs the raw track-79 reader `copyprot.s` and hangs with a "not a valid original disk" message when the checksum is
  wrong (Omega-Origin-Systems `recon/omega/cprot.c`). In Starflight it is still called once, from `vidinit` before the stack is
  moved, but its body is empty. It compiles to `link`/`movem`/`unlk`/`rts`:

  ```c
  VOID chkorig()          /* C:18834, keyget.c */
  {
  }
  ```

  See [keyget.c](../recon/src/keyget.c) and [vidinit.c](../recon/src/vidinit.c).
* **Nothing touches the floppy hardware or raw sectors.** All TOS access goes through three trap wrappers. The game uses
  GEMDOS file calls, BIOS console calls, `Drvmap`, `Kbshift`, and XBIOS screen, sound, timer and `Supexec` calls. There is no
  `Rwabs`, `Floprd`, `Flopwr`, `Getbpb` or `Mediach`, and no FDC/DMA register (`$FF8604..$FF860D`). The `Supexec` routines touch only
  the key click, the 200 Hz timer, the VBL queue, `_nflops` and the sound chip. See
  [50-disk-and-protection.md §5](../analysis/50-disk-and-protection.md) and [20-runtime-platform.md](../analysis/20-runtime-platform.md).
  The reconstruction confirms this. The only direct BIOS calls in `recon/src` are 1, 2 (console), 10 (`Drvmap`) and 11 (`Kbshift`).
* **The loader is plain.** `AUTO/LOADAGO.PRG` (1645 bytes) prints "Loading...", opens `STARFLT.AGO` and hands control to it. It only
  uses GEMDOS (plus `Supexec` to clear `memvalid` for the "Please re-boot your system." exit). The entry `init.a68`
  ([init.a68](../recon/src/init.a68)) only stores the four loader arguments and calls `main`.
* **The disk images are clean.** `tools/stx.py map` over both Pasti images (`games/Starflight.STX`, 11 sectors per track, the source of
  [STARFLIG.HT](../STARFLIG.HT); `games/Star Flight - Electronic Arts (USA).stx`, 9 sectors per track) shows no fuzzy bytes, no FDC error
  status, no duplicate or odd sector IDs and no timing records. The only anomalies are the unformatted tracks 80-82 of the USA disk
  and one long track (42/0) with ordinary sectors, checked again for this page. The EOA disk's 11-sector interleaved format is a
  capacity/speed format that no code checks.

So the extracted file tree runs without the original floppy. Only the code wheel stands between a copy and a normal game.

## 4. Anti-debug and integrity checks

None found. The reconstruction has no checksum over code or data, no trap or exception vector hooks beyond the VBL slot, and no
timing tricks or self-modifying code. The few `Error("illegal mode ...")` calls are ordinary internal consistency aborts.

## 5. Hidden features and leftovers

* **The "ataraxia" easter egg** ([o1_pad_ataraxia.c](../recon/src/o1_pad_ataraxia.c), O1:F01E/F062). When you leave the Ship's Log
  notepad (`bridge_log_exit` calls `ataraxia()`), the game checks whether the log starts with "ataraxia" or "ATARAXIA". Ataraxia
  is Greek for tranquility. The game's only pointer to it is the analysis of the Hypercube (ARTTEXT entry 8: "Its use produces
  an overwhelming feeling of ataraxia."). The cube itself is never checked: no code tests `ART_HYPERCUBE`, and the word
  works without it.

  ```c
  BYTE isataraxia()
  {
  	if (prefixmatch("ataraxia", notepad) || prefixmatch("ATARAXIA", notepad))
  		return -1;
  	...
  ```

  If it does, the word is overwritten with spaces and the main view shows a screensaver until a key is pressed: a wireframe
  triangle bounces around with its corners moving independently. It leaves a trail of eight copies in rotating colours, and the oldest copy is erased each frame.
* **A developer's save game.** In the EOA release the default `GAME.DAT` is a played game rather than the blank template
  (`GAME1.DAT`). Its ship is "explora ii", its captain "peter", and its crew "shinoby", "yoda", "marcus", "Z6PO" and "D2R2".
* **Dead debug code.** `creature_box_dump` (C:085FA, [creature_db.c](../recon/src/creature_db.c)) prints a creature-database box
  with a "More?" prompt and is never referenced.

## Corrections to the older notes

[50-disk-and-protection.md](../analysis/50-disk-and-protection.md) (written before the reconstruction) is right about the disk
(§3 above) and about the formula. The code now shows the following points differently:

* **It is a code wheel, not a printed table.** The note assumed a "printed table/reference card not in the repository". The wheel is
  scanned in the manual, and its numbers match `codehash` (§1).
* **The penalty is the Interstel Police.** The note found only that the flag gates objects whose "low nibble is 15" and "adds +6 on a
  1-in-16 condition", and left the penalty open. 15 is the police race: the flag unfreezes the police encounter and makes it hunt
  the ship, and the +6 is the police attitude added in `comm_finish`. The police re-check the code, and a second failure leads to
  disabled engines and, if you give up, "GAME OVER".
* **"C:CEB0 clears it at start"** is actually `comm_police_security_check` clearing the flag after an accepted code. Nothing clears it at start-up
  except starting a new game. The flag is saved with the game.
* **The missing argument.** An earlier version of [RELINK.md](../recon/RELINK.md) said it "depends on a stale stack word". In this
  binary that word is always 8, because of Aztec's deferred argument pops (§1), so the check always runs.
