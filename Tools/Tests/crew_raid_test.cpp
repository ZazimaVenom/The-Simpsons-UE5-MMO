// Portable coverage for the same clocks, role table and packet codec used by a live host.
#include "RaidWire.h"
#include "DreamPlanet.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>

namespace
{
using namespace DreamRaid;
using DreamTown::Town;
constexpr int Roles=DreamTown::Roles;
int samples=0,peak=0,bytes=0;
void RoundTrip(const State& s)
{
    RaidWire::Packet p,q;
    State v{};
    assert(p.Encode(s) && RaidWire::Decode(p.data,p.size,v));
    assert(q.Encode(v) && q.size==p.size && !std::memcmp(p.data,q.data,p.size));
    assert(s.expansion==v.expansion && GateCount(v)==GateCount(s));
    assert(s.hq==v.hq && s.focus==v.focus && s.phase==v.phase && s.broken==v.broken);
    assert(s.count==v.count && s.guards==v.guards && s.sent==v.sent && Reserve(s)==Reserve(v));
    for (int r=0;r<Roles;++r) assert(s.ready[r]==v.ready[r] && s.deployed[r]==v.deployed[r]);
    for (int i=0;i<s.sent+s.guards;++i)
    {
        const Unit& src=i<s.sent ? s.units[i] : s.guard[i-s.sent];
        const Unit& dst=i<s.sent ? v.units[i] : v.guard[i-s.sent];
        assert(src.role==dst.role && src.link==dst.link && src.target==dst.target && src.hp==dst.hp);
        assert(src.jam==dst.jam && src.slow==dst.slow && src.heal==dst.heal && src.cheer==dst.cheer);
        assert(!dst.resist && !dst.delivery && dst.recipient==-1);
    }
    for (int p0=0;p0<DreamTown::Lots(s);++p0)
        assert(s.hp[p0]==v.hp[p0] && s.slow[p0]==v.slow[p0] && s.jam[p0]==v.jam[p0] && !v.resist[p0]);
    ++samples; bytes+=p.size;
    if (peak<p.size) peak=p.size;
}
Town Home(int growth,int role=-1)
{
    Town t;
    DreamTown::Start(t,27);
    t.expansion=growth;
    if (role<0)
    {
        for (int& n:t.crew) n=1;
        t.crew[1]+=2;
    }
    else
    {
        for (int& n:t.crew) n=0;
        t.crew[role]=12;
    }
    assert(DreamTown::Valid(t));
    return t;
}
void Techniques()
{
    for (int role=3;role<Roles;++role)
    for (bool defence:{false,true})
    {
        const Town a=Home(0,defence ? 2 : role), b=Home(0,defence ? role : 2);
        State s;
        const int visitors=defence ? 2 : role;
        assert(!Begin(s,a,b) && !Deploy(s,visitors,0,3));
        Unit* own=defence ? s.guard : s.units;
        Unit* other=defence ? s.units : s.guard;
        Unit& u=own[0];
        assert(u.role==role && s.guards==4);
        for (int i=0;i<3;++i)
        {
            own[i].x=own[i].y=0.f;
            other[i].x=.1f*float(i+1); other[i].y=0.f;
        }
        own[1].hp-=10; own[2].hp=2;
        const int first=other[0].hp, second=other[1].hp, third=other[2].hp;
        Detail::TakeTurn(s,u,defence,0.f);
        assert(u.swing==5 && other[0].hp<first && u.target==(defence?0:DreamTown::MaxPlots));
        if (role==3)
        {
            assert(u.link==2 && own[2].hp==2+(defence?6:9) && own[2].heal==5);
            assert(!own[1].heal && !u.heal);
            own[1].hp=0; own[2].hp=own[2].maxHp-1;
            Detail::Support(s,u,defence);
            assert(!own[1].hp && own[2].hp==own[2].maxHp);
            own[1].hp=own[1].maxHp;
        }
        if (role==4) assert(u.link==(defence?1:DreamTown::MaxPlots+1) && other[1].hp<second && other[2].hp==third);
        if (role==5)
        {
            assert(other[0].jam==12 && other[0].resist==38);
            Detail::TakeTurn(s,other[0],!defence,0.f);
            assert(!other[0].swing);
            for (int i=0;i<12;++i) Detail::Age(other[0],i);
            Detail::Disrupt(s,defence,u.target,5);
            assert(!other[0].jam && other[0].resist==26);
        }
        if (role==6)
        {
            const int once=other[0].hp;
            for (int i=1;i<=3;++i)
            {
                Detail::Age(u,i);
                Detail::TakeTurn(s,u,defence,0.f);
                assert(i<3 ? other[0].hp==once : other[0].hp==once-(first-once));
            }
            assert(!u.delivery && u.recipient==-1);
        }
        if (role==7)
        {
            assert(other[0].slow==12);
            other[0].cd=10;
            for (int i=1;i<=6;++i) Detail::Age(other[0],i);
            assert(other[0].cd==7);
        }
        if (role==8) assert(other[1].hp<second && other[2].hp<third);
        if (role==9)
        {
            assert(!u.cheer && own[1].cheer==15 && own[2].cheer==15);
            const int hp=other[0].hp;
            Detail::TakeTurn(s,own[1],defence,0.f);
            assert(other[0].hp==hp-(first-hp)-(defence?2:3));
        }
        RoundTrip(s);
    }
    // Both hindrances also work against the building at the far corner,
    // even though its stable lot ID exceeds the whole starter board.
    for (int role:{5,7})
    {
        auto a=Home(0,role), b=Home(3);
        b.kind[63]=9; b.level[63]=1;
        State s;
        assert(!Begin(s,a,b) && !Deploy(s,role,15,1) && !Rally(s,63));
        s.units[0].x=7.5f; s.units[0].y=7.f;
        Detail::Attack(s,0);
        assert(s.hp[63]<s.maxHp[63]);
        if (role==5)
        {
            const int hp=s.units[0].hp;
            Detail::Defend(s,63);
            assert(s.jam[63]==12 && s.units[0].hp==hp && !s.swing[63]);
        }
        else
        {
            assert(s.slow[63]==12);
            s.cd[63]=12;
            for (int i=0;i<6;++i) Step(s);
            assert(s.cd[63]==9);
        }
        RoundTrip(s);
    }
}
void Blocks()
{
    int routes=0;
    for (int growth=0;growth<=3;++growth)
    {
        auto a=Home(0,2), b=Home(growth);
        const int side=DreamTown::SideOf(b), cells=side*side;
        b.kind[12]=2;
        b.kind[cells-1]=1; b.level[cells-1]=1;
        assert(DreamTown::Valid(b));
        for (int g=0;g<4*side;++g)
        {
            State s;
            assert(!Begin(s,a,b) && s.hq==cells-1 && GateCount(s)==4*side);
            assert(Rally(s,cells)==DreamTown::BadPlot && !Rally(s,cells-1));
            assert(Deploy(s,2,GateCount(s))==InvalidGate);
            for (int i=0;i<4;++i) assert(!Deploy(s,2,g,3));
            assert(!Reserve(s));
            RoundTrip(s);
            for (int i=0;i<MaxUnits;++i)
            for (int p=0;p<cells;++p)
            {
                Unit u=s.units[i];
                const float x=float(DreamTown::Col(p)), y=float(DreamTown::Row(p));
                for (int t=0;t<450 && Detail::ToLot(u,p)>.71f*.71f;++t)
                {
                    Detail::Walk(u,x,y,Track(i),.043f,.71f);
                    assert(u.x>=-1 && u.y>=-1 && u.x<=side && u.y<=side);
                    if (u.x<-.36f || u.y<-.36f || u.x>side-.64f || u.y>side-.64f) continue;
                    assert(std::abs(u.x-std::round(u.x))>=.36f || std::abs(u.y-std::round(u.y))>=.36f);
                }
                assert(Detail::ToLot(u,p)<=.71f*.71f);
                ++routes;
            }
        }
        // Neither a changed survey nor a modified outer lot can be settled
        // against the old layout.
        State s;
        assert(!Begin(s,a,b));
        Withdraw(s);
        if (growth<3)
        {
            ++b.expansion;
            assert(Settle(s,a,b).error==DreamTown::BadTown);
            --b.expansion;
        }
        b.kind[cells-2]=2; b.level[cells-2]=1;
        assert(Settle(s,a,b).error==DreamTown::BadTown);
    }
    std::printf("PASS %d street paths over 5x5 to 8x8 boards, stable edge lots, all gates, lost survey guards.\n",routes);
}
void Fights()
{
    int roles=0,wards=0,wins=0,losses=0,claims=0,stalls=0;
    for (int i=0;i<360;++i)
    {
        auto a=Home((i/4)%4,i%3==2?-1:i%Roles), b=Home(i%4,(i+3+i/10)%Roles);
        const bool capture=i%5==0;
        if (capture) DreamPlanet::Garrison(1+i/5,b);
        else
        {
            const int last=DreamTown::Lots(b)-1;
            if (i%2) { b.kind[12]=2; b.kind[last]=1; b.level[last]=1; }
            if (i%7==0)
                for (int p=0;p<=last;++p)
                {
                    b.kind[p]=b.kind[p]==1 ? 1:9;
                    b.level[p]=3;
                }
        }
        State s;
        assert(!(capture ? BeginCapture(s,a,b) : Begin(s,a,b)));
        for (int j=0;j<s.guards;++j) wards|=1<<s.guard[j].role;
        while (Active(s))
        {
            if (!(s.tick%3)) RoundTrip(s);
            Bot(s);
            Step(s);
        }
        RoundTrip(s);
        if (s.phase==Timeout) ++stalls;
        const int before=DreamTown::Total(a);
        int lost[Roles]{},original[Roles]{};
        for (int r=0;r<Roles;++r) original[r]=a.crew[r];
        for (int j=0;j<s.sent;++j)
        {
            roles|=1<<s.units[j].role;
            if (!s.units[j].hp) ++lost[s.units[j].role];
        }
        const auto result=Settle(s,a,b);
        assert(!result.error && DreamTown::Valid(a) && DreamTown::Valid(b));
        assert(DreamTown::Total(a)==before-Casualties(s));
        for (int r=0;r<Roles;++r) assert(a.crew[r]==original[r]-lost[r]);
        assert(Settle(s,a,b).error==AlreadySettled);
        if (result.won)
        {
            if (capture) { assert(Percent(s)>=90); ++claims; }
            else ++wins;
        }
        else ++losses;
    }
    assert(roles==(1<<Roles)-1 && wards==roles && wins && losses && claims);
    std::printf("PASS ten attacking and defending roles, seven special effects, %d wins, %d captures, %d holds (%d timed out).\n",wins,claims,losses,stalls);
    std::printf("PASS %d live crew frames, %.1f bytes mean, %d peak, hidden cooldowns omitted.\n",samples,double(bytes)/samples,peak);
}
}
int main() { Techniques(); Blocks(); Fights(); }
