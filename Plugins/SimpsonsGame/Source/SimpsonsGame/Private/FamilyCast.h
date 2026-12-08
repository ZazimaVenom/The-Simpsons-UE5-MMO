#pragma once

// Full, untrimmed RGBA cells. Faces right. Mirror around the vertical centre line.
// Place the pivot at the character's simulated foot point, even while airborne.
namespace FamilyCast
{
    inline constexpr const char* Names[5] = {"Trip_Bart", "Trip_Homer", "Trip_Marge", "Trip_Lisa", "Trip_Maggie"};
    inline constexpr int Frames = 12, Columns = 4, Rows = 3, Cell = 384;
    inline constexpr int Width = Columns * Cell, Height = Rows * Cell;
    inline constexpr float PivotX = 0.5f, PivotY = 0.9f;
    inline constexpr float Sizes[5] = {124.f, 155.f, 185.f, 116.f, 92.f};
    inline int Pose(bool moving, bool airborne, bool power, float clock)
    {
        if (power) return 11;
        if (airborne) return 10;
        const float t = clock > 0.f ? clock : 0.f;
        if (moving) return 2 + (static_cast<int>(t * 13.f) % 8);
        return static_cast<int>(t * 2.f) % 2;
    }
}
