# Sunday on the Avenue

This is an original 32-bar menu score in B-flat. A clarinet and wooden mallet introduce the tune over a walking bass. Brass takes the second chorus, a flute leads the quieter middle eight, and the band returns for a short turnaround into the first downbeat.

The renderer synthesises the instruments, percussion, room reflections and three related interface cues. All notes and instrument models live in [render.py](render.py). It uses no recorded voice, television audio, downloaded sample bank or SoundFont.

The four supplied WAVs are ready to import. Rebuilding them is optional. To audition a new arrangement without replacing the files in the project, run these commands in the project folder with Python 3.12.

```bat
py -m pip install numpy==2.3.5 scipy==1.17.0
py Tools\NxtScore\render.py "%TEMP%\NxtScore"
```

The generator defaults to the project's AudioSource folder if you omit the output directory. This overwrites the four NXT cues. Keep the supplied copies for the release hash checks. Floating-point differences across platforms or dependency versions can change rendered bytes.

| File | Length | Playback |
| --- | ---: | --- |
| NXT_Menu.wav | 48.000 s | Loop the whole file |
| NXT_Switch.wav | 0.196 s | Single accent |
| NXT_Confirm.wav | 0.485 s | Rising chime |
| NXT_Welcome.wav | 1.680 s | Welcome flourish |

Each file contains stereo 16-bit PCM at 32 kHz. The score uses a fixed seed, circular effect tails and exactly 1,536,000 sample frames. The source WAV measured −16.3 LUFS integrated and −3.6 dB true peak before Unreal volume settings and cooking. Check the loop and cue balance again on the target platform.
