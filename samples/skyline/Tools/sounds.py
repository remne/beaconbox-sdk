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


os.makedirs(OUT, exist_ok=True)
effects()
music()
# Last, so that the others keep their chance.
course_effects()
