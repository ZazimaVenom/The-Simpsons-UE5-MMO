// Test the same foreground visitor used by the UE stage, including live
// personality changes in Bartman's five encounters. No renderer is required.
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/DreamStageDraw.h"
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Public/DreamWire.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

namespace FX = DreamStageDraw;
using Shot = std::vector<FX::Sprite>;

static Shot Sample(const Dream::Runner& runner,float wall)
{
    Shot shot;
    FX::Paint(runner,Dream::SceneryCameraX(runner),wall,[&](const FX::Sprite& s)
    {
        assert(s.w>0.f && s.h>0.f && s.z>0.f);
        assert(std::isfinite(s.x+s.y+s.w+s.h+s.z+s.tint.red+s.tint.green+s.tint.blue));
        assert(s.art>=0 && s.art<FX::ArtCount && s.region>=0 && s.region<FX::RegionCount);
        assert(s.x+s.w*.5f>=0 && s.x-s.w*.5f<=256);
        assert(s.y+s.h*.5f>=0 && s.y-s.h*.5f<=224);
        shot.push_back(s);
    });
    assert(shot.size()<=72);
    return shot;
}
static int Count(const Shot& shot,int art,int region=FX::Original)
{
    return int(std::count_if(shot.begin(),shot.end(),[=](const FX::Sprite& s)
        {return s.art==art && s.region==region;}));
}
static bool Equal(const FX::Sprite& a,const FX::Sprite& b)
{
    return a.art==b.art && a.region==b.region && a.flip==b.flip &&
        a.x==b.x && a.y==b.y && a.w==b.w && a.h==b.h && a.z==b.z &&
        a.tint.red==b.tint.red && a.tint.green==b.tint.green && a.tint.blue==b.tint.blue;
}
int main()
{
    constexpr std::array<int,5> cast={FX::Twins,FX::Barney,FX::Smithers,FX::SmithersEncore,FX::Burns};
    Dream::Runner r;
    r.id=1;
    Dream::Enter(r,1);
    for (int i=0;i<5;++i)
    {
        r.stage=i;
        r.x=Dream::Detail::BossX(i)-100.f;
        r.aux=i+5;
        for (int t=0;t<60;++t)
        {
            r.age=float(t)*.1f;
            const Shot shot=Sample(r,r.age);
            for (int id:cast) assert(Count(shot,id)==int(id==cast[i]));
            assert(!Count(shot,Dream::KBoss) && !Count(shot,FX::Apu) && !Count(shot,FX::FairyLisa));
            for (const auto& s:shot)
                if (s.art==cast[i])
                {
                    assert(s.x==Dream::Detail::BossX(i)-Dream::SceneryCameraX(r));
                    assert(s.y==Dream::Detail::BossY(r) && s.w==43 && s.h==32);
                }
        }
    }
    r.stage=5;
    r.x=1491.f;
    for (int id:cast) assert(!Count(Sample(r,.4f),id));
    Dream::Enter(r,3);
    r.stage=799;
    r.y=73;
    const auto summit=Sample(r,.3f);
    assert(Count(summit,Dream::KBoss)==1);
    r.cooldown=.18f;
    assert(Count(Sample(r,.3f),Dream::KHit,FX::Spark)==6);
    Dream::Enter(r,4);
    assert(Count(Sample(r,.1f),Dream::KHit,FX::Drop)==4);
    r.cooldown=.13f;
    assert(Count(Sample(r,.1f),Dream::KHit,FX::Drop)==10);
    Dream::Enter(r,0);
    r.special=.2f;
    const auto landed=Sample(r,.2f);
    r.special=0;
    assert(landed.size()==Sample(r,.2f).size()+2);
    r.x=988.f;
    r.doorLeft=1;
    r.doorRight=2;
    assert(Count(Sample(r,.5f),Dream::KDoor)==2);
    Dream::Enter(r,8);
    r.stage=3;
    r.x=904.f;
    r.aux=12;
    r.cooldown=.15f;
    assert(!Count(Sample(r,.4f),Dream::KProjectile,FX::Drop));
    r.flags=8;
    auto hot=Sample(r,.4f);
    assert(Count(hot,Dream::KProjectile,FX::Drop)==1 && Count(hot,Dream::KHit,FX::Drop)==2);
    r.aux=20;
    assert(hot.size()==Sample(r,.4f).size()+2);

    // Sweep complete runs with independent clocks, including the local 1000 s
    // rollover. Changing render cadence must never alter a network snapshot.
    int samples=0;
    std::size_t peak=0;
    for (int level=0;level<Dream::LevelCount;++level)
    {
        Dream::Enter(r,level);
        r.bot=true;
        bool animated=false;
        for (int t=0;t<9000 && !r.outcome && r.level==level;++t)
        {
            DreamWire::Packet before,after;
            before.Pack(r,nullptr,0);
            const float wall=std::fmod(999.5f+float(t)*.037f,1000.f);
            const auto first=Sample(r,wall), second=Sample(r,wall+.11f), repeated=Sample(r,wall);
            assert(std::equal(first.begin(),first.end(),repeated.begin(),repeated.end(),Equal));
            if (!std::equal(first.begin(),first.end(),second.begin(),second.end(),Equal)) animated=true;
            peak=std::max({peak,first.size(),second.size()});
            after.Pack(r,nullptr,0);
            assert(before.ok && after.ok && before.size==after.size &&
                !std::memcmp(before.data,after.data,std::size_t(before.size)));
            samples+=3;
            Dream::Step(r,Dream::Bot(r),1.f/30.f);
        }
        assert(animated && (level ? r.outcome==1 : r.level!=0));
    }
    std::printf("PASS five Bartman encounters and Homer Kong, nine animated dreams, %d render samples, %zu peak quads and unchanged host packets.\n",samples,peak);
}
