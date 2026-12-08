// Layout, DPI, modal boundaries and stale presses. Build with C++20.
#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/FamilyBoard.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace FamilyBoard;
    int n=0;
    for(View v:{View::Select,View::Run,View::Confirm,View::Won,View::Lost})
    for(bool next:{false,true})
    for(int i=Town;i<Count;++i)
    {
        const auto r=Bounds(i);
        assert(r.x>=0 && r.y>=0 && r.w>0 && r.h>0 && r.x+r.w<=Width && r.y+r.h<=Height);
        if(!Shown(v,i,next))continue;
        for(float sx:{.5f,1.f,1.4f,2.25f})
        for(float sy:{.6f,1.f,1.5f,2.75f})
        {
            assert(Pick(v,r.CX()*sx/sx,r.CY()*sy/sy,next)==i);
            ++n;
        }
        assert(Pick(v,r.x,r.y,next)==i);
        assert(Pick(v,r.x+r.w-.001f,r.y+r.h-.001f,next)==i);
        assert(Pick(v,r.x+r.w,r.y,next)!=i && Pick(v,r.x,r.y+r.h,next)!=i);
        for(int j=i+1;j<Count;++j) if(Shown(v,j,next))
        {
            const auto s=Bounds(j);
            assert(r.x+r.w<=s.x || s.x+s.w<=r.x || r.y+r.h<=s.y || s.y+s.h<=r.y);
        }
        for(View after:{View::Select,View::Run,View::Confirm,View::Won,View::Lost})
            if(v!=after && !Shown(after,i,next))assert(Pick(after,r.CX(),r.CY(),next)!=i);
    }
    assert(!Shown(View::Won,Next,false));
    assert(!Shown(View::Lost,Next,true));
    assert(!Shown(View::Run,Abandon,true));
    std::printf("Family Road Trip board: %d scaled hit checks passed.\n",n);
}
