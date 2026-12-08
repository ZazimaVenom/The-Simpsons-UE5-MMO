"""Verify the After Dark score, beat-aligned loops and playable key pitches."""
from array import array
import argparse
import hashlib
import json
import math
from pathlib import Path
import sys
import wave

HERE = Path(__file__).resolve().parent
BAKED = HERE.parents[1] / 'AudioSource'
RATE = 32000
BEAT = 16000
PITCHES = (72, 74, 76, 77)
FRAMES = dict(Theme=512000, Jazz=512000, Win=48000, Miss=7680,
              **{f'Note{i}': 10880 for i in range(4)})


def power(pcm):
    return sum(n*n for n in pcm) / len(pcm)


def tone_power(pcm, midi):
    # Goertzel magnitude at one concert pitch, summed across both channels.
    coeff = 2*math.cos(2*math.pi*440*2**((midi-69)/12.)/RATE)
    a = b = 0.
    for i in range(0, len(pcm), 2):
        a, b = pcm[i]+pcm[i+1]+coeff*a-b, a
    return a*a+b*b-coeff*a*b


def check(folder):
    manifest = (HERE if folder.resolve() == BAKED else folder) / 'manifest.json'
    records = json.loads(manifest.read_text(encoding='utf-8'))['files']
    expected = {f'Night_{key}.wav' for key in FRAMES}
    if len(records) != len(expected) or {r['file'] for r in records} != expected:
        raise ValueError('The manifest must contain all eight After Dark cues just once')
    if {p.name for p in folder.glob('Night_*.wav')} != expected:
        raise ValueError('Unexpected or missing After Dark cues')
    if len({r['sha256'] for r in records}) != len(records):
        raise ValueError('A cue is duplicated')

    total = 0
    for r in records:
        path = folder / r['file']
        key = path.stem.removeprefix('Night_')
        loop = key in {'Theme', 'Jazz'}
        total += path.stat().st_size
        if r['loop'] is not loop or r['frames'] != FRAMES[key]:
            raise ValueError(f'{key} has an invalid length or loop flag')
        if hashlib.sha256(path.read_bytes()).hexdigest() != r['sha256']:
            raise ValueError(f'{key} checksum mismatch')
        with wave.open(str(path), 'rb') as wav:
            if wav.getparams()[:4] != (2, 2, RATE, FRAMES[key]) or wav.getcomptype() != 'NONE':
                raise ValueError(f'{key} must be 32 kHz stereo PCM16')
            samples = array('h', wav.readframes(FRAMES[key]))
            if sys.byteorder == 'big':
                samples.byteswap()
        if len(samples) != 2*FRAMES[key] or any(samples[:2]+samples[-2:]):
            raise ValueError(f'{key} has a bad seam or a short read')
        peak = max(map(abs, samples)) / 32768
        left, right = power(samples[::2]), power(samples[1::2])
        if min(left, right) < (32768*.025)**2 or not .15 < peak < .86:
            raise ValueError(f'{key} failed the level check')
        balance = 10*math.log10(left/right)
        if abs(balance) > (1.25 if loop else 3.5):
            raise ValueError(f'{key} exceeds expected stereo balance')
        if loop:
            # Each quarter-note downbeat contains an audible percussion attack.
            for beat in range(32):
                pos = beat * BEAT * 2
                if power(samples[pos:pos+4000]) < (32768*.065)**2:
                    raise ValueError(f'{key} has a weak beat at {beat}')
        if key.startswith('Note'):
            pitch = PITCHES[int(key[-1])]
            if tone_power(samples, pitch) < max(tone_power(samples, pitch+n)
                                                 for n in (-1, 1, 12, 19)) * 3:
                raise ValueError(f'{key} is mistuned')
            if max(map(abs, samples[:640])) < 2500:
                raise ValueError(f'{key} has a delayed attack')
        print(f'{key:6} {FRAMES[key]/RATE:5.2f}s  peak {20*math.log10(peak):5.2f} dBFS  L/R {balance:+.2f} dB')
    if total > 8000000:
        raise ValueError('After Dark audio exceeds 8 MB')
    print(f'Passed all eight cues, 64 beats, four pitches and {total:,} bytes.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder', type=Path, nargs='?', default=BAKED)
    check(parser.parse_args().folder)
