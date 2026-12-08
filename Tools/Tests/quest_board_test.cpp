#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/QuestBoard.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace QuestBoard;
    int checks=0;
    for (const Viewport v:{Viewport(480,270),Viewport(1280,720),Viewport(1440,1080),
                            Viewport(2560,1080),Viewport(3840,2160),Viewport(720,1280)})
    {
        assert(Pick(v,0,0)==NoneSelected);
        for(int key=ExitBook;key<ControlCount;++key)
        {
            const auto b=Bounds(key);
            assert(b.w>=45 && b.h>=45 && b.x>=0 && b.y>=0 && b.x+b.w<=Width && b.y+b.h<=Height);
            assert(!b.Has(b.x+b.w,b.CY()) && !b.Has(b.CX(),b.y+b.h));
            for(float dx:{.01f,.5f,.99f})for(float dy:{.01f,.5f,.99f})
            {
                assert(Pick(v,v.ToX(b.x+b.w*dx),v.ToY(b.y+b.h*dy))==key);
                ++checks;
            }
            for(int other=key+1;other<ControlCount;++other)
            {
                const auto o=Bounds(other);
                assert(b.x+b.w<=o.x || o.x+o.w<=b.x || b.y+b.h<=o.y || o.y+o.h<=b.y);
                assert(!SamePress(key,other,4,4,4,4));
            }
        }
    }
    assert(!Pick({0,0},0,0));
    for(int step=0;step<=Missions+1;++step)
    {
        int done=0,live=0;
        for(int i=1;i<=Missions;++i)
        {
            const auto state=Status(i,step);
            done+=state==Page::Completed;
            live+=state==Page::Current;
            assert((state==Page::Introduction)==(step==0 && i==1));
            assert((state==Page::Locked)==(i>Focus(step)));
            assert(SamePress(Primary,Primary,step,step,i,i));
            assert(!SamePress(Primary,Primary,step,step+1,i,i));
            assert(!SamePress(Primary,Primary,step,step,i,i+1));
            assert(SamePress(ExitBook,ExitBook,step,step+1,i,i+1));
        }
        assert(done==Cleared(step) && live==(step>=1 && step<=Missions?1:0));
        for(int c=0;c<Chapters;++c)
        {
            assert(Chapter(TabTarget(c,step))==c);
            if(c==Chapter(step))assert(TabTarget(c,step)==Focus(step));
        }
    }
    std::printf("PASS Springfield Stories journal, %d scaled targets, 675 mission states, chapter routing and stale clicks.\n",checks);
}
