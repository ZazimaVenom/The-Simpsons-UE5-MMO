// Run the production presentation visitor directly against all nine authoritative simulations.
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/DreamStageDraw.h"
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/AdventureUV.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>

namespace Draw = DreamStageDraw;
namespace UV = DreamAdventureArt;

int main()
{
    static_assert(sizeof(UV::Rect)/sizeof(UV::Rect[0]) == Draw::RegionCount - 1);
    for (const auto& rect : UV::Rect)
    {
        assert(rect[0] >= 0 && rect[1] >= 0 && rect[2] <= UV::Width && rect[3] <= UV::Height);
        assert(rect[2] > rect[0] + 1 && rect[3] > rect[1] + 1);
    }
    std::array<bool, Draw::RegionCount> seen{};
    int peak = 0, frames = 0;
    auto render = [&](const Dream::Runner& r)
    {
        int draws = 0;
        Draw::Paint(r, Dream::CameraX(r), r.age, [&](const Draw::Sprite& sprite)
        {
            assert(sprite.art >= 0 && sprite.art < Draw::ArtCount);
            assert(sprite.region >= 0 && sprite.region < Draw::RegionCount);
            seen[sprite.region] = true;
            assert(std::isfinite(sprite.x + sprite.y + sprite.w + sprite.h + sprite.z));
            assert(std::isfinite(sprite.tint.red + sprite.tint.green + sprite.tint.blue));
            assert(sprite.w > 0 && sprite.h > 0);
            assert(sprite.x + sprite.w*.5f >= 0 && sprite.x - sprite.w*.5f <= 256);
            assert(sprite.y + sprite.h*.5f >= 0 && sprite.y - sprite.h*.5f <= 224);
            ++draws;
        });
        peak = std::max(peak, draws);
        ++frames;
    };
    for (int level = 0; level < Dream::LevelCount; ++level)
    {
        Dream::Runner r;
        r.id = 1;
        r.bot = true;
        Dream::Enter(r,level);
        for (int t = 0; t < 9000 && !r.outcome && r.level == level; ++t)
        {
            render(r);
            Dream::Step(r, Dream::Bot(r), 1.f/30.f);
        }
        assert(level == 0 ? r.level != 0 : r.outcome == 1);
    }
    for (int i = 0; i < Draw::RegionCount; ++i)
    {
        if (!seen[i]) std::fprintf(stderr, "Unvisited atlas region %d\n", i);
        assert(seen[i]);
    }
    assert(peak <= 72);
    // A locked page is dimmed and does not flash the victory effect.
    Dream::Runner blood;
    Dream::Enter(blood, 4);
    for (int count = 0; count <= 6; ++count)
    {
        blood.aux = count;
        bool gold = false, shield = false;
        Draw::Paint(blood, 0, 0, [&](const Draw::Sprite& sprite)
        {
            gold |= sprite.region == Draw::GoldPage;
            shield |= sprite.art == Dream::KShield;
        });
        assert(gold == (count == 6) && shield == (count < 6));
    }
    // The same target keeps its vehicle when the previous one is cleared.
    Dream::Runner city;
    Dream::Enter(city, 2);
    city.x = 144;
    for (int stage = 0; stage <= 1; ++stage)
    {
        city.stage = stage;
        const float cam = Dream::CameraX(city);
        bool plane = false;
        Draw::Paint(city, cam, 0, [&](const Draw::Sprite& sprite)
        {
            if (sprite.x + cam == Dream::Detail::CityX(1)) plane |= sprite.art == Draw::Plane;
        });
        assert(plane);
    }
    // Temple bridge and switch visuals follow the exact corresponding flag.
    for (int level : {5,6})
    {
        Dream::Runner temple;
        Dream::Enter(temple, level);
        const float bridgeX = Dream::Detail::ColX(5);
        const float bridgeY = Dream::Detail::RowY(Dream::Detail::SafeRow(level,5))+2.f;
        for (int pressed : {0,1})
        {
            temple.flags = pressed;
            bool pad = false, bridge = false, lava = false;
            Draw::Paint(temple, 0, 0, [&](const Draw::Sprite& sprite)
            {
                if (sprite.region == Draw::Pad && sprite.x == Dream::Detail::ColX(4))
                    pad = pressed ? sprite.h == 10 : sprite.h >= 16;
                if (sprite.x != bridgeX || sprite.y != bridgeY) return;
                bridge |= sprite.art == Dream::KFloorTile;
                lava |= sprite.region == Draw::Lava;
            });
            assert(pad && bridge == bool(pressed) && lava != bridge);
        }
    }
    // Check the visual cue on each side of the strict distance boundary.
    Dream::Runner flight;
    Dream::Enter(flight, 1);
    flight.y = Dream::Detail::BossY(flight) + 10;
    for (int distance : {134,135})
    {
        flight.x = Dream::Detail::BossX(0) - float(distance);
        bool ready = false, found = false;
        Draw::Paint(flight, Dream::CameraX(flight), 0, [&](const Draw::Sprite& sprite)
        {
            if (sprite.art != Draw::White || sprite.h != 3) return;
            found = true;
            ready = sprite.tint.green > sprite.tint.red;
        });
        assert(found && ready == (distance < 135));
    }
    std::printf("Adventure art passed: 9 levels, 9 atlas regions, %d frames, peak %d prop draws.\n", frames, peak);
}
