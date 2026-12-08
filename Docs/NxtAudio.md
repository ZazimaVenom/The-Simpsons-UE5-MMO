# Music, voice and sound in The Simpsons NXT

## Listen now

[Sunday on the Avenue](../AudioSource/NXT_Menu.wav) is the original 48-second opening loop. Listen for a clarinet and mallet over walking bass, a brass answer and a flute break. The tab, confirmation and arrival cues use instruments from the same arrangement. The [score source and render instructions](../Tools/NxtScore/README.md) are included. The original 246 game WAVs are still present.

**Music** on the opening screen toggles background music for the running session, including after travel to the town. The switch leaves short sound effects and voices independent. **Motion** toggles the title animation. Both choices reset on restart.

Open **Project Settings → Game → The Simpsons NXT → Audio**. The default music level is 0.55, effects 0.70 and voice 0.85. **Classic Menu Music** selects the older game title track in preference to the new menu music. **Use Broadcast Audio Pack** is off by default. **Animate Menu** is under Presentation.

## Springfield After Dark

Opening the festival switches to [Last Ride on the Ferris Wheel](../AudioSource/Night_Theme.wav), an eight-bar swing tune. Starting an event brings in [Bleeding Gums’ Last Train](../AudioSource/Night_Jazz.wav), a straight 120 BPM funk arrangement. Both play over the entire 16-second file. The festival tracks take priority while the festival is open, including when the optional broadcast pack is enabled. Leaving the festival restores the town soundtrack.

Each of the four action buttons plays a different short note. In Sax Appeal the pitches follow Do, Re, Mi and Fa. A falling brass accent marks a miss and an ascending fanfare celebrates a star finish. These six cues follow **Effects Volume**, so you can still hear inputs with background music switched off.

The [festival score guide](../Tools/NightScore/README.md) includes the compositions, playback timing and rebuild instructions. The game ships with 258 WAVs across the cartridge, menu and festival collections. Run these checks from the project folder before importing.

```bat
py -3 Tools\Audio\check_audio.py
py -3 Tools\NightScore\check.py
```

For a playback check, enter the festival and wait through one complete lobby loop. Start Sax Appeal and try all four buttons. Check a miss, a star finish and a replay. Exit the festival, turn off music from the opening screen and confirm that button sounds still play after signing back in. Repeat on a joined client with the packaged build.

## Optional broadcast recordings

The archive contains no cartoon audio or actor voice recordings. Any subset of the twelve slots below can be supplied by the game owner. Each absent slot falls back independently. The broadcast bank runs entirely on each machine and adds no network audio stream.

1. Obtain the recordings and clearance for the intended game use. Keep the licence and cue documentation outside the build.
2. Place your approved WAV files in `AudioSource/Broadcast` under the exact names below. Use uncompressed PCM16 at 32, 44.1 or 48 kHz, mono or stereo. Trim each theme to a loop. Short speech cues should start promptly and fit the action.
3. Optionally run `py -3 Tools\\Audio\\check_broadcast.py` in the project folder to validate names and PCM data. It checks the files locally. It cannot validate permission to use them.
4. Open the editor and run **Simpsons Setup** to import new recordings. For replacements of existing assets use **Tools → The Simpsons NXT → Refresh Artwork and Audio** after backing up any custom imports.
5. Turn on **Use Broadcast Audio Pack**, save the project, close the editor, run **VerifySetup.cmd** and package. Try a fresh login, open Channel 6 and Krustyland, then start a dream.

All audio imported under `/Game/Simpsons` can ship with the build. Disabling playback does not exclude files from the cook. To build without the pack, use a clean extraction without those WAVs or their imported packages.

| WAV filename | Event | Without this file |
| --- | --- | --- |
| TV_MainTitle.wav | Opening theme | Sunday on the Avenue |
| TV_Springfield.wav | Town and home menus | Game soundtrack |
| TV_Midway.wav | Krustyland | Game soundtrack |
| TV_Cartoon.wav | Itchy & Scratchy I and II | Game soundtrack |
| TV_Welcome.wav | Arrival after sign-in | Welcome flourish |
| TV_Channel6.wav | Open Springfield Today | Welcome flourish |
| TV_Krusty.wav | Enter Krustyland | Switch accent |
| TV_Bart.wav | Start or resume a dream | No extra line |
| TV_Victory.wav | Adventure victory | Original win cue |
| TV_Defeat.wav | Adventure loss | Original loss cue |
| TV_Switch.wav | Change tab or preference | Switch accent |
| TV_Confirm.wav | Valid sign-in submission | Confirm accent |

## Official recording references and enquiries

[Danny Elfman’s theme page](https://www.dannyelfman.com/television/the-simpsons) identifies the composer and listening services. The [television soundtrack album](https://music.apple.com/us/album/songs-in-the-key-of-springfield-original-music/1598044816) and [main title recording](https://music.apple.com/us/song/1598035609) help identify the recordings for a request. Those are listening references.

[Disney Studio Licensing](https://www.disneystudiolicensing.com/) lists **21CF.FoxClips@disney.com** for 20th Century and Fox television content and **musicpublishing@disney.com** for music enquiries. It treats clip and music requests separately. For music it requests the subject **DISNEY MUSIC USE INQUIRY**, a contact name and phone number. Ask for referral to the appropriate game licensing teams for brand, character, performer, music composition and recording permissions. No request has been sent.

### Request draft

I am developing The Simpsons NXT, an independently developed Windows multiplayer fan game. I am seeking written permission before any public distribution. Could you identify the appropriate contacts for use of the series name and characters, the specified music compositions and recordings, and dialogue clips in interactive gameplay? I can provide a private build or video, the exact episode and track identifiers, clip lengths, planned looping, distribution model, territories, duration, marketing uses and whether any source files would be distributed. Please advise on available materials, separate approvals, restrictions, fees and required credits.

Add your contact details and actual release plans before sending. If a request only covers a compiled game, keep source recordings out of any shared source package.
