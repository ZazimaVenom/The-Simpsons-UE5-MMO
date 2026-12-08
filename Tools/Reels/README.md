# Rebuilding the Dream Reels drawings

All import-ready artwork is in ArtSource. Opening the Unreal project does not require the drawing tools. The scripts below use the same inked poses in several parts of the game. They are optional and overwrite the corresponding PNGs when run.

## Sources

The 101 previous keys, including aliases and a material swatch, are listed with their historical hashes in `Tools/Art/OriginalInventory.json`. No legacy pixel capture is needed to draw the new sprites. The live `ArtSource/ArtManifest.json` describes 115 images including five additional flight opponents and nine posters. The separate `MidwayManifest.json` describes the upgraded nine-cell adventure sheet. The historic extraction tool now writes to Saved/ReferenceArt by default.

The new Bedroom scene is a supplied generated painting. Keep that file, the existing HD paintings, the NXT logo and the original region definitions in MidwayManifest. The scene compositor uses the Family Road Trip vector model for the family group. It also builds the compact alternatives from the HD paintings. Logo shares the existing NXT title graphic. Different versions of the rasterizer may produce different file hashes.

## Optional rebuild

Use a copy of the project, Node.js, Inkscape 1.2 or later on PATH and Python 3 with Pillow. From the project root run the following in order.

```sh
node Tools/ToonCast/bart.cjs
node Tools/ToonCast/bosses.cjs
node Tools/ToonGiants/render.cjs
node Tools/ToonGiants/adventure.cjs
node Tools/ToonProps/render.cjs
node Tools/ToonProps/machines.cjs
node Tools/ToonToons/render.cjs
node Tools/Reels/scenes.cjs
python Tools/Reels/catalog.py
python Tools/Tests/reel_art_test.py
python Tools/Tests/source_check.py
```

Review the PNGs before refreshing a project. The catalogue records hashes and editor dimensions. Rebuild the editor if dimensions changed. Use **Tools → The Simpsons NXT → Refresh Artwork and Audio** to replace an already imported custom image of the same dimensions. Back up local edits first. The normal **Simpsons Setup** action also recognises older adventure packages by dimensions or filter and upgrades them.
