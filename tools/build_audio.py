#!/usr/bin/env python3
"""Original music + sound effects, synthesised from scratch (numpy/scipy), no samples.

Music  -> game/data/mus_<name>.ogg   (stereo 32 kHz Vorbis via ffmpeg; streamed by Tremor on the Wii)
SFX    -> game/data/sfx_<name>.pcm   (mono 16-bit BIG-endian 22050 Hz raw PCM for ASND)
Header -> game/source/gen/sfx_list.h

Loops are made seamless by rendering one extra pass and folding the reverb tail back
onto the start of the loop.
"""
import math
import os
import subprocess

import numpy as np
from scipy.signal import fftconvolve, lfilter

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
DATA = os.path.join(ROOT, "game", "data")
GEN = os.path.join(ROOT, "game", "source", "gen")
BUILD = os.path.join(ROOT, "build", "assets")
SR = 32000
SFX_SR = 22050
rng = np.random.default_rng(1234)

NOTE = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5, "F#": 6, "Gb": 6,
        "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10, "Bb": 10, "B": 11}


def hz(n):
    if isinstance(n, (int, float)):
        return 440.0 * 2 ** ((n - 69) / 12)
    name, octv = n[:-1], int(n[-1])
    return 440.0 * 2 ** ((NOTE[name] + (octv + 1) * 12 - 69) / 12)


def midi(n):
    name, octv = n[:-1], int(n[-1])
    return NOTE[name] + (octv + 1) * 12


# ------------------------------------------------------------------ envelopes & oscillators
def adsr(n, sr, a=0.01, d=0.1, s=0.7, r=0.2, hold=None):
    hold = n / sr if hold is None else hold
    t = np.arange(n) / sr
    env = np.where(t < a, t / max(a, 1e-4), 1.0)
    env = np.where((t >= a) & (t < a + d), 1 - (1 - s) * (t - a) / max(d, 1e-4), env)
    env = np.where((t >= a + d) & (t < hold), s, env)
    rel = np.clip(1 - (t - hold) / max(r, 1e-4), 0, 1) * s
    return np.where(t >= hold, rel, env)


def lowpass(x, cutoff, sr):
    a = math.exp(-2 * math.pi * cutoff / sr)
    return lfilter([1 - a], [1, -a], x)


def highpass(x, cutoff, sr):
    return x - lowpass(x, cutoff, sr)


def saw(f, t):
    return 2 * ((f * t) % 1.0) - 1


def tri(f, t):
    return 2 * np.abs(2 * ((f * t) % 1.0) - 1) - 1


def pluck(f, dur, sr=SR, bright=0.5):
    """Karplus-Strong harp-like pluck."""
    n = int(dur * sr)
    p = max(2, int(sr / f))
    buf = rng.uniform(-1, 1, p)
    buf = lowpass(buf, 2000 + 6000 * bright, sr)
    out = np.zeros(n)
    decay = 0.996
    idx = 0
    for i in range(n):
        out[i] = buf[idx]
        nxt = (idx + 1) % p
        buf[idx] = decay * 0.5 * (buf[idx] + buf[nxt])
        idx = nxt
    return out * adsr(n, sr, 0.002, 0.05, 1.0, 0.05)


def inst(name, note, dur, sr=SR):
    f = hz(note)
    tail = {"pad": 0.6, "bell": 1.6, "flute": 0.25, "bass": 0.12, "harp": 0.0, "brass": 0.15, "str": 0.3}[name]
    n = int((dur + tail) * sr)
    t = np.arange(n) / sr
    if name == "harp":
        return pluck(f, dur + 1.2, sr, 0.55) * 0.55
    if name == "pad":
        x = sum(saw(f * (1 + d), t + ph) for d, ph in ((-0.006, 0), (0.0, 0.3), (0.007, 0.6)))
        x = lowpass(x / 3, 1400, sr)
        return x * adsr(n, sr, 0.35, 0.3, 0.8, 0.6, hold=dur) * 0.35
    if name == "str":
        vib = 1 + 0.004 * np.sin(2 * math.pi * 5.5 * t)
        x = sum(saw(f * vib * (1 + d), t) for d in (-0.004, 0.004))
        x = lowpass(x / 2, 2400, sr)
        return x * adsr(n, sr, 0.05, 0.1, 0.8, 0.3, hold=dur) * 0.35
    if name == "flute":
        vib = 1 + 0.006 * np.sin(2 * math.pi * 5.2 * t) * np.clip(t * 3, 0, 1)
        ph = np.cumsum(f * vib) / sr
        x = np.sin(2 * math.pi * ph) + 0.18 * np.sin(4 * math.pi * ph) + 0.06 * np.sin(6 * math.pi * ph)
        x += 0.03 * lowpass(rng.uniform(-1, 1, n), 3000, sr)
        return x * adsr(n, sr, 0.04, 0.1, 0.85, 0.25, hold=dur) * 0.42
    if name == "bell":
        x = np.zeros(n)
        for k, (mult, amp, dec) in enumerate(((1, 1, 1.4), (2.0, 0.45, 0.9), (3.01, 0.25, 0.5), (4.2, 0.12, 0.3))):
            x += amp * np.sin(2 * math.pi * f * mult * t) * np.exp(-t / dec)
        return x * adsr(n, sr, 0.002, 0.01, 1, 0.1) * 0.22
    if name == "bass":
        x = tri(f, t) * 0.7 + np.sin(2 * math.pi * f * t) * 0.5
        return lowpass(x, 900, sr) * adsr(n, sr, 0.005, 0.15, 0.6, 0.1, hold=dur) * 0.55
    if name == "brass":
        env = adsr(n, sr, 0.04, 0.12, 0.75, 0.15, hold=dur)
        x = sum(saw(f * (1 + d), t) for d in (-0.003, 0.003)) / 2
        # "opening filter" brass: crossfade a dark and a bright copy following the envelope
        x = lowpass(x, 700, sr) * (1 - env) + lowpass(x, 3200, sr) * env
        return x * env * 0.33
    raise ValueError(name)


def drum(kind, sr=SR):
    if kind == "kick":
        n = int(0.35 * sr); t = np.arange(n) / sr
        f = 50 + 110 * np.exp(-t * 30)
        return np.sin(2 * math.pi * np.cumsum(f) / sr) * np.exp(-t * 9) * 0.9
    if kind == "snare":
        n = int(0.25 * sr); t = np.arange(n) / sr
        nz = highpass(rng.uniform(-1, 1, n), 1500, sr) * np.exp(-t * 18)
        return (nz * 0.5 + np.sin(2 * math.pi * 190 * t) * np.exp(-t * 25) * 0.4) * 0.6
    if kind == "hat":
        n = int(0.06 * sr); t = np.arange(n) / sr
        return highpass(rng.uniform(-1, 1, n), 7000, sr) * np.exp(-t * 70) * 0.25
    if kind == "shaker":
        n = int(0.09 * sr); t = np.arange(n) / sr
        return highpass(rng.uniform(-1, 1, n), 5000, sr) * np.sin(np.pi * t / t[-1]) * 0.14
    if kind == "tom":
        n = int(0.4 * sr); t = np.arange(n) / sr
        f = 90 + 60 * np.exp(-t * 15)
        return np.sin(2 * math.pi * np.cumsum(f) / sr) * np.exp(-t * 7) * 0.7
    if kind == "crash":
        n = int(1.6 * sr); t = np.arange(n) / sr
        return highpass(rng.uniform(-1, 1, n), 4000, sr) * np.exp(-t * 2.5) * 0.25
    raise ValueError(kind)


def reverb_ir(sec=2.2, sr=SR, damp=3.2):
    n = int(sec * sr); t = np.arange(n) / sr
    ir = np.zeros((n, 2))
    for ch in range(2):
        nz = rng.uniform(-1, 1, n) * np.exp(-t * damp)
        ir[:, ch] = lowpass(nz, 5000, sr)
    ir[:int(0.012 * sr)] = 0
    return ir / np.abs(ir).sum(axis=0).max() * 9


class Song:
    def __init__(self, bpm, bars, beats_per_bar=4):
        self.bpm, self.spb = bpm, 60.0 / bpm
        self.length = bars * beats_per_bar * self.spb
        n = int((self.length * 2 + 4) * SR)
        self.dry = np.zeros((n, 2))
        self.wet_send = np.zeros((n, 2))

    def put(self, sig, beat, pan=0.0, vol=1.0, send=0.3, passes=2):
        l = math.cos((pan + 1) * math.pi / 4); r = math.sin((pan + 1) * math.pi / 4)
        for p in range(passes):
            start = int((beat * self.spb + p * self.length) * SR)
            end = min(len(self.dry), start + len(sig))
            s = sig[:end - start] * vol
            self.dry[start:end, 0] += s * l; self.dry[start:end, 1] += s * r
            self.wet_send[start:end, 0] += s * l * send; self.wet_send[start:end, 1] += s * r * send

    def note(self, instr, note, beat, beats, **kw):
        if note is None:
            return
        self.put(inst(instr, note, beats * self.spb * 0.98), beat, **kw)

    def render_loop(self, rev_sec=2.2):
        ir = reverb_ir(rev_sec)
        wet = np.stack([fftconvolve(self.wet_send[:, c], ir[:, c])[:len(self.dry)] for c in range(2)], 1)
        mix = self.dry + wet
        L = int(self.length * SR)
        loop = mix[L:2 * L].copy()  # second pass already contains the first pass's tails
        return master(loop)

    def render_once(self, rev_sec=2.0):
        ir = reverb_ir(rev_sec)
        wet = np.stack([fftconvolve(self.wet_send[:, c], ir[:, c])[:len(self.dry)] for c in range(2)], 1)
        mix = self.dry + wet
        end = int((self.length + rev_sec) * SR)
        return master(mix[:end])


def master(x):
    x = x - x.mean(axis=0)
    peak = np.abs(x).max()
    x = x / max(peak, 1e-6) * 0.95
    return np.tanh(x * 1.15) / np.tanh(1.15) * 0.9


def write_ogg(x, name):
    os.makedirs(BUILD, exist_ok=True)
    wav = os.path.join(BUILD, f"{name}.raw")
    (x * 32767).astype("<i2").tofile(wav)
    out = os.path.join(DATA, f"{name}.ogg")
    subprocess.run(["ffmpeg", "-y", "-loglevel", "error", "-f", "s16le", "-ar", str(SR), "-ac", "2", "-i", wav,
                    "-c:a", "vorbis", "-strict", "-2", "-b:a", "112k", out], check=True)
    print(f"[audio] {name}.ogg {os.path.getsize(out) // 1024} KB, {len(x) / SR:.1f}s")


# ------------------------------------------------------------------ composition helpers
CHORDS = {
    "D": ["D3", "A3", "D4", "F#4"], "A": ["A2", "E3", "A3", "C#4"], "A/C#": ["C#3", "E3", "A3", "C#4"],
    "Bm": ["B2", "F#3", "B3", "D4"], "G": ["G2", "D3", "G3", "B3"], "Em": ["E3", "B3", "E4", "G4"],
    "F#m": ["F#2", "C#3", "F#3", "A3"],
    "Dm": ["D3", "A3", "D4", "F4"], "Bb": ["Bb2", "F3", "Bb3", "D4"], "C": ["C3", "G3", "C4", "E4"],
    "Gm": ["G2", "D3", "G3", "Bb3"], "A7": ["A2", "E3", "G3", "C#4"],
    "Gmaj7": ["G2", "D3", "F#3", "B3"], "Cmaj7": ["C3", "G3", "B3", "E4"], "Am7": ["A2", "E3", "G3", "C4"],
    "D/F#": ["F#2", "D3", "A3", "D4"],
}


def up(n, k):
    m = midi(n) + k
    names = ["C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"]
    return f"{names[m % 12]}{m // 12 - 1}"


def melody(song, instr, notes, start_beat=0, octave=0, **kw):
    b = start_beat
    for n, d in notes:
        if n != "r":
            song.note(instr, up(n, octave) if octave else n, b, d, **kw)
        b += d
    return b


FOREST_A = [
    ("A4", .5), ("D5", .5), ("F#5", 1), ("E5", .5), ("D5", .5), ("E5", 1),
    ("C#5", 1), ("A4", 1), ("E5", 1.5), ("D5", .5),
    ("D5", .5), ("F#5", .5), ("B5", 1), ("A5", .5), ("F#5", .5), ("D5", 1),
    ("E5", 1), ("D5", .5), ("B4", .5), ("D5", 2),
    ("A4", .5), ("D5", .5), ("F#5", 1), ("A5", .5), ("B5", .5), ("A5", 1),
    ("G5", .5), ("F#5", .5), ("E5", 1), ("C#5", 1), ("E5", 1),
    ("D5", .5), ("E5", .5), ("F#5", 1), ("G5", .5), ("F#5", .5), ("E5", 1),
    ("E5", 2), ("r", 1), ("A4", 1),
]
FOREST_B = [
    ("F#5", 1.5), ("E5", .5), ("D5", 1), ("F#5", 1),
    ("G5", 1.5), ("F#5", .5), ("E5", 1), ("D5", 1),
    ("A5", 1.5), ("G5", .5), ("F#5", 1), ("D5", 1),
    ("E5", 3), ("r", 1),
    ("B5", 1), ("A5", .5), ("F#5", .5), ("D5", 1), ("F#5", 1),
    ("G5", 1), ("F#5", .5), ("D5", .5), ("B4", 1), ("D5", 1),
    ("E5", .5), ("F#5", .5), ("G5", 1), ("A5", .5), ("G5", .5), ("E5", 1),
    ("A5", 2), ("G5", .5), ("F#5", .5), ("E5", 1),
]
FOREST_PROG = ["D", "A/C#", "Bm", "G", "D", "A", "G", "A", "Bm", "G", "D", "A", "Bm", "G", "Em", "A"]


def song_forest():
    s = Song(128, 16)
    for bar, ch in enumerate(FOREST_PROG):
        b0 = bar * 4
        notes = CHORDS[ch]
        s.note("pad", notes[1], b0, 4, pan=-0.2, vol=0.5, send=0.5)
        s.note("pad", notes[3], b0, 4, pan=0.2, vol=0.45, send=0.5)
        arp = [notes[0], notes[1], notes[2], notes[3], up(notes[2], 12), notes[3], notes[2], notes[1]]
        for i, n in enumerate(arp):
            s.note("harp", up(n, 12) if i in (4,) else n, b0 + i * 0.5, 0.5, pan=0.35, vol=0.55, send=0.35)
        root = up(notes[0], -12) if midi(notes[0]) > 45 else notes[0]
        for bb, d in ((0, 1.5), (1.5, .5), (2, 1.5), (3.5, .5)):
            s.note("bass", root if bb != 3.5 else up(root, 7), b0 + bb, d, vol=0.8, send=0.08)
        for bb in (0, 2.5):
            s.put(drum("kick"), b0 + bb, vol=0.7, send=0.05)
        for bb in (1, 3):
            s.put(drum("snare"), b0 + bb, vol=0.45, send=0.2)
        for k in range(8):
            s.put(drum("shaker"), b0 + k * 0.5, pan=0.4, vol=0.6 if k % 2 else 0.35, send=0.1)
    b = melody(s, "flute", FOREST_A, 0, vol=0.85, send=0.35, pan=-0.05)
    melody(s, "flute", FOREST_B, b, vol=0.85, send=0.35, pan=-0.05)
    melody(s, "bell", FOREST_B, b, octave=12, vol=0.35, send=0.4, pan=0.3)
    s.put(drum("crash"), 0, vol=0.4); s.put(drum("crash"), 32, vol=0.35)
    write_ogg(s.render_loop(), "mus_forest")


def song_title():
    s = Song(76, 8)
    prog = ["D", "Bm", "G", "A", "D", "F#m", "G", "A"]
    bells = [("F#5", 2), ("A5", 1), ("D6", 1), ("C#6", 2), ("A5", 2), ("B5", 3), ("A5", 1), ("E5", 4),
             ("F#5", 2), ("A5", 1), ("C#6", 1), ("D6", 2), ("B5", 2), ("G5", 2), ("B5", 1), ("D6", 1), ("C#6", 4)]
    for bar, ch in enumerate(prog):
        notes = CHORDS[ch]; b0 = bar * 4
        for n in notes[1:]:
            s.note("pad", n, b0, 4, vol=0.55, send=0.6)
        s.note("bass", up(notes[0], -12) if midi(notes[0]) > 45 else notes[0], b0, 4, vol=0.5, send=0.2)
        arp = [notes[0], notes[2], notes[3], up(notes[1], 12), up(notes[2], 12), up(notes[1], 12), notes[3], notes[2]]
        for i, n in enumerate(arp):
            s.note("harp", n, b0 + i * 0.5, 0.5, pan=-0.3 + 0.08 * i, vol=0.5, send=0.5)
    melody(s, "bell", bells, 0, vol=0.6, send=0.6, pan=0.2)
    write_ogg(s.render_loop(3.0), "mus_title")


def song_boss():
    s = Song(150, 16)
    prog = ["Dm", "Dm", "Bb", "C", "Dm", "Dm", "Gm", "A7"] * 2
    ost = ["D3", "D3", "F3", "D3", "G3", "D3", "F3", "E3"]
    lead = [("D5", 1.5), ("F5", .5), ("A5", 2), ("G5", 1), ("F5", 1), ("E5", 2),
            ("F5", 1.5), ("G5", .5), ("A5", 1), ("Bb5", 1), ("A5", 2), ("E5", 2),
            ("D5", 1.5), ("F5", .5), ("A5", 2), ("D6", 1.5), ("C6", .5), ("Bb5", 2),
            ("A5", 1), ("G5", 1), ("F5", 1), ("G5", 1), ("A5", 4)]
    for bar, ch in enumerate(prog):
        b0 = bar * 4; notes = CHORDS[ch]
        for i, n in enumerate(ost):
            nn = up(n, midi(notes[0]) - midi("D3")) if ch not in ("Dm",) else n
            s.note("bass", up(nn, -12), b0 + i * 0.5, 0.5, vol=0.9, send=0.05)
        for k in (0, 1.5, 2.5):
            s.note("str", notes[2], b0 + k, 0.4, vol=0.7, pan=-0.3, send=0.3)
            s.note("str", notes[3], b0 + k, 0.4, vol=0.6, pan=0.3, send=0.3)
        for bb in (0, 0.75, 2, 2.75):
            s.put(drum("kick"), b0 + bb, vol=0.8, send=0.05)
        for bb in (1, 3):
            s.put(drum("snare"), b0 + bb, vol=0.6, send=0.2)
        for k in range(8):
            s.put(drum("hat"), b0 + k * 0.5, vol=0.5, pan=0.3)
        if bar % 4 == 3:
            for k, bb in enumerate((3, 3.25, 3.5, 3.75)):
                s.put(drum("tom"), b0 + bb, vol=0.6, pan=-0.4 + k * 0.25)
    if True:
        melody(s, "brass", lead, 32, vol=0.75, send=0.3)
        melody(s, "brass", lead, 32, octave=-12, vol=0.4, send=0.3)
    s.put(drum("crash"), 0, vol=0.45); s.put(drum("crash"), 32, vol=0.45)
    write_ogg(s.render_loop(1.8), "mus_boss")


def song_lake():
    """1-2 O Lago das Bolhas: slow, floaty, harp ripples + bell melody, no hard drums."""
    s = Song(92, 16)
    prog = ["Gmaj7", "Cmaj7", "Em", "D/F#", "Gmaj7", "Cmaj7", "Am7", "D",
            "Em", "Cmaj7", "Gmaj7", "D/F#", "Am7", "Cmaj7", "D", "D"]
    for bar, ch in enumerate(prog):
        b0 = bar * 4
        notes = CHORDS[ch]
        s.note("pad", notes[1], b0, 4, pan=-0.3, vol=0.45, send=0.7)
        s.note("pad", notes[3], b0, 4, pan=0.3, vol=0.4, send=0.7)
        s.note("bass", up(notes[0], -12) if midi(notes[0]) > 45 else notes[0], b0, 3, vol=0.55, send=0.2)
        ripple = [notes[1], notes[2], notes[3], up(notes[1], 12), up(notes[2], 12), up(notes[3], 12), up(notes[2], 12), notes[3]]
        for i, n in enumerate(ripple):
            s.note("harp", n, b0 + i * 0.5, 0.75, pan=-0.4 + i * 0.1, vol=0.42, send=0.6)
        for k in (1, 3):
            s.put(drum("shaker"), b0 + k + 0.5, pan=0.35, vol=0.25, send=0.3)
    tune = [("B4", 1.5), ("D5", .5), ("G5", 2), ("E5", 1.5), ("D5", .5), ("B4", 2),
            ("G4", 1), ("A4", 1), ("B4", 1), ("D5", 1), ("C#5", 2), ("A4", 2),
            ("B4", 1.5), ("D5", .5), ("G5", 2), ("A5", 1.5), ("G5", .5), ("E5", 2),
            ("C5", 1), ("E5", 1), ("D5", 1), ("B4", 1), ("A4", 4),
            ("E5", 1.5), ("G5", .5), ("B5", 2), ("A5", 1), ("G5", 1), ("E5", 2),
            ("D5", 1.5), ("B4", .5), ("D5", 2), ("F#5", 1), ("E5", 1), ("D5", 2),
            ("C5", 1.5), ("E5", .5), ("A5", 2), ("G5", 1), ("E5", 1), ("C5", 2),
            ("D5", 2), ("F#5", 1), ("A5", 1), ("G5", 4)]
    melody(s, "bell", tune, 0, vol=0.55, send=0.65, pan=0.1)
    melody(s, "flute", tune, 0, octave=-12, vol=0.35, send=0.5, pan=-0.1)
    write_ogg(s.render_loop(3.0), "mus_lake")


def song_victory():
    s = Song(120, 3)
    fan = [("D5", 1 / 3), ("F#5", 1 / 3), ("A5", 1 / 3), ("D6", 1.5), ("A5", .5), ("B5", 1), ("C#6", 1), ("D6", 3)]
    melody(s, "brass", fan, 0, vol=0.8, send=0.4, passes=1)
    melody(s, "bell", fan, 0, octave=12, vol=0.4, send=0.5, passes=1)
    for n in CHORDS["D"]:
        s.note("str", n, 4, 4, vol=0.6, send=0.5, passes=1)
    s.note("bass", "D2", 4, 4, vol=0.7, passes=1)
    s.put(drum("crash"), 4, vol=0.5, passes=1); s.put(drum("kick"), 4, vol=0.8, passes=1)
    for i, n in enumerate(["D4", "F#4", "A4", "D5", "F#5", "A5"]):
        s.note("harp", n, 4 + i * 0.25, 1, vol=0.5, send=0.5, passes=1)
    write_ogg(s.render_once(), "mus_victory")


# ------------------------------------------------------------------ SFX
def sfx_env(n, a, decay):
    t = np.arange(n) / SFX_SR
    return np.clip(t / max(a, 1e-4), 0, 1) * np.exp(-t * decay)


def sweep(f0, f1, dur, wave="sine", curve=1.0):
    n = int(dur * SFX_SR); t = np.linspace(0, 1, n)
    f = f0 + (f1 - f0) * t ** curve
    ph = np.cumsum(f) / SFX_SR
    if wave == "sine":
        return np.sin(2 * math.pi * ph)
    if wave == "square":
        return np.sign(np.sin(2 * math.pi * ph)) * 0.6
    if wave == "tri":
        return 2 * np.abs(2 * (ph % 1) - 1) - 1
    if wave == "saw":
        return 2 * (ph % 1) - 1


def noise(dur):
    return rng.uniform(-1, 1, int(dur * SFX_SR))


def tones(seq, wave="sine", gap=0.0, decay=10):
    out = []
    for f, d in seq:
        n = int(d * SFX_SR); t = np.arange(n) / SFX_SR
        x = np.sin(2 * math.pi * f * t) + 0.3 * np.sin(4 * math.pi * f * t)
        out.append(x * sfx_env(n, 0.003, decay))
        out.append(np.zeros(int(gap * SFX_SR)))
    return np.concatenate(out)


def mixl(*xs):
    n = max(len(x) for x in xs)
    o = np.zeros(n)
    for x in xs:
        o[:len(x)] += x
    return o


def make_sfx():
    S = {}
    n = lambda d: int(d * SFX_SR)
    S["jump"] = sweep(300, 720, 0.16, "tri", 0.6) * sfx_env(n(0.16), 0.005, 14) * 0.6
    S["djump"] = mixl(sweep(500, 1100, 0.18, "tri", 0.5) * sfx_env(n(0.18), 0.005, 12) * 0.5,
                      tones([(1568, 0.08), (2093, 0.12)], decay=20) * 0.25)
    S["land"] = lowpass(noise(0.1), 900, SFX_SR) * sfx_env(n(0.1), 0.002, 40) * 0.8
    S["swish"] = highpass(lowpass(noise(0.16), 5000, SFX_SR), 900, SFX_SR) * np.sin(np.linspace(0, math.pi, n(0.16))) * 0.6
    z = sweep(1800, 200, 0.28, "saw") * (0.6 + 0.4 * np.sign(np.sin(np.arange(n(0.28)) * 0.35)))
    S["zap"] = mixl(z * sfx_env(n(0.28), 0.002, 9) * 0.35, highpass(noise(0.28), 3000, SFX_SR) * sfx_env(n(0.28), 0.001, 14) * 0.3)
    S["dash"] = mixl(sweep(200, 1400, 0.22, "saw", 0.4) * sfx_env(n(0.22), 0.01, 8) * 0.25,
                     highpass(noise(0.25), 2000, SFX_SR) * sfx_env(n(0.25), 0.02, 9) * 0.35)
    S["star"] = mixl(tones([(1318, 0.05), (1760, 0.05), (2637, 0.15)], decay=16) * 0.35,
                     sweep(1200, 2400, 0.12, "sine") * sfx_env(n(0.12), 0.002, 20) * 0.2)
    S["shield"] = mixl(sweep(300, 900, 0.4, "sine", 0.5) * sfx_env(n(0.4), 0.05, 5) * 0.4,
                       tones([(784, 0.1), (988, 0.1), (1175, 0.3)], decay=8) * 0.2)
    S["bloom"] = mixl(tones([(659, 0.07), (880, 0.07), (1047, 0.07), (1319, 0.25)], decay=10) * 0.35,
                      lowpass(noise(0.3), 2500, SFX_SR) * sfx_env(n(0.3), 0.05, 10) * 0.15)
    S["hit"] = mixl(sweep(600, 120, 0.12, "square") * sfx_env(n(0.12), 0.001, 25) * 0.4,
                    lowpass(noise(0.12), 3000, SFX_SR) * sfx_env(n(0.12), 0.001, 30) * 0.5)
    S["stomp"] = mixl(sweep(260, 60, 0.18, "sine") * sfx_env(n(0.18), 0.001, 14) * 0.9,
                      tones([(1047, 0.06), (1568, 0.1)], decay=20) * 0.2)
    S["hurt"] = mixl(sweep(700, 250, 0.3, "square", 0.7) * sfx_env(n(0.3), 0.002, 8) * 0.3,
                     sweep(705, 255, 0.3, "square", 0.7) * sfx_env(n(0.3), 0.002, 8) * 0.25)
    S["shard"] = tones([(1760, 0.05), (2637, 0.14)], decay=18) * 0.4
    S["seal"] = tones([(1047, 0.1), (1319, 0.1), (1568, 0.1), (2093, 0.45)], decay=5) * 0.4
    S["heart"] = tones([(880, 0.08), (1109, 0.08), (1319, 0.2)], decay=9) * 0.4
    S["checkpoint"] = mixl(tones([(784, 0.1), (988, 0.1), (1175, 0.1), (1568, 0.4)], decay=5) * 0.35,
                           lowpass(noise(0.6), 3500, SFX_SR) * sfx_env(n(0.6), 0.1, 5) * 0.08)
    S["menu_move"] = tones([(1320, 0.05)], decay=40) * 0.3
    S["menu_ok"] = tones([(988, 0.06), (1480, 0.15)], decay=14) * 0.4
    S["roar"] = mixl(lowpass(noise(0.9), 500, SFX_SR) * sfx_env(n(0.9), 0.08, 3) * 0.9,
                     sweep(110, 70, 0.9, "saw") * sfx_env(n(0.9), 0.05, 3) * 0.4)
    S["boom"] = mixl(sweep(120, 35, 0.5, "sine") * sfx_env(n(0.5), 0.001, 6) * 1.0,
                     lowpass(noise(0.5), 1200, SFX_SR) * sfx_env(n(0.5), 0.001, 7) * 0.6)
    S["throw"] = highpass(noise(0.12), 1500, SFX_SR) * np.sin(np.linspace(0, math.pi, n(0.12))) * 0.4
    S["pop"] = mixl(sweep(900, 300, 0.1, "sine") * sfx_env(n(0.1), 0.001, 25) * 0.6,
                    tones([(1568, 0.08)], decay=30) * 0.2)
    S["portal"] = mixl(*[tones([(f * (1 + 0.5 * k), 0.08)], decay=6) * 0.2 for k, f in enumerate((523, 659, 784, 1047, 1319))])
    os.makedirs(DATA, exist_ok=True)
    names = sorted(S)
    hdr = ["/* Generated by tools/build_audio.py - do not edit. */", "#pragma once", "enum {"]
    for k in names:
        x = S[k]
        x = x / max(1e-6, np.abs(x).max()) * 0.85 * min(1.0, np.abs(x).max() / 0.4 + 0.5)
        pad = (-len(x)) % 16  # ASND wants 32-byte aligned sizes
        x = np.concatenate([x, np.zeros(pad)])
        (np.clip(x, -1, 1) * 32767).astype(">i2").tofile(os.path.join(DATA, f"sfx_{k}.pcm"))
        hdr.append(f"  SFX_{k.upper()},")
    hdr.append("  SFX_COUNT\n};")
    hdr.append("#define SFX_RATE %d" % SFX_SR)
    hdr.append("#define SFX_TABLE(X) \\")
    hdr += [f"  X({k}) \\" for k in names]
    hdr.append("")
    open(os.path.join(GEN, "sfx_list.h"), "w").write("\n".join(hdr) + "\n")
    print(f"[audio] {len(names)} sfx written")


def main():
    os.makedirs(GEN, exist_ok=True)
    make_sfx()
    song_title(); song_forest(); song_boss(); song_victory(); song_lake()


if __name__ == "__main__":
    main()
