// Portable tests of the actual 30 Hz host code, with no engine dependency.
#include "FamilySim.h"
#include <cassert>
#include <climits>
#include <initializer_list>
#include <cstdio>
#include <type_traits>

namespace
{
using namespace FamilySim;
static_assert(std::is_trivially_copyable_v<State> && sizeof(State)<=96);
static_assert(Routes==10 && Heroes==5 && MaxDonuts<=24 && Hz==30);

void Boundaries()
{
    State s;
    assert(!Active(s) && !Ended(s) && !Valid(s) && Stars(s)==0 && Bot(s).bits==0);
    Step(s,{INT_MIN,INT_MIN});
    assert(s.tick==0 && !Start(s,-1,Bart) && !Start(s,Routes,Homer));
    assert(!Start(s,0,Heroes) && !Start(s,INT_MIN,INT_MAX));
    assert(Map(INT_MAX).count==0 && Target(INT_MIN)==0 && CameraX(s)==0);
    assert(!Platform(0,INT_MIN,INT_MAX).w && !Prop(INT_MAX,INT_MAX,INT_MAX).x);
    assert(!Platform(0,Map(0).count,0).w && !Prop(0,Map(0).items,0).x);
    for(int h=0;h<Heroes;++h)assert(*HeroName(h) && *Ability(h) && *Hint(h));
    assert(Start(s,0,Lisa) && Valid(s));
    assert(!Start(s,Routes,Marge) && s.hero==Lisa && s.route==0);
    Step(s,{INT_MIN,Heroes});assert(s.hero==Lisa && s.x==64);
    Step(s,{Left|Right,INT_MAX});assert(s.vx==0);
    for(int i=0;i<40;++i)Step(s,{Left});
    assert(s.x>=0 && CameraX(s)==0 && s.face==-1);
    const State valid=s;
    for(int bad:{INT_MIN,INT_MAX})
    {
        s=valid;s.vy=bad;assert(!Valid(s));
        s=valid;s.floor=bad;assert(!Valid(s));
        s=valid;s.invuln=bad;assert(!Valid(s));
        s=valid;s.mask=bad;assert(!Valid(s));
        s=valid;s.hero=bad;assert(!Valid(s));
        s=valid;s.x=bad;assert(!Valid(s));
        s=valid;s.route=bad;assert(!Valid(s) && !Active(s));
    }
    s=valid;s.mask=1<<Map(0).donuts;assert(!Valid(s));
    s=valid;s.floor=Map(0).count;assert(!Valid(s));
    s=valid;
    while(Active(s))Step(s,{});
    assert(Ended(s) && s.outcome<0 && s.tick==Duration && s.hp==4 && Stars(s)==0);
    Step(s,{Power|Jump,Maggie});assert(s.tick==Duration && s.hero==Lisa);
}

void Abilities()
{
    State s;
    assert(Start(s,0,Bart));
    Step(s,{Jump});
    const int first=s.vy;
    for(int i=0;i<9;++i)Step(s,{Jump});
    assert(s.extra && s.vy>first && s.floor==-1 && !s.active);
    Step(s,{});Step(s,{Jump});
    assert(s.active && s.vy< -15 && !s.extra);
    Step(s,{0,Homer});Step(s,{Jump,Bart});
    assert(!s.extra && !s.active && s.vy> -21); // no third jump by swapping
    while(s.floor<0)Step(s,{});
    assert(s.extra && s.y==570);
    Step(s,{Power|Right,Homer});
    assert(s.vx==25 && s.cooldown==45 && s.active==7);
    Step(s,{0,Lisa});Step(s,{Power,Lisa});
    assert(!s.stun && !s.active && s.cooldown>0);
    assert(Start(s,0,Marge));
    Step(s,{Jump});
    while(s.vy<=0)Step(s,{Power});
    for(int i=0;i<6;++i){Step(s,{Power});assert(s.active && s.vy<=3);}
    Step(s,{});Step(s,{});assert(s.vy>3 && !s.active);
    assert(Start(s,0,Lisa));Step(s,{Power});
    assert(s.stun==90 && s.active>0 && s.cooldown>s.stun);
    for(int i=0;i<140;++i)Step(s,{Power});
    assert(!s.stun && !s.cooldown && !s.active); // no auto-repeat
    Step(s,{});Step(s,{Power,Maggie});
    assert(s.hero==Maggie && s.active==60 && s.cooldown==120);
}

State OnPlatform(int route,int index,int hero)
{
    State s;
    assert(Start(s,route,hero));
    const Surface f=Platform(route,index,0);
    assert(f.w>0);
    s.floor=index;s.x=f.x+f.w/2;s.y=f.y;
    return s;
}
int FindFloor(int route,int kind)
{
    const auto& c=Map(route);
    for(int i=0;i<c.count;++i)if(c.floors[i].kind==kind)return i;
    return -1;
}

void Terrain()
{
    State s;
    assert(Start(s,0,Homer));
    while(s.floor>=0)Step(s,{Right});
    assert(s.coyote>0);
    Step(s,{Right|Jump});
    assert(s.vy<0 && s.coyote==0);
    s=OnPlatform(0,0,Homer);
    s.floor=-1;s.y-=12;s.vy=10;
    Step(s,{Jump});assert(s.floor==0 && s.buffer>0);
    Step(s,{});assert(s.floor<0 && s.vy<0 && !s.buffer);
    for(int kind:{Lift,Ferry})
    {
        const int index=FindFloor(0,kind);
        assert(index>=0);
        s=OnPlatform(0,index,Bart);
        bool moved=false;
        const int x=s.x,y=s.y;
        for(int i=0;i<120;++i)
        {
            Step(s,{});
            const auto f=Platform(s.route,index,s.tick);
            assert(s.floor==index && s.x==f.x+f.w/2 && s.y==f.y);
            if(x!=s.x || y!=s.y)moved=true;
        }
        assert(moved);
    }
    s=OnPlatform(0,FindFloor(0,Spring),Homer);
    s.y-=2;s.floor=-1;Step(s,{});
    assert(s.floor<0 && s.vy< -25);
    // Hazard contacts, protection and priority. Use the authored first lane.
    assert(Map(0).props[2].kind==Cone);
    s=OnPlatform(0,1,Bart);
    Step(s,{});assert(s.hp==3 && s.invuln==45);
    for(int i=0;i<44;++i)Step(s,{});
    assert(s.hp==3);Step(s,{});assert(s.hp==2);
    s=OnPlatform(0,1,Maggie);
    Step(s,{Power});assert(s.hp==4 && s.active);
    s=OnPlatform(0,1,Homer);Step(s,{Power});assert(s.hp==4);
    assert(Map(2).props[2].kind==Spark);
    s=OnPlatform(2,1,Bart);Step(s,{});assert(s.hp==3);
    s=OnPlatform(2,1,Maggie);
    for(int i=0;i<90;++i)Step(s,{});
    assert(s.hp==4);
    s=OnPlatform(2,1,Lisa);
    Step(s,{Power});
    for(int i=0;i<89;++i)Step(s,{});
    assert(s.hp==4 && s.stun==1);
    s=OnPlatform(0,0,Bart);
    Step(s,{});assert(Donuts(s)==1 && s.score==100);
    Step(s,{});assert(Donuts(s)==1 && s.score==100);
    while(!s.checkpoint && Active(s))Step(s,Bot(s));
    assert(s.checkpoint==1);
    const int mask=s.mask,score=s.score,hp=s.hp;
    s.y=706;s.floor=-1;s.vy=10;
    Step(s,{});
    assert(s.hp==hp-1 && s.floor>=0 && s.invuln && s.checkpoint==1 && s.mask==mask && s.score==score);
    assert(s.y==Map(s.route).floors[s.floor].y && s.x>500);
    s.hp=1;s.y=706;s.floor=-1;s.vy=20;Step(s,{});
    assert(s.outcome<0 && !s.hp && Stars(s)==0 && Ended(s));
}

void RoutesAndReplay()
{
    int plays=0;
    bool usedPower[Heroes]{};
    for(int r=0;r<Routes;++r)
    {
        const Course& c=Map(r);
        assert(*Name(r) && c.par>0 && c.par<Duration && c.finish>1280 && c.finish+40<=12000);
        assert(c.count>1 && c.count<=MaxFloors && c.items<=MaxProps && c.donuts<=MaxDonuts);
        assert(c.donuts>Target(r) && Target(r)>0 && c.floors[0].x==0);
        int flags=0,rings=0,goals=0;
        for(int i=0;i<c.items;++i)
        {
            const Item p=c.props[i];
            assert(p.x>0 && p.x<=c.finish && p.y>=100 && p.y<=630);
            if(p.kind==Flag)assert(p.id==++flags);
            if(p.kind==Donut)assert(p.id==rings++);
            if(p.kind==Goal){++goals;assert(p.x==c.finish);}
        }
        assert(flags==2 && rings==c.donuts && goals==1);
        for(int h=0;h<Heroes;++h)
        {
            // Vary the lift and patrol phases. A neutral start also exercises
            // the clock and verifies that the par star can actually be lost.
            for(int delay:{0,5,19,39,66,90,131,179})
            {
                State s;
                assert(Start(s,r,h));
                for(int t=0;t<delay;++t)Step(s,{});
                State replay=s;
                for(int t=0;Active(s) && t<Duration;++t)
                {
                    const Input keys=Bot(s);
                    Step(s,keys);Step(replay,keys);
                    if(s.active)usedPower[h]=true;
                    assert(Valid(s) && s.x==replay.x && s.y==replay.y && s.score==replay.score &&
                           s.mask==replay.mask && s.hp==replay.hp && s.floor==replay.floor);
                    assert(CameraX(s)>=0 && CameraX(s)+1280<=c.finish+350);
                }
                assert(s.outcome==1 && Ended(s) && s.hero==h && s.checkpoint==2 && s.x>=c.finish);
                assert(Donuts(s)>=Target(r) && s.score>0 && Stars(s)==2+(s.tick<=c.par));
                if(!delay)assert(Stars(s)==3);
                if(delay==179)assert(Stars(s)==2);
                const State won=s;
                Step(s,{Left|Jump|Power,(h+1)%Heroes});
                assert(s.tick==won.tick && s.hero==won.hero && s.score==won.score);
                s.mask=0;s.tick=c.par+1;assert(Stars(s)==1);
                s.tick=c.par;assert(Stars(s)==2);
                ++plays;
            }
        }
    }
    for(bool used:usedPower)assert(used);
    std::printf("Family Road Trip: %d clears across %d courses, %d heroes and 8 timing offsets.\n",plays,Routes,Heroes);
}
}

int main()
{
    Boundaries();
    Abilities();
    Terrain();
    RoutesAndReplay();
}
