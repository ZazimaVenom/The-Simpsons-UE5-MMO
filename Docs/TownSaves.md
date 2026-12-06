# Host town saves and upgrades

**Before upgrading, stop the host and copy its entire Saved/SaveGames directory to a separate location.** Keep the copy until you have restarted twice and verified both towns and standings. Start only one host using this directory.

Human town data is part of each private account record in the existing alternating `SimpsonAccounts_A.sav` and `SimpsonAccounts_B.sav` files. The public ladder rows do not contain these fields. Each bot's town is part of its existing row in `PlayerBots.json`. Lowering the bot count keeps the extra rows for later reactivation. The host uses the same full checkpoint schedule as the adventure. Progress made after the last successful save can be lost in a crash.

## Planet Springfield in 0.5.0

When upgrading from 0.4.0, keep both account slots and the bot JSON together. The first planet session assigns permanent home and site addresses. The host writes `SpringfieldPlanet.json` with each town's name, bot flag, site owner, shield, ownership revision and partial production minute. This file contains no passwords. Connection IDs, active battles and bookmarks are temporary. The host checks the planet file on startup, checkpoints it with the hourly full save, and writes pending planet changes at logout and normal shutdown.

The host verifies a temporary file before replacing the primary and keeps `SpringfieldPlanet.json.bak`. A damaged primary can recover from the backup. The next successful recovery write retains the damaged file with a `.rejected` suffix. A newer primary format or an unusable pair blocks hosting. Restore a matching backup of the entire folder while the game is closed. Removing both planet files starts a new land registry and loses ownership. Account, bot and planet files are separate checkpoints and can differ after a crash.

## Upgrading from 0.2.0 or 0.3.0

Version 0.5.0 keeps account and bot format 2 and the same save locations. The town, unlocks, standings and homework remain with the host. A paused side run lasts for the current connection. Choosing a new destination starts a new attempt. Run Simpsons Setup in a fresh extraction. Use this build for the host and every client.

A raid lives in the host world until it finishes. A checkpoint during a raid includes the last settled ratings, crew and buildings, plus normal production and training. The battle clock, positions and temporary building damage stay in memory. An interrupted host session cannot resume a raid. A result already applied before a successful checkpoint stays with the saved towns.

If the attacker disconnects while the host stays up, the host records a retreat. If a defender disconnects, their town defends itself until the battle ends. Their account remains reserved during that time. After settlement the host releases the seat and flushes the account save. The disconnected defender can then sign in again. Bot progress still follows the host’s normal JSON checkpoint schedule.

## Upgrading from 0.1.0

The host migrates format 1 in memory. It creates an initial town from each player's normalized name or each bot's numeric ID. Existing credentials, adventure progression and rankings stay in place. A successful checkpoint writes format 2. Older builds cannot read the new format reliably. To roll back, stop the host and restore the entire saved backup to the previous build.

Format 2 requires one complete, valid town per record. The stable integer order follows `DreamTown::Fields`. The host rejects a missing town, a partial vector, a non-integer JSON entry or an invalid combination of plots and resources. The existing account integrity check covers the town data. The game will refuse to host if both account slots are unusable or an account slot uses a newer format.

## Recovery

For a damaged primary bot file, the host tries `PlayerBots.json.bak`. The next successful replacement retains the damaged primary as `PlayerBots.json.rejected`. If that filename already exists, move the rejected file to a safe backup location with the host stopped before retrying. A newer primary bot format, or a failure to read both bot snapshots, disables bot writes for the session. Temporary bots may appear in memory. Check the server log before continuing.

Accounts and bot JSON are separate checkpoints. A write failure or interruption between them can roll them back to different generations. Restore matching backups together. Joining clients cannot submit save payloads. Access to the host's own files still requires appropriate operating-system permissions.

## Verification on Windows

Run the `TheSimpsonsUE5.Accounts.Credentials` and `TheSimpsonsUE5.Towns.BotData` automation tests. Also use a disposable copy of a 0.1.0 save to verify an existing login, new buildings, training, a raid and the next restart. Check both participants' RP and inventories. Lower and then restore the bot count and check that the previously inactive towns return. Use separate Windows profiles when checking that joining clients do not receive save files.
