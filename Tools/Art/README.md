# Historical cartridge reference tool

Dream Reels ships all game artwork ready to import. See [the current art guide](../Reels/README.md) for the vector sources. This older tool reproduces the original reference captures only. The default destination is now `Saved/ReferenceArt`. Export there once before using `--verify`.

This optional tool reads a user-supplied US cartridge image. It runs locally. It accepts a ZIP containing one .sfc or .smc, or a standalone dump. It checks the SHA-256 hash of the 1 MiB image before extracting anything. A 512-byte copier header is accepted.

```text
f0d98e9061d0f6a193bb856de8a592f336dada97c41966e8d03119ba97465413
```

Use a Visual Studio x64 Native Tools command prompt with Python 3.10 or newer, or a shell with g++ or clang++ supporting C++17. From the project directory run these commands, substituting the path of your own source archive.

```bat
py -m pip install numpy pillow
py -B Tools\Art\extract.py "C:\Games\Bart.zip"
py -B Tools\Art\extract.py "C:\Games\Bart.zip" --verify
```

To regenerate into a separate directory use the following command.

```bat
py -B Tools\Art\extract.py "C:\Games\Bart.zip" --output "C:\Temp\RebuiltArt"
```

The tool rejects the live ArtSource directory to prevent replacement of HD drawings.

## How the data was obtained

The cartridge contains code, compressed resources, palettes, map descriptors and individual hardware tiles. The custom offline interpreter in capture.cpp models the subset of the 65816, memory map, DMA and input registers used by the selected loading routines. It intercepts the game dispatcher at bank 15 address 87F1 to select individual scenes. The two second rooms use the game's own stage bytes in working memory at 0150 and 0107. Audio acknowledgments, interrupt timing and vertical position are approximated. This tool has no runtime dependency on Unreal Engine and is not used by the packaged game.

graphics.py decodes the planar VRAM graphics, tile flips, palettes and OAM objects. extract.py assembles the selected poses, makes color index zero transparent for sprites, and exports the backgrounds without their original moving players or score displays where appropriate. The street composite also reads the original scanline tables for scrolling and backdrop colors. Animation frames are padded to a common canvas within each set. White.png is a generated two-pixel-square material utility. Some files are direct aliases or reuse the same first frame as the idle pose.

Tools/Art/OriginalInventory.json records the input hash, run, frame, layer or object selection, dimensions and SHA-256 of decoded pixels. The frame numbers refer to this interpreter's deterministic capture schedule. They do not describe exact timing on an SNES. The --verify option performs a fresh extraction in a temporary directory, reopens every reference image and compares dimensions, color mode and pixel hashes.

## Scope

The selected assets cover the title, logo, bedroom, report sequence, HUD elements, street, Bartman, both Bartzilla phases, bloodstream, both temple rooms, two Itchy & Scratchy rooms, protagonist poses and selected enemies and props. The artwork comes from the supplied game. Crops, static scene compositions, aliases and simulation names describe how this project reuses that art. For example Shield is a ring from the flight scene, Door comes from the hallway and Television comes from the tower. The original full scrolling maps, every enemy and boss, every animation, console color math, raster effects and exact priority interactions have not been reconstructed. The contact frame for a gameplay prop may differ from that used in the corresponding cartridge encounter. The ROM itself is excluded from the source distribution. Use the material only where you have the necessary rights.
