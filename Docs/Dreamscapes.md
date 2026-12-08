# Dreamscapes • 0.7.0

Press **L** in My Springfield, choose **Windy World** and head right. The treehouse, pink car and power plant slide into view as you cross Evergreen Terrace. The road carries the same three traffic lanes and the page still leads to a choice of dream doors.

[Watch the comparison](Dreamscapes-preview.mp4) · [See the controls](../README.md#playing) · [Read the verification record](Validation.md)

The preview runs the C++ simulation with bot inputs, the game's camera calculations, sprite drawing commands and audio. An offline renderer adds the comparison panels. The actual game keeps its existing HUD.

![Windy World with a comparison to the original background](Dreamscapes.png)

## Scene guide

| Preview time | Destination | New artwork |
| --- | --- | --- |
| 0:00 | Windy World | Evergreen Terrace, Bart’s treehouse, the family car and the distant plant |
| 0:06 | Bartman | A sunset flight above Springfield’s hills and illuminated skyline |
| 0:11 | Bartzilla City | City Hall, shops and the elevated monorail |
| 0:16 | Bartzilla Tower | A single vertical skyscraper with stepped setbacks and a beacon at its crown |
| 0:22 | Bart’s Bloodstream | A slowly drifting vessel wall, bubbles and a hidden doughnut |
| 0:26 | Temple of Maggie I | Waterfalls, pacifier shrine and gold stone platforms |
| 0:31 | Temple of Maggie II | A volcanic chamber, a sleeping Maggie relief and purple stone platforms |
| 0:35 | Itchy & Scratchy I | The family sofa, staircase, Bart’s room and basement laundry |
| 0:44 | Itchy & Scratchy II | Krustylu stage, animation studio, Krusty Burger and the Simpsons’ kitchen |

## Install or switch styles

1. Back up the host’s entire Saved/SaveGames directory. The current build writes [save format 9](TownSaves.md).
2. Extract the entire project to a fresh folder. Open **SimpsonsUE5.uproject** in UE 5.8 and rebuild the modules. Click **Simpsons Setup** to import the 15 paintings and two stone tiles along with the existing art and sounds. Save changes.
3. Under **Project Settings → Game → The Simpsons NXT → Dreams** leave **Panoramas and individual dream rooms** enabled. Switching it off selects compact still HD plates. The 0.7.0 video above records the earlier art comparison.
4. Close the editor and run **VerifySetup.cmd**, then **PackageGame.cmd** beside the project. Use the new package for the host and all clients.

Both styles ship together. The editor checks for all 17 new files during setup. The packager checks the corresponding imported assets before cooking. If a painting is unavailable during local development, the scene can still use a compact HD plate. Restore the missing source file and run setup again. Use **Refresh Artwork and Audio** only when replacing artwork that has already been imported.

## What changed in the renderer

The game fits the artwork to the same 256 × 224 logical playfield. Each panorama moves from one edge to the other during the horizontal journey. The tower scrolls from the bottom up and stops at climb height 694 for the roof encounter. The cartoon rooms hold their full composition as Bart walks from side to side. The last room stays on screen for the page reward.

The camera smooths horizontal travel and the tower climb between host updates. Backgrounds use fractional positions and bilinear sampling. Dream Reels adds new drawings for Bart, enemies and pickups. The unlit material, overhead camera and collision coordinates remain in place. The host considers both room camera views when choosing nearby players within the existing rival cap.

All new paintings and stones are generated interpretations for this project. The HD paintings remain under `ArtSource`. [RemasterManifest.json](../ArtSource/RemasterManifest.json) records the new file sizes in pixels and the decoded and file hashes.
