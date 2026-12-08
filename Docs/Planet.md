# Planet Springfield

**Press P from My Springfield** or select **Planet** on the world map. You can do this with zero homework pages. Everyone connected to this host shares the same land. Your town remains your home, and **L** still opens the nine side adventures.

![Planet Springfield board with Lard Lad Donut Works selected](Planet_Springfield_Preview.png)

[Watch the six-second board preview](Planet_Springfield_Preview.mp4)

This sample shows the board drawn offline from the game's artwork and drawing code. The full game adds the surrounding search, ownership and action panels. The stars, clouds, UFO and other effects animate locally. Their positions have no effect on which hex you select.

## Your first capture

1. Choose **Find → Unclaimed territory**. The host searches within reach, starting with the easier garrisons. If they are taken, try **Challenge an owner** or visit a rival town.
2. Select **Scout**. Check the exact garrison layout, your crew and the site's income. **Enlarge** opens a closer view. Look for a street that lets your crew reach several buildings quickly.
3. Choose **Capture**. Pick a [crew type](BlockParty.md) with **1–9** or **0**, then deploy on a turquoise **+** within 20 seconds. Click a building to rally. Damage must reach **90% of the combined starting health of all buildings** before the clock runs out. Taking the house alone will not win a post.
4. Open **My Turf** to see your holdings. Return with **T** and use **Collect** in town after the first minute. Make space in storage if full. Replenish your crew in **Train** before another fight.

A capture awards territory and income. Recruits can be lost and the crew must recover. A rival can take the post after its shield expires, even when its owner is offline. Every challenge starts against the site's own garrison. The host locks a contested site to one battle, checks ownership again at settlement and discards stale scout reports. Releasing a post takes confirmation and gives up both reach and production.

For ranked play, select a live player or bot town. **Scout** opens its town layout. **Invade** starts the existing [town battle](Neighbourhoods.md#live-invasions). Capture the house or destroy half of its occupied buildings for the configured RP stake. Offline homes keep their place and cannot be invaded. Town invasions retain their own shield and rematch rules.

## Navigate

| Control | Result |
| --- | --- |
| Drag or WASD | Move around the curved hex grid |
| Wheel or zoom buttons | Zoom between 90% and 240% |
| Home | Centre on your town |
| X and Y, then Jump | Visit signed map coordinates. These are axial hex coordinates. |
| Find | Cycle through player towns, bot towns, reachable unclaimed sites, rival holdings or your own posts |
| My Turf | Review your holdings, income and reach |
| Saved | Revisit up to 24 places during this connection |
| P, T or Escape | Close the planet |
| L or Tab | Open adventures or the ladder |

You can filter the map by players, bots, resource bases, frontier sites, your holdings or saved places. The selection panel displays the actual range, owner, shield and availability. A point beyond the visible horizon comes into view as you pan. The map is a projected 2D board. Its geography has an expanding outer edge.

## Where to expand

Your home reaches six hexes. Each captured site extends your options from its own position. Distances affect territory capture. You can find and raid an eligible town anywhere on the planet.

| Site | Tier 1 income per minute | Reach |
| --- | --- | --- |
| Lard Lad Donut Works | $10 and 2 donuts | 4 |
| Duff Brewery | $48 | 4 |
| Krusty Burger Depot | $28 and 1 donut | 4 |
| Burns Power Annex | $32 | 6 |
| Channel 6 Relay | $16 | 7 |
| Kang & Kodos Landing | $18 and 1 donut | 6 |

Each district's central post reaches at least five hexes. Tier 2 pays 1.5 times the cash. Tier 3 doubles both cash and donuts. Income goes to the owner's uncollected town balance, up to the usual storage limits. The production timer pauses when the owner is offline. Shields continue counting down while the server is running.

## Host settings and growth

Under **Project Settings → Game → The Simpsons NXT**, change the following settings before starting the host.

| Setting | Default | Effect |
| --- | --- | --- |
| Planet Claim Limit | 5 | Maximum outposts per owner, from 1 to 20. Lowering the limit preserves existing holdings. |
| Planet Protection Seconds | 180 | Shield after a capture, from 30 to 3,600 seconds |
| Planet Bot Seconds | 2 | Interval between host-wide batches of bot decisions, from 1 to 600 seconds |

Town raids must be enabled for captures. The existing bot invasion switch and grace period also apply to bot challenges against human owners. Bots spend their real crew and use the same battle simulation and cooldowns. They cannot open another battle while racing or raiding.

Every registered town adds one permanent home and one capturable site. Existing player profiles and active bots receive addresses when upgrading. Slots grow outwards in districts of four. Returning players and reactivated bots reuse their addresses. A nearby tier 1 site can already be occupied. There is no reserved owner. The address generator supports up to one million registered town slots. This is a layout bound. Actual host capacity depends on the machine and network. The default configuration remains 100 simultaneous players and 1,000 active bots.

The server sends public markers for the current region, skips unchanged views and coalesces rapid camera requests. A scout requests a detailed layout. Settlement, shields, RP, income and eligibility are checked on the host. Bookmarks and visual effects stay local. See [save and recovery](TownSaves.md) before moving your game.
