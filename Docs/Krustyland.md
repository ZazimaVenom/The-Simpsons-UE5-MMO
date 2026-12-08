# Krustyland Midway

[Watch the 15-second preview](Krustyland-preview.mp4) · [Open the park image](Krustyland.png)

![Krustyland with three booths and a prize counter](Krustyland.png)

The preview uses the widget's drawing commands, simulated rounds and project audio rendered outside Unreal. The records and wallet in the example belong to a demonstration profile.

## Your first visit

In **My Springfield**, press **K** or click the peach **Krustyland** button. No homework pages, buildings or entry fee are required. Leave the ranked queue first. A visit from another town returns you home.

Pick a booth with the mouse or the left and right arrows. Choose **Play Free** or press **Enter**. Every round lasts 30 seconds, including a one-second lead-in. Click a lane or press **1**, **2** or **3** from left to right. Repeated misses break the combo. Choose **End Round** and confirm to forfeit. The timer keeps running during confirmation.

| Booth | How to play | One star | Two stars | Three stars |
| --- | --- | ---: | ---: | ---: |
| Sideshow Balloons | Pop balloons and gold stars. Stars give double base points. Avoid the purple boxes. | 1,600 | 2,950 | 4,200 |
| Donut Drop | Pick a lane to activate the cart. Stay under the next donut as it reaches the bottom. | 1,250 | 2,350 | 3,500 |
| Itchy & Scratchy | Tap the window with Itchy the blue mouse. Leave Scratchy alone. | 900 | 1,700 | 2,450 |

Press **Enter** on the results screen to visit another booth. Use **K** or **Escape** from the park or results to go home. A paused adventure can still be resumed. An active round occupies the player until it ends or the player gives up.

## Tickets and the prize counter

A finished round with at least one star awards four tickets per star plus one for every complete 250 points, up to 12 score tickets. Each booth has its own upgrades. The game rounds the final payout to the nearest whole ticket and caps your balance at 9,999.

| Spend | What you receive |
| ---: | --- |
| 40 tickets | Level 2 at the selected booth, granting a 25% payout bonus |
| 85 tickets | Level 3 at that booth, granting a 50% total bonus |
| 30 tickets | $150 for your town |
| 45 tickets | 5 donuts for your town |

For example, earning 3,500 points at Donut Drop gives three stars and 24 tickets at level 1. At level 2 the same round pays 30, enough for a cash prize. The shop only completes a trade if the whole prize fits in the wallet. Arcade results have no effect on ranked RP. Giving up or losing the connection before the host settles the round awards nothing.

## Host rules

The host simulates the booths at 20 steps a second. Clients send a booth, a lane or a shop choice. Only the host computes scores and credits prizes. The start and final result use reliable messages. Intermediate snapshots contain the visible state and older frames are ignored. A player cannot start a race, travel to an adventure, change a plot or launch an invasion during a round. The town keeps producing resources and defending itself against raids. A defence already underway must finish before the player can start another round or shop.

Each booth shows the highest saved personal score among the connected players and active bot roster, sampled on entry and after a round. On ties, the alphabetically earlier name wins. Keep an eye on your own records across sessions. The live leader may change when someone leaves. Scouts cannot see ticket balances, play counts, booth levels or the rest of a rival's private arcade data.

| Project Settings → Game → The Simpsons NXT → Krustyland | Default | Range |
| --- | ---: | --- |
| Enable Midway | On | Turn off to close the park for everyone |
| Midway Bot Seconds | 3 | 1–300 seconds between batches |
| Midway Bot Batch | 4 | 0–32 new participants per batch. Zero reserves the park for humans. |
| Midway Snapshot Hz | 10 | 5–20 snapshots per second for the player in the round |

Bots choose a least-played booth, inspect visible prompts and use the same lane actions and rewards as people. Each bot has at least 90 seconds between starts. For small populations, the park can admit one bot or a third of the roster, whichever is greater. Bots in the park leave adventure counts and nearby sprites, then rejoin their paused level. They remain available as defenders. Their towns continue building, training and collecting. Bot purchases favour lower-level booths before cash and donuts.

## Upgrading

Use this build on the host and all clients. Run **Simpsons Setup** in the new project to import the panorama, icon sheet and adventure props. Keep a backup of the entire host save folder before the first launch. Read [Town saves and recovery](TownSaves.md) before moving saves. Only completed arcade progress is checkpointed. The host never resumes an interrupted round after restart.
