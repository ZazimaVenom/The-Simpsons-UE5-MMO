// Run the production camera, art selector and visibility visitor outside Unreal.
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/DreamBackdrop.h"
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/DreamStageDraw.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <set>
#include <string>

namespace Back = DreamBackdrop;
static void Covers(const Back::Rect& r,int w,int h)
{
    assert(r.x<=0 && r.y<=0 && r.x+r.w>=255.999f && r.y+r.h>=223.999f);
    assert(std::abs(r.w/r.h-float(w)/float(h))<.00001f);
}
int main()
{
    const int sizes[][2]={{1983,793},{1999,787},{2022,778},{778,2021},{1983,793},
        {1774,887},{1983,793},{1341,1173},{1341,1173},{1341,1173},{1341,1173},
        {1341,1173},{1341,1173},{1340,1174},{1341,1173}};
    std::set<std::string> visited;
    int scans=0;
    assert(!*Back::Name(-1,0) && !*Back::Name(9,0));
    for (int level=0;level<Dream::LevelCount;++level)
    {
        for (int stage=0;stage<(level>=7?4:1);++stage)
        {
            const int i=level<7 ? level : 7+(level-7)*4+stage;
            const int w=sizes[i][0], h=sizes[i][1];
            assert(std::string(Back::Name(level,stage))==DreamScenery::Plates[i]);
            assert(visited.insert(Back::Name(level,stage)).second);
            float previousX=0, previousY=-1000;
            const float end=float(Dream::Width(level)-256);
            for (int k=0;k<=4096;++k)
            {
                const float t=float(k)/4096.f;
                const auto f=Back::Frame(level,w,h,end*t,800*t,t*50.f);
                Covers(f,w,h);
                if (level<7 && level!=3 && level!=4)
                {
                    assert(f.x<=previousX && f.y==0);
                    if (k>0) assert(f.x<previousX && previousX-f.x<.1f);
                    if (k==0) assert(f.x==0);
                    if (k==4096) assert(std::abs(f.x+f.w-256)<.0001f);
                }
                if (level==3)
                {
                    assert(f.x==0 && f.y>=previousY);
                    if (!k) assert(std::abs(f.y+f.h-224)<.0001f);
                    if (800*t>=694.f) assert(f.y==0);
                    if (k>0) assert(f.y-previousY<.15f);
                }
                if (level==4 && k>0) assert(std::abs(f.x-previousX)<.25f);
                previousX=f.x; previousY=f.y; ++scans;
            }
        }
    }
    assert(visited.size()==15);
    for (int level:{7,8})
    {
        Dream::Runner r; Dream::Enter(r,level);
        for (int i=0;i<4;++i)
        {
            r.stage=i;
            for (int x:{10,232})
            {
                r.x=float(256*i+x);
                assert(Back::Camera(r)==float(256*i));
                bool tool=false,enemy=false;
                DreamStageDraw::Paint(r,Back::Camera(r),0,[&](const DreamStageDraw::Sprite& s)
                {
                    if (s.art==Dream::KTool) { tool=true; assert(s.x==58); }
                    if (s.art==Dream::KCat || s.art==Dream::KMouse || s.art==Dream::KVacuum) enemy=true;
                });
                assert(tool && enemy);
            }
        }
        r.stage=4;
        assert(std::string(Back::Name(level,r.stage))==Back::Name(level,3));
        for (int x=10;x<=1014;++x)
        {
            r.x=float(x);
            const float hero=r.x-Back::Camera(r);
            assert(hero>=0 && hero<=256);
        }
        r.x=992;
        bool page=false;
        DreamStageDraw::Paint(r,Back::Camera(r),0,[&](const DreamStageDraw::Sprite& s)
        { if(s.art==DreamStageDraw::Flutter0 && s.x==224.f) page=true; });
        assert(page);
    }
    // A stationary target must converge at different render rates, without
    // oscillation, large teleports between levels or an integer pixel staircase.
    for (int hz:{30,60,120,144})
    {
        Back::Axis a;
        assert(a.Follow(100,0,true)==100.f);
        float prev=100;
        for (int f=0;f<hz;++f)
        {
            const float x=a.Follow(124,1.f/hz,false);
            assert(x>=prev && x<=124);
            if (!f) assert(x>100 && x<124 && x!=std::round(x));
            prev=x;
        }
        assert(std::abs(prev-124)<.0001f);
        assert(a.Follow(770,.01f,false)==770 && !a.velocity);
        assert(a.Follow(767,.01f,true)==767 && !a.velocity);
        for (int net:{5,12,30})
        {
            a.Follow(0,0,true);
            prev=0;
            for (int f=1;f<=hz*5;++f)
            {
                const float target=80.f*float((f*net)/hz)/float(net);
                const float x=a.Follow(target,1.f/hz,false);
                assert(x>=prev && x<=target && target-x<22);
                prev=x;
            }
        }
    }
    std::printf("PASS %d camera samples on 15 paintings, room edges and reward, 5/12/30 Hz snapshots at 30/60/120/144 fps.\n",scans);
}
