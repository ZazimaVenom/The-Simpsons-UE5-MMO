# Cartridge audio

The editor imports the supplied WAV files from `AudioSource`. There is no need to install Python, an emulator or an audio library to use those files in the game.

The full set contains 258 WAVs. Alongside the cartridge audio are the [NXT menu score and interface sounds](../NxtScore/README.md) and [Springfield After Dark music and game cues](../NightScore/README.md). Their generators are separate from the cartridge renderer.

## What was recovered

The 16 music renders and 230 sound effects come from the provided US SNES cartridge image. Each file is a 32,000 Hz stereo, signed 16-bit PCM recording of an individual command sent to the game's sound program. `AudioSource/AudioManifest.json` contains the exact source digest, transfer bank offset, command, slot, sample count and SHA-256 for every rendered file. One additional effect slot, `Sfx_B04_05`, returned silence when issued alone and was omitted. The counts are command slots and can include variations of the same sound.

The transfer parser loads the SPC700 program at ROM offset `0x06FBDA`, the selected sample and sequence bank, and the extra sample upload at `0x0B3A00` for bank 04. It checks the dispatch table at SPC address `$179E`. An in-memory startup patch invokes the original INIT command 2 once, followed by command 4 for a sound or command 6 for a song. The original sequencer and DSP program then run through Game Music Emu. The patch replaces the console-side request for one cue. It leaves all BRR data and music sequences untouched. No cartridge, SPC file or third-party library is required at runtime.

| Bank | ROM offset | Music slots | Audible effects | Likely role |
| --- | --- | ---: | ---: | --- |
| B00 | 0x070CC0 | 2 | 41 | Itchy & Scratchy, Bartman |
| B01 | 0x07AD19 | 9 | 55 | Bloodstream variants, jingles, Indiana Bart |
| B02 | 0x081A02 | 1 | 89 | Bartzilla city ambience |
| B03 | 0x08888E | 2 | 36 | Dream Street and low-energy variation |
| B04 | 0x090020 | 2 | 5 | Opening sting and title screen |
| B05 | 0x047730 | 0 | 4 | Small auxiliary effects bank |

Names use decimal bank and slot numbers. The table's role labels are inferred from the game's bank-loading code, sequence timing and [published SNES soundtrack track list](https://www.youtube.com/watch?v=DVVUG2bcx7o). No external soundtrack files were used. Exact event assignments and mixing have not been checked against console playthroughs.

Several tracks have independently repeating voices or change dynamically as the game runs. The WAVs use finite render windows, including excerpts of those layers and brief ramps at boundaries to reduce clicks. The game can repeat these files, with a possible audible transition. The current files do not reproduce every interactive transition or guarantee sample-accurate hardware output. Effects retain their tails and have leading and trailing silence trimmed. The original game mix can saturate on loud effects.

## Verify or regenerate

Run these from the project directory. The first command verifies all 258 filenames, PCM headers, frame counts, boundary samples and hashes. The second checks the festival loops and playable pitches. Both use only Python's standard library.

```bat
py -3 Tools\Audio\check_audio.py
py -3 Tools\NightScore\check.py
```

Optional regeneration requires Python 3.9 or newer, NumPy and a trusted compatible Game Music Emu shared library. The source WAVs were rendered with libgme 0.6.3 on Linux. Other library versions or platforms may produce different samples. Use an output directory outside the project to compare other versions.

```bat
py -3 Tools\Audio\render_audio.py "D:\Cartridges\your-game.zip" --libgme "D:\Tools\libgme.dll" --output "D:\AudioCheck"
py -3 Tools\Audio\check_audio.py --cartridge-only "D:\AudioCheck"
```

On Linux the script detects an installed libgme automatically. It also accepts an uncompressed `.sfc` file. It verifies the entire cartridge digest before attempting to run its audio program. The optional rebuild script writes a new manifest with each render. Compare it against the shipped one for a byte-level check. The original artwork and sound remain the property of their respective rights holders.
