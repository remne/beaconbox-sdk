# Copyright Remne Technologies AB.
"""Makes all sounds of the game from numbers, into Sounds/. Runs with Python and NumPy, outside Unreal."""

import os
import wave

import numpy as np

RATE = 44100
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Sounds")
chance = np.random.default_rng(5)


def time(seconds):
    return np.arange(int(seconds * RATE)) / RATE


def save(name, sound, loud=0.8):
    sound = np.atleast_2d(np.asarray(sound, float))
    sound = sound / np.abs(sound).max() * loud
    with wave.open(os.path.join(OUT, name + ".wav"), "wb") as file:
        file.setnchannels(len(sound))
        file.setsampwidth(2)
        file.setframerate(RATE)
        file.writeframes((sound.T * 32767).astype("<i2").tobytes())


def band(noise, low, high):
    """Keeps the frequencies between low and high, with soft sides. The result loops, as the Fourier transform does."""
    spectrum = np.fft.rfft(noise)
    pitch = np.fft.rfftfreq(len(noise), 1 / RATE) + 1e-9
    spectrum *= 1 / (1 + (low / pitch) ** 4) / (1 + (pitch / high) ** 4)
    return np.fft.irfft(spectrum, len(noise))


def noise(seconds, low, high):
    made = band(chance.normal(size=int(seconds * RATE)), low, high)
    return made / np.abs(made).max()


def swell(t, rise, fall):
    """Up in `rise` seconds, then away with the time `fall`."""
    return np.clip(t / rise, 0, 1) * np.exp(-np.maximum(t - rise, 0) / fall)


def glide(t, start, end, fall):
    """The phase of a tone that goes from one pitch to another."""
    return 2 * np.pi * np.cumsum(end + (start - end) * np.exp(-t / fall)) / RATE


def bell(t, pitch, fall):
    return sum(np.sin(2 * np.pi * pitch * part * t) * np.exp(-t / fall * part) / part for part in (1, 2, 3.01, 4.1))


def loop_tone(seconds, pitch):
    """A pitch near the wanted one that fits into the loop."""
    return round(pitch * seconds) / seconds


def effects():
    t = time(4)
    wander = 0.65 + 0.35 * np.sin(2 * np.pi * t / 4) * np.sin(2 * np.pi * t / 2 + 1)
    save("S_Wind", [noise(4, 150, 900) * wander, noise(4, 150, 900) * wander], 0.6)
    t = time(2)
    hum = sum(np.sin(2 * np.pi * loop_tone(2, 92 * part) * t + part) / part ** 1.2 for part in range(1, 9))
    save("S_Wheel", hum * (1 + 0.25 * np.sin(2 * np.pi * 23 * t)) + 0.5 * noise(2, 500, 2500), 0.6)
    save("S_Slide", noise(2, 1500, 7000) * (0.8 + 0.2 * np.sin(2 * np.pi * 31 * t)) + 0.4 * noise(2, 200, 600), 0.6)

    t = time(0.9)
    save("S_Dash", noise(0.9, 300, 5000) * swell(t, 0.03, 0.16) + 0.7 * np.sin(glide(t, 900, 110, 0.12)) * swell(t, 0.01, 0.2))
    t = time(0.35)
    save("S_Jump", np.sin(glide(t, 190, 520, 0.12)) * swell(t, 0.01, 0.07) + 0.25 * noise(0.35, 900, 5000) * swell(t, 0.01, 0.05), 0.6)
    t = time(0.45)
    save("S_Land", np.sin(glide(t, 150, 48, 0.05)) * swell(t, 0.004, 0.09) + 0.35 * noise(0.45, 200, 2500) * swell(t, 0.003, 0.04), 0.8)
    t = time(1.6)
    save("S_Gate", bell(t, 659.3, 0.5) + np.roll(bell(t, 987.8, 0.6) * (t < 1.5), int(0.07 * RATE)) + 0.8 * np.sin(glide(t, 70, 55, 0.2)) * swell(t, 0.02, 0.35), 0.7)
    t = time(0.5)
    save("S_Count", (np.sin(2 * np.pi * 440 * t) + 0.3 * np.sin(2 * np.pi * 880 * t)) * swell(t, 0.004, 0.1), 0.6)
    t = time(1.2)
    save("S_Go", sum(np.sin(2 * np.pi * pitch * t) for pitch in (880, 1318.5, 440)) * swell(t, 0.004, 0.3), 0.7)
    t = time(1.1)
    save("S_Fall", np.sin(glide(t, 620, 70, 0.35)) * swell(t, 0.02, 0.35) + 0.3 * noise(1.1, 100, 1200) * swell(t, 0.1, 0.4), 0.6)
    t = time(3.2)
    finish = np.zeros_like(t)
    for step, pitch in enumerate((523.3, 659.3, 784.0, 1046.5)):
        start = int(step * 0.11 * RATE)
        finish[start:] += bell(t[: len(t) - start], pitch, 0.9 if step == 3 else 0.5)
    save("S_Finish", finish, 0.7)
    t = time(0.12)
    save("S_Button", np.sin(2 * np.pi * 1200 * t) * swell(t, 0.002, 0.02), 0.4)


def course_effects():
    """Boost pads and lasers."""
    t = time(1.0)
    save("S_Boost", np.sin(glide(t, 120, 620, 0.35)) * swell(t, 0.04, 0.35) + 0.5 * np.sin(glide(t, 180, 930, 0.35)) * swell(t, 0.04, 0.3) + 0.5 * noise(1.0, 600, 6000) * swell(t, 0.05, 0.25), 0.7)
    t = time(0.6)
    crackle = (chance.random(len(t)) > 0.985) * chance.normal(size=len(t))
    buzz = np.sign(np.sin(2 * np.pi * 95 * t)) * (0.6 + 0.4 * np.sin(2 * np.pi * 31 * t))
    save("S_Zap", (0.6 * band(buzz, 80, 4000) + 1.2 * band(crackle, 1500, 9000) + 0.5 * noise(0.6, 2000, 9000)) * swell(t, 0.003, 0.16), 0.7)


def saw(t, pitch, bright):
    """A saw without the harsh upper parts."""
    parts = [part for part in range(1, 40) if pitch * part < bright * 4 and pitch * part < RATE / 2.2]
    return sum(np.sin(2 * np.pi * pitch * part * t) / part / (1 + (pitch * part / bright) ** 2) for part in parts)


def music():
    """Sixteen bars that loop: a bass that runs, wide chords, a drum and a small melody."""
    beat = 60 / 112
    bars, length = 16, 16 * 4 * beat
    size = int(length * RATE)
    left, right, drums = np.zeros(size), np.zeros(size), np.zeros(size)

    def put(track, start, sound):
        index = (int(start * RATE) + np.arange(len(sound))) % size
        np.add.at(track, index, sound)

    def pitch(step):
        return 440 * 2 ** ((step - 69) / 12)

    chords = [(57, 60, 64, 71), (53, 57, 60, 67), (48, 55, 60, 64), (55, 59, 62, 69)]
    melody = [76, 0, 74, 72, 0, 71, 0, 67, 69, 0, 0, 72, 0, 71, 0, 0]
    ducks = np.ones(size)
    for step in range(bars * 4):
        start = step * beat
        t = time(0.3)
        put(drums, start, np.sin(glide(t, 160, 46, 0.035)) * swell(t, 0.002, 0.11) * 1.1)
        index = (int(start * RATE) + np.arange(int(beat * RATE))) % size
        ducks[index] = np.minimum(ducks[index], 0.35 + 0.65 * np.clip(np.linspace(0, 1.7, len(index)), 0, 1))
        if step % 2 and step >= 16:
            t = time(0.25)
            put(drums, start, (noise(0.25, 900, 7000) * 0.8 + 0.4 * np.sin(2 * np.pi * 190 * t)) * swell(t, 0.002, 0.07) * 0.6)
        if step >= 32:
            t = time(0.06)
            put(drums, start + beat / 2, noise(0.06, 7000, 14000) * swell(t, 0.001, 0.015) * 0.3)
    for bar in range(bars):
        chord = chords[bar // 2 % 4]
        t = time(4 * beat + 0.6)
        shape = np.clip(t / 0.4, 0, 1) * np.clip((t[-1] - t) / 0.6, 0, 1)
        for number, note in enumerate(chord):
            for detune, track in ((0.997, left), (1.003, right), (1.0005, left), (0.9995, right)):
                put(track, bar * 4 * beat, saw(t, pitch(note) * detune, 900) * shape * 0.09)
        for eighth in range(16):
            t = time(beat / 4)
            note = chord[0] - 24 + (12 if eighth % 4 == 2 else 0)
            sound = saw(t, pitch(note), 420) * swell(t, 0.004, 0.09) * 0.42
            put(left, bar * 4 * beat + eighth * beat / 4, sound)
            put(right, bar * 4 * beat + eighth * beat / 4, sound)
        if bar >= 8:
            for eighth, note in enumerate(melody):
                if note:
                    t = time(0.9)
                    sound = (np.sin(2 * np.pi * pitch(note) * t) + 0.35 * np.sin(4 * np.pi * pitch(note) * t)) * swell(t, 0.006, 0.22) * 0.16
                    for echo in range(4):
                        put(left if echo % 2 else right, bar * 4 * beat + eighth * beat / 4 + echo * beat * 0.75, sound * 0.55 ** echo)
                        put(right if echo % 2 else left, bar * 4 * beat + eighth * beat / 4 + echo * beat * 0.75, sound * 0.3 * 0.55 ** echo)
    both = np.array([left * ducks + drums, right * ducks + drums])
    save("S_Music", np.tanh(both / np.abs(both).max() * 1.6), 0.85)


class Track:
    """A stereo loop of whole bars. What sounds past its end comes back at its start, so that it loops without a seam."""

    def __init__(self, tempo, bars):
        self.beat = 60 / tempo
        self.size = int(bars * 4 * self.beat * RATE)
        self.left, self.right = np.zeros(self.size), np.zeros(self.size)
        self.wet = np.zeros((2, self.size))
        self.ducks = np.ones(self.size)

    def put(self, at, sound, pan=0.0, wet=0.0):
        """At a time in beats; pan from -1, left, to 1, right."""
        index = (int(at * self.beat * RATE) + np.arange(len(sound))) % self.size
        for number, track in enumerate((self.left, self.right)):
            share = np.sqrt(0.5 * (1 + (pan if number else -pan)))
            np.add.at(track, index, sound * share)
            if wet:
                np.add.at(self.wet[number], index, sound * share * wet)

    def duck(self, at, depth, beats):
        """Makes room for a kick drum."""
        index = (int(at * self.beat * RATE) + np.arange(int(beats * self.beat * RATE))) % self.size
        self.ducks[index] = np.minimum(self.ducks[index], depth + (1 - depth) * np.clip(np.linspace(0, 1.6, len(index)), 0, 1))

    def echo(self, at, sound, beats, keep, times, pan=0.5, wet=0.0):
        for number in range(times):
            self.put(at + number * beats, sound * keep ** number, pan if number % 2 else -pan if number else 0, wet)

    def save(self, name, room, drive):
        """With a room around what was put in wet, made by convolution with fading noise, around the loop."""
        tail = time(room)
        dry = np.array([self.left, self.right]) * self.ducks
        for number in range(2):
            impulse = np.zeros(self.size)
            impulse[:len(tail)] = rhythm.normal(size=len(tail)) * np.exp(-tail / (room / 5))
            dry[number] += 0.07 * np.fft.irfft(np.fft.rfft(self.wet[number]) * np.fft.rfft(impulse), self.size) * self.ducks
        save(name, np.tanh(dry / np.abs(dry).max() * drive), 0.85)


def note(step):
    return 440 * 2 ** ((step - 69) / 12)


def kick(track, at, loud=1.0):
    t = time(0.35)
    track.put(at, np.sin(glide(t, 150, 44, 0.03)) * swell(t, 0.002, 0.13) * loud)


def night_music():
    """Thirty-two bars in D minor at 126 beats a minute: an arpeggio, a bass that pulses with the kick, claps in a big room and a lead."""
    track = Track(126, 32)
    chords = [(62, 65, 69, 74), (58, 62, 65, 70), (55, 62, 67, 70), (57, 61, 64, 69)]
    lead = [(0, 81, 1.5), (1.5, 79, 0.5), (2, 77, 1), (3, 76, 1), (4, 74, 2), (6, 76, 1), (7, 77, 1),
            (8, 79, 1.5), (9.5, 77, 0.5), (10, 76, 1), (11, 74, 1), (12, 73, 3), (15, 76, 1)]
    for bar in range(32):
        chord = chords[bar // 2 % 4]
        start = bar * 4
        part = bar // 8  # 0: the arpeggio comes, 1 and 2: everything, 3: the lead alone with the arpeggio, then back
        # The arpeggio, in sixteenths, with an echo of three of them.
        for sixteenth in range(16):
            step = chord[(0, 1, 2, 3, 2, 1, 2, 3)[sixteenth % 8]] + (12 if sixteenth % 8 == 3 else 0)
            t = time(0.22)
            bright = 700 + 2400 * (0.5 + 0.5 * np.sin(2 * np.pi * (bar * 16 + sixteenth) / 128))
            sound = saw(t, note(step), bright) * swell(t, 0.002, 0.07) * (0.11 if sixteenth % 4 else 0.15)
            track.echo(start + sixteenth / 4, sound, 0.75, 0.4, 3, 0.55, 0.4)
        # A dark pad below it all.
        t = time(8 * track.beat + 0.5)
        shape = np.clip(t / 1.2, 0, 1) * np.clip((t[-1] - t) / 0.8, 0, 1)
        if bar % 2 == 0:
            for number, step in enumerate(chord[:3]):
                for detune, pan in ((0.996, -0.8), (1.004, 0.8)):
                    track.put(start, saw(t, note(step - 12) * detune, 600) * shape * 0.05, pan, 0.5)
        if part in (1, 2) or (part == 3 and bar >= 30):
            for beat in range(4):
                kick(track, start + beat)
                track.duck(start + beat, 0.25, 1)
                # The bass between the kicks.
                for off in (0.25, 0.5, 0.75):
                    t = time(track.beat / 4)
                    track.put(start + beat + off, saw(t, note(chord[0] - 24), 330) * swell(t, 0.003, 0.07) * 0.9)
                if beat % 2:
                    t = time(0.3)
                    clap = sum(noise(0.3, 900, 6000) * swell(np.maximum(t - delay, 0), 0.001, 0.05) * (t >= delay) for delay in (0, 0.011, 0.023))
                    track.put(start + beat, clap * 0.45, 0, 1.2)
                for eighth in (0, 0.5):
                    t = time(0.05 if eighth == 0 else 0.16)
                    track.put(start + beat + eighth + 0.25, noise(len(t) / RATE, 7000, 15000) * swell(t, 0.001, 0.012 if eighth == 0 else 0.05) * 0.18, 0.3)
        elif part == 0 and bar >= 4:
            kick(track, start, 0.8)
            kick(track, start + 2, 0.8)
        if part in (2, 3):
            for at, step, beats in lead:
                if (bar % 4) * 4 <= at < (bar % 4) * 4 + 4:
                    t = time(beats * track.beat + 0.1)
                    vibrato = 1 + 0.004 * np.sin(2 * np.pi * 5.5 * t) * np.clip(t - 0.25, 0, 1)
                    phase = 2 * np.pi * np.cumsum(note(step) * vibrato) / RATE
                    sound = (np.sin(phase) + 0.5 * np.sin(2 * phase) + 0.25 * np.sin(3 * phase)) * swell(t, 0.01, beats * track.beat) * np.clip((t[-1] - t) / 0.08, 0, 1) * 0.13
                    track.echo(bar // 4 * 16 + at, sound, 0.75, 0.35, 3, 0.4, 0.8)
    track.save("S_MusicNight", 2.4, 2.8)


def menu_music():
    """Sixteen calm bars in F at 80 beats a minute: warm chords that swell, a soft bass and bells that echo far away."""
    track = Track(80, 16)
    chords = [(53, 57, 60, 64), (57, 60, 64, 67), (50, 57, 60, 65), (58, 62, 65, 69)]
    bells = [72, 76, 79, 77, 76, 72, 74, 0, 69, 72, 76, 74, 72, 0, 67, 0]
    for bar in range(0, 16, 2):
        chord = chords[bar // 2 % 4]
        t = time(8 * track.beat + 2.5)
        shape = np.clip(t / 2.2, 0, 1) * np.clip((t[-1] - t) / 2.5, 0, 1)
        breath = 1 + 0.25 * np.sin(2 * np.pi * t / (4 * track.beat))
        for step in chord:
            for detune, pan in ((0.997, -0.7), (1.003, 0.7), (1.0, 0.0)):
                track.put(bar * 4, saw(t, note(step) * detune, 500) * shape * breath * 0.035, pan, 0.9)
        t = time(8 * track.beat + 1.0)
        track.put(bar * 4, np.sin(2 * np.pi * note(chord[0] - 24) * t) * np.clip(t / 0.6, 0, 1) * np.clip((t[-1] - t) / 1.0, 0, 1) * 0.3)
        # Air that rises and falls.
        t = time(8 * track.beat)
        track.put(bar * 4, noise(len(t) / RATE, 2500, 9000) * np.sin(np.pi * t / t[-1]) ** 2 * 0.025, 0.4 if bar % 4 else -0.4, 0.6)
    for bar in range(16):
        if bar < 4:
            continue
        for beat in range(4):
            step = bells[(bar % 4) * 4 + beat]
            if step:
                t = time(3.0)
                track.echo(bar * 4 + beat, bell(t, note(step), 1.1) * 0.06, 1.5, 0.45, 4, 0.6, 1.0)
    track.save("S_MusicMenu", 4.0, 1.5)


os.makedirs(OUT, exist_ok=True)
effects()
music()
# Last, so that the others keep their chance.
course_effects()
# The new music has its own chance, so that it does not change the sounds above.
rhythm = np.random.default_rng(11)
chance = rhythm
night_music()
menu_music()
