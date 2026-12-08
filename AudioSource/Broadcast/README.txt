Optional broadcast recordings for The Simpsons NXT

Only put WAV files here when you have permission to use and distribute them in
your game. This source release includes no recordings from the TV show.
The folder can stay empty. The built-in score plays by default.

See Docs/NxtAudio.md for the 12 exact filenames and import procedure.
To validate this folder before opening the editor, run from the project root

    py -3 Tools\Audio\check_broadcast.py

Simpsons Setup imports every WAV under AudioSource. Disabling playback does
not remove imported recordings from the cooked project.
