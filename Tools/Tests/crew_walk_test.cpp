#include "CrewWalk.h"
#include <cassert>
#include <cstdio>
#include <cmath>

using namespace CrewWalk;
static void Counts(const Crowd& c,const DreamTown::Town& t)
{
    int types[DreamTown::Roles]{};
    for (const auto& person:c.people)
    {
        assert(person.role>=-1 && person.role<DreamTown::Roles);
        if(person.role>=0) ++types[person.role];
    }
    for(int i=0;i<DreamTown::Roles;++i) assert(types[i]==t.crew[i] && c.seen[i]==types[i]);
    assert(c.count==DreamTown::Total(t));
}
static void Arrivals(int expansion)
{
    DreamTown::Town t{};
    DreamTown::Start(t,7);
    t.expansion=expansion;
    const int edge=DreamTown::SideOf(t)-1;
    Crowd c;
    c.Sync(t,false,0);
    Counts(c,t);
    for(const auto& a:c.people) assert(a.joined<0);
    for(int r=0;r<DreamTown::Roles;++r)
    {
        const int p=DreamTown::Lot(edge,r%(edge+1));
        for(int q=0;q<DreamTown::Lots(t);++q)
            if(t.kind[q]==DreamTown::Required(r)) t.level[q]=1;
        t.kind[p]=DreamTown::Required(r); t.level[p]=3;
        const int time=30+r;
        t.training[r]=3;
        c.Sync(t,false,time-3); Counts(c,t);
        const auto before=c;
        t.training[r]=0;
        ++t.crew[r]; c.Sync(t,false,time); Counts(c,t);
        int found=0;
        for(int i=0;i<Seats;++i)
        {
            const auto& person=c.people[i];
            if(person.joined==time)
            {
                assert(person.role==r && before.people[i].role==-1);
                const auto pos=At(i,time,edge+1);
                assert(std::abs(pos.col-edge)<1.2 && std::abs(pos.row-r%(edge+1))<1.2);
                ++found;
            }
            else assert(person.role==before.people[i].role);
        }
        assert(found==1);
    }
    c.Sync(t,true,50); Counts(c,t);
    for(const auto& a:c.people) assert(a.joined<0);
    c.Sync(t,false,51); Counts(c,t);
    for(int r=0;r<DreamTown::Roles;++r)
    {
        --t.crew[r];
        c.Sync(t,false,55.+r); Counts(c,t);
    }
    for(int r=0;r<DreamTown::Roles;++r) t.crew[r]=Seats/DreamTown::Roles+int(r<Seats%DreamTown::Roles);
    c.Sync(t,true,71); Counts(c,t);
    assert(c.count==Seats);
    c.Reset();
    assert(!c.known && !c.count);
}
static bool Street(float n) { return std::abs((n+.5f)-std::round(n+.5f))<.00001f; }
int main()
{
    int samples=0;
    for(int side=5;side<=8;++side)
    {
        Arrivals(side-5);
        bool across[9]{},down[9]{};
        for(int i=0;i<Seats;++i)
        {
            auto prev=At(i,0,side);
            int mask=0;
            for(int t=1;t<=750;++t)
            {
                const auto p=At(i,t*.1,side);
                assert(p.frame>=0 && p.frame<5 && p.paused==(p.frame==0));
                assert(p.col>=-.5f && p.col<=side-.5f && p.row>=-.5f && p.row<=side-.5f);
                assert(Street(p.col) || Street(p.row));
                const float dx=p.col-prev.col,dy=p.row-prev.row;
                assert(std::abs(dx)+std::abs(dy)<.051f);
                if(std::abs(dx)>.02f && Street(p.row)) across[int(p.row+.5f)]=true;
                if(std::abs(dy)>.02f && Street(p.col)) down[int(p.col+.5f)]=true;
                mask|=1<<p.frame;prev=p;
                ++samples;
            }
            assert(mask==31);
        }
        for(int j=0;j<=side;++j) assert(across[j] && down[j]);
    }
    std::printf("PASS %d street samples, 10 roles, arrivals, retirement, scout visits, all roads on four grid sizes.\n",samples);
}
