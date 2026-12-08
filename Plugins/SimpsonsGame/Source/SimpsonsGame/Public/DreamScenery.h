#pragma once

// Names are package stems. Runtime, setup and the validation suite use this list.
namespace DreamScenery
{
inline constexpr const char* Plates[] = {
    "HD_Street", "HD_Bartman", "HD_City", "HD_Tower", "HD_Blood",
    "HD_Temple", "HD_Temple2",
    "HD_Itchy", "HD_Itchy_A", "HD_Itchy_B", "HD_Itchy_C",
    "HD_Itchy2", "HD_Itchy2_A", "HD_Itchy2_B", "HD_Itchy2_C"
};
inline constexpr const char* Stones[] = {"HD_JadeBlock", "HD_BasaltBlock"};
inline constexpr int Count = int(sizeof(Plates) / sizeof(Plates[0]));
static_assert(Count == 15);
}
