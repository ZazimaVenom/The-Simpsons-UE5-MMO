# Springfield and the world map

**My Springfield is home.** After Host & Play or Join Game, you arrive at your own neighbourhood. Build, collect, train and visit rivals here. The yellow **Dreams** button shows your page count. The green **Planet** button opens the shared territory map. The peach **Krustyland** button opens the [midway](Krustyland.md) and displays your ticket balance. The pink **Ladder** button shows your rating or an active race search.

The **Planet** tab opens [Planet Springfield](Planet.md). It is always available from home with **P**. The five adventure filters and their completion counts work independently.

## Dream Reels

Use the **R  Reels** button or press **R** to switch between the illustrated map and your album. Choose a numbered frame to see the large poster you earned and the next score goal. You can pick another destination directly from the album and use **Enter** to start it. Locked levels keep their normal prerequisites. [See the nine score targets](DreamReels.md).

## Choose a destination

Open the map with **L**. Click a marker or its caption, then use the large action button on the right. The preview shows the selected [panorama or compact scene](Dreamscapes.md), Bart’s form, the objective, how many bots are there and whether the page is already yours.

| Tab | Destinations |
| --- | --- |
| All levels | Windy World and all eight homework dreams |
| Springfield | Windy World |
| Superheroes | Bartman, Bartzilla City and Bartzilla Tower |
| Strange dreams | Bloodstream and both Temple of Maggie chapters |
| Itchy & Scratchy | Both rooms-and-tools adventures |

The fractions on the tabs count unlocked destinations. The page total counts the eight dreams. Windy World is the starting street, so it contributes to the first count only. The host updates the bot population every two seconds. Changing tabs filters the map while keeping Windy World visible as a shortcut.

- **Gold** marks your current selection. An animated page follows the selected open route.
- **Mint** marks a collected page. You can replay the level when the host permits it.
- **Locked** destinations can still be inspected. Click the **Show** button to select the named prerequisite.

### Your first page

Select the pink house in **Springfield** and choose **Play level**. Move right along Windy World, line up with a fluttering homework page and jump onto it. Choose a door with left or right. This unlocks the corresponding dream on the world map. Completing Bartzilla City, Temple of Maggie I or Itchy & Scratchy I also unlocks that story’s second act.

### Pause, resume and return

Press **T** or **Escape** during a side adventure to go home, or **L** to open the map. The host holds your position, health, score and remaining time. Your crew keeps training and your town keeps producing. Other players and bots continue playing.

**Resume** continues the paused run from town or the map. **Play**, **Replay** and **Restart** begin a fresh attempt and replace any paused one after the host accepts your choice. Each player can hold one paused run for the current connection. Signing out saves your town, unlocks, homework pages, score record and rating. Your next login starts at home with no suspended attempt.

After a result, press **Enter** for town, **L** for the map or **R** to retry if available. The default automatic return takes ten seconds. In **Project Settings → Game → The Simpsons NXT → Dreams**, set **Return To Town Seconds** to 0 to leave results up until you choose. The setting accepts 0 to 120 seconds and runs on the local client. **Enable Replay** is enforced by the host.

### Town defence

A live defence leaves your current adventure running until you press **V** or click **Watch Town Defence**. Watching pauses that adventure through the normal return-home route. Close the live view with **Escape**, then use **Resume** from home to return when ready. If you were already browsing the map or ladder, closing the view restores that screen. From town, **V** also reopens the most recent defence report during this session. Starting an invasion or being attacked cancels a pending race search.

### Ranked races

Use **Tab → Find a Rival**. You can return to town to manage your base or browse the map while queued. Cancel the search on the ladder, or launch or resume an adventure to leave the queue. A confirmed match takes priority. Active races prevent navigation to other levels and towns. When the race ends, you go home with the updated rating and access to your previous paused adventure.

## Keyboard reference

| Key | Effect |
| --- | --- |
| L | Open the map or return from the map to town |
| Q / E | Previous / next map tab |
| Left / Right | Previous / next destination in this tab |
| Enter | Start the selected available adventure, or return home from a result |
| T / Escape | Return home from a side level or menu. Escape also cancels sign-out |
| Tab | Open the ranked ladder or return from the ladder to town |
| R | Retry from a result when available |

## Project integration

The map is a full-screen native Slate view inside the same DreamWorld session. MainMenu remains the startup map. The host uses the same paused state for the town, map and ladder. A reliable snapshot supplies progress at sign-in and when changing destinations. The host checks unlocks, page ownership, race state and resume eligibility before starting a run. The regular adventure frame stream stays off while the player is home.

[DreamAtlas.png](../ArtSource/DreamAtlas.png) is an original generated landscape. Its landmarks provide positions for the clickable markers and animated branches. The stage previews, portraits and fluttering pages reuse existing game art. [WorldMapManifest.json](../ArtSource/WorldMapManifest.json) records the image hashes and landmark order. Run **Simpsons Setup** to import the art, including when upgrading an existing project.
