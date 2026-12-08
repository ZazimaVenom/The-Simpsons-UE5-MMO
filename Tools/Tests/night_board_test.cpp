// Exercise the production painter and hit regions without Slate or an engine.
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/NightBoard.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include <limits>

namespace
{
using namespace AfterDarkDraw;
constexpr int ActionCount=Pad+4;
int painted=0, samples=0, peak=0;
void Finite(std::initializer_list<float> values)
{
    for (float value:values) assert(std::isfinite(value));
}
struct Probe final : Canvas
{
    int depth=0, clips=0, boxes=0, segments=0, labels=0, images=0, scenes=0, sheetBits=0;
    int seenScenes=0;
    bool title=false, leave=false, start=false, browse=false, modal=false;
    void Geometry(float x,float y,float w,float h,float opacity) const
    {
        Finite({x,y,w,h,opacity});
        assert(w>0 && h>0 && opacity>=0 && opacity<=1);
        if (!depth) assert(x>=0 && y>=0 && x+w<=1280.001f && y+h<=720.001f);
        else assert(x>-1280 && y>-720 && x+w<2560 && y+h<1440);
    }
    void rect(float x,float y,float w,float h,unsigned rgb,float opacity,float radius) override
    {
        Geometry(x,y,w,h,opacity);
        assert(rgb<=0xffffff && std::isfinite(radius) && radius>=0);
        ++boxes;
    }
    void segment(float x,float y,float x2,float y2,float thickness,unsigned rgb,float opacity) override
    {
        Finite({x,y,x2,y2,thickness,opacity});
        assert(rgb<=0xffffff && thickness>0 && opacity>=0 && opacity<=1);
        ++segments;
    }
    void label(float x,float y,float w,float h,const char* str,int size,unsigned rgb,int align,float opacity) override
    {
        Geometry(x,y,w,h,opacity);
        assert(str && *str && size>0 && size<=100 && rgb<=0xffffff && align>=0 && align<=2);
        ++labels;
        const std::string text(str);
        title|=text.find("A F T E R")!=std::string::npos;
        leave|=text=="ESC   END" || text=="T   MY TOWN";
        start|=text=="ENTER     PLAY" || text=="ENTER     RETRY" || text=="Opening...";
        browse|=text=="CHOOSE EVENT";
        modal|=text=="End this round?";
    }
    void image(int sheet,float x,float y,float w,float h,float u,float v,float uw,float vh,
               float degrees,float opacity,bool) override
    {
        Geometry(x,y,w,h,opacity);
        Finite({u,v,uw,vh,degrees});
        assert(sheet>=0 && sheet<int(sizeof(Sheets)/sizeof(*Sheets)) && *Sheets[sheet]);
        assert(u>=0 && v>=0 && uw>0 && vh>0 && u+uw<=1 && v+vh<=1);
        if (sheet<3)
        {
            assert(uw>.8f && vh>.45f && (v<.5f ? v+vh<=.5f : v+vh<=1));
            seenScenes|=1<<(2*sheet+int(v>=.5f));
            ++scenes;
        }
        else
        {
            // The sample must stay within a single icon or animation cell.
            const int cols=sheet==3 ? 8 : 4, rows=sheet==3 ? 5 : 3;
            assert(int(u*cols)==int((u+uw)*cols) && int(v*rows)==int((v+vh)*rows));
        }
        sheetBits|=1<<sheet;
        ++images;
    }
    void clip(float x,float y,float w,float h) override
    {
        assert(!depth && !ox && !oy);
        Geometry(x,y,w,h,1);
        ++depth;
        ++clips;
    }
    void unclip() override
    {
        assert(depth==1 && !ox && !oy);
        --depth;
    }
};
void Paint(const View& v)
{
    Probe c{};
    Board(c,v);
    const bool active=AfterDark::Active(v.s), ended=AfterDark::Ended(v.s);
    assert(!c.ox && !c.oy && !c.depth && c.clips==(active ? 1 : ended ? 0 : 6));
    assert(c.title && c.leave && c.start==!active && c.browse==ended && c.modal==(active && v.confirm));
    assert(c.boxes>=10 && c.images>=5 && c.labels>=10);
    const int count=c.boxes+c.images+c.labels+c.segments;
    assert(count>=40 && count<=512);
    if (count>peak) peak=count;
    if (!active && !ended) assert(c.scenes==6 && c.seenScenes==63 && c.sheetBits==511);
    else
    {
        const int scene=ended && v.s.game==AfterDark::Marathon ? 1 : AfterDark::Mode(v.s);
        assert(c.scenes==1 && c.seenScenes==(1<<scene));
    }
    ++painted;
}

bool Enabled(const View& v,int id)
{
    if (v.busy || id<0 || id>=ActionCount) return false;
    if (AfterDark::Active(v.s))
    {
        if (v.confirm) return id==Quit || id==Resume;
        return id==Leave || (id>=Pad && id<Pad+(AfterDark::Mode(v.s)==0 ? 3 : 4));
    }
    if (id==Start || id==Leave) return true;
    return AfterDark::Ended(v.s) ? id==Browse : id<AfterDark::Games;
}
void Point(const View& v,float x,float y)
{
    int expected=NoAction;
    for (int id=0;id<ActionCount;++id)
    {
        if (!Enabled(v,id)) continue;
        const auto a=Bounds(id,AfterDark::Mode(v.s));
        if (x>=a.x && x<a.x+a.w && y>=a.y && y<a.y+a.h)
        {
            assert(expected==NoAction);
            expected=id;
        }
    }
    assert(Hit(v,x,y)==expected);
    ++samples;
}
void CheckTargets(View v)
{
    const int m=AfterDark::Mode(v.s);
    for (int id=0;id<ActionCount;++id)
    {
        const auto a=Bounds(id,m);
        if (Enabled(v,id))
        {
            assert(a.x>=0 && a.y>=0 && a.w>=40 && a.h>=40 && a.x+a.w<=1280 && a.y+a.h<=720);
            for (int j=id+1;j<ActionCount;++j)
            {
                if (!Enabled(v,j)) continue;
                const auto b=Bounds(j,m);
                assert(a.x+a.w<=b.x || b.x+b.w<=a.x || a.y+a.h<=b.y || b.y+b.h<=a.y);
            }
            for (float sx:{.5f,1.f,1.75f,2.25f})
                for (float sy:{.5f,1.f,1.35f,2.75f})
                    assert(Hit(v,(a.x+a.w*.5f)*sx/sx,(a.y+a.h*.5f)*sy/sy)==id);
            v.hover=v.pressed=id;
            Paint(v);
        }
        // Probe invisible targets too, including horizontal and vertical
        // gutters and the right/bottom half-open boundaries.
        for (float x:{a.x-.01f,a.x,a.x+a.w*.5f,a.x+a.w-.01f,a.x+a.w})
            for (float y:{a.y-.01f,a.y,a.y+a.h*.5f,a.y+a.h-.01f,a.y+a.h})
                Point(v,x,y);
    }
    for (int y=-1;y<=721;y+=13)
        for (int x=-1;x<=1281;x+=17) Point(v,float(x),float(y));
    Point(v,std::numeric_limits<float>::quiet_NaN(),12);
    Point(v,15,std::numeric_limits<float>::infinity());
    Paint(v);
}
void States(View v)
{
    CheckTargets(v);
    v.busy=true;
    CheckTargets(v);
    if (!AfterDark::Active(v.s)) return;
    v.confirm=true;
    CheckTargets(v);
    v.busy=false;
    CheckTargets(v);
    assert(Hit(v,1110,45)==NoAction);
    assert(Hit(v,425,410)==Resume && Hit(v,665,410)==Quit);
}

void Run(int game)
{
    View v{};
    v.selected=game;
    States(v);
    for (int i=0;i<AfterDark::Games;++i)
    {
        v.best[i]=AfterDark::Target(i,3);
        v.plays[i]=999999;
        v.leaders[i]=AfterDark::MaxScore;
        v.champions[i]="SpringfieldSuperstar";
    }
    v.tickets=999999;
    v.notice="Select an event for another run.";
    for (int reward:{5,6,11,12,17,18,20,21})
    {
        v.total=reward;
        v.pending=reward==21?243:0;
        v.hover=v.pressed=game;
        Paint(v);
    }
    assert(AfterDark::Begin(v.s,game,20261207u));
    int last=-1;
    while (AfterDark::Active(v.s))
    {
        const int mode=AfterDark::Mode(v.s);
        if (mode!=last)
        {
            States(v);
            last=mode;
        }
        const int key=AfterDark::Bot(v.s,74);
        if (key>=0) AfterDark::Act(v.s,key);
        v.hover=Pad+v.s.tick%4;
        v.pressed=key>=0 ? Pad+key : NoAction;
        v.time=float(v.s.tick)/AfterDark::Hz;
        v.lead=float(v.s.tick%7)*.5f-.5f;
        assert(AfterDark::Valid(v.s));
        Paint(v);
        assert(AfterDark::Step(v.s));
    }
    assert(AfterDark::Ended(v.s));
    v.pending=0;
    v.earned=24;
    States(v);
    v.earned=0;
    Paint(v);
}
}
int main()
{
    for (int i=0;i<AfterDark::Games;++i) Run(i);
    std::printf("PASS After Dark board, %d frames, %d hit probes, %d peak primitives, valid atlas UVs and balanced clips.\n",
                painted,samples,peak);
}
