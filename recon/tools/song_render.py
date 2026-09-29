#!/usr/bin/env python3
"""Render the songs of STARFLT.SLB with the game's own sequencer.

The music is not re-implemented: the shipped STARFLT.AGO runs in a 68000 emulator (unicorn, sfemu.py), and its own
functions, found through the reconstruction's symbols, play the songs.  sndinit resets the driver, MLoad reads
STARFLT.SLB through GEMDOS, start_song(n) fills the voice slots, and sndstep, the sequencer step the game runs from its
idle hook, is called once per 200 Hz tick with the tick count until every slot is free.  The sound chip is written only
through snd_set_register(value, 0x80 | register); that function is replaced by a hook that records (tick, register,
value).  sndnote, sndfrq, the voice modes and the note table all run as shipped.

The recorded register writes then drive a YM2149 model written here (the only part that is not the game's code):
tone counters at 2 MHz / 8 (tone frequency 2000000 / (16 * period), period 0 acting as 1), the 17-bit noise LFSR, the
mixer (register 7) and the fixed volume levels on the chip's logarithmic scale (3 dB per level).  Each output sample
is the exact mean of the square waves over its interval (a box filter), the three channels are summed as on the ST's
mono output, and a 10 Hz high-pass removes the DC.  44100 Hz mono, then MP3 through ffmpeg (or lame).

  song_render.py [--out DIR] [--wav] [--songs 0,5,...] [--list N]

--list N prints song N's notes as the chip plays them (channel, time, note, YM volume) and writes nothing.
Needs the relink's symbol file (run relink.sh); the relocated code and data image come from `ghidra_sync.py --dry-run`,
which is run on demand.  Writes docs/audio/song-NN-NAME.mp3.
"""
import argparse, math, os, shutil, struct, subprocess, sys, wave

import sfemu
from sfemu import ROOT, WORK

TICK_HZ = 200                   # the sequencer's clock: _hz_200
CLOCK = 2_000_000               # YM2149 master clock on the ST
STEP_HZ = CLOCK // 8            # tone counter rate: half a tone cycle = period steps
RATE = 44100
TAIL = 0.25                     # seconds of silence after the last tick

# snd.h: the song numbers, and where the game plays them (the callers of start_song / play_song)
SONGS = [
    ('title', 'SONG_TITLE', 'the title and credits slides; the only looping song (`play_song`)', 'o0_intro.c'),
    ('medal', 'SONG_MEDAL', 'the end of the game: the Interstel medal', 'o1_endgame.c'),
    ('minstrel', 'SONG_MINSTREL', 'hailing the Minstrels', 'bridge.c'),
    ('police', 'SONG_POLICE', 'hailing the Interstel police (the siren)', 'bridge.c'),
    ('nomad', 'SONG_NOMAD', 'hailing the Nomad', 'bridge.c'),
    ('fanfare', 'SONG_FANFARE', 'hailing the Veloxi probe; an optimal planet in the evaluation', 'bridge.c'),
    ('game-over', 'SONG_GAME_OVER', 'the Options screen after the game is lost', 'main.c'),
    ('thrynn', 'SONG_THRYNN', 'hailing the Thrynn', 'bridge.c'),
    ('veloxi', 'SONG_VELOXI', 'hailing the Veloxi', 'bridge.c'),
    ('mysterion', 'SONG_MYSTERIO', 'hailing the Mysterion', 'bridge.c'),
    ('elowan', 'SONG_ELOWAN', 'hailing the Elowan', 'bridge.c'),
    ('gazurtoid', 'SONG_GAZURTOI', 'hailing the Gazurtoid', 'bridge.c'),
    ('mechan', 'SONG_MECHAN', 'hailing the Mechans', 'bridge.c'),
    ('spemin', 'SONG_SPEMIN', 'hailing the Spemin', 'bridge.c'),
]
NOTE_NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']


class Player(sfemu.Game):
    """the emulated game, with the sound chip replaced by a register log"""

    START = 1000                # the 200 Hz count when a song starts (setup_song waits for a non-zero count)

    def __init__(self):
        super().__init__()
        self.tick = self.START
        self.writes = []
        self.hook('alloc', lambda g, p: g.alloc(g.r16(p)))           # the song buffer
        self.hook('rhz200', lambda g, p: g.tick)                      # the 200 Hz count
        self.hook('snd_set_register', Player._ymwrite)
        self.hook('Error', Player._error)
        name = WORK
        self.mu.mem_write(name, b'starflt\0')
        self.call('sndinit')
        self.call('MLoad', ('w', ord('A')), ('l', name))
        self.nsongs = self.r8(self.g('songhdr') + 8)
        if not self.r32(self.g('songbuf')):
            raise sfemu.EmuError('MLoad did not load STARFLT.SLB')

    def _ymwrite(self, p):
        # snd_set_register(BYTE data, BYTE regno): two words on the stack, bit 7 of regno = write
        data, regno = self.r8(p + 1), self.r8(p + 3)
        if regno & 0x80:
            self.writes.append((self.tick, regno & 15, data))

    def _error(self, p):
        raise sfemu.EmuError('the game reported an error: ' + self.cstr(self.r32(p)))

    def busy(self):
        base = self.g('sndslot')
        return any(self.r32(base + 14 * i) for i in range(5))

    def play(self, n, limit=200 * 600):
        """start_song(n), then sndstep once per tick until every voice has ended.
        Returns (ticks, [(tick, register, value)]) with ticks counted from the song's start."""
        self.tick = self.START
        self.call('sndstop')
        self.writes = []
        self.call('start_song', ('w', n))
        while self.busy():
            self.call('sndstep', ('l', self.tick))
            self.tick += 1
            if self.tick - self.START > limit:
                raise sfemu.EmuError('song %d does not end' % n)
        return self.tick - self.START, [(t - self.START, r, v) for t, r, v in self.writes]


# ---------------------------------------------------------------- YM2149
def level_amp(v):
    """fixed volume level 0..15 -> amplitude: 3 dB per level (the envelope's 1.5 dB steps, taken two at a time)"""
    return 0.0 if v == 0 else 2.0 ** ((v - 15) / 2.0)


AMP = [level_amp(v) for v in range(16)]


class Tone:
    """one tone channel: a square wave, high for `period` steps then low for `period` steps (steps at 250 kHz)"""

    def __init__(self):
        self.p = 1
        self.phi = 0.0          # x = t + phi; the wave is high for x mod 2p in [0, p)

    def integral(self, t):
        """the time the wave has been high from x = 0 to x = t + phi"""
        x, p = t + self.phi, self.p
        q, m = divmod(x, 2 * p)
        return q * p + min(m, p)

    def set_period(self, p, t):
        """a new period at time t: the counter and the output bit carry on, as the chip keeps them"""
        p = max(p, 1)
        if p == self.p:
            return
        m = (t + self.phi) % (2 * self.p)
        high = m < self.p
        c = m if high else m - self.p
        if c >= p:              # the counter is past the new period: the chip toggles at once
            high, c = not high, 0.0
        self.p = p
        self.phi = ((c if high else c + p) - t) % (2 * p)


def synthesise(ticks, writes, rate=RATE):
    """the chip's output for the register writes, as a list of floats (not scaled)"""
    regs = [0] * 16
    regs[7] = 0xFF
    tones = [Tone() for _ in range(3)]
    lfsr, nacc = 1, 0.0
    out = []
    spt = STEP_HZ / TICK_HZ                             # 1250 steps per tick
    dstep = STEP_HZ / rate                              # 5.67 steps per sample
    total = int((ticks / TICK_HZ + TAIL) * rate)
    wi = 0
    prev = [t.integral(0.0) for t in tones]
    for k in range(total):
        t1 = (k + 1) * dstep
        # the register writes of every tick that starts inside this sample (applied at the tick's start)
        while wi < len(writes) and writes[wi][0] * spt < t1:
            tick = writes[wi][0]
            t0 = tick * spt
            # split the channels' integrals at the tick boundary so the new period starts there
            while wi < len(writes) and writes[wi][0] == tick:
                _, r, v = writes[wi]
                regs[r] = v
                wi += 1
            for c in range(3):
                period = regs[2 * c] | (regs[2 * c + 1] & 0x0F) << 8
                if max(period, 1) != tones[c].p:
                    before = tones[c].integral(t0)
                    tones[c].set_period(period, t0)
                    prev[c] += tones[c].integral(t0) - before      # keep the running integral continuous
        mixer = regs[7]
        noise_on = (~mixer >> 3) & 7
        if noise_on:
            np_ = max(regs[6] & 0x1F, 1)
            nacc += CLOCK / 16 / np_ / rate
            while nacc >= 1.0:                          # 17-bit LFSR, taps 0 and 3
                lfsr = (lfsr >> 1) | (((lfsr ^ (lfsr >> 3)) & 1) << 16)
                nacc -= 1.0
        nbit = lfsr & 1
        s = 0.0
        for c in range(3):
            cur = tones[c].integral(t1)
            high = (cur - prev[c]) / dstep
            prev[c] = cur
            vol = regs[8 + c]
            if vol & 0x10:
                raise NotImplementedError('envelope mode: the game never uses it')
            if not vol:
                continue
            tone = high if not (mixer >> c) & 1 else 1.0
            noise = nbit if (noise_on >> c) & 1 else 1
            s += AMP[vol & 15] * tone * noise
        out.append(s)
    return out


def finish(samples, gain=0.6, rate=RATE):
    """high-pass (DC removal, 10 Hz) and scale; returns (16-bit PCM bytes, peak, rms, clipped samples)"""
    r = 1.0 - 2 * math.pi * 10 / rate
    y, px, pcm = 0.0, samples[0] if samples else 0.0, []
    peak, sq, clip = 0.0, 0.0, 0
    for x in samples:
        y = x - px + r * y
        px = x
        v = y * gain
        peak = max(peak, abs(v))
        sq += v * v
        if abs(v) > 1.0:
            clip += 1
            v = max(-1.0, min(1.0, v))
        pcm.append(int(round(v * 32767)))
    rms = math.sqrt(sq / max(1, len(samples)))
    return struct.pack('<%dh' % len(pcm), *pcm), peak, rms, clip


def write_wav(path, pcm, rate=RATE):
    with wave.open(path, 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(pcm)


def encode_mp3(wav, mp3, title, kbps=96):
    ffmpeg, lame = shutil.which('ffmpeg') or '/opt/homebrew/bin/ffmpeg', shutil.which('lame') or '/opt/homebrew/bin/lame'
    if os.path.exists(ffmpeg):
        cmd = [ffmpeg, '-hide_banner', '-loglevel', 'error', '-y', '-i', wav, '-c:a', 'libmp3lame', '-b:a', '%dk' % kbps,
               '-ac', '1', '-metadata', 'title=' + title, '-metadata', 'album=Starflight (Atari ST)', mp3]
    else:
        cmd = [lame, '--quiet', '-b', str(kbps), '-m', 'm', '--tt', title, '--tl', 'Starflight (Atari ST)', wav, mp3]
    subprocess.check_call(cmd)


# ---------------------------------------------------------------- the notes
def period_note(period):
    """the nearest note name to a tone period (A4 = 440 Hz)"""
    f = CLOCK / (16 * max(period, 1))
    n = int(round(12 * math.log2(f / 440.0))) + 57            # 57 = A4 in C0-based numbering
    return '%s%d' % (NOTE_NAMES[n % 12], n // 12), f


def notes(writes):
    """the notes each channel plays: [(channel, start tick, end tick, period, level)]"""
    regs = [0] * 16
    cur = [None] * 3
    res = []
    i = 0
    while i < len(writes):
        tick = writes[i][0]
        while i < len(writes) and writes[i][0] == tick:
            regs[writes[i][1]] = writes[i][2]
            i += 1
        for c in range(3):
            period = regs[2 * c] | (regs[2 * c + 1] & 0x0F) << 8
            vol = regs[8 + c] & 15
            state = (period, vol) if vol else None
            if state != (cur[c][1:] if cur[c] else None):
                if cur[c]:
                    res.append((c, cur[c][0], tick) + cur[c][1:])
                cur[c] = (tick,) + state if state else None
    for c in range(3):
        if cur[c]:
            res.append((c, cur[c][0], tick) + cur[c][1:])
    return sorted(res, key=lambda n: (n[1], n[0]))


def main():
    ap = argparse.ArgumentParser(description=__doc__.split('\n')[0])
    ap.add_argument('--out', default=os.path.join(ROOT, 'docs', 'audio'))
    ap.add_argument('--wav', action='store_true', help='keep the WAV files')
    ap.add_argument('--songs', help='comma-separated song numbers (default: all)')
    ap.add_argument('--list', type=int, metavar='N', help="print song N's notes and stop")
    ap.add_argument('--kbps', type=int, default=96)
    a = ap.parse_args()

    g = Player()
    if a.list is not None:
        ticks, writes = g.play(a.list)
        print('song %d (%s): %d ticks, %.2f s, %d register writes' % (a.list, SONGS[a.list][0], ticks, ticks / TICK_HZ,
                                                                     len(writes)))
        for c, t0, t1, period, vol in notes(writes):
            name, f = period_note(period)
            print('  %s  %7.3f s  %5.3f s  %-4s %7.1f Hz  period %4d  level %2d' % (
                'ABC'[c], t0 / TICK_HZ, (t1 - t0) / TICK_HZ, name, f, period, vol))
        return

    os.makedirs(a.out, exist_ok=True)
    todo = [int(s) for s in a.songs.split(',')] if a.songs else range(g.nsongs)
    total = 0
    for n in todo:
        ticks, writes = g.play(n)
        pcm, peak, rms, clip = finish(synthesise(ticks, writes))
        base = os.path.join(a.out, 'song-%02d-%s' % (n, SONGS[n][0]))
        write_wav(base + '.wav', pcm)
        encode_mp3(base + '.wav', base + '.mp3', 'Song %d: %s' % (n, SONGS[n][0]), a.kbps)
        if not a.wav:
            os.remove(base + '.wav')
        size = os.path.getsize(base + '.mp3')
        total += size
        print('song %2d %-10s %6.2f s  %5d writes  peak %.3f  rms %.3f  clipped %d  %s (%d bytes)' % (
            n, SONGS[n][0], ticks / TICK_HZ, len(writes), peak, rms, clip, os.path.basename(base) + '.mp3', size))
    print('total %d bytes' % total)


if __name__ == '__main__':
    main()
