"""Render the original Springfield After Dark score and interactive instrument.

Python 3.10+, NumPy and SciPy. Reuses the project's room, rhythm section and
brass synthesizers. All sound comes from oscillators and seeded noise.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path
import sys

import numpy as np

HERE = Path(__file__).resolve().parent
BAKED = HERE.parents[1] / 'AudioSource'
sys.dont_write_bytecode = True
sys.path.insert(0, str(HERE.parent / 'NxtScore'))
from render import Stage, RATE, TAU, hz, attack, band

BEAT = .5
BARS = 8
LENGTH = BEAT * 4 * BARS
KEYS = (72, 74, 76, 77)


class Band(Stage):
    def voice(self, pos, kind, midi, gate, level, pan=0., scoop=0.):
        """Alto sax with a moving formant, electric piano or a glassy key hit."""
        t = np.arange(round((gate+.37) * RATE)) / RATE
        freq = hz(midi)
        if kind == 'alto':
            vibe = np.sin(TAU * self.rng.uniform(5.1, 5.8) * t)
            drift = scoop*np.exp(-t*26) + .085*vibe*attack(t, 166)
            phase = TAU * freq / RATE * np.cumsum(2.**(drift/12.))
            env = attack(t, 13) * np.exp(-39*np.maximum(t-gate, 0))
            env *= (.82 + .18*np.exp(-t*10)) * (1+.038*vibe)
            color = 1220 + 430*np.exp(-t*15) + 55*vibe
            x = np.zeros_like(t)
            for n in range(1, min(23, int(13400 / freq))):
                ring = 1. + 1.66*np.exp(-((n*freq-color)/620.)**2)
                harmonic = np.sin(n*phase + .56*math.cos(n*2.5))
                x += harmonic * ring * env**(1+.065*n) * n**(-1.32)
            air = band(self.rng.standard_normal(len(t)), [1250, 5900], 'bandpass')
            x = .16 * (x + (.042 + .10*np.exp(-t*80)) * air * env)
        elif kind == 'tines':
            # Stereo electric piano with a short, metallic hammer transient.
            phase = TAU * freq * t
            fm = (.16+.86*np.exp(-t*18))*np.sin(phase*2.006)
            x = .53*np.sin(phase + fm) + .47*np.sin(phase*1.0025 + fm)
            x += .25*np.sin(phase*3.985) * np.exp(-t*18)
            x *= .124 * attack(t, 3) * np.exp(-t*3.6 - 23*np.maximum(t-gate, 0))
        elif kind == 'key':
            # Tuned mallet over a short reed body. Keep the pitch centre fixed.
            phase = TAU * freq * t
            tonguing = (.045+.5*np.exp(-t*47))*np.sin(phase*2)
            x = np.sin(phase+tonguing) + .31*np.sin(2*phase) + .21*np.sin(3*phase)
            x += .33*np.sin(4.018*phase)*np.exp(-t*24)
            x *= .21 * attack(t, 2.6)*np.exp(-7*t-25*np.maximum(t-gate, 0))
        else:
            raise ValueError(kind)
        x *= level * attack(t[-1]-t, 14)
        theta = (pan+1)*math.pi/4
        stereo = np.array([[math.cos(theta)], [math.sin(theta)]]) * x
        offset = round(pos*RATE)
        if self.loop:
            offset %= self.length
        left = min(len(x), self.length-offset)
        for bus, gain in ((self.mix, 1.), (self.fx, .89)):
            bus[:, offset:offset+left] += gain*stereo[:, :left]
            if self.loop and left < len(x):
                bus[:, :len(x)-left] += gain*stereo[:, left:]


# Score in concert pitch. Harmony changes on the half-bar. Melodies are
# (subdivision, MIDI note, length in subdivisions). Each bass cell is a beat.
VOICING = {
    'C6': (52, 57, 62, 67), 'C7': (52, 58, 60, 67), 'Am': (52, 55, 60, 64),
    'D9': (54, 60, 64, 69), 'Dm': (53, 57, 60, 64), 'G9': (53, 59, 62, 69),
    'G13': (53, 59, 64, 69), 'Gs': (53, 57, 60, 62), 'F6': (53, 57, 62, 67),
    'Fm': (53, 56, 60, 62), 'Em': (52, 55, 59, 62), 'A7': (55, 61, 64, 69),
}

# "Last Ride on the Ferris Wheel", triplet subdivisions.
SWING = (
    ('C6', 'C6', (36,40,43,44), ((0,76,2),(2,79,1),(3,81,3),(8,79,1),(9,76,2),(11,72,1))),
    ('Am', 'D9', (45,40,38,42), ((0,71,2),(2,72,1),(3,76,2),(6,74,3))),
    ('Dm', 'Dm', (38,41,45,44), ((0,77,2),(2,81,1),(3,84,3),(8,81,1),(9,77,2),(11,74,1))),
    ('Gs', 'G9', (43,38,35,31), ((0,72,2),(2,74,1),(3,77,2),(6,71,3),(11,67,1))),
    ('C6', 'C7', (36,40,43,46), ((0,76,4),(5,79,1),(6,82,2),(8,81,1),(9,79,2))),
    ('F6', 'Fm', (41,45,44,41), ((0,81,3),(3,77,2),(5,74,1),(6,80,3),(9,74,2))),
    ('Em', 'A7', (40,35,33,37), ((0,79,2),(2,76,1),(3,74,2),(5,71,1),(6,73,2),(8,76,1),(9,81,2))),
    ('Dm', 'G13',(38,41,43,35), ((0,77,3),(3,74,2),(5,69,1),(6,71,2),(8,74,1),(9,79,2),(11,75,1))),
)

# "Bleeding Gums' Last Train", straight sixteenths. Short phrases leave
# beat-centred gaps for the player's four notes, especially on beats 1 and 3.
FUNK = (
    ('C6', 'C6', (36,43,48,40), ((2,67,2),(5,69,2),(7,72,3),(11,74,1),(14,76,2))),
    ('Am', 'Am', (33,40,45,37), ((2,72,2),(6,69,1),(7,67,2),(13,64,2))),
    ('Dm', 'Dm', (38,45,50,45), ((2,69,2),(5,72,2),(7,74,3),(11,76,1),(14,77,2))),
    ('Gs', 'G13',(31,38,41,35), ((2,74,2),(6,72,1),(7,71,2),(13,67,2),(15,69,1))),
    ('C6', 'Em', (36,43,40,43), ((2,72,3),(6,76,2),(10,74,2),(12,71,1),(14,67,2))),
    ('F6', 'Dm', (41,36,38,45), ((2,69,3),(6,72,2),(10,77,2),(13,76,1),(14,74,2))),
    ('Am', 'Dm', (33,40,38,41), ((2,72,2),(4,69,1),(6,67,1),(7,69,2),(10,65,2),(14,69,1))),
    ('Gs', 'G9', (31,38,43,35), ((2,72,2),(6,74,2),(9,71,2),(11,69,1),(14,67,1),(15,71,1))),
)


def score(jazz):
    band = Band(LENGTH, 273 if jazz else 125, loop=True)
    step = BEAT / (4 if jazz else 3)
    for bar, (first, second, bass, melody) in enumerate(FUNK if jazz else SWING):
        start = bar*4*BEAT
        for b, pitch in enumerate(bass):
            now = start+b*BEAT
            strong = b % 2 == 0
            # Kick, pocket snare, hats and a little left/right percussion.
            band.play(now, 'kick', vol=(.82 if jazz else .64) if strong else .32)
            if not strong:
                band.play(now+.004, 'snare' if jazz else 'rim', vol=.82, pan=-.14)
                if not jazz:
                    band.play(now+.007, 'snare', vol=.39, pan=.1)
            band.play(now, 'hat' if jazz else 'ride', vol=.59 if strong else .49, pan=.32)
            off = now + step*2
            band.play(off, 'hat', vol=.58 if jazz else .4, pan=.34)
            band.play(now+.002, 'bass', pitch, .242 if jazz else .345, .91 if strong else .78)
            if jazz:
                if b in (0, 2):
                    band.play(off, 'bass', pitch+12, .086, .52)
                    band.play(off, 'kick', vol=.46)
                else:
                    band.play(now+3*step, 'snare', vol=.23, pan=-.22)
                band.play(now+step, 'hat', vol=.19, pan=.22)
            elif strong:
                band.play(now+.012, 'bone', pitch+12, .161, .47, .17, -.54)
            # Piano chords sit on the left, muted guitar answers on the right.
            chord = VOICING[first if b < 2 else second]
            if strong:
                for i, n in enumerate(chord):
                    band.voice(now+.004*i, 'tines', n, .54 if jazz else .38, .55, -.55+.14*i)
            if not strong or jazz:
                for i, n in enumerate(chord[1:]):
                    band.play((off if jazz else now)+i*.005, 'chop', n, .087, .61, .49)
        for j, (p, note, length) in enumerate(melody):
            now = start+p*step
            duration = length*step*.82
            if jazz or bar in (0, 1, 4, 6):
                band.voice(now, 'alto', note, duration, .715 if jazz else .89,
                           -.09, -.98 if j == 0 else -.24)
            else:
                band.play(now, 'reed', note, duration, .82, -.14, -.21)
            if not jazz:
                band.play(now+.003, 'wood', note+12, .07, .48, .29)
                if length >= 3:
                    band.play(now+.008, 'bell', note+12, .22, .51, -.32)
            elif j == 0 or length == 3:
                band.play(now+.005, 'horn', note-12, duration, .48, .24, -.48)
        if bar in (1, 3, 5, 7):
            replies = (9, 11) if not jazz else (10, 12)
            for j, p in enumerate(replies):
                for i, n in enumerate(VOICING[second][1:]):
                    band.play(start+p*step+i*.003, 'bone' if i == 0 else 'horn',
                              n, .086 if j == 0 else .144, .44, -.49+.43*i, -.79 if not j else -.18)
        if bar in (0, 4):
            band.play(start, 'splash', vol=.59, pan=-.37)
        if bar in (3, 7):
            fill = (12, 14, 15) if jazz else (9, 10, 11)
            for j, p in enumerate(fill):
                band.play(start+p*step, 'snare' if j == 0 else 'tom', 55-j*5,
                          .083, .59+j*.077, -.34+j*.34)
    return band


def fanfare():
    band = Band(1.5, 598)
    for i, n in enumerate((67, 72, 76, 79, 81, 84)):
        at = (0, .096, .192, .333, .428, .59)[i]
        band.voice(at, 'alto', n-12, .084 if i < 5 else .32, .75, -.08, -.36)
        band.play(at+.004, 'wood', n, .075, .66, -.35+i*.13)
        band.play(at+.009, 'chime', n+12, .208, .53, .35-i*.13)
    for i, n in enumerate((48, 55, 64, 69, 72)):
        band.play(.593+.003*i, 'bone' if i < 2 else 'horn', n, .23, .56, -.47+.22*i, -.38)
    band.play(.587, 'kick', vol=.62)
    band.play(.594, 'splash', vol=.51, pan=.32)
    band.play(.59, 'bass', 36, .31, .76)
    for i, n in enumerate((84, 88, 91, 96)):
        band.play(.77+i*.055, 'bell', n, .15, .47, -.35+i*.22)
    return band


def cues():
    yield 'Theme', score(False), .128
    yield 'Jazz', score(True), .122
    yield 'Win', fanfare(), .086
    miss = Band(.24, 514)
    miss.play(0., 'bone', 49, .099, .67, 0., 6.)
    miss.play(.069, 'blip', 43, .108, .56, .06, 2.)
    miss.play(0., 'rim', vol=.28, pan=-.09)
    yield 'Miss', miss, .066
    for i, n in enumerate(KEYS):
        key = Band(.34, 1212+i)
        key.voice(0., 'key', n, .147, .81, (i-1.5)*.093)
        key.play(.008, 'wood', n+12, .075, .22, (.15-i*.1))
        yield f'Note{i}', key, .088


def render(folder, manifest):
    folder.mkdir(parents=True, exist_ok=True)
    rows = []
    for name, track, rms in cues():
        path = folder / f'Night_{name}.wav'
        track.write(path, rms)
        rows.append(dict(file=path.name, frames=track.length, loop=track.loop,
                         sha256=hashlib.sha256(path.read_bytes()).hexdigest()))
    data = dict(source='Original Springfield After Dark score and effects. See Tools/NightScore.', files=rows)
    manifest.write_bytes((json.dumps(data, indent=2)+'\n').encode('utf-8'))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path, nargs='?', default=BAKED)
    args = parser.parse_args()
    render(args.output, (HERE if args.output.resolve() == BAKED else args.output) / 'manifest.json')
