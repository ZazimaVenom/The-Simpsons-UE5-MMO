# Springfield After Dark

The lobby opens with *Last Ride on the Ferris Wheel*. A walking bass and
trombone carry the swing pulse under an alto sax, a reed and high wooden
mallets. *Bleeding Gums’ Last Train* switches to a straight funk backbeat
for the games. The sax leaves space for the four playable notes.

Both scores run at 120 BPM in 4/4. Each loop begins on beat one and lasts
eight bars. At 32 kHz, one beat is 16,000 sample frames or ten 20 Hz game
ticks. Loop the entire file, including the start. Start the performance
track on entry to a new run. The marathon re-cues it on entering Sax Appeal
so the first downbeat lands at the start of that act. The game clock
judges inputs independently of audio playback.

| WAV stem | Seconds | Playback |
| --- | ---: | --- |
| Night_Theme | 16.00 | Festival lobby loop |
| Night_Jazz | 16.00 | Performance loop |
| Night_Note0, Night_Note1, Night_Note2, Night_Note3 | 0.34 each | Play once for Do, Re, Mi, Fa in C5 through F5 |
| Night_Miss | 0.24 | Falling brass accent |
| Night_Win | 1.50 | Rising brass and bell fanfare |

All eight WAVs ship as 32 kHz stereo 16-bit PCM. The score uses seeded
oscillators and noise, with the rhythm section, brass and room from
[the menu synthesizer](../NxtScore/render.py). No recordings or SoundFonts
are required. At the source level the lobby and performance tracks measure
−16.4 and −17.2 LUFS integrated, respectively. Their true peaks are
−4.4 and −5.2 dBTP. Check the audible loop and key timing again on the
cooked target, where buffering and the audio device can change latency.

## Verify or rebuild

From the project directory, check the shipped WAVs with Python 3.10 or
later. The verifier only needs the standard library.

```bat
py Tools\NightScore\check.py
```

To render and validate a separate copy, use Python 3.12 and run the following.

```bat
py -m pip install numpy==2.3.5 scipy==1.17.0
py Tools\NightScore\score.py "%TEMP%\NightScore"
py Tools\NightScore\check.py "%TEMP%\NightScore"
```

Omitting the output path when rendering replaces all eight Night WAVs in
AudioSource and updates [manifest.json](manifest.json). A separate output
folder gets its own manifest. Rebuilding on a different numerical stack or
processor may change checksum values. The verifier checks headers, hashes,
loop flags, exact lengths, boundary samples, beat strength, peak levels,
channel balance, key pitches, attack timing and total file size.
