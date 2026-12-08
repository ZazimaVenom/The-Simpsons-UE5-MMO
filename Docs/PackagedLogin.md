# Verify the packaged game

## Rebuild an existing setup

1. Stop the host and close Unreal Editor. Keep a backup of the project and the host's Saved/SaveGames folder.
2. Extract the complete 0.13.0 source ZIP into a fresh folder. Follow the README first-launch steps, including **Simpsons Setup**, to create the levels and import all 173 PNGs and 258 included WAV files. Check the host settings before closing the editor.
3. Run PackageGame.cmd beside the project. It rebuilds the modules, checks both imported levels, cooks MainMenu and DreamWorld, then starts the archived Win64 binary in an offline test process. The editor's own Package Project command does not run this additional check.
4. Look for **Packaged offline login test passed**. Open the newly archived **Packaged/Windows/SimpsonsUE5.exe**. An older copy or shortcut still runs the old menu code.
5. Choose **Host & Play** to start a host. Select account creation only for a name that is new to this host. Once My Springfield opens, leave normally and choose the Sign In tab to sign in again. Join Game requires an already running host.

## What the command checks

The verifier starts the actual packaged executable under Binaries/Win64. It gives that process a unique report ID and waits up to three minutes. The normal user launch has no test identifier. The offline test uses the menu's Connect function, loads the cooked world, checks the game instance, game modes and the cooked Crew_Cast and Crew_Green textures, then exercises the account service before opening a network listener. The verification process exits without starting a normal server.

A generated password exists only during the run. The service creates a temporary account in a new GUID-named pair of SimpsonsBuildCheck save slots, writes both generations, reopens the newest generation, verifies the login and checks the starter town. The verifier removes only its own temporary slots. It never opens the host's two regular account slots, bot file or planet file. It checks the account service directly, so it can test a package configured for closed public registration. Normal play still enforces the configured registration policy.

The check requires both a clean process exit and an exact, per-run success report. To rerun without cooking, use **VerifyPackagedGame.cmd**. For a custom archive, pass the path to the folder containing the outer launcher.

```bat
VerifyPackagedGame.cmd "D:\Builds\Simpsons\Windows"
```

## If a test fails

| Symptom | Check |
| --- | --- |
| Missing binary or report | Check the selected archive, first startup error, Win64 prerequisites and write access to the Windows temporary folder. Confirm this executable was rebuilt with the hotfix. |
| Could not open DreamWorld | Check that the level is in the cook and that the archive includes its matching Paks directory. Move the complete packaged folder together. |
| Wrong game mode or game instance | MainMenu needs DreamMenuMode, DreamWorld needs DreamWorldMode, and the project needs /Script/SimpsonsGame.DreamInstance. VerifySetup.cmd checks these settings in the editor. |
| Temporary save or reload failed | Check available disk space and permission for the game to write its Saved directory. Keep all existing host saves. |
| Offline check passes but hosting fails | Check the first game message. The offline check does not bind UDP, admit a network client, or load existing account, bot and planet data. Verify the configured port is available and review any reported save recovery error. |

A packaged host can use a different Saved directory from an editor session. An absent account on a new host does not imply a deleted editor save. Back up both locations before migrating any data. See [save recovery](TownSaves.md).
