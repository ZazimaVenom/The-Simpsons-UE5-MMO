#pragma once

// Both Slate boards use this projection. Coordinates are relative to the
// *centre* of a lot, with its half-diagonals DX and DY including roads.
namespace TownFootprints
{
struct Placement
{
    float X, Y, W, H; // image rectangle before shear, pivot at its top left
    float Shear;      // add Shear * local X to the rendered Y
    float Top;        // first opaque row relative to the lot, after projection
};

struct Survey
{
    int Width, Height;
    float GroundX, GroundY, Slope, Vertical, Scale, Top;
};

// The six Road Trip silhouettes are cropped from Trip_Landmarks.png. These
// half-open bounds include five transparent pixels on every side. Kinds
// 1..9 retain their original TownManifest crops and ground measurements.
inline constexpr int BuildingCount=15, FirstLandmark=10;
inline constexpr int LandmarkWidth=1536, LandmarkHeight=1024;
inline constexpr int LandmarkRects[BuildingCount-FirstLandmark+1][4] = {
    { 10, 33, 496, 492 },
    { 515, 14, 1018, 492 },
    { 1029, 5, 1531, 494 },
    { 7, 558, 503, 1015 },
    { 529, 532, 993, 1015 },
    { 1024, 511, 1527, 1012 },
};

// For a painted base with slopes a and b, choose Vertical=2*pitch/(a-b)
// and Slope=pitch-a*Vertical. The two edges then run along +/-40/75, and
// all upright lines stay vertical. Ground is the midpoint between the left
// and right base corners. Scale fits the longer facade inside the turf.
// The tree has a round patch of grass. Anchor the patch rather than its
// off-centre canopy, and size the canopy to clear the next row of buildings.
inline constexpr Survey Buildings[] = {
    { 392, 356, 196.00f, 284.42f, .39493f,  .94548f, .18580f, -58.92f }, // House
    { 400, 319, 199.50f, 247.99f, .35584f, 1.10164f, .18702f, -54.36f }, // Kwik-E-Mart
    { 413, 360, 205.50f, 284.26f, .36668f,  .95077f, .17113f, -55.38f }, // Elementary
    { 378, 395, 188.50f, 328.31f, .42511f,  .91540f, .18784f, -56.36f }, // Lard Lad
    { 369, 397, 170.00f, 357.00f, .00000f, 1.00000f, .16625f, -58.69f }, // Treehouse
    { 422, 353, 210.00f, 280.16f, .40378f,  .93110f, .16586f, -47.30f }, // Comic shop
    { 388, 351, 193.00f, 271.88f, .37783f,  .86068f, .18697f, -48.65f }, // Power plant
    { 419, 372, 209.50f, 295.94f, .38884f,  .95641f, .17294f, -48.02f }, // Bowlarama
    { 412, 370, 205.00f, 290.82f, .39108f,  .91339f, .17790f, -48.16f }, // Police station
    { 486, 459, 242.500f, 356.242f, 0.348500f, 0.914228f, 0.146307f, -44.360f }, // Springfield Library
    { 503, 478, 255.000f, 391.706f, 0.385406f, 1.024117f, 0.144656f, -53.148f }, // Monorail Station
    { 502, 489, 250.500f, 385.474f, 0.346559f, 0.948700f, 0.142446f, -48.061f }, // Burns Research Lab
    { 496, 457, 247.500f, 357.726f, 0.380236f, 0.975129f, 0.142154f, -49.758f }, // Krusty Burger
    { 464, 483, 231.500f, 385.162f, 0.305654f, 1.010795f, 0.148069f, -58.000f }, // Springfield Observatory
    { 503, 501, 251.000f, 416.576f, 0.357774f, 1.148321f, 0.131759f, -58.000f }, // Channel 6 Studios
};

inline constexpr Placement Place(int Kind, float DX, float DY)
{
    if (Kind < 1 || Kind > BuildingCount || DX <= 0.f || DY <= 0.f) return {};
    const Survey& B = Buildings[Kind - 1];
    const float SX = DX / 75.f, SY = DY / 40.f;
    return {
        -B.GroundX * B.Scale * SX,
        -(B.GroundY * B.Vertical + B.GroundX * B.Slope) * B.Scale * SY,
        B.Width * B.Scale * SX, B.Height * B.Scale * B.Vertical * SY,
        B.Slope * SY / SX, B.Top * SY
    };
}

// A 16x16 occupancy mask per crop keeps transparent space beside roofs
// clickable on the plot behind, without CPU access to cooked textures.
// One row per word, least significant bit on the left. A cell is active if
// at least 25% of its pixel centres have alpha >= 128. Verified against PNG.
inline constexpr unsigned short Silhouettes[BuildingCount][16] = {
    { 0x000c, 0x003c, 0x07fc, 0x0ffc, 0x1ffe, 0x1ffe, 0x7ffe, 0x7ffe, 0xfffe, 0x7ffe, 0x7ffe, 0xfffe, 0x7fff, 0x3fff, 0x1ffc, 0x0f00 },
    { 0x06e0, 0x1ff8, 0x7ffc, 0xfffe, 0xfffe, 0x7fff, 0x7fff, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0xfffe, 0x7fff, 0x3fff, 0x1ff0, 0x0e00 },
    { 0x0000, 0x000c, 0x07ec, 0x0ffc, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0xffff, 0x7fff, 0x3fff, 0x1ff8, 0x1f00 },
    { 0x07c0, 0x0fe0, 0x0fe0, 0x1ff0, 0x0ff0, 0x0ff0, 0x7ff8, 0x7ffe, 0x7ffe, 0x7ffc, 0x7ffc, 0xfffe, 0xffff, 0x7fff, 0x3fff, 0x1f80 },
    { 0x0340, 0x0ff0, 0x3ff8, 0x7ffe, 0xfffe, 0xffff, 0x7fff, 0x7ffe, 0x7ffe, 0x3ff8, 0x13e0, 0x19e0, 0x3be0, 0x1ff8, 0x1ffc, 0x07f0 },
    { 0x0e70, 0x3ff8, 0x7ffc, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0xffff, 0x7fff, 0x3fff, 0x3ff8, 0x1e00 },
    { 0x00f0, 0x3ff8, 0x3ef8, 0x3ef8, 0x3ff8, 0x3ff8, 0x3ff8, 0x3ffc, 0x7ffc, 0x7ffe, 0xfffe, 0xffff, 0x7fff, 0x3fff, 0x1ff8, 0x0f00 },
    { 0x0100, 0x0180, 0x0180, 0x03c0, 0x07cc, 0x07fc, 0x7ff8, 0xfffe, 0xfffe, 0xffff, 0xfffe, 0xfffe, 0x7ffe, 0x3fff, 0x1ffc, 0x0f00 },
    { 0x0080, 0x19f0, 0x7ff8, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0xffff, 0x7fff, 0x3fff, 0x1ffc, 0x0f00 },
    { 0x0600, 0x0f80, 0x1ff0, 0x7ff8, 0x7ffc, 0xfffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0xfffe, 0x7fff, 0x3ffe, 0x1ff8, 0x0e70 },
    { 0x0800, 0x0800, 0x1ff0, 0x3ffc, 0x7ffc, 0x3ffc, 0x7ffc, 0x7ffe, 0x7ffe, 0x7fff, 0x7ff6, 0xfff6, 0xfffe, 0x7ffe, 0x3ffe, 0x1f60 },
    { 0x0600, 0x1e00, 0x1ec0, 0x3ff0, 0x3ff8, 0x7ffc, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0x7ffe, 0xfffe, 0x7fff, 0x3fff, 0x1ff8, 0x0f30 },
    { 0x03c0, 0x07e0, 0x0fe0, 0x1ff0, 0x7ff0, 0x7ffc, 0x7ffe, 0xfffe, 0x7ffe, 0x7fff, 0x7ffe, 0xfffe, 0x7fff, 0x3fff, 0x1ff8, 0x0fc0 },
    { 0x07c0, 0x0ff0, 0x1ff8, 0x3ff8, 0x3ffc, 0x3ffc, 0x3ffc, 0x7ffc, 0x7ffe, 0x7ffc, 0x7ffc, 0x7ffe, 0xffff, 0x7ffe, 0x1ff8, 0x0f70 },
    { 0x1000, 0x1c00, 0x18f0, 0x18f0, 0x1bf8, 0x1ff8, 0x7ffc, 0x7ffe, 0x7ffc, 0xfffe, 0xfffe, 0xfffe, 0xfffe, 0x7fff, 0x3ffe, 0x1fb8 },
};
static_assert(sizeof(Buildings)/sizeof(Buildings[0])==BuildingCount);

inline constexpr bool Contains(int Kind, float DX, float DY, float X, float Y)
{
    const Placement B = Place(Kind, DX, DY);
    const float LocalX = X - B.X;
    const float LocalY = Y - B.Y - LocalX * B.Shear;
    if (LocalX < 0.f || LocalX >= B.W || LocalY < 0.f || LocalY >= B.H) return false;
    const int Col = int(16.f * LocalX / B.W);
    const int Row = int(16.f * LocalY / B.H);
    return Row < 16 && Col < 16 && (Silhouettes[Kind - 1][Row] & (1u << Col)) != 0;
}
}
