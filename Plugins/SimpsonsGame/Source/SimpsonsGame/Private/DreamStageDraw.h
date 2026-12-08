#pragma once
#include "DreamSim.h"
#include <cmath>

// Pure presentation. Every world position, target and pickup comes from the same
// snapshot as collision detection. Only decorative motion uses the local clock.
namespace DreamStageDraw
{
enum Region : int { Original, Sedan, Heart, Helper, Lava, Stove, Pad, GoldPage, Drop, Spark, RegionCount };
enum ExtraArt : int
{
    Shadow = Dream::KGoal + 1, White, Plane, Tank, Apu, FairyLisa,
    Flutter0, FlutterLast = Flutter0 + 7, Twins, Barney, Smithers, SmithersEncore, Burns, ArtCount
};
struct Tint { float red = 1, green = 1, blue = 1; };
struct Sprite
{
    int art, region;
    float x, y, w, h, z;
    Tint tint;
    bool flip;
};

template<class Emit> inline void Paint(const Dream::Runner& r, float cam, float clock, Emit emit)
{
    using namespace Dream;
    using namespace Dream::Detail;
    const float beat = .5f + .5f * std::sin(clock * 5.f);
    const int tick = int(clock * 10.f);
    auto stamp = [&](int art, int region, float x, float y, float w, float h, float z,
                     Tint tint = {}, bool flip = false)
    {
        if (x + w*.5f >= 0 && x - w*.5f <= 256 && y + h*.5f >= 0 && y - h*.5f <= 224)
            emit(Sprite{art, region, x, y, w, h, z, tint, flip});
    };
    // Black keyline and a left-anchored fill. Mint means the next action can connect.
    auto meter = [&](float x, float y, int remaining, int capacity, bool aligned)
    {
        const float width = float(ClampI(remaining, 0, capacity)) * 24.f / float(capacity);
        y = ClampF(y, 4.f, 220.f);
        stamp(White, Original, x, y, 26, 5, 12, {.015f,.012f,.04f});
        if (width > 0)
            stamp(White, Original, x - 12.f + width*.5f, y, width, 3, 12.1f,
                  aligned ? Tint{.18f,1,.62f} : Tint{1,.17f,.33f});
    };
    // Each effect is a bounded group of pooled quads. The clock drives the
    // loops locally. No emitter history is needed when a runner joins mid-dream.
    const float hero = r.x - cam;
    const float feet = FeetY(r);
    const float facing = float(r.facing);
    const auto cycle = [clock](float rate,float offset)
    {
        const float t = clock * rate + offset;
        return t - std::floor(t);
    };
    const auto slipstream = [&](float x,float y,float sign,float size,Tint tint)
    {
        // Stagger the two speed lines so they appear to peel away from a moving object.
        for (int i=0;i<2;++i)
        {
            const float life = cycle(3.f,.5f*float(i));
            const float length = size*(1.f-AbsF(2.f*life-1.f));
            if (length>1.f)
                stamp(White,Original,x-sign*(life*size),y+float(i)*3.f,length,.9f,2.5f,tint);
        }
    };
    if ((r.level==0 || r.level>=7) && !r.doorLeft && r.special>0 && r.special<=.26f && r.jumpTime<=0)
    {
        // The authoritative jump timer finishes 0.26 s before jump is ready again.
        const float life = r.special/.26f;
        for (float side : {-1.f,1.f})
            stamp(KHit,Spark,hero+side*(17.f-life*10.f),r.y-4.f+life*3.f,
                  1.f+life*5.f,1.f+life*3.f,5,{1.f,.91f,.6f},side<0);
    }
    if (r.level==1)
    {
        slipstream(hero-21.f*facing,feet-17.f,facing,13.f,{.78f,.92f,1.f});
    }
    else if (r.level==2)
    {
        // Bartzilla casts a broad shadow that contracts as he rises.
        const float proximity = ClampF((r.y-66.f)/110.f,0.f,1.f);
        stamp(Shadow,Original,hero,192.f,28.f+23.f*proximity,4.f+4.f*proximity,1.5f);
    }
    else if (r.level==3)
    {
        // Leave the middle of the tower clear for the falling masonry.
        for (int i=0;i<4;++i)
        {
            const float t = cycle(.52f+.07f*float(i),float(i)*.24f+r.height*.002f);
            const float x = i<2 ? 7.f+10.f*float(i) : 249.f-10.f*float(i-2);
            stamp(White,Original,x,264.f*t-20.f,.8f,9.f+15.f*t,.65f,{.66f,.84f,1.f});
        }
    }
    else if (r.level==4)
    {
        // A little trail of bubbles follows the snorkel. Tiny drops use their
        // own atlas region so they cannot be confused with the locked page.
        for (int i=0;i<4;++i)
        {
            const float t = cycle(.92f,.25f*float(i));
            const float size = 1.f+3.f*std::sin(t*3.141593f);
            stamp(KHit,Drop,hero+(12.f-10.f*t)*facing+std::sin(t*11.f)*3.f,
                  feet-22.f-t*33.f,size,size,.75f,{1.f,1.25f,1.4f});
        }
    }
    else if (r.level==5 || r.level==6)
    {
        // Four motes above the stone grid, never over the safe path or a switch.
        const bool fire = r.level==6;
        for (int i=0;i<4;++i)
        {
            const float t = cycle((fire?.53f:.29f)+float(i)*.03f,float(i)*.28f);
            const float size = .8f+3.2f*(1.f-AbsF(2.f*t-1.f));
            const float px = float(i)*64.f+32.f+std::sin(t*8.f+float(i))*10.f;
            stamp(KHit,Spark,px,fire?62.f-69.f*t:10.f+49.f*t,size,size,.75f,
                  fire?Tint{1.3f,.42f,.12f}:Tint{.45f,1.2f,.9f});
        }
    }
    Visit(r,[&](int kind,float worldX,float y,float w,float h)
    {
        const float x = worldX - cam;
        const float wave = std::sin(4.f*clock + worldX*.03125f);
        int art = kind, region = Original;
        float z = 4;
        bool flip = false;
        Tint tint;
        switch (kind)
        {
            case KPage: case KGoal:
            {
                const bool sealed = r.level == 4 && r.aux < 6;
                art = Flutter0 + tick % 8;
                if (sealed)
                {
                    tint = {.45f,.55f,.8f};
                    meter(x, y + 25.f, r.aux, 6, true);
                }
                else
                {
                    // Eight flutter frames keep the gold edge visible underneath.
                    y += 1.5f*wave;
                    stamp(KPage, GoldPage, x, y, w+6.f+beat*2.f, h+5.f+beat*2.f, 3);
                    stamp(KHit, Spark, x+8.f*wave, y-9.f-beat*3.f, 6, 6, 5);
                }
                break;
            }
            case KBus:
            {
                region = Sedan;
                const int index = int((worldX - 116.f)/92.f + .5f);
                const bool left = std::cos(r.age*2.f+float(index)) < 0;
                flip = left;
                stamp(Shadow, Original, x, y+12.f, 38, 5, 2);
                y += .6f * std::sin(clock*16.f);
                const float sign = left ? -1.f : 1.f;
                slipstream(x-21.f*sign,y+4.f,sign,9.f,{.94f,.86f,.73f});
                break;
            }
            case KMailbox:
                stamp(Shadow,Original,x,y+10.f,13.f,3.f,2.f);
                h=28; w=14; y-=4; break;
            case KTelevision:
                stamp(Shadow,Original,x,y+10.f,18.f,3.f,2.f);
                y-=1.6f*AbsF(wave);
                break;
            case KBlueZ:
                y += wave*2.f; tint = {1.2f,1.2f,2.2f};
                stamp(KHit,Spark,x-6.f,y-7.f+1.5f*wave,3.f+beat*2.f,3.f+beat*2.f,4.6f);
                break;
            case KDoor:
                z = 12;
                for (int i=0;i<3;++i)
                {
                    const float t = cycle(.74f,float(i)/3.f);
                    const float s = 1.f+6.f*(1.f-AbsF(2.f*t-1.f));
                    stamp(KHit,Spark,x+26.f*std::cos(t*3.141593f),y+10.f-54.f*std::sin(t*3.141593f),s,s,13.f);
                }
                tint = x < 128 ? Tint{.55f+.2f*beat,1,1} : Tint{1,.63f+.2f*beat,.9f};
                break;
            case KFruit:
                region = Heart; y += wave*1.5f; w += beat*2; h += beat*2; break;
            case KBoss: case KAirship:
                if (r.level == 1)
                {
                    constexpr int encounters[] = {Twins,Barney,Smithers,SmithersEncore,Burns};
                    art = encounters[ClampI(r.stage,0,4)];
                    if (r.stage>=2)
                        slipstream(x+w*.5f,y+4.f,-1.f,8.f,{1.f,.85f,.57f});
                    meter(x, y-h*.5f-5, r.aux, 5+r.stage,
                          worldX-r.x < 135.f && AbsF(y-r.y+10.f) < 24.f);
                }
                else if (r.level == 3)
                    meter(x, y-h*.5f-5, r.aux, 7, r.stage >= 790 && AbsF(r.x-128.f) < 24.f);
                break;
            case KHazard: case KRotor:
                if (r.level == 2)
                {
                    // Upcoming vehicles have their own identity as the active target changes.
                    const int target = int((worldX-CityX(0))/(CityX(1)-CityX(0))+.5f);
                    if (kind == KHazard) art = target % 2 ? Plane : Tank;
                    if (art==Plane)
                    {
                        flip=true; w=34.f; h=20.f;
                        slipstream(x+17.f,y,-1.f,8.f,{.86f,.93f,1.f});
                    }
                    if (kind==KRotor && wave>.25f)
                        stamp(KHit,Spark,x+10.f,y-8.f,4.f,4.f,5.f);
                    if (target == r.stage)
                        meter(x, y-h*.5f-5, r.aux, 3, worldX-r.x < 100 && AbsF(y-r.y+8.f) < 25);
                    else tint = {.72f,.74f,.82f};
                }
                else if (r.level >= 7 || (r.level == 1 && w < 15))
                {
                    region = Spark; w += 2*beat; h += 2*beat; flip = tick%2 != 0;
                }
                else if (r.level == 1 && beat > .63f)
                    stamp(KHit, Spark, x+4.f*wave, y+8, 10, 11, 5);
                else if (r.level == 3)
                {
                    flip = std::cos(r.age*1.38f) < 0;
                    const float sign = flip ? -1.f : 1.f;
                    slipstream(x-sign*19.f,y-2.f,sign,11.f,{.87f,.95f,1.f});
                }
                break;
            case KRadar:
                if (r.stage >= 9) stamp(KHit, Spark, x, y-18.f-beat*3.f, 10, 10, 5);
                else tint = {.62f,.62f,.7f};
                break;
            case KWindow:
                if ((int(worldX/24.f)+int((y-float(ClampI(r.stage,0,694)%36))/36.f))%5) return;
                z = 1; break;
            case KDebris:
                stamp(White, Original, x-2, y-10, 1, 5, 3, {1,.77f,.44f});
                stamp(White, Original, x+3, y-12, 1, 7, 3, {1,.94f,.71f});
                flip = tick%4 < 2; break;
            case KJoe:
                region = Helper; w += wave*1.5f; h -= wave*1.5f; break;
            case KVirus:
                tint = {1,.84f+.16f*wave,.82f+.18f*wave}; break;
            case KShield:
                w += beat*3; h += beat*3; tint = {.45f+.3f*beat,.85f,1};
                stamp(KHit,Spark,x+std::cos(clock*2.f)*w*.46f,y+std::sin(clock*2.f)*h*.46f,
                      5.f,5.f,5.f,{.6f,1.f,1.4f});
                break;
            case KLava:
                region = Lava; z = 1;
                tint = {1,.81f+.18f*std::sin(clock*5.f + y*.1f + worldX*.07f),.73f};
                break;
            case KFloorTile: case KSwitchPad:
            {
                z = 1;
                const int col = int(worldX/24.f);
                if (kind == KSwitchPad || (SwitchColumn(col) && y == RowY(SafeRow(r.level,col))+2.f))
                {
                    const bool pressed = kind != KSwitchPad;
                    stamp(KFloorTile, Original, x, y, w, h, 1);
                    region = Pad; z = 2; w = 20; h = pressed ? 10.f : 16.f+beat*2.f;
                    if (pressed) { y += 3; tint = {.35f,1,.85f}; }
                    else stamp(KHit, Spark, x, y-10.f-beat*2.f, 7, 7, 3);
                }
                else if (BridgeColumn(col)) tint = {.52f,1.2f,1};
                break;
            }
            case KEgg: case KTool:
                stamp(Shadow, Original, x, y+8, 13, 4, 2);
                y -= 1.f + wave*2.f;
                stamp(KHit, Spark, x+6, y-6-beat*3.f, 5, 5, 5);
                break;
            case KImp: case KMouse: case KCat: case KVacuum:
                stamp(Shadow, Original, x, y+h*.45f, w*.8f, 4, 2);
                y -= std::abs(wave)*1.8f;
                if (kind!=KImp)
                {
                    // Match the room enemy's actual sine path, including its
                    // direction reversal. Squash at the turn and stretch in flight.
                    const float speed = std::cos(r.age*1.8f+float(r.aux)*1.86f);
                    const float stretch = (AbsF(speed)-.5f)*.16f;
                    w *= 1.f+stretch;
                    h *= 1.f-stretch;
                    if (AbsF(speed)>.38f)
                    {
                        const float sign = speed<0.f ? -1.f : 1.f;
                        slipstream(x-sign*12.f,y+1.f,sign,10.f,{.99f,.9f,.68f});
                    }
                }
                break;
            case KOven:
            {
                region = Stove;
                const float dx = worldX - r.x;
                const float reach = (r.flags & (1 << r.stage)) ? 100.f : 32.f;
                meter(x, y-h*.5f-6, EnemyCount(r.level,r.stage)+9-r.aux, 9,
                      dx*float(r.facing) >= -8 && AbsF(dx)<reach && AbsF(y+11-r.y)<26);
                const float heat = ClampF(float(EnemyCount(r.level,r.stage)+9-r.aux)/9.f,0.f,1.f);
                stamp(KHit,Spark,x+wave*7,y-h*.5f+1,5+heat*5,4+heat*(6+beat*5),5);
                // The two side flames die away as the stove cools.
                if (heat>.33f)
                    for (float side : {-1.f,1.f})
                        stamp(KHit,Spark,x+side*12,y-16.f,heat*7,heat*(10+side*wave*4),5,
                              {1.2f,.55f,.16f},side<0);
                break;
            }
            case KProjectile:
                z = 15;
                if (r.level == 0) { art = White; w=4; h=2; tint={.06f,.025f,.08f}; }
                else if (r.level>=7 && r.stage<4 && !(r.flags & (1<<r.stage)))
                {
                    // Bare-handed swipes cannot travel beyond the short reach.
                    stamp(KHit,Spark,hero+facing*ClampF(AbsF(x-hero),12.f,31.f),y,12.f,10.f,9.f);
                    return;
                }
                else if (r.level == 8 && r.stage == 3 && ToonKind(r) == KOven)
                {
                    region = Drop; w=9; h=11;
                    stamp(KHit,Drop,x-facing*8.f,y+2.f*wave,5.f,6.f,9.f);
                    stamp(KHit,Drop,x-facing*14.f,y-3.f*wave,3.f,4.f,9.f);
                }
                else slipstream(x-6.f*facing,y-1.5f,facing,7.f,{1.f,.72f,.23f});
                break;
            case KHit:
            {
                z = (r.level == 3 || r.level == 4) ? 8.f : 15.f;
                flip = tick%2 != 0;
                if (r.level==3 || r.level==4)
                {
                    // Sparks for the tower shock, blue pressure ripples for the pump.
                    const bool pump = r.level==4;
                    const float p = ClampF(1.f-(r.cooldown-.08f)/(pump?.06f:.15f),0.f,1.f);
                    const float radius = 13.f+p*(pump?28.f:10.f);
                    for (int i=0;i<6;++i)
                    {
                        const float angle = float(i)*1.047198f+clock*2.f;
                        stamp(KHit,pump?Drop:Spark,x+radius*std::cos(angle),y+radius*std::sin(angle),
                              5.f-2.f*p,5.f-2.f*p,8.f,pump?Tint{.75f,1.3f,1.5f}:Tint{.76f,1.f,1.3f});
                    }
                }
                break;
            }
            default: break;
        }
        stamp(art, region, x, y, w, h, z, tint, flip);
    },cam);
}
}
