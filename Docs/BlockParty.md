# Springfield Block Party

[Watch the 36-second preview](The-Simpsons-NXT-Block-Party.mp4) · [Town controls](Neighbourhoods.md) · [Upgrade an existing host](TownSaves.md)

## Your first minute

Open **My Springfield → Train** and pick Penny. She costs $28, needs no donuts and trains at the Kwik-E-Mart you already own. Queue Buster at the treehouse while she trains. When the timers finish, look for Penny's teal uniform and Buster's orange cap on the streets. You now have five different roles ready and earn an extra $5 per payout.

You can spend your starting 12 donuts on land straight away. If you train Buster first, collect a payout to replace the donut he used. You can always train Penny with cash alone.

![The crew guide showing Sprinkle, her venue and her training shortcut, rendered offline](BlockParty.png)

## Buy more building space

Press **B → Expand Town** in the Springfield Exchange. Gold squares show occupied plots. Mint squares show the new streets. Choose **Expand**, check your remaining balance and select **Confirm**. **Cancel** backs out without spending donuts. All three purchases are permanent and belong to your town.

| District | Grid | New plots | Total plots | Price | Raid entry points |
| --- | --- | ---: | ---: | ---: | ---: |
| Starting neighbourhood | 5 × 5 | — | 25 | Included | 20 |
| The East End | 6 × 6 | 11 | 36 | 12 donuts | 24 |
| Evergreen Heights | 7 × 7 | 13 | 49 | 25 donuts | 28 |
| Greater Springfield | 8 × 8 | 15 | 64 | 45 donuts | 32 |

The full upgrade costs **82 donuts** and adds **39 buildable plots**. Each purchase opens the next east column and south row. Plot numbers and building locations stay fixed. The camera fits the larger district and the Build panel selects the first new plot when you return. Use the wheel to zoom in, right-drag to pan and middle-click to reset.

There is no house-level requirement for players. The host checks the balance, current district, town ownership and activity before accepting the order. Repeated confirmations for an earlier district cannot buy the next one. A larger town gives you space to build housing. Housing determines your crew limit.

## Meet the neighbourhood

Press **C** in town or **Crew Guide** in Train. Click a portrait or browse with **Left / Right**. Choose **Open Training** or press **Enter** to open that role's training panel. Starting prices and times below assume a level-one venue without perks.

| Raid key | Role | Training venue | Cash | Donuts | Time | Special move |
| --- | --- | --- | ---: | ---: | ---: | --- |
| 1 | Pranksters | Springfield Elementary | $25 | 0 | 16s | Shop Hop deals bonus damage to commercial sites. |
| 2 | Brainiacs | Android’s Dungeon | $32 | 1 | 21s | Pop Quiz targets schools, power, police, libraries and labs. |
| 3 | Mascots | Barney’s Bowlarama | $40 | 2 | 25s | Showtime draws guards away from teammates. |
| 4 | Sprinkle | Lard Lad Donuts | $38 | 2 | 22s | Donut Dash heals a wounded teammate nearby. |
| 5 | Sparky | Springfield Power Plant | $46 | 2 | 25s | Chain Reaction jumps to a second target. |
| 6 | Buster | Treehouse | $35 | 1 | 20s | Lights Out temporarily disables a defence or guard. |
| 7 | Penny | Kwik-E-Mart | $28 | 0 | 15s | Special Delivery lands two quick hits. |
| 8 | Taffy | Springfield Elementary | $30 | 1 | 17s | Bubble Trouble slows movement and attacks. |
| 9 | Otto Jr. | Barney’s Bowlarama | $44 | 2 | 24s | Pinball Roll hits targets near the first impact. |
| 0 | Dottie | Android’s Dungeon | $36 | 1 | 19s | Pep Rally boosts nearby teammates’ damage. |

Each role has its own queue. Taffy and the Pranksters can train together at the same school. Each student reserves one housing space. Upgrading a venue saves four seconds per level. Springfield Express saves another two. Keep a mix of ready roles for the cash bonus below.

| Different roles ready | Bonus every 30 seconds |
| ---: | ---: |
| 5–7 | $5 |
| 8–9 | $10 |
| 10 | $15 |

The highest applicable bonus pays once per cycle. Students count when they graduate. Use **Retire** and confirm to release one ready resident without a refund. The host protects your last ready recruit. Build housing or retire someone when you need room. The town can support up to 160 residents including students.

## Take the crew on the road

Scout a town from **Rivals** or choose a resource base on [Planet Springfield](Planet.md). Select a portrait or press the number above. Deploy one resident or a group of up to three at a turquoise plus. You have 20 seconds to make the first deployment and 12 places for the whole raid. A roster can include all ten roles.

Try a Mascot first, then send Sprinkle and Penny from the same street. Drop Dottie near them to boost the group. Click a building to rally them together. Against clustered targets, try Sparky and Otto Jr. Watch your own defence with **V**. Guards can also use their special moves.

![A simulated raid on a fully surveyed town with the new cast and 32 entrances, rendered offline](BlockPartyRaid.jpg)

Rival bots use the same training prices, abilities and land costs. They plan expansions once the house reaches level three, the town has two or fewer vacant plots and they can keep four donuts in reserve. They can keep building and training on the new land.

## Art and testing

The seven newcomers are original Springfield-themed characters. [Crew_Cast](../ArtSource/Crew_Cast.png) contains seven rows of eight poses with a shared foot alignment. The original three roles keep their existing artwork. [Crew_Green](../ArtSource/Crew_Green.png) is a new illustrated neighbourhood for the guide and land office. The editor imports both on setup. The optional vector source is in [cast.cjs](../Tools/CrewArt/cast.cjs). The game needs no art-generation tools to run.

The preview uses sample towns, offline animation and game drawing code. The raid image uses a scripted match and a substitute renderer for the board. [Validation](Validation.md) describes the automated checks and the Windows playtest.
