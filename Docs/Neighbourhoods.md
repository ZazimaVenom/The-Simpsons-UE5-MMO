# My Springfield

Sign in to start in **My Springfield**. Open **Build**, **Train** or **Rivals** to manage a 25-lot neighbourhood. Coming home pauses your adventure. A race search continues while you manage your town. The rest of the world keeps playing. Finish an active race before opening town.

**P** opens [Planet Springfield](Planet.md). Choose another town to raid for RP or claim a nearby resource base for income and reach.

| Control | Effect |
| --- | --- |
| Left click | Select a building or a vacant lot marked with a plus |
| Mouse wheel | Zoom around the pointer |
| Hold right mouse and drag | Pan while zoomed in |
| Middle click | Reset the map view |
| L or Dreams | Browse [optional adventures](WorldMap.md) |
| T or Escape | Return home from a side level or another menu |
| Resume | Continue an active run in this session |
| Leave | Confirm sign-out, or end the session if you are the host |
| Tab or Ladder | Open the shared standings |

## A first construction plan

You start with $520, 12 donuts, six recruits, a Simpsons house, a Kwik-E-Mart, Springfield Elementary and a treehouse. Their initial output is $43 and one donut every 30 seconds. Choose **Collect** to move the proceeds into your wallet. Storage fills up if you leave the proceeds uncollected.

For an early training route, place the comic shop for $155 and the bowling alley for $180. You can then train all three roles. A $130 donut shop leaves $55 for training. For a quicker upgrade path, spend $390 on the house first. The house sets the maximum level of every other building. Level 3 is the cap.

| Building | Cost | Benefit |
| --- | ---: | --- |
| Simpsons house | Included | Raises the upgrade limit and adds storage, income, housing and protection to adjacent lots |
| Kwik-E-Mart | $95 | Generates $25 per level each payout, plus a local power bonus |
| Springfield Elementary | $115 | Trains Pranksters and houses more crew |
| Lard Lad Donuts | $130 | Supplies donuts for specialist classes |
| Treehouse | $90 | Adds two crew spaces per level and protects nearby lots |
| Android’s Dungeon | $155 | Trains Brainiacs and earns cash |
| Springfield power plant | $210 | Expands storage and improves nearby shop production |
| Barney’s Bowlarama | $180 | Trains Mascots and earns cash |
| Springfield police station | $200 | Improves local defence |

Click a building to check its level, upgrade price and coverage. Yellow highlights show power and turquoise highlights show defence. Plants, treehouses and police stations reach up to two steps along the grid. Only the strongest local plant supplies a given shop. Cover bonuses have a cap.

**Move** transfers a building to a vacant lot for free. **Sell** asks for confirmation and returns half the total construction and upgrade cost, rounded down. You must keep the house, enough housing for all recruits and students, and a matching venue for each active class.

## Train a crew

The three classes can run at the same time. Each role has one training slot, even if you build several copies of its venue. Upgrading the best venue reduces the class time by four seconds per level above the first. The class reserves a housing space when it starts.

| Role | Venue | Starting price and duration | Best targets |
| --- | --- | --- | --- |
| Pranksters | Elementary school | $25, 16 seconds | Mart, donut shop, bowling alley |
| Brainiacs | Comic shop | $32 and 1 donut, 21 seconds | School, power plant, police station |
| Mascots | Bowling alley | $40 and 2 donuts, 25 seconds | House, treehouse, comic shop |

The map shows a sample of your crew walking the streets. The crew count in the header is the full roster.

## Live invasions

1. Open **Rivals** and scout an online player or an active bot. The directory shows six towns per page. Select an occupied lot to inspect its level, health and recommended specialist. You can still choose any entry point after selecting a lot.
2. Press **Start Invasion**. The clock starts on the host. Select Pranksters, Brainiacs or Mascots with **1**, **2** or **3**. Choose **Single** or **Group**. Click a turquoise **+** along the perimeter within 20 seconds. Missing the deadline counts as a retreat.
3. Reinforce from any of the 20 entry points. A group sends up to three of your selected role. You may deploy up to 12 crew in total, limited by your trained roster at the start. Fallen units still count toward the limit. Newly trained recruits become available for the next raid.
4. Hover over buildings to see health and defensive coverage. Click a building to rally your crew there for up to seven seconds. The rally becomes available again ten seconds after the order. Otherwise units move along streets, engage nearby guards and choose their own targets. Mascots draw defenders away from nearby recruits. The house, treehouses and police station respond automatically. Damaged defences respond more slowly.
5. **Take the Simpsons house or destroy at least half the occupied buildings**, rounded up. The town holds if time runs out, the attacking crew is exhausted with no reserves, or the attacker retreats. The default time limit is 100 seconds. **Escape** opens a retreat confirmation and the battle keeps running.
6. Inspect the final board, duration, building damage, surviving guards, invader losses, cash and RP before returning home or to Rivals. Use the wheel to zoom, right-drag to pan and middle-click to reset.

**Defending your town** — Up to four guards from your roster defend automatically, even during a side adventure. Press **V** to watch. If you are in an adventure, watching pauses it and returns you to town when you close the view. Use **Resume** to continue. Press **V** again to review the latest defence report. Both towns keep producing income and completing training. The host locks layout changes, new training orders, collection and ranked races for the duration of the battle.

**Rewards** — An attacking win earns $25 plus $5 per building destroyed, $10 extra for the house and up to a fifth of uncollected cash, capped at $75 taken from the defender. A successful defence earns $20. Wallet limits apply. The host deducts fallen attacking recruits. Survivors and reserves stay on the roster. Guards and buildings recover at the end. The normal ladder award is 20 RP to the winner and a 20 RP deduction from the loser, subject to rating limits.

Attacking drops your town shield and starts 75 seconds of recovery at settlement. A defender gets a shield for 150 seconds after a loss or 75 seconds after a hold. A five-minute truce between the two accounts applies in either direction and persists across reconnects while the host is running. If the attacker leaves the server, the host settles a retreat. A disconnected defender’s town finishes the battle before they can log back in.

## Host settings

Open **Project Settings → Game → The Simpsons UE5 → Neighbourhood**. Save before rebuilding the package.

| Setting | Default | Effect |
| --- | ---: | --- |
| Enable Town Raids | On | Allow invasions when ranked play is also on |
| Bots May Invade Players | On | Allow bots to target online humans |
| Invasion RP | 20 | Rating at stake per result |
| Invasion Seconds | 100 | Maximum raid duration, between 60 and 120 seconds |
| Bot Invasion Seconds | 8 | Delay between automated raid attempts across the entire host |
| Bot Management Seconds | 12 | Staggered interval for each bot to collect, plan construction and train |
| Bot Grace Seconds | 300 | Protect a player from bots after signing in or being targeted by a bot |
| Repeat Raid Seconds | 300 | Minimum interval between raids involving the same pair of towns |

Bots use the same building costs, resource limits, classes and contest rules as players. Their planner considers nearby power and cover, recruits replacements and upgrades buildings. With multiple bots, one in five automated attempts considers a human target first. The host falls back to an eligible bot if needed.

Owners earn income and finish training while connected, including during adventures. Human towns pause on logout after any active defence finishes. Active bots continue while the host runs. A restart restores saved timers. The host keeps pair truces and the login grace timer in memory. See [host saves and migration](TownSaves.md).

## Implementation and artwork

The neighbourhood is a native Slate screen in DreamWorld. Its isometric streets, selectable lots, coverage borders and animations are drawn on the client. The host stores one small record per owner and sends the current town plus a scouted layout when needed. While the screen is open, town updates replace that player’s regular adventure frames. The scouted layout omits earnings, wallet balances, training timers and career totals.

[The building sheet](../ArtSource/TownBuildings.png) and [the skyline](../ArtSource/TownSky.png) were generated for this expansion. The nine building images share one transparent texture. [TownManifest.json](../ArtSource/TownManifest.json) records each rectangle and both source hashes. The characters and props reuse the project’s cartridge artwork, including Bart, Fairy Lisa, the germ, Bartman, the airship, the mailbox and the homework page. Run **Simpsons Setup** to import the complete set.

The portable town and battle rules live in `DreamTown.h` and `DreamRaid.h`. The host uses `TownNetwork.cpp` and `RaidNetwork.cpp` to validate commands, schedule encounters and settle results. The snapshot codecs are `TownWire.h` and `RaidWire.h`. The two boards share `TownFootprints.h` for building placement and picking. `RaidBoard.cpp` handles animation and input, while `RaidUI.cpp` supplies the live controls and report.
