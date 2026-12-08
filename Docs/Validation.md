# Verification record

## 0.13.0 Springfield Block Party

[Captured output](PortableResults.txt) · [Player guide](BlockParty.md) · [Preview](The-Simpsons-NXT-Block-Party.mp4)

The portable suite ran from the project root with `sh Tools/Tests/verify-portable.sh`. The gameplay and network handlers are C++ from the plugin. The tests substitute local objects for Unreal, file services and network transport. The preview uses sample profiles and offline rendering.

| Area | Checks |
| --- | --- |
| Assets | 173 PNGs and 258 WAVs. All 56 crew poses have distinct pixels and an alpha border of at least 11 pixels. The packaged test checks the new cooked texture paths. The portable adapter exercises the missing-texture branches. |
| Town and shop | All 3 expansions, a 12-donut starting balance, stale requests, exact final cost and disabled purchases at maximum size. Moving the house and rallying to plot 64 succeeded. All 6,960 empty and occupied lot picking probes passed across four sizes and four zoom levels. |
| Training | 10 queues, the 160-resident cap, venue and retirement checks, 1,710 income comparisons, 1,500 guide frames, every training shortcut and 1,188,000 street samples. |
| Raids | 57,408 routes, 104 gate positions, 174 lot centres and 360 mixed encounters exercising every role and seven special effects. All seven specialists took a planet outpost together. Capture left RP unchanged. |
| Bots | In 1,800 simulated seconds, 1,000 towns resolved 9,687 raids with all ten roles represented and balanced RP. A separate growth run took 100 towns to 64 plots. |
| Saves and traffic | Account and bot migrations from formats 1–8, scout privacy and 65,536 owner snapshots. The largest town packet in that sample was 142 bytes. The 30,876 sampled crew battle frames averaged 136.1 bytes and peaked at 218 bytes. These are payload samples, excluding engine and transport overhead. |
| Host integration | 100 scripted seats and 1,000 bots ran for 120 simulated seconds in memory. This does not establish network capacity, frame rate or the number of real clients a machine can sustain. |

### Windows release checks still needed

1. Stop the host and back up the entire save folder. Open the new project with UE 5.8 and rebuild. Run **Simpsons Setup** once in this copy. Confirm the new crew and neighbourhood textures in Content/Simpsons/Art. Save and close the editor.
2. Run **VerifySetup.cmd** for Unreal automation including **TheSimpsonsUE5.Shop.Board**, then **PackageGame.cmd**. Confirm the archived login and texture check completes.
3. Start the packaged game twice. Host a test account and join with a different account over UDP. Spend the first 12 donuts on land. Verify 36 plots, zero donuts and the same starter buildings on both the home and scout screen. Try cancelling the next purchase. Test the next two districts on a funded copy of a town.
4. Queue Penny and Buster in parallel. Check timers, arrivals, retirement confirmation and guide shortcuts on both clients. Verify a visitor cannot see private timers. At 1280×720 and 1920×1080, check the Train buttons, pointer zoom, outer-lot selection and gate alignment.
5. Move a building to plot 64. Start a raid from the expanded perimeter, switch between the ten keys and watch on the defender. Check a planet capture too. Compare both rosters after settlement.
6. Close the host normally, reopen and sign in again. Confirm land, crew, balances and buildings persist. Repeat with a copy of a format 8 save. Keep the old backup for rollback.

## 0.12.0 Springfield After Dark

[Read the captured test output](PortableResults.txt) or run `sh Tools/Tests/verify-portable.sh` from the project root on Linux. The portable tests exercise C++ gameplay and host methods with local stand-ins for Unreal services. The [preview](The-Simpsons-NXT-After-Dark.mp4) shows simulated play and sample profiles drawn from the game board's C++ commands using Cairo. It is edited for length.

| Area | Portable results |
| --- | --- |
| Source inventory | 171 PNGs, 258 WAVs, 40 matching RPC declarations and implementations. Four new sheets hold six scenes and 40 transparent sprites. |
| Audio | Both original loops and six short cues passed metadata, checksum, beat, pitch and level checks. |
| Game rules | 3,360 complete runs cover every game, 21 attainable stars, idle and rapid inputs, deterministic replay and marathon changes. |
| Controls and artwork | 7,505 board frames and 354,008 hit probes cover lobby, active play, quit, results, blocked input, scaling, UV bounds and clipping. A portable geometry adapter ran 188 assertions from the editor test body at four aspect and scale combinations. |
| Game messages | The 7,207 sampled event frames averaged 21.5 bytes and peaked at 27 bytes. This excludes RPC headers, transport overhead, confirmations, town and other traffic. Clients were exercised at 5, 12 and 20 updates per second with stale, lost, damaged and out-of-order frames. |
| Saves | Account slots and bot records migrate from formats 1–7. Tests exercise all milestone rewards, full wallets, duplicate awards, disconnects, privacy and rejoining. |
| Shared play | Two owners played concurrent events in memory. A separate server scenario ran 100 scripted players and 1,000 bots for 120 simulated seconds. |
| Bot scheduling | A 180-second test with 1,000 bots completed 52 After Dark and 200 Krustyland rounds with other play active. A 480-second test with five bots completed four After Dark and eight Krustyland rounds despite only one shared arcade slot. |

### Still to verify in Windows and UE 5.8

1. With the host stopped, back up the complete save directory. Extract the new project to a fresh path, rebuild the editor modules and run **Simpsons Setup**. Save and close the editor. Run **VerifySetup.cmd**. Check all 17 Unreal tests, including **TheSimpsonsUE5.AfterDark.Board** and the imported-content test.
2. Run **PackageGame.cmd** and check its archived login test. Launch two processes from that same package. Choose **Host & Play** and **Join Game** with different test accounts. Verify that Y and the town button open the festival independently.
3. At 1280×720 and 1920×1080, test the three rooftop buttons, all four note lanes and both arrow-key movement games. Check mouse focus after switching windows. Listen for the downbeat and test the note timing on a remote client. Verify that the music toggle leaves effects available.
4. Finish The Night Shift, replay it and cancel a new attempt. Check that a score pays only for newly earned stars. Spend tickets, save normally and restart the host. Test a copy of an existing format 7 town to check old progress and new rewards together.
5. Confirm the second account can see the online record but no personal event history while scouting. Check the six-star payout and twelve-star crew slot. Disable the festival and check normal Krustyland, adventure, town and raid controls again.

Native compilation, Unreal automation, sound latency, cooking, account creation in the shipping executable and live UDP behavior remain unverified in this environment. The test counts below are historical.

## 0.11.0 Dream Reels

Read the [portable test log](PortableResults.txt). Run `sh Tools/Tests/verify-portable.sh` on Linux to repeat these checks. They use the C++ game rules and local adapters. The movie uses the real simulation, draw commands and music with an offline renderer and custom side panels. Native UE 5.8 compilation, Slate layout, cooking, packaged sign-in and live UDP play require Windows verification.

- Every one of the 101 legacy keys differs from every original pixel hash. Tests check the new dimensions, animation canvases, alpha margins, nine atlas regions and nine poster slots.
- All 27 score thresholds were reached over 1,350 digital-input trials. The flight cast and effects were sampled across 11,589 frames with a peak of 62 prop draws.
- The account and bot readers migrate formats 1–6. Snapshot tests cover all 64 feature flag sets, 512 reel masks and held-ticket values from 0 through 135. The tests cover privacy, rejoining, duplicate clears, first rewards, bots, full wallets, incomplete runs and ranked play.
- A server scenario runs 100 scripted seats and 1,000 bots for 120 simulated seconds. This measures data encoded by the game. It excludes Unreal and network transport overhead.

### Windows acceptance checks

1. Extract to a fresh folder. Back up live saves. Rebuild and run **Simpsons Setup**. Save and close the editor. **VerifySetup.cmd** should report 16 passing Unreal automation tests. The content test checks imported dimensions and filters. The map test also checks reel awards and duplicate clears.
2. Run **PackageGame.cmd** and inspect its packaged account verification. Host and join with different accounts from the same build. Keep test saves separate from live saves.
3. Open the map, press **R** and examine the locked album. Start Windy World, jump on the page, wait at the doors and reopen the map. Confirm the first illustration unlocks and waiting pays no extra tickets. Check **R**, the numbered slots, mouse and arrows at two resolutions.
4. Check the flight opponents in order, Homer Kong, the animated page, switches, stove and end panels. Compare the scrolling setting on and off. Review town, raids and Krustyland for correct orientation and clear edges.
5. Improve a record, spend tickets, restart after a successful save and check the album. Verify that a second account scouting the town cannot see private scores. Repeat with a backup copy of a version 6 host.

The remaining sections describe earlier builds.

## 0.10.0 Springfield Stories

The 0.10.0 run covered 153 PNGs, 250 WAV files, 40 RPC pairs, account and bot save migration, the campaign, shop and earlier modes. Run `sh Tools/Tests/verify-portable.sh` from the project directory on Linux to repeat the suite.

The host harness finished all 25 missions from a fresh town, then exercised a second career with Krustyland, Family Road Trip and level replays disabled. Tests also covered full towns, capped wallets, previous wins, 100 guidance paths, 675 journal states, 648 scaled targets and reward persistence. Shop tests covered all twelve products, their actual effects, visits, interrupted play, stale orders, repeated clicks, 50,000 layout commands and all 4,096 display encodings.

The harness runs game code through portable adapters. The video and PNG previews use an offline renderer. UnrealHeaderTool, MSVC, editor play, Win64 packaging, packaged sign-in and live multiplayer still require a Windows UE 5.8 installation.

### Windows acceptance checks for this build

1. Back up host saves. Rebuild in a fresh extraction, run Simpsons Setup, check the seven new images and save. Close the editor. Run **VerifySetup.cmd** and check for 16 passing tests including Quests.Board, Quests.Rewards and Shop.Board.
2. Run **PackageGame.cmd** and check its packaged sign-in report. Host from the archive and join with another account from the same build.
3. Press **Q**, start the first case and collect one payout. Check that the second mission appears and the reward arrives once. Follow the building prompt and verify the game waits for your choice before spending cash.
4. Press **B**. Buy an upgrade, check the changed town value and buy a decoration. Move it between spots and store it. Put it back, then scout from the second account and check that the decoration is visible and the owner's journal stays private.
5. Save, shut down cleanly and sign in again. Confirm that mission progress, inventory, display and balances survived. Repeat with a copy of your old saves. Test a full town and both wide and narrow windows.

The sections below record earlier releases. Their asset counts and test counts refer to those builds.

## 0.9.0 Family Road Trip

The 0.9.0 suite checked 146 PNGs and 250 WAVs, 38 RPC pairs, 400 clears across five runners and ten routes, the 60 character frames, course selection and results, owner records, star payouts, host rejoin, forged client stars and the new buildings. It exercises 100 bot towns starting with full lots, 675 pairs of building silhouettes, 3,840 hit cells and all 15 building IDs. Runner payload sizes exclude Unreal and network overhead.

The host tests use in-memory adapters. The preview uses a substitute renderer. No UnrealHeaderTool run, MSVC compile, Unreal Editor session, Windows cook, packaged login or live UDP session was available here.

### Windows acceptance checks

1. Back up host saves. Use a clean extraction and run Simpsons Setup to import the new artwork. Save and close the editor. Run VerifySetup.cmd and expect 13 automation passes, including TheSimpsonsUE5.Family.RoadTrip and TheSimpsonsUE5.Towns.PlotAlignment.
2. Run PackageGame.cmd and check the packaged login report. Start the archived game as a host. Use the same build in a second process and join with a different account.
3. Press F on both clients and start the same route together. Check movement, portrait swaps, checkpoints, three-star and one-star finishes, replay rewards, Escape, reconnect and town return. Test wide and narrow displays.
4. Buy the Library and move it. Check training and crew capacity. Complete all ten stops and place Channel 6 Studios. Scout from the second account and enter an invasion. Confirm the new lot icons and select buildings at different zoom levels.
5. After a successful host save and clean shutdown, sign in again. Check the buildings, cash, personal bests, bot activity and the older Bart's Nightmare adventures.

## 0.8.0 Hotfix 1

The Windows editor build reported 38 errors in the NXT menu automation test. UE 5.8's SlateRenderer header forward-declares a global `Rect`. A namespace import brought the menu rectangle into the same lookup, causing C2872 and the follow-on C2027, C2664, C2296 and C2297 errors. The test now qualifies the menu type and control functions explicitly.

The new regression test in [nxt_editor_test.py](../Tools/Tests/nxt_editor_test.py) compiles the production automation test body with a global `struct Rect;` declaration. The original failed on the ambiguity. The fix passed all 35 assertions. Both portable test runners include this check. The [portable run](PortableResults.txt) covers the updated source. It does not run MSVC or link Unreal. On Windows, rebuild SimpsonsUE5Editor and run VerifySetup.cmd after the project is set up.

## 0.8.0 The Simpsons NXT

The [portable run](PortableResults.txt) tests the production menu action and travel methods using in-memory substitutes. It covers both account tabs, host and join, duplicate requests, invalid inputs and clearing the password field. The drawing checks exercise 10,080 states and field and control bounds. The audio tests cover the new score, local settings, 12 optional slots, missing recordings and zero voice volume. Synthetic test inputs exercised the optional paths.

The daily tests cover 27 editions, 162 completion orders, first-day accounts, returning players, bot activity, midnight and backward clock changes, private snapshots, save migration and a full ticket wallet. Existing game, networking and economy tests run alongside them.

The menu video uses the same drawing header and score with a substitute renderer, cursor and editable text. The Channel 6 image uses simulated progress. Neither preview is native UE footage. No live network, Windows compiler, UnrealHeaderTool, UE editor or packaged binary was available here.

**Windows acceptance check**. Run Setup and VerifySetup.cmd in a fresh extraction. Check text entry and focus at 1280×720 and 1920×1080. Create a test host and a second client, leave and sign in again. Check music and motion settings after travelling. Open N on both clients and finish a story. Restart the host, confirm progress and inspect a neighbour for privacy. Rebuild with PackageGame.cmd and repeat on the archived executable. Use backup copies of old saves for migration tests.

## 0.7.0 Dreamscapes

See the [portable test log](PortableResults.txt) and [offline comparison](Dreamscapes-preview.mp4). The new C++ checks exercised 61,455 camera samples across all 15 actual image sizes. They check coverage, aspect ratio, both ends of the horizontal routes, the entire climb and roof stop, Bloodstream drift, room selection and the last page. The camera response was checked with 5, 12 and 30 updates per second at four display rates. The in-memory host check places two players at opposite edges of the cartoon rooms under both host settings.

The source checks verify the 126 PNGs and 246 WAVs, including 17 new images, their hashes, opaque backgrounds, masked tiles and packaging references. The existing **Simpsons.Setup.ImportedContent** editor test now also checks the resolution, texture mode and sampling of the new assets.

**Windows checks still needed.** Build and run VerifySetup.cmd on UE 5.8. Test both art settings in Standalone Game. Travel in both directions on the street, reach the tower roof, check tile and switch alignment in the two temples, and finish all eight cartoon rooms. Then run PackageGame.cmd and check the packaged game with a second client. The offline renderer does not exercise native Slate, GPU texture sampling, UnrealHeaderTool, the cooker or real sockets.

## 0.6.0 Krustyland

The [portable test log](PortableResults.txt) covers the current source. The previous release record below is retained for comparison. These checks use C++20 and Python on Linux. The host adapter calls the production controller and server methods with substitute containers, storage, synchronous RPC delivery and a controlled clock.

| Area | Result |
| --- | --- |
| Game logic | 15,000 simulated rounds across the three booths. Timing, skill choices, streaks and zero-input payouts checked. |
| Host integration | Keyboard play, simultaneous users, replay, disconnects, incoming defence, no payout for a disconnected defender, purchases, expired and duplicate commands, personal records, spectator privacy and rejoin checked. |
| Bot competition | 60 rounds with all three booths and upgrades. A separate 1,000-bot test finished 276 games while starting 240 outpost capture attempts. |
| Arcade clock and data | Tested 30, 60 and 120 Hz host loops and 5–20 Hz snapshot settings. The 108,360 sampled arcade frames averaged 16.70 bytes at 10 Hz. This excludes RPC, transport, town updates, other gameplay traffic and one-off messages. |
| Progress | Account slot migration and recovery, all 68 legacy town fields, 80,000 simulated shopping turns and failed purchases checked. |
| Adventure presentation | Nine walkthroughs across 3,863 frames. Tested all nine adventure sprite regions, switch states, boss feedback and helper progression. |
| Asset and source checks | Verified the 109 PNGs and 246 WAVs, crop bounds, 33 RPC declarations and definitions, settings, cook paths and packaging test list. |

The park preview uses an offline drawing harness and simulated inputs. The Unreal Editor, UnrealHeaderTool, Windows toolchain, real sockets and packaged build were unavailable. The included Windows checks and manual playtest remain necessary.

## 0.5.0 Hotfix 2

The portable suite now includes `packaged_login_test.py` and `packaged_slots_test.py`. The menu test compiles the actual Connect method without package filesystem APIs. It checks both account modes, host travel, the configured join endpoint, input validation, repeat clicks and missing game instance errors. The second test exercises the actual verification, A/B slot choice, flush, re-open, cleanup and failure paths with in-memory storage and substitute platform, account and cryptography methods. The separate credential suite checks the portable authentication code.

The [Windows archive check](PackagedLogin.md) is included for a real Win64 run. It must be run on the new build. Unreal Engine, Windows PowerShell, Windows CNG and a real listen-server session were unavailable here.

## 0.5.0 Hotfix 1

A C++20 test harness with an inherited Slate Tag member reproduced the shadowing errors in both original board sources. The fixed sources compiled with GCC shadow warnings treated as errors. The planet harness passed 715 pointer checks, and the raid harness passed all 20 entry points and 25 building centres. The complete portable suite passed again. The harness uses substitute Slate types. Rebuild the editor target on Windows to confirm the actual MSVC build, including the Windows account headers.

## Earlier 0.5.0 source checks

The 0.5.0 release suite ran on Linux with g++ and Python. The original cartridge extraction checks below come from the previous releases. The current checks verified the included asset files against their manifests. Unreal Engine, UnrealHeaderTool, the Win64 toolchain and a running game client were unavailable. No engine build, editor viewport, packaged executable or network benchmark has been certified.

| Check | Observed result |
| --- | --- |
| Cartridge graphics | Regenerating from the uploaded ZIP reproduced the dimensions, color modes and pixel hashes of every one of the 101 PNGs. There are 90 distinct pixel hashes. |
| Cartridge sound | Independent renders from the ZIP and raw dump matched all 246 WAV hashes. The manifest check confirmed 16 music commands and 230 non-silent effects, 32 kHz stereo PCM, 1,379.10 seconds total. |
| Adventure simulation | 7,200,000 model updates at 20 Hz. Every one of the 1,000 bots collected eight pages. |
| Population scheduling | In a separate 600-second test at 30 Hz using the same per-zone limits and rest timing, all 1,000 finished every zone, with 24–31 finishes each. Across all nine zones, counts ranged from 96 to 113. This scenario excluded ranked reallocations. |
| Ranked and cooperative rules | Mirrored races, assists, door selection, timeout, unlocks, page masks, restore round trips and replay checks passed. |
| Snapshot codec | 5,000 cases with round trips, truncation, corruption handling and signed integer bounds passed. The largest observed stress case was 471 bytes. |
| Server methods | An in-memory test compiled the actual Pair, FinishMatch, Schedule, Simulate and SendFrames method bodies with stand-ins for Unreal containers, time, controllers and network delivery. It ran 100 scripted player seats with 1,000 bots over 120 seconds. It exercised all three matchup types, observed 53 decisive matches and balanced RP. All 144,000 snapshots decoded, with a mean of 181 bytes and peak of 206 bytes for this scenario. These figures exclude UE, transport, connection, reliable message and other replication overhead. |
| World map and home | The production controller, admission, map navigation and host methods ran with synchronous in-memory adapters. The tests covered initial town login for new and returning players, five tabs, all nine destinations, disabled replays, door unlocks, live counts, resume, result timeouts, matchmaking from town and cleanup. |
| Town art | Both generated source hashes and pixel dimensions matched. All nine atlas rectangles matched the runtime constants. Tests fitted the actual ground pixels to the street axes and checked the round tree base separately. All 243 neighbouring sprite combinations and 2,304 hit-mask cells passed. The [offline board preview](Springfield_Invasion_Preview.png) uses the project art and draw calls with a substitute renderer. It shows the board alone and can differ from an Unreal viewport. |
| Town selection and browsing | All 25 plot centres and nearby offsets passed on empty and filled maps at three zoom levels. The directory delivered 1,099 distinct rival towns across 184 pages and adjusted when the eligible population shrank. |
| Town simulation | In an accelerated 1,800-second test, all 1,000 owners raided another town. Across 10,034 battles there were 7,446 attacker wins and 2,588 holds. RP balanced. 995 owners reached house level 3 during the test. All 1,000 reached level 3 after a recovery period. The stress schedule is faster than the default host cadence. Another 50,000 malformed or random requests exercised the shared command rules. |
| Town network payload | 12,000 snapshots round-tripped at an average of 69.8 bytes per town before RPC and transport overhead. Corrupt, truncated and oversized messages were rejected. |
| Live invasion rules | In 1,000 separate mixed-strength battles, attackers won 523 times and defenders held 477 times. Of the 523 wins, 326 came from taking the house and 197 from destroying half the town. Battles lasted 7.5–49.6 seconds in this sample. The route test covers all 6,000 gate, slot and destination combinations. |
| Raid snapshots | All 19,892 snapshots passed round trips, averaging 80.1 bytes before RPC and transport overhead. The measured range was 44–187 bytes. At 5 Hz the mean payload was about 401 bytes/s for each participant, excluding normal town and adventure traffic. Tests include all four endings, missing bytes and corrupt data. |
| Invasion controls | Checked 20 distinct entry points and 25 building centres, pointer zoom, spectator restrictions, hotkeys, retreat confirmation, first deployment deadline, clock, late messages and returning to a paused adventure. |
| Invasion host | The in-memory host exercised player and bot encounters, a 12-battle concurrency peak, bot grace, double disconnects, single settlement, rejoining, stale commands and race exclusion. No actual network load was generated. |
| Host town methods | An in-memory adapter exercised the actual RPC handlers and host methods. Checks included changed lots, wrong targets, duplicate commands, bot and player opponents, score changes, race handoff, and timer boundaries at 75, 150 and 300 seconds. These tests use stand-ins for UE delivery and time. |
| Credentials | Portable code passed known password and challenge vectors, incorrect passwords, altered proof bytes, replay, registration envelope and memory wipe checks with an OpenSSL test adapter. The shipping implementation uses Windows CNG. |
| Planet geography | Tested address uniqueness, inverse lookups and two-way reach across one million town and site pairs. The separate population test checked 10,512 slots, six themes, three tiers and deterministic layouts. No live connections were used. |
| Planet capture | 512 starter and 512 veteran battles succeeded. The longest lasted 38.4 seconds. Separate tests rejected 89.96% damage, accepted 90% and checked that taking the house alone does not bypass the objective. |
| Shared planet | The in-memory host grew from 1,000 to 10,000 bots with three player accounts. A sweep of the 1,003-town map found at most 93 visible markers per region. Tests covered scouting, stale identities, rejoining, simultaneous claims, separate shields, income, transfer, release, offline pauses and balanced town RP. |
| Bot expansion | In the 1,000-bot scenario there were 240 capture attempts with a peak of 51 simultaneous fights. At the end 225 bots held 225 posts. The host scenario also passed address and undefined-behaviour sanitizers with leak scanning disabled. |
| Planet persistence | A supplemental run of the ledger logic on Linux with substitute JSON and filesystem APIs checked 10,000 slots, payout remainders, corruption checks, fallback, future-format rejection and client write refusal. The Windows replacement path still needs the engine test. |
| Planet art | Both new file hashes, raw pixels, all nine UV regions and six landmark names checked against the manifest. The board's stand-in test checked 715 marker hits over six zoom levels and five display scales, plus projection, dragging and wheel movement. The [offline board preview](Planet_Springfield_Preview.png) uses a substitute renderer. Actual Slate font metrics, blending, DPI scaling and frame rate may differ. |
| Source consistency | Project and plugin descriptors, module files, generated header order, 29 RPC declarations with implementations, default settings, frame sets, imported source names and cook path checked. |

Separate address and undefined-behaviour sanitizer passes exercised live combat, the raid codec, the host and menu navigation with leak checking disabled. [Raw portable results](PortableResults.txt) record a final release-tree run. Timing from that test is specific to the test machine.

To reproduce the portable suite under Linux, install a C++20 compiler, OpenSSL development headers, Python 3.10 or later and Pillow. From the project folder run `sh Tools/Tests/verify-portable.sh`. Windows users can run `Tools\Tests\sim-test.cmd` from a Visual Studio x64 Native Tools prompt to exercise the adventure, town and snapshot code. Optional graphics and audio regeneration instructions are in their respective Tools folders.

## Tests still required in Unreal 5.8

Use a test directory and separate Windows accounts or computers to verify storage separation. Do not use a valuable password.

1. Open the project and build both modules. Run **Simpsons Setup** and check the import summary. Verify the material is unlit, two-sided and masked. Open both maps, confirm the GameMode overrides, then reopen MainMenu. Run setup twice and ensure saved content is reused.
2. Save and close the editor. Run **VerifySetup.cmd**. It builds the editor and looks for successful results for `Simpsons.Setup.ImportedContent`, `TheSimpsonsUE5.Accounts.Credentials`, `TheSimpsonsUE5.Towns.BotData`, `TheSimpsonsUE5.WorldMap.Layout`, `TheSimpsonsUE5.Towns.LiveInvasion`, `TheSimpsonsUE5.Towns.PlotAlignment`, `TheSimpsonsUE5.Invasions.Board`, `TheSimpsonsUE5.Planet.Board`, `TheSimpsonsUE5.Planet.Ledger`, `TheSimpsonsUE5.Midway.Board`, `TheSimpsonsUE5.Today.Board` and `TheSimpsonsUE5.NXT.Menu` under `Saved/Automation`. Review compiler and test logs on failure.
3. Run **PackageGame.cmd**. Start the packaged host and a joining client from the same build. Confirm the title screen, hidden server address, cursor, creation, correct sign-in, wrong-password rejection, duplicate-name rejection and second-session rejection.
4. Check the host's game port with `Get-NetUDPEndpoint -LocalPort 7779` in PowerShell. Repeat with a different port after setting it on both builds. Try a second host on the same port with a different save directory. It should report a bind error, with no automatic move to another port.
5. Confirm that both players start in their own towns with the correct page counts. Press L on both clients and launch Windy World. Check both characters see one another on the street. Compare the street with ArtSource/HD_Street.png. In classic mode compare with ArtSource/Street.png. Check that the character is upright and the camera looks down. Inspect all nine areas at 16:9, 4:3 and a narrow window. Test input after clicking panels, sound loop transitions, directional changes, objective hints, page pickup, doors, failure, replay and the final grade.
6. Test locked-level denial, the 2-second census, nearby assists and ranked matchmaking. Test a player pair, the bot fallback and a disconnect forfeit. Check standings, RP and return to town. Resume a previously paused stage. Verify a client cannot submit a score or switch levels while ranked.
7. Temporarily set the player limit to 2. Confirm the host plus one client can sign in and a third is denied. Test a simultaneous join. Temporarily lower the autosave interval to 60 seconds. Let two saves finish, then exit normally. Restart the host and confirm profiles, bot positions and ratings. Restore the defaults afterward.
8. Back up the host saves and follow the [recovery checklist](../Tools/AuthTests/README.md) with disposable copies. Test a damaged bot file and the previous-generation backup. Verify a joining client has no new account or bot files. Check that lowering and raising the bot count preserves inactive IDs.
9. On a disposable copy of 0.1.0 host saves, sign in with a previous account. Check its RP and page unlocks. Press T, select a vacant plot and build the comic shop. Check zoom, right-drag and reset. Move the shop, start a Brainiac class, confirm that selling the last active venue is blocked, then collect a payout and upgrade the house when affordable.
10. With two clients, visit the other town. Verify a changed building cannot be attacked from an outdated selection. Press Start Invasion and verify the clock begins without changing either rating. Deploy by clicking two different turquoise pads, switch roles and rally to the house. Press V on the defender. Compare both boards, the outcome, shared RP, cash, shield and rematch delay. Check the timer and retreat with confirmation. Test the defender closing and reopening the live view. Try each participant disconnecting separately. Confirm surviving attackers return, only fallen attackers need replacements and the defending buildings recover. Compare a bot town before and after several planning cycles. Disable bot attacks on humans and check that bots still compete with one another.
11. Exit and restart. Verify the buildings, crew, timer values and standings for both players and bots. Confirm both clients can return to their adventures and rejoin a ranked race. See the [save checklist](TownSaves.md).
12. Test every world map tab by mouse and keyboard. Verify pin alignment, previews and bot counts on different aspect ratios. Inspect a locked destination and use Show to display its prerequisite. Verify that a denied selection leaves a paused run intact. Compare location, HP and elapsed time after returning home, training a recruit and resuming. Verify normal completion, retry, the timed home transition and setting the delay to zero.
13. Build or visit all nine building types and check the signs, base corners and selection outlines against the roads. Inspect the house, mart, school and treehouse at default and maximum zoom. Pan, select a rear building and check the same layout in a live invasion. Test at 16:9, 4:3 and ultrawide with Windows DPI scaling.
14. Use two clients on the same host. Press **P** at zero pages, then try the town shortcut and adventure map tab. Find each other by coordinates. Compare names, flags and zoomed hit targets on both screens. Verify dragging, WASD, Home, a negative coordinate jump, filters, bookmarks and the enlarged scout. Test an empty location and an offline town.
15. Scout the same free post twice and try to start both battles. Only one crew should enter. Check the first deployment deadline, retreat and a capture at 90%. Confirm both views agree on ownership and that the next minute pays the winner. Watch for the shield to expire, transfer the post and verify payout changes. Test a town invasion separately for RP. Verify a bot can compete after grace expires.
16. Close and restart the host with a disposable save. Check identical coordinates, shields, holdings and partial minutes. Change bot count down and back up. On a copy, damage only the primary planet ledger, verify backup recovery, then verify hosting stops with two broken copies. Restore the original test files.
17. Before considering public access, review transport authentication, registration abuse, player privacy and save permissions. Load-test actual remote clients with packet delay and loss. Profile CPU, memory, stalls on checkpoint, upstream traffic and reconnect behaviour. The in-memory results do not establish safe public deployment or a live concurrency limit.

18. Press K on a new account. Play all three booths with clicks and the number keys, including a double-click and a cancelled quit. Check target alignment, stars, timer, audio, animation, leaderboard and paid ticket count. Play on a remote client with network emulation. Verify the HUD and clickable areas at different window sizes.
19. Buy a booth upgrade and trade for each prize. Check the balance after restarting the host. Inspect a neighbour from town and the planet. Test an incoming raid during a round, including a disconnected defender. Disable the park and then just the bot batch in separate sessions. Confirm normal towns, adventures and invasions keep working.
20. Inspect all nine adventures for new unlit props, especially a car in Windy World, temple switches, Bloodstream helpers and the final Itchy & Scratchy stove. Check the original artwork stays visible and transitions between rooms have no stale draw calls.
