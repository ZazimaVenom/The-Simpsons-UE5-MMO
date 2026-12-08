# Scope and fidelity

This C++ multiplayer adaptation builds on the 0.1.0 project and the US SNES cartridge supplied for it. The project does not execute the SNES game as its runtime. The source archive deliberately omits the cartridge image, Unreal binaries, personal files, user saves and generated editor packages.

## Original data

The extractor checked a 1,048,576-byte LoROM with an internal checksum of 0x6952 and SHA-256 `f0d98e9061d0f6a193bb856de8a592f336dada97c41966e8d03119ba97465413`. It ran selected original loading routines and reconstructed backgrounds and sprites from tile maps, object memory and palettes. The original asset set contained 101 PNG files with 90 unique pixel hashes, including aliases, repeated first poses and a generated white material texture. The included sound program renders comprise 16 music commands and 230 audible sound effects. The current build uses new artwork for all 101 image keys. It retains the audio set. Gameplay uses a selection of those cues.

Tools/Art/OriginalInventory.json and the audio manifest record the original files. ArtSource/ArtManifest.json identifies the 115 Dream Reels images. The generated expansion artwork includes two town images, an adventure map, the planet background and its nine-sprite sheet, the adventure prop sheet and two Krustyland images. TownManifest, WorldMapManifest and PlanetManifest describe the town and world maps. MidwayManifest records the new panorama, carnival icons and adventure sprites. The [Dreamscapes guide](Dreamscapes.md) covers 15 new paintings and two new stone platforms. RemasterManifest records these files. The NXT menu and Channel 6 add three illustrated images and four original audio files. The [Family Road Trip expansion](FamilyRoadTrip.md) adds ten illustrated courses, a set of props, a landmark sheet and five animated character sheets. FamilyManifest records all 17 additions. The [Springfield Stories update](SpringfieldStories.md) adds five illustrated scenes and two transparent sprite sheets for chapter souvenirs and lawn decorations. StoriesManifest records all seven additions. The [Dream Reels update](DreamReels.md) adds five flight opponents and nine album posters. The [After Dark expansion](AfterDark.md) brings six illustrated scenes, 40 vector-drawn sprites, two original music loops and six short cues. [Springfield Block Party](BlockParty.md) adds a neighbourhood painting and a 56-pose crew atlas recorded in CrewManifest. The full import includes 173 PNGs and 258 WAVs. The [audio guide](NxtAudio.md) lists the optional recording slots. Reproducible extraction scripts are under Tools. The editor imports the included PNG and WAV sources directly, so the preparation scripts are optional. The original game art, sounds and trademarks belong to their respective owners. No distribution licence is included.

## Nine Bart’s Nightmare gameplay areas

| Area | Adapted objective | Compact plate |
| --- | --- | --- |
| Windy World | Gather supplies, avoid hazards and jump on the homework page | Street |
| Bartman | Fly, dodge lightning, clear five encounters, recover the page | Bartman |
| Bartzilla City | Aim attacks as the skyline scrolls and reach the final target | City |
| Bartzilla Tower | Climb, avoid falling objects and clear the rooftop | Tower |
| Bloodstream | Pump viruses, collect six helpers and recover the page | Blood |
| Temple of Maggie I | Step between raised stones, collect eggs and find the page | Temple |
| Temple of Maggie II | Trigger switches and cross the second path | Temple2 |
| Itchy & Scratchy I | Pick up tools and clear four rooms | Itchy |
| Itchy & Scratchy II | Clear the rooms and put out the stove | Itchy2 |

The native Slate login, tabbed world map, overlays and ladder are new. The NXT title screen uses new logo and scenery art. The game uses new designs for the title, characters, doors, HUD and ending scenes. Dreamscapes shows panoramic paintings behind the C++ layouts. The compact option shows a single HD composition for each level. Collision, scoring, boss behaviour, grade thresholds and timing are authored approximations. An adventure attempt times out at 300 seconds. Several poses or props are used outside their original contexts. The game uses cue assignments inferred from banks and duration. Finite PCM loops may have audible transitions. See the two extraction guides for further differences.

### Adventure presentation

The generated sprite sheet `ArtSource/AdventureProps.png` supplies nine drawings. The renderer reads their boundaries from `Private/AdventureUV.h` and reuses the same unlit sprite components as you move. The eight redrawn homework frames play above a gold outline.

| Area | What to watch for |
| --- | --- |
| Windy World | Pink cars turn with traffic. The homework page shimmers when you reach the end of the street. |
| Bartman | Pink hearts bob beneath the lightning clouds. The boss meter turns mint when your next shot lines up. |
| Bartzilla City and Tower | The current target has a health meter. Falling debris leaves streaks, and the tower stops scrolling at the roof. |
| Bloodstream | Each green helper fills the meter beneath the shield. The page lights up after the sixth helper. |
| Temple of Maggie I and II | Lava glows around the stones. Step on a flashing red switch to lower its button and raise the highlighted bridge. |
| Itchy & Scratchy I and II | Tools sparkle and a moving electrical hazard marks the unsafe strip of floor. Watch for water drops and the stove meter in the last room of the second dream. |

A pink target meter shows remaining health. A mint target meter means the current position and aim are in range. The action still has its normal cooldown. The Bloodstream meter counts helpers instead. Bart stays visible during hit protection, with a short tint and sparks to distinguish damage from rewards. These are local visual cues. The host still decides the outcome of every action.

These drawings, effects and meters were made for the adaptation. The five flight turns have distinct artwork for the twins, Barney, two Smithers appearances and Mr Burns. Homer Kong appears at the top of the tower. Run Simpsons Setup after updating the source and before packaging to import the new artwork.

## Neighbourhood expansion

[My Springfield](Neighbourhoods.md) is the starting location after sign-in. Its neighbourhood grows from 25 to 64 building plots within DreamWorld. The [world map](WorldMap.md) connects this home screen to the nine optional adventure areas. The map uses a generated panorama and a transparent sheet of nine buildings. They are sampled with bilinear filtering for smaller lot icons. The existing game sprites supply the animated crew, guards and impact effects. The town economy, recruit classes, upgrades, protection timers and ranked invasions are new gameplay for this adaptation.

The live invasion mode adapts the perimeter deployment, autonomous movement, active defences and tactical orders of Backyard Monsters to Springfield’s four town sizes. It uses Springfield characters, building roles, rewards, timing and victory conditions. It does not import another game’s roster, persistent ruins, repair queues or combat formulas. During a raid, attacks can disable structures and eliminate guards. The defender keeps the layout and resident roster. Attacker casualties, cash, cooldowns and RP affect progression.

The host advances each active raid at 10 Hz and sends a complete, compact view to each participating player at 5 Hz. Bot-only battles use the same simulation with no battle traffic. The start and result are reliable. A later complete frame recovers missed movement updates. The controller rejects stale ticks and mismatched encounter IDs. The host accepts only crew deployment, a rally target or retreat from the attacking seat.

Each building’s painted base is projected onto the street axes using its measured centre, scale and slope. Vertical posts stay vertical. The treehouse follows its rounded patch of ground. A separate mask per building lets players select roofs while leaving nearby transparent areas clickable. The same code places the art on both boards. Catalogue icons retain the original image orientation.

## How the plugin works

The **SimpsonsEditor** module creates two UE maps and a masked, two-sided unlit material. The **SimpsonsGame** module handles settings, Slate, host logic, account persistence, bot saves, rendering and gameplay. The project module only loads the game. The adventure camera looks straight down at textured XY quads. It uses a fixed 256-by-224 orthographic view, bilinear sprite sampling and pooled components. The world creates these at play time. A level editor viewport will not show a prebuilt street scene.

All human players and bots run in one DreamWorld host process. The nine areas are logical zones inside that map. Players can see nearby participants, assist and enter ranked matches. Adventure objectives, doors, enemies, timers and collectibles are per runner. They are not globally shared destructible objects. Group quests, a persistent global map of modified objects, seamless travel between physical UE maps and interactive world editing are outside this build. Host departure ends the session.

Adventures use 30 Hz simulation steps, packed input bits, lossy-delivery snapshots that decode independently, signed variable-length integers and quarter-pixel positions for nearby runners. The local runner's float state remains exact in each snapshot. The host prioritizes an active opponent and nearby humans over bots. Distant runners keep playing on the host. Closely overlapping bot sprites are culled locally to keep the player visible. The network does not send textures, audio or per-prop actors each frame. UI requests and authentication use reliable RPCs. This design has no HTTP service or hardware identifier.

Profiles save on registration, logout, hourly checkpoints and normal host shutdown. Recovery selects the newest valid account slot. The account file contains a verifier and a corruption-checking digest. A malicious host could still edit its own data. The client never receives the account database. Bot JSON carries individual positions, level state, timers, flags, profile data and rest time. Inactive bot IDs are retained when the population setting is lowered. During an active ranked match the bot's pre-match adventure is checkpointed, so unfinished matches are void after a restart. A corrupt primary bot file falls back to the previous snapshot. If both are invalid the host preserves the files and disables bot writes. Checkpoint serialization and verification are synchronous and may cause a hitch. A crash can lose unsaved changes.

## Krustyland

The [three arcade games](Krustyland.md), tickets and booth upgrades are original additions to the multiplayer adaptation. The board reuses the existing Bart, Itchy and Scratchy sprites and sound banks. Its panorama and carnival icons are new illustrations. The one-second town updates and fixed-rate arcade snapshots are separate. Ticket balances and booth history go only to the owner.

## Shared territory

[Planet Springfield](Planet.md) adds a curved, animated Slate board with an expanding axial grid. The host keeps one shared set of claims for this save. Each camera subscribes to a radius of nine hexes. The planet has no additional world actors or third-party services. The globe illustration, land art, site designs and capture economy are original expansion features. Battles reuse the street-based invasion simulation and town sprites.

## Reference material

- [SNES manual transcription](https://www.world-of-nintendo.com/manuals/super_nes/simpsons_barts_nightmare.shtml)
- [Game walkthrough](https://gamefaqs.gamespot.com/snes/588660-the-simpsons-barts-nightmare/faqs/11348)
- [Epic Games documentation for procedural mesh sections](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/ProceduralMeshComponent/UProceduralMeshComponent/CreateMeshSectio-?application_version=5.8)
- [Epic Games build, cook and package operations](https://dev.epicgames.com/documentation/en-us/unreal-engine/build-operations-cooking-packaging-deploying-and-running-projects-in-unreal-engine)
