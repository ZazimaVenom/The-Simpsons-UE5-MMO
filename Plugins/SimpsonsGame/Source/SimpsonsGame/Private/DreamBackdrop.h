#pragma once
#include "DreamSim.h"
#include "DreamScenery.h"

// All geometry is local and expressed in logical playfield units. No background
// coordinates or textures need to be synchronised by the listen host.
namespace DreamBackdrop
{
struct Rect { float x, y, w, h; };

inline const char* Name(int level, int stage)
{
    if (level < 0 || level >= Dream::LevelCount) return "";
    const int slot = level < 7 ? level : 7 + 4*(level-7) + Dream::ClampI(stage,0,3);
    return DreamScenery::Plates[slot];
}

inline float Camera(const Dream::Runner& r)
{
    return Dream::SceneryCameraX(r);
}

inline Rect Frame(int level, int textureWidth, int textureHeight, float cameraX, float climbHeight, float clock=0.f)
{
    if (textureWidth <= 0 || textureHeight <= 0) return {0,0,256,224};
    const float aspect = float(textureWidth) / float(textureHeight);
    // Cover the viewport while preserving painted proportions, even for
    // replacements of a different aspect. Avoid accumulated end-point error.
    const bool wide = aspect >= 256.f/224.f;
    const float w = wide ? 224.f * aspect : 256.f;
    const float h = wide ? 224.f : 256.f / aspect;
    const int travel = Dream::Width(level)-256;
    float u = .5f, v = .5f;
    if (level == 3)
        v = 1.f - Dream::ClampF(climbHeight / 694.f,0.f,1.f);
    else if (level == 4)
        // The swimmer stays in one arena. A slow current moves only the far wall.
        // Twenty full cycles in the local animation clock's 1000-second period.
        u = .5f + .5f * std::sin(clock*.12566370614f);
    else if (level < 7 && travel > 0)
        u = Dream::ClampF(cameraX / float(travel),0.f,1.f);
    return {-(w-256.f)*u, -(h-224.f)*v, w, h};
}

// Exact critically damped response for a piecewise-constant network target.
// A new 12 Hz position changes acceleration, never the displayed position.
// Clamp on reversals to avoid overshooting the play area after a quick stop.
struct Axis
{
    float position=0.f, velocity=0.f;
    float Follow(float target, float seconds, bool reset)
    {
        const float error = position - target;
        if (reset || std::abs(error)>48.f)
        {
            position = target;
            velocity = 0.f;
        }
        else if (seconds > 0.f)
        {
            constexpr float rate=30.f;
            const float decay=std::exp(-rate*seconds);
            const float slope=velocity+rate*error;
            const float next=(error+slope*seconds)*decay;
            if (error*next <= 0.f)
            {
                position=target;
                velocity=0.f;
            }
            else
            {
                position=target+next;
                velocity=(velocity-rate*slope*seconds)*decay;
            }
        }
        return position;
    }
};
}
