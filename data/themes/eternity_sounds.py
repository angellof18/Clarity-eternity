#!/usr/bin/env python3
"""Regenerate Eternity's original, deterministic theme alarm sounds.

Uses only Python's standard library. The committed WAV files are copied and
installed by Meson; Python is not needed to play them or build the application.
"""

import math
from pathlib import Path
import random
import struct
import wave

ETERNITY_RATE = 22050
ETERNITY_DURATION = 2.6


def eternity_envelope(t, decay, length=0.65):
    if t < 0 or t >= length:
        return 0.0
    return min(1.0, t / 0.006) * math.exp(-decay * t) * min(1.0, (length - t) / 0.035)


def eternity_bell(t, frequency, decay=7, length=0.8, ceramic=False):
    envelope = eternity_envelope(t, decay, length)
    if not envelope:
        return 0.0
    ratios = (1, 2.76, 5.4) if ceramic else (1, 2.01, 3.98)
    return envelope * sum(level * math.sin(2 * math.pi * frequency * ratio * t)
                          for ratio, level in zip(ratios, (1, 0.32, 0.12)))


def eternity_voice(theme, t, noise):
    if theme == 'midnight':
        return sum(eternity_bell(t - start, pitch, 5, 1.0)
                   for start, pitch in [(0, 523.25), (0.32, 783.99), (1.15, 523.25), (1.47, 1046.5)])
    if theme == 'elaro-midnight':
        return sum(eternity_bell(t - start, pitch, 6, 0.9)
                   for start, pitch in [(0, 392), (0.24, 587.33), (0.48, 739.99), (1.35, 783.99)])
    if theme == 'porcelain':
        return sum(eternity_bell(t - start, pitch, 8, 0.75, ceramic=True)
                   for start, pitch in [(0, 659.25), (0.23, 880), (1.1, 659.25), (1.33, 987.77)])
    if theme == 'undertow':
        result = 0
        for start in (0, 1.2):
            for delay, gain in ((0, 1), (0.18, 0.32), (0.36, 0.12)):
                u = t - start - delay
                if 0 <= u < 0.8:
                    result += gain * eternity_envelope(u, 5, 0.8) * math.sin(
                        2 * math.pi * (620 * u - 65 * u * u))
        return result
    if theme == 'frequency':
        result = 0
        for index in range(12):
            u = t - index * 0.17
            result += eternity_bell(u, 880 if index % 2 == 0 else 1174.66, 15, 0.16, ceramic=True)
        return result
    if theme == 'gant':
        result = 0
        for start in (0, 0.22, 0.44, 1.22, 1.44, 1.66):
            u = t - start
            result += eternity_bell(u, 740, 12, 0.28, ceramic=True)
            result += 0.35 * eternity_envelope(u, 50, 0.08) * noise
        return result
    if theme == 'folio':
        result = 0
        for start, pitch in [(0, 440), (0.19, 554.37), (0.38, 659.25), (1.2, 440), (1.39, 659.25)]:
            u = t - start
            if 0 <= u < 0.7:
                result += eternity_envelope(u, 11, 0.7) * (
                    math.sin(2 * math.pi * pitch * u)
                    + 0.22 * math.sin(2 * math.pi * pitch * 3 * u)
                    + 0.08 * noise * math.exp(-80 * u))
        return result
    if theme == 'nocturne':
        return sum(eternity_bell(t - start, pitch, 4, 1.15)
                   for start, pitch in [(0, 293.66), (0.3, 440), (0.6, 587.33), (1.35, 880)])
    if theme == 'voltage':
        result = 0
        for index in range(10):
            u = t - index * 0.21
            if 0 <= u < 0.13:
                pitch = 880 if index % 2 == 0 else 1320
                # Band-limited square-wave character without sharp sample jumps.
                tone = sum(math.sin(2 * math.pi * pitch * harmonic * u) / harmonic
                           for harmonic in (1, 3, 5))
                result += eternity_envelope(u, 1.5, 0.13) * tone
        return result
    raise ValueError(theme)


def eternity_generate(theme, directory):
    random_source = random.Random(1789)
    samples = [eternity_voice(theme, index / ETERNITY_RATE, random_source.uniform(-1, 1))
               for index in range(round(ETERNITY_RATE * ETERNITY_DURATION))]
    peak = max(abs(sample) for sample in samples)
    amplitude = 0.78 * 32767 / peak
    frames = bytearray()
    for index, sample in enumerate(samples):
        # Short fades at file boundaries avoid clicks on repeated playback.
        fade = min(1, index / (ETERNITY_RATE * 0.005),
                   (len(samples) - 1 - index) / (ETERNITY_RATE * 0.02))
        frames.extend(struct.pack('<h', round(sample * amplitude * fade)))
    with wave.open(str(directory / theme / (theme + '.wav')), 'wb') as sound:
        sound.setparams((1, 2, ETERNITY_RATE, 0, 'NONE', 'not compressed'))
        sound.writeframes(frames)


if __name__ == '__main__':
    for eternity_theme in ('midnight', 'porcelain', 'undertow', 'frequency', 'gant', 'folio', 'nocturne',
                           'voltage', 'elaro-midnight'):
        eternity_generate(eternity_theme, Path(__file__).parent)
