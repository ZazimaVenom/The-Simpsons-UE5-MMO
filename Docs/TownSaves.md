# Host town saves and upgrades

**Before upgrading, stop the host and copy its entire Saved/SaveGames directory to a separate location.** Keep the copy until you have restarted twice and verified both towns and standings. Start only one host using this directory.

Human town data is part of each private account record in the existing alternating `SimpsonAccounts_A.sav` and `SimpsonAccounts_B.sav` files. The public ladder rows do not contain these fields. Each bot's town is part of its existing row in `PlayerBots.json`. Lowering the bot count keeps the extra rows for later reactivation. The host uses the same full checkpoint schedule as the adventure. Progress made after the last successful save can be lost in a crash.

## Crews and larger towns in 0.13.0

The host reads formats 1 through 9. It upgrades older saves in memory and writes format 9 on the next successful checkpoint. Keep all clients and the host on the same build. To roll back, stop the host and restore the complete pre-upgrade backup, including both account slots, the bot files and the planet files.

Your first 25 lots keep their original numbers and locations. The three original crew counts, their training timers, remaining cash, donuts, tickets and previous progress carry over. New roles start empty. A purchase at the Springfield Exchange increases the town to 36, then 49 and finally 64 lots. Existing buildings keep their positions. Each purchase adds the next eastern column and southern row.

The owner account and each bot save 243 integer fields per town. The order is fixed. Both readers require the correct field count for the declared format and reject buildings outside purchased land.

| Fields, counting from 1 | Contents |
| --- | --- |
| 1–150 | All fields from format 8 in the original order |
| 151–157 | Ready counts for the seven new roles in roster order |
| 158–164 | Seconds remaining for those seven classes |
| 165 | Survey tier, from 0 to 3 |
| 166–204 | Building types on lots 26–64 |
| 205–243 | Building levels on lots 26–64 |

The host sends a compact update to each owner. A starter town needs no extra bytes. Empty surveyed land adds one byte. The host packs each active new role's count and timer together. Occupancy bits identify the purchased lots that have buildings, each of which uses one byte for type and level. A scout sees the actual town size, buildings and ready residents. Training clocks, wallet balances and private career records stay with the owner.

To check the upgrade, load a copy of a format 8 save. Confirm your previous town, After Dark scores and shop decorations. Survey a new row and column, place a building in the new area and train a new resident. Close the host normally, reopen the same account and verify the new lot and roster. Check from another account that the building and ready residents are visible and the training clocks are hidden.

## Springfield After Dark in 0.12.0

Version 0.12.0 read formats 1 through 8 and wrote format 8.

A format 7 town keeps all 135 integers in order. The host adds seven best scores, seven completed round counts and one held ticket balance, bringing each town to 150 integers. Existing players and bots start with no After Dark records. A completed round with zero points still counts as a play. After restarting, you can improve a record by playing again. An unfinished round has no saved score.

The host calculates stars from each personal best. A new star pays eight tickets. Six stars add $5 to every town payout and twelve stars add one crew slot. Crossing eighteen and twenty-one stars pays another 25 and 50 tickets respectively. A town can earn 243 tickets in total. The host banks overflow and moves held tickets into the wallet when you spend. Replaying the same result after a restart pays no extra tickets.

An unplayed event adds no bytes to an owner snapshot. Otherwise a seven-bit mask identifies the games with recorded plays. The host packs the held balance into the same header and sends a score and play count for each marked game. Scout visits hide all event scores, play counts and held tickets. If the extra crew slot has a deployed defender, one byte marks that occupied slot so visitors see the correct defence.

To check the upgrade, use a backup copy of a format 7 town. Confirm its Dream Reels and wallet, earn a new After Dark star, then close the host normally and sign in again. Verify that your best and ticket balance survived. Check the crew count from a second account while the extra slot is occupied.

## Dream Reels in 0.11.0

Version 0.11.0 upgraded formats 1 through 6 in memory and wrote format 7. Each host account and bot keeps the previous 125 town integers in their original order. Nine personal bests and one held ticket balance bring the record to 135 integers. Earlier saves have no per-level scores and begin with an empty album. Their overall best, pages, town, currency, story progress, purchases and ranking stay intact.

The host awards each new star once, including when two or three stars arrive on the same clear. Stars and poster access come from saved scores. Pending tickets move into the wallet when space becomes available. Scouts receive none of those private records. Empty albums add no bytes to the town snapshot. For a populated album the host packs a nine-bit presence mask with the held tickets and sends only the scores in use.

Roll back by stopping the host and restoring the entire backup with your previous build. Keep all players on one version.

## Springfield Stories in 0.10.0

Version 0.10.0 read versions 1 through 6 and wrote version 6. The first 119 town integers keep their order. Six additional integers hold the current mission, progress including alternate objectives, pending cash, pending tickets, the twelve purchases and the three lawn positions. Older towns start with the journal available and an empty collection. Players start the story themselves. Bots participate automatically.

An earned reward that would overflow the wallet stays with the town until there is space. A purchase spends the price on the host and records ownership once. Moving and storing decorations is free. Visitors can see displayed decorations. Quest progress and reward balances remain private.

To roll back, close the game and restore the complete pre-upgrade save folder alongside the previous build.

## Family Road Trip in 0.9.0

Version 0.9.0 read formats 1 through 5 and wrote format 5. Each town keeps its previous 88 integer values in order, then appends ten star records, ten personal scores, ten best times in 30 Hz ticks and one deferred ticket balance. Existing towns start with School Bell Sprint available. The host derives every permit from completed courses and rejects duplicate landmarks and missing prerequisites on load. Scouting hides the owner's records and shows the actual buildings. The six new building IDs are 10 through 15.

Use one build across all players. A previous version needs the original backup. Keep the bot and planet files together with both account slots. [Road Trip rewards](FamilyRoadTrip.md) explain the new fields.

## The Simpsons NXT in 0.8.0

Version 0.8.0 read formats 1 through 4 and wrote format 4. The previous 82 town values keep their order. Six new values store the [Channel 6 edition, progress, held tickets and fallback mode](SpringfieldToday.md). Keep all players on the same build. The planet ledger, account slots and bot filenames are unchanged. Restore the backup if you need to reopen the game with v0.7.0.

## Dreamscapes in 0.7.0

The new backdrops are local presentation assets. They add no account, planet or bot fields. Keep using the existing format 3 saves from 0.6.0 and build the same release for every player.

## Krustyland in 0.6.0

This build reads formats 1, 2 and 3 and writes format 3 for both accounts and bots. A format 2 town retains its original 68 integers. The host appends 14 integers for tickets, three personal bests, three booth levels, three play counters, three star records and one best combo. A newly migrated town starts with zero tickets and level 1 at every booth. The planet ledger and existing save locations stay the same.

Completed rounds, prize purchases and upgrades update the host's in-memory town. They reach disk on the existing checkpoint schedule. Leaving during a round cancels that round even when a defending town temporarily keeps its seat on the host. A completed round stays on the account after normal sign-out. To return to an earlier build, close the host and restore the complete backup from before migration.

Test a copy of your 0.5.0 saves first. Compare the town, account, crew, ratings, homework, outposts and planet positions. Play a booth, note the ticket balance and quit normally. Restart and check that the stage record and tickets survived. Use the same release on every machine.

## Planet Springfield in 0.5.0

When upgrading from 0.4.0, keep both account slots and the bot JSON together. The first planet session assigns permanent home and site addresses. The host writes `SpringfieldPlanet.json` with each town's name, bot flag, site owner, shield, ownership revision and partial production minute. This file contains no passwords. Connection IDs, active battles and bookmarks are temporary. The host checks the planet file on startup, checkpoints it with the hourly full save, and writes pending planet changes at logout and normal shutdown.

The host verifies a temporary file before replacing the primary and keeps `SpringfieldPlanet.json.bak`. A damaged primary can recover from the backup. The next successful recovery write retains the damaged file with a `.rejected` suffix. A newer primary format or an unusable pair blocks hosting. Restore a matching backup of the entire folder while the game is closed. Removing both planet files starts a new land registry and loses ownership. Account, bot and planet files are separate checkpoints and can differ after a crash.

## Upgrading from 0.2.0 or 0.3.0

These releases used format 2. The 0.6.0 host imports them automatically. The town, unlocks, standings and homework remain with the host. A paused side run lasts for the current connection. Choosing a new destination starts a new attempt. Run Simpsons Setup in a fresh extraction. Use this build for the host and every client.

A raid lives in the host world until it finishes. A checkpoint during a raid includes the last settled ratings, crew and buildings, plus normal production and training. The battle clock, positions and temporary building damage stay in memory. An interrupted host session cannot resume a raid. A result already applied before a successful checkpoint stays with the saved towns.

If the attacker disconnects while the host stays up, the host records a retreat. If a defender disconnects, their town defends itself until the battle ends. Their account remains reserved during that time. After settlement the host releases the seat and flushes the account save. The disconnected defender can then sign in again. Bot progress still follows the host’s normal JSON checkpoint schedule.

## Upgrading from 0.1.0

The host migrates format 1 in memory. It creates an initial town from each player's normalized name or each bot's numeric ID. Existing credentials, adventure progression and rankings stay in place. A successful checkpoint in 0.12.0 writes format 8. Older builds cannot read the new format reliably. To roll back, stop the host and restore the entire saved backup to the previous build.

Each modern format requires one complete, valid town per record. The stable integer order follows `DreamTown::Fields`. The host rejects a missing town, a partial vector, a non-integer JSON entry or an invalid combination of plots and resources. The existing account integrity check covers the town data. The game will refuse to host if both account slots are unusable or an account slot uses a newer format.

## Recovery

For a damaged primary bot file, the host tries `PlayerBots.json.bak`. The next successful replacement retains the damaged primary as `PlayerBots.json.rejected`. If that filename already exists, move the rejected file to a safe backup location with the host stopped before retrying. A newer primary bot format, or a failure to read both bot snapshots, disables bot writes for the session. Temporary bots may appear in memory. Check the server log before continuing.

Accounts and bot JSON are separate checkpoints. A write failure or interruption between them can roll them back to different generations. Restore matching backups together. Joining clients cannot submit save payloads. Access to the host's own files still requires appropriate operating-system permissions.

## Verification on Windows

Run the `TheSimpsonsUE5.Accounts.Credentials` and `TheSimpsonsUE5.Towns.BotData` automation tests. Also use a disposable copy of a 0.1.0 save to verify an existing login, new buildings, training, a raid and the next restart. Check both participants' RP and inventories. Lower and then restore the bot count and check that the previously inactive towns return. Use separate Windows profiles when checking that joining clients do not receive save files.
