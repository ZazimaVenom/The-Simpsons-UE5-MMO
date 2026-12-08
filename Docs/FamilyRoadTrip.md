# Family Road Trip

**Press F in My Springfield.** Pick a route, choose a family member and press **Enter**. You can change runners in midair. Try launching Bart from a spring, taking the high donut trail, then switching to Marge for the landing.

[Watch 46 seconds of gameplay highlights](NXT-Family-Road-Trip.mp4) · [Town construction](Neighbourhoods.md) · [Save upgrades](TownSaves.md)

![Family Road Trip selection with the first four stops cleared](FamilyRoadTrip.png)

## Meet the runners

| Key | Runner | How to use the ability |
| --- | --- | --- |
| 1 | Bart | Jump again in midair with Space or J. Land before using another double jump. |
| 2 | Homer | Press J to dash in the facing direction. Time it to pass through a cluster of hazards. |
| 3 | Marge | Hold J on the way down to glide across a gap. Let go to drop onto a lift. |
| 4 | Lisa | Press J to stun patrol robots and electrical hazards for three seconds. Jump over cones. |
| 5 | Maggie | Press J for a two-second bubble. It protects against contact damage. Watch for gaps. |

Use **A / D** or the arrow keys to move and **Space**, **W** or **Up** to jump. Select a character with a number key or click their portrait. Changing runners ends the active power and keeps the cooldown. Every course is possible with a single family member.

You have four hearts and three minutes. Cross the pink flags to set checkpoints. Moving lifts carry you up and down, shuttles move sideways and red springs launch you automatically. Press Escape for the leave prompt. The host clock keeps running. Confirm to abandon this attempt or cancel to keep playing. After a result, R retries, Enter advances after a win or retries a loss, and Escape opens the routes. Press Escape or F from the route screen to go home.

![Homer on Monorail Rush](MonorailRush.png)

## Bring a piece of each stop home

Finish once to unlock the next route. One star earns the building permit even when you miss par or skip donuts. Select a vacant lot in **Build → Road Trip**. The host only charges cash when you place a building. Towns start with 25 lots and the original nine building types. [Expand Town](BlockParty.md) opens up to 64 lots. Each new landmark has its own artwork, one site per town and up to three levels. Move it for free or sell it for half the total investment. Selling keeps the permit.

| Stop | Scenery | Donuts | Par | First win |
| --- | --- | ---: | ---: | --- |
| 01 · School Bell Sprint | Springfield Elementary | 10 of 16 | 23 s | Springfield Library |
| 02 · Monorail Rush | City Hall and the elevated railway | 11 of 17 | 24 s | Monorail Station |
| 03 · Sector 7-G | A glowing river at dusk | 11 of 18 | 26 s | Burns Research Lab |
| 04 · Krusty's Boardwalk | A seaside funfair at sunset | 11 of 18 | 25 s | Krusty Burger |
| 05 · Gorge Crossing | A high railway trestle | 11 of 18 | 25 s | Springfield Observatory |
| 06 · Detention Dash | A snowy schoolyard | 14 of 22 | 30 s | Library income bonus |
| 07 · Last Train Home | A rainy night by the diner | 14 of 22 | 29 s | Station income bonus |
| 08 · Night Shift | A rainbow over the plant | 14 of 23 | 32 s | Lab income bonus |
| 09 · Pier Pandemonium | Fireworks over Krustyland | 14 of 22 | 30 s | Burger income bonus |
| 10 · Beyond the Gorge | A waterfall and rope bridge | 15 of 24 | 30 s | Observatory income bonus and Channel 6 Studios |

The five encore bonuses each add **$6 per building level every 30 seconds**. They also apply if you build later. Placing a new landmark never removes or replaces a player's existing building.

| Landmark | Price | Town benefit |
| --- | ---: | --- |
| Springfield Library | $110 | Adds one crew space and removes two seconds from Brainiac training per level. You still need the comic shop for training. |
| Monorail Station | $165 | Each level earns $14 plus $3 per occupied adjacent lot. Try an intersection with four neighbours. |
| Burns Research Lab | $230 | Each level produces $8 and a donut. It powers adjacent businesses. Only the strongest local supply counts. |
| Krusty Burger | $190 | Each level pays $19 and a donut. Local power adds $4 per power point. |
| Springfield Observatory | $245 | Each level pays $6. It watches three steps in every street direction and responds during an invasion. |
| Channel 6 Studios | $320 | Each level pays $12 plus $6 per different district landmark standing in town. With all five, a level 3 studio earns $126 per payout. |

## Stars and records

Earn one star for a finish, another for collecting the listed donut target, and another for finishing at or below par. Score, fastest clear and best star count are independent records. Improve from one star to three and receive 20 more Krustyland tickets. Repeating a three-star run pays no extra tickets. The total across all ten courses is 300. If the ticket wallet fills, the host holds the excess and releases it when you spend tickets. Course donuts are pickups for the score and star target. Successful runs also advance today's adventure story. The ranked ladder still uses its own races and invasions.

## The shared host

The host runs the courses at 30 steps per second. Players send controls and hero changes. Each player can see up to three nearby runners on the same route. These runners have their own pickups, health and records. They cannot take your collectibles or push you into a gap. The host pauses an existing Bart's Nightmare run while you are away. Leave a ranked queue or finish a current invasion before starting a new course.

In **Project Settings → Game → The Simpsons NXT → Family Road Trip**, enable the mode, choose 5–20 snapshots per second (default 12), and set the active bot limit from 0 to 128 (default 20). These runners come from the existing bot population. A limit of zero leaves the courses to people. Bots earn the same permits, pay the same costs, and can sell a duplicate building to free a lot if the replacement purchase succeeds.

Completed records are part of each host account or bot town. An in-progress attempt and its checkpoint flags are temporary. The host's regular save interval still applies. Back up the entire host save directory before upgrading. See [Town saves](TownSaves.md).

## How the preview was made

The video and images use the C++ gameplay and drawing routines with an offline renderer, simulated input and the project's music and effects. Font measurements, timing and audio mixing can differ in Unreal. The six new landmark illustrations, ten panoramas and prop atlas are new artwork. The runner sheets come from a custom vector animation rig. See [the project scope](Scope.md) and [test record](Validation.md) for the remaining Windows checks.
