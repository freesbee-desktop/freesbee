#!/usr/bin/env python3
"""Writes Nectar, Freesbee's sound theme (config/sound-theme), the sounds the
shell and GTK apps play by their freedesktop names: a notification, the
bell, the volume, the low battery, a device plugged in...

Every sound is synthesised here, from nothing but Python's standard library,
so they are Freesbee's own and can be tuned and made again. ffmpeg with
libvorbis encodes them as Ogg Vorbis (.oga), as sound themes are. Fixed
seeds: the same sounds every run. Run it again after changing a sound, and
commit the .oga files:

    python3 tools/sound-theme.py
    python3 tools/sound-theme.py --listen <dir>   # also WAVs and a sequence

The rules, so the set stays one family:
- F major pentatonic (F G A C D), nothing with its fundamental below C4, which
  laptop speakers don't play (note() refuses both);
- wood for everyday sounds, glass for what asks for attention; a short
  downward glide, the drop, on the small frequent sounds;
- up for good news, down for a warning or for something leaving;
- frequent sounds heard for 0.4 s at most, the low battery about 0.8 s, the
  optional login about 1.5 s; every file fades fully to silence;
- loudness set on the loudest 100 ms (after a 150 Hz high-pass), not on the
  peak, with peaks no higher than -8 dBFS.

EVENTS also says which sounds are on by default, for the shell to follow
when it plays them.
"""

import array
import math
import os
import random
import shutil
import subprocess
import sys
import tempfile
import wave

RATE = 48000
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), os.pardir)
OUT = os.path.join(ROOT, "config", "sound-theme")


def hz(name):
    """A note name (F4, C#5) to its frequency, A4 = 440 Hz."""
    names = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
    semis = names[name[0]] + (1 if "#" in name else 0)
    octave = int(name[-1])
    midi = 12 * (octave + 1) + semis
    return 440.0 * 2 ** ((midi - 69) / 12)


SCALE = {0, 2, 5, 7, 9}  # C D F G A, the pitch classes of F pentatonic

# Materials: partials as (ratio, level, decay as a share of the note's).
WOOD = dict(partials=[(1.0, 1.0, 1.0), (3.93, 0.24, 0.22), (9.0, 0.05, 0.07)],
            attack=0.003, mallet=0.10)
GLASS = dict(partials=[(1.0, 1.0, 1.0), (2.76, 0.28, 0.60), (5.40, 0.09, 0.40), (8.93, 0.025, 0.25)],
             attack=0.005, mallet=0.0)
# The pad of the login and logout: glass with a slow attack and a slow beat.
AIR = dict(partials=[(1.0, 1.0, 1.0), (1.003, 0.30, 1.0), (2.0, 0.10, 0.6), (2.76, 0.06, 0.4)],
           attack=0.030, mallet=0.0)


class Sound:
    def __init__(self, seed):
        self.left = []
        self.right = []
        self.rnd = random.Random(seed)

    def _grow(self, n):
        if n > len(self.left):
            self.left.extend([0.0] * (n - len(self.left)))
            self.right.extend([0.0] * (n - len(self.right)))

    def note(self, start, name, gain, material, decay, pan=0.0, glide=0.0):
        """A struck note. glide: start that much sharp (0.12 = 12%) and fall
        to the note within 15 ms, the drop."""
        freq = hz(name)
        assert freq >= hz("C4") - 0.01, f"{name} is below C4"
        assert round(12 * math.log2(freq / hz("C4"))) % 12 in SCALE, f"{name} is outside F pentatonic"
        i0 = int(start * RATE)
        length = int((decay * 7 + 0.01) * RATE)
        self._grow(i0 + length)
        gl = gain * math.cos((pan + 1) * math.pi / 4) * math.sqrt(2)
        gr = gain * math.sin((pan + 1) * math.pi / 4) * math.sqrt(2)
        attack = material["attack"]
        for ratio, level, share in material["partials"]:
            d = max(decay * share, 0.003)
            phase = 0.0
            for n in range(length):
                t = n / RATE
                env = math.exp(-t / d)
                if env < 2e-4:
                    break
                env *= 0.5 - 0.5 * math.cos(math.pi * min(1.0, t / attack))
                f = freq * ratio * (1 + glide * math.exp(-t / 0.015))
                phase += 2 * math.pi * f / RATE
                s = level * env * math.sin(phase)
                self.left[i0 + n] += s * gl
                self.right[i0 + n] += s * gr
        if material["mallet"]:
            self.noise(start, gain * material["mallet"], 0.002, 2500, pan)

    def noise(self, start, gain, decay, cutoff, pan=0.0):
        """A soft click or a grain of paper: noise through a two-pole
        low-pass, with a 1 ms attack."""
        i0 = int(start * RATE)
        length = int(decay * 9 * RATE) + 1
        self._grow(i0 + length)
        a = math.exp(-2 * math.pi * cutoff / RATE)
        y1 = y2 = 0.0
        gl = gain * (1 - pan * 0.5)
        gr = gain * (1 + pan * 0.5)
        for n in range(length):
            t = n / RATE
            x = self.rnd.uniform(-1, 1)
            y1 = (1 - a) * x + a * y1
            y2 = (1 - a) * y1 + a * y2
            env = math.exp(-t / decay) * min(1.0, t / 0.001)
            self.left[i0 + n] += y2 * env * gl * 3
            self.right[i0 + n] += y2 * env * gr * 3


# --------------------------------------------------------------- Finishing
def biquad(x, fc, kind):
    w0 = 2 * math.pi * fc / RATE
    alpha = math.sin(w0) / (2 * 0.7071)
    c = math.cos(w0)
    if kind == "lp":
        b0, b1, b2 = (1 - c) / 2, 1 - c, (1 - c) / 2
    else:
        b0, b1, b2 = (1 + c) / 2, -(1 + c), (1 + c) / 2
    a0, a1, a2 = 1 + alpha, -2 * c, 1 - alpha
    out = []
    x1 = x2 = y1 = y2 = 0.0
    for s in x:
        y = (b0 * s + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2) / a0
        x2, x1, y2, y1 = x1, s, y1, y
        out.append(y)
    return out


def room(left, right):
    """Early reflections, a little different on each side, and room for them
    at the end of the file."""
    taps = [(0.017, 0.11, 0.05), (0.023, 0.05, 0.11), (0.037, 0.05, 0.04)]
    pad = int(0.06 * RATE)
    l = left + [0.0] * pad
    r = right + [0.0] * pad
    out_l, out_r = list(l), list(r)
    for delay, gl, gr in taps:
        d = int(delay * RATE)
        for i in range(d, len(l)):
            out_l[i] += l[i - d] * gl + r[i - d] * gr * 0.3
            out_r[i] += r[i - d] * gr + l[i - d] * gl * 0.3
    return out_l, out_r


def loudness(left, right):
    """The loudest 100 ms after a 150 Hz high-pass, in dB: the measure of
    analysis 3, so the numbers here and there agree."""
    mono = biquad([(a + b) / 2 for a, b in zip(left, right)], 150, "hp")
    win = int(0.1 * RATE)
    best = 0.0
    step = win // 4
    for i in range(0, max(1, len(mono) - win), step):
        best = max(best, sum(s * s for s in mono[i:i + win]) / win)
    return 10 * math.log10(best) if best > 0 else -180.0


def finish(sound, target_db, peak_cap_db=-8.0):
    left = biquad(sound.left, 7500, "lp")
    right = biquad(sound.right, 7500, "lp")
    left, right = room(left, right)
    # Trim the silence at the end (below -66 dB of the peak), then fade the
    # last 15 ms, so nothing is cut off and the file is no longer than it is
    # heard.
    peak = max(max(map(abs, left)), max(map(abs, right)))
    floor = peak * 10 ** (-66 / 20)
    end = len(left)
    while end > 1 and abs(left[end - 1]) < floor and abs(right[end - 1]) < floor:
        end -= 1
    end = min(len(left), end + int(0.015 * RATE))
    left, right = left[:end], right[:end]
    fade = min(int(0.015 * RATE), end)
    for k in range(fade):
        g = math.sin(math.pi / 2 * k / fade) ** 2
        left[end - 1 - k] *= g
        right[end - 1 - k] *= g
    # Loudness first, then the peak cap.
    gain = 10 ** ((target_db - loudness(left, right)) / 20)
    peak = max(max(map(abs, left)), max(map(abs, right)))
    gain = min(gain, 10 ** (peak_cap_db / 20) / peak)
    return [s * gain for s in left], [s * gain for s in right]


# ---------------------------------------------------------------- The events
# Loudness targets (dB, the loudest 100 ms): everyday sounds -19, attention
# sounds 2 dB above, the volume drop and the clicks a little below.
EVERYDAY, ATTENTION, SMALL = -19.0, -17.0, -20.0


def message_new_instant_a():
    # The notification, warm: wood, up a third, F5 -> A5 (study 1's notes).
    s = Sound("message-a")
    s.note(0.000, "F5", 0.80, WOOD, 0.060, pan=-0.10, glide=0.04)
    s.note(0.075, "A5", 1.00, WOOD, 0.070, pan=0.10, glide=0.04)
    return finish(s, EVERYDAY)


def message_new_instant_b():
    # Not in the theme: the other notification heard in study 4, kept to
    # compare. The notification, brighter: wood, up a fourth, A5 -> D6 (study 3's notes,
    # shorter, without the glint).
    s = Sound("message-b")
    s.note(0.000, "A5", 0.80, WOOD, 0.055, pan=-0.10, glide=0.04)
    s.note(0.070, "D6", 1.00, WOOD, 0.065, pan=0.10, glide=0.04)
    return finish(s, EVERYDAY)


def dialog_warning():
    # Attention, without alarm: glass, the same note twice (study 2's idea).
    s = Sound("warning")
    s.note(0.00, "D5", 0.85, GLASS, 0.09, pan=-0.05)
    s.note(0.17, "D5", 1.00, GLASS, 0.10, pan=0.05)
    return finish(s, ATTENTION)


def dialog_error():
    # Something failed: wood, a short fall of a fifth, C5 -> F4 (study 2's
    # error, an octave up so a laptop plays it).
    s = Sound("error")
    s.note(0.00, "C5", 0.80, WOOD, 0.070)
    s.note(0.11, "F4", 1.00, WOOD, 0.090)
    return finish(s, ATTENTION)


def bell():
    # An app refused something (bell-terminal, bell-window-system fall back
    # to it): two soft knocks on wood, D4.
    s = Sound("bell")
    s.note(0.00, "D4", 1.00, WOOD, 0.050, glide=0.06)
    s.note(0.00, "D5", 0.25, WOOD, 0.030)
    s.note(0.10, "D4", 0.75, WOOD, 0.050, glide=0.06)
    return finish(s, EVERYDAY)


def audio_volume_change():
    # The level chosen: one drop, C6. Heard many times in a row.
    s = Sound("volume")
    s.note(0.0, "C6", 1.0, WOOD, 0.028, glide=0.12)
    return finish(s, SMALL)


def screen_capture():
    # The screenshot: a soft shutter, two dark clicks, and a small tick.
    s = Sound("capture")
    s.noise(0.000, 1.0, 0.009, 1800, pan=-0.1)
    s.noise(0.055, 0.8, 0.011, 1500, pan=0.1)
    s.note(0.055, "C6", 0.45, WOOD, 0.030)
    return finish(s, SMALL)


def battery_low():
    # The battery at 10%: glass, falling in three steps, A5 F5 D5 (study 2's
    # gesture, an octave up), ringing a little.
    s = Sound("battery")
    s.note(0.00, "A5", 0.85, GLASS, 0.09, pan=-0.08)
    s.note(0.17, "F5", 0.85, GLASS, 0.09, pan=0.0)
    s.note(0.36, "D5", 1.00, GLASS, 0.11, pan=0.08)
    return finish(s, ATTENTION)


def device_added():
    # Something plugged in: two drops of wood, up a fourth, C5 -> F5.
    s = Sound("device-added")
    s.note(0.00, "C5", 0.85, WOOD, 0.060, pan=-0.12, glide=0.08)
    s.note(0.08, "F5", 1.00, WOOD, 0.070, pan=0.12, glide=0.08)
    return finish(s, EVERYDAY)


def device_removed():
    # And out: the same two, down.
    s = Sound("device-removed")
    s.note(0.00, "F5", 1.00, WOOD, 0.060, pan=0.12, glide=0.08)
    s.note(0.08, "C5", 0.85, WOOD, 0.070, pan=-0.12, glide=0.08)
    return finish(s, EVERYDAY)


def power_plug():
    # The charger in: glass, up a fifth, F5 -> C6. Glass, because on a laptop
    # it answers "is it charging?".
    s = Sound("power-plug")
    s.note(0.00, "F5", 0.85, GLASS, 0.06, pan=-0.08)
    s.note(0.07, "C6", 1.00, GLASS, 0.08, pan=0.08)
    return finish(s, EVERYDAY)


def power_unplug():
    # And out: down.
    s = Sound("power-unplug")
    s.note(0.00, "C6", 1.00, GLASS, 0.06, pan=0.08)
    s.note(0.07, "F5", 0.85, GLASS, 0.08, pan=-0.08)
    return finish(s, EVERYDAY)


def trash_empty():
    # The Trash emptied: a little paper, settling on wood, F4 and C5, in the
    # scale and darker than study 2's.
    s = Sound("trash")
    t = 0.0
    while t < 0.20:
        s.noise(t, s.rnd.uniform(0.25, 0.55) * (1 - t / 0.3), 0.004,
                s.rnd.uniform(1400, 2600), pan=s.rnd.uniform(-0.3, 0.3))
        t += s.rnd.uniform(0.010, 0.028) * (1 + t * 3)
    s.note(0.22, "F4", 1.00, WOOD, 0.060)
    s.note(0.22, "C5", 0.30, WOOD, 0.040)
    return finish(s, EVERYDAY)


def complete():
    # Something long finished (complete-download, complete-copy... fall back
    # to it): three notes of wood, up, A4 C5 F5.
    s = Sound("complete")
    s.note(0.00, "A4", 0.80, WOOD, 0.060, pan=-0.12)
    s.note(0.09, "C5", 0.85, WOOD, 0.060, pan=0.0)
    s.note(0.20, "F5", 1.00, WOOD, 0.080, pan=0.12)
    return finish(s, EVERYDAY)


def desktop_screen_lock():
    # The session locked: a closing, A5 -> D5, short, with a click.
    s = Sound("lock")
    s.noise(0.00, 0.5, 0.004, 2200)
    s.note(0.00, "A5", 0.70, WOOD, 0.040)
    s.note(0.06, "D5", 1.00, WOOD, 0.060)
    return finish(s, SMALL)


def desktop_login():
    # The signature (study 2's motif, 1.5 s): F4 C5 A4, then G5 over F5 and
    # C5, on air. Optional, off by default.
    s = Sound("login")
    s.note(0.00, "F4", 0.62, AIR, 0.21, pan=-0.20)
    s.note(0.16, "C5", 0.72, AIR, 0.21, pan=0.15)
    s.note(0.33, "A4", 0.62, AIR, 0.21, pan=-0.10)
    s.note(0.58, "G5", 0.50, AIR, 0.21, pan=0.20)
    s.note(0.58, "F5", 0.35, AIR, 0.21, pan=-0.05)
    s.note(0.59, "C5", 0.40, AIR, 0.21, pan=0.05)
    return finish(s, EVERYDAY)


def desktop_logout():
    # The same motif the other way, 1.2 s: G5 A4 C5, then F4 under C5.
    s = Sound("logout")
    s.note(0.00, "G5", 0.55, AIR, 0.18, pan=0.20)
    s.note(0.14, "A4", 0.70, AIR, 0.18, pan=-0.10)
    s.note(0.28, "C5", 0.62, AIR, 0.18, pan=0.15)
    s.note(0.44, "F4", 0.80, AIR, 0.20, pan=-0.15)
    s.note(0.45, "C5", 0.35, AIR, 0.20, pan=0.05)
    return finish(s, EVERYDAY)


# (file, what it is, made by, on by default)
EVENTS = [
    ("message-new-instant", "Notification", message_new_instant_a, True),
    ("dialog-warning", "Warning, a critical notification", dialog_warning, True),
    ("bell", "Alert, the bell", bell, True),
    ("audio-volume-change", "Volume change", audio_volume_change, True),
    ("screen-capture", "Screenshot", screen_capture, True),
    ("battery-low", "Battery low", battery_low, True),
    ("device-added", "Device plugged in", device_added, True),
    ("device-removed", "Device removed", device_removed, True),
    ("power-plug", "Charger plugged in", power_plug, True),
    ("power-unplug", "Charger unplugged", power_unplug, False),
    ("dialog-error", "Error", dialog_error, False),
    ("trash-empty", "Trash emptied", trash_empty, False),
    ("complete", "Finished (download, copy)", complete, False),
    ("desktop-screen-lock", "Screen locked", desktop_screen_lock, False),
    ("desktop-login", "Login", desktop_login, False),
    ("desktop-logout", "Logout", desktop_logout, False),
]
# ------------------------------------------------------------------ Writing
def write_wav(path, left, right):
    data = array.array("h")
    for l, r in zip(left, right):
        data.append(int(round(max(-1.0, min(1.0, l)) * 32767)))
        data.append(int(round(max(-1.0, min(1.0, r)) * 32767)))
    if sys.byteorder != "little":
        data.byteswap()
    with wave.open(path, "wb") as w:
        w.setnchannels(2)
        w.setsampwidth(2)
        w.setframerate(RATE)
        w.writeframes(data.tobytes())


def to_oga(wav, oga):
    # bitexact: no random Ogg serial number and no encoder tag, so a run
    # that changes no sound changes no file.
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", wav,
                    "-c:a", "libvorbis", "-q:a", "6",
                    "-fflags", "+bitexact", "-flags:a", "+bitexact", oga], check=True)


def heard(left, right):
    peak = max(max(map(abs, left)), max(map(abs, right)))
    thr = peak / 100
    idx = [i for i in range(len(left)) if abs(left[i]) > thr or abs(right[i]) > thr]
    return (idx[-1] - idx[0]) / RATE if idx else 0.0


def main():
    listen = None
    if len(sys.argv) == 3 and sys.argv[1] == "--listen":
        listen = sys.argv[2]
        os.makedirs(listen, exist_ok=True)
    elif len(sys.argv) != 1:
        sys.exit(__doc__)
    if shutil.which("ffmpeg") is None:
        sys.exit("sound-theme.py: needs ffmpeg with libvorbis")

    stereo = os.path.join(OUT, "stereo")
    os.makedirs(stereo, exist_ok=True)
    for old in os.listdir(stereo):
        if old.endswith(".oga"):
            os.remove(os.path.join(stereo, old))
    with open(os.path.join(OUT, "index.theme"), "w") as f:
        f.write("[Sound Theme]\nName=Nectar\nComment=Freesbee's sounds\n"
                "Inherits=freedesktop\nDirectories=stereo\n\n[stereo]\nOutputProfile=stereo\n")

    tmp = tempfile.mkdtemp()
    demo_l, demo_r = [], []
    gap = [0.0] * int(0.7 * RATE)
    print(f"{'event':22} {'heard':>6} {'loud':>6} {'peak':>6}  default")
    for name, label, make, on in EVENTS:
        left, right = make()
        wav = os.path.join(listen or tmp, name + ".wav")
        write_wav(wav, left, right)
        to_oga(wav, os.path.join(stereo, name + ".oga"))
        peak = 20 * math.log10(max(max(map(abs, left)), max(map(abs, right))))
        print(f"{name:22} {heard(left, right):5.2f}s {loudness(left, right):6.1f} {peak:6.1f}  {'on' if on else 'optional'}")
        demo_l += left + gap
        demo_r += right + gap
    shutil.rmtree(tmp)
    if listen:
        write_wav(os.path.join(listen, "Nectar.wav"), demo_l, demo_r)
        print(f"WAVs and the sequence (Nectar.wav) in {listen}")


if __name__ == "__main__":
    main()
