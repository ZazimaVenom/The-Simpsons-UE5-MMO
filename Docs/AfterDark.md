# Springfield After Dark

An order just came in for a pink donut with cherries. You've got six seconds. Homer is watching.

Press **Y** in **My Springfield** or choose **After Dark** next to the story strip. Pick a poster with the mouse or Left and Right, then press **Enter**. All seven events are free from your first visit. A short game lasts 45 seconds. **The Night Shift** runs all six in 90 seconds.

[Watch the 42-second preview with sound](The-Simpsons-NXT-After-Dark.mp4) · [Check your upgrade steps](TownSaves.md)

![After Dark event posters with the best score, next reward and star targets](AfterDark.png)

## How to play

Tap the numbered buttons on screen or use the number row. Each press is one action. The matching arrow controls are printed along the bottom of the board.

| Event | First move | One, two and three-star scores |
| --- | --- | --- |
| Rooftop Rush | Wait for the timing window. Press **1** to jump a chimney, **2** to duck a pigeon or **3** to trick off a ramp. | 1,000 · 2,150 · 3,200 |
| Sax Appeal | Play Lisa's lowest note when it reaches the coloured ring. Keys **1–4** follow the lanes from left to right. | 1,300 · 2,850 · 4,500 |
| Donut Duty | Read the order from left to right. Add **1** chocolate, **2** pink icing, **3** sprinkles or **4** cherries. Orders grow from three to five toppings. | 1,250 · 2,600 · 4,400 |
| Mr. Plow | Drive with the arrows. Pick up the starred drift and finish each six-by-four block for a bonus. | 1,250 · 2,450 · 4,150 |
| Maggie's UFO Shift | Move with Left and Right. Fly over a passenger, press Up to grab them, move above the pad and press Down to drop them off. | 1,000 · 2,050 · 3,600 |
| Marge's Encore | Watch the lights, then repeat the sequence with **1** couch, **2** TV, **3** sax and **4** pacifier. The sequence grows to five. | 800 · 1,600 · 2,500 |
| The Night Shift | Play the six events in table order for 15 seconds each. The next act appears in the side panel. Your score and streak travel with you. | 2,200 · 4,500 · 6,800 |

**Esc** during a round opens a confirmation. The host clock keeps running. Press **Esc** again to keep playing or **Enter** to give up that run. No entry fee or previous record is lost. On the results screen use **Enter** to retry, **Choose Event** to browse, or **T** to go home.

## Bring the rewards back to town

Each new star pays eight tickets. A first three-star clear pays 24. Your personal best determines which stars you already have, so a second identical score pays nothing. Spend tickets on decorations at the **Springfield Exchange** with **B** or trade them in **Krustyland** with **K**.

| Total stars | Town reward |
| ---: | --- |
| 6 | $5 extra on every town payout |
| 12 | One extra crew space |
| 18 | 25 bonus tickets |
| 21 | 50 more bonus tickets |

There are 243 tickets to earn across all seven events. A full wallet holds excess rewards in reserve and releases them as you spend. The records screen compares your best with connected players and configured active bots. The host refreshes that list on entry and after a completed round. Individual event scores do not affect the RP ladder.

## Hosting and saves

The same listen host runs each player's own round. Other people can play simultaneously and compete on score. The host accepts button inputs and calculates the timer, hits, star awards and town bonuses. A late press from a previous act cannot score in the next one. Closing the client mid-round discards the unfinished run.

Open **Project Settings → Game → The Simpsons NXT → Springfield After Dark**. The event switch defaults to on. The default scheduler invites up to two eligible bots every five seconds and gives them the same game rules, targets and bonuses. A batch size of zero stops new bot entries. The simulation takes 20 steps per second. The default private update rate is 12 frames per second, adjustable from 5 to 20. On high-latency connections a press can reach the host after the timing window. Check Sax Appeal with a remote client before changing these settings.

[Save format 9](TownSaves.md) keeps seven bests, seven play counts and any outstanding ticket award per town. Human saves remain on the host. Bots use the existing JSON checkpoint. Keep a backup before upgrading. All clients need the new build.

## Artwork, audio and checks

Three new illustrated PNG sheets contain six scenes. The fourth sheet holds 40 transparent icons, including the topping layers. The five family animation sheets come from Family Road Trip. The new soundtrack includes two original loops, four instrument notes and two result effects. The [score notes](../Tools/NightScore/README.md) explain how to reproduce the audio. The source for the icons is in [icons.cjs](../Tools/NightArt/icons.cjs).

The preview uses a sample player and simulated inputs. It cuts between games and uses the same C++ board and simulation with a separate renderer outside Unreal. [Validation](Validation.md) distinguishes the portable tests from the Windows editor, package and multiplayer checks.
