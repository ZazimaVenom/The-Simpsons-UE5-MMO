// Standalone tests for the live, participant-only raid snapshot.
#include "RaidWire.h"
#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>

namespace
{
using DreamRaid::State;
using DreamRaid::Unit;
using RaidWire::Packet;

void SameUnit(const Unit& a,const Unit& b)
{
    assert(std::abs(a.x-b.x)<=1.f/512.f+1.e-6f && std::abs(a.y-b.y)<=1.f/512.f+1.e-6f);
    assert(a.role==b.role && a.hp==b.hp && a.maxHp==b.maxHp && a.target==b.target);
    assert(a.cd==b.cd && a.flash==b.flash && a.swing==b.swing);
    assert(a.jam==b.jam && a.slow==b.slow && a.cheer==b.cheer && a.heal==b.heal && a.link==b.link);
    assert(!b.resist && !b.delivery && b.recipient==-1);
}

Packet Check(const State& s)
{
    Packet p;
    assert(p.Encode(s) && p.size>0 && p.size<=RaidWire::Capacity);
    State t{};
    t.settled=true;
    assert(RaidWire::Decode(p.data,p.size,t));
    assert(s.capture==t.capture && s.expansion==t.expansion);
    assert(s.tick==t.tick && s.limit==t.limit && s.phase==t.phase && s.focus==t.focus && s.rally==t.rally);
    assert(s.sent==t.sent && s.count==t.count && s.guards==t.guards);
    assert(s.total==t.total && s.broken==t.broken && s.hq==t.hq);
    assert(!t.settled && t.wave==0 && t.plan==-1); // simulation bookkeeping stays on the host
    for (int i=0;i<DreamTown::Roles;++i) assert(s.ready[i]==t.ready[i] && s.deployed[i]==t.deployed[i]);
    for (int i=0;i<DreamTown::MaxPlots;++i)
    {
        assert(s.hp[i]==t.hp[i] && s.maxHp[i]==t.maxHp[i] && s.kind[i]==t.kind[i] && s.level[i]==t.level[i]);
        assert(s.jam[i]==t.jam[i] && s.slow[i]==t.slow[i] && !t.resist[i]);
        assert(s.flash[i]==t.flash[i] && s.cd[i]==t.cd[i] && s.aim[i]==t.aim[i] && s.swing[i]==t.swing[i]);
    }
    for (int i=0;i<s.sent;++i) SameUnit(s.units[i],t.units[i]);
    for (int i=0;i<s.guards;++i) SameUnit(s.guard[i],t.guard[i]);
    Packet q;
    assert(q.Encode(t) && p.size==q.size && !std::memcmp(p.data,q.data,p.size));
    return p;
}

void Reject(const std::uint8_t* data,int size)
{
    State t{};
    t.tick=555; t.hp[13]=479; t.units[6].role=2; t.wave=11;
    std::array<std::uint8_t,sizeof(State)> before;
    std::memcpy(before.data(),&t,sizeof(t));
    assert(!RaidWire::Decode(data,size,t));
    assert(!std::memcmp(before.data(),&t,sizeof(t)));
}
void Seal(Packet& p)
{
    const auto crc=RaidWire::Detail::Checksum(p.data,p.size-2);
    p.data[p.size-2]=std::uint8_t(crc);
    p.data[p.size-1]=std::uint8_t(crc>>8);
}
void BadField(Packet p,int pos,int width,unsigned value)
{
    for (int i=0;i<width;++i)
    {
        auto& byte=p.data[(pos+i)/8];
        const unsigned bit=1u<<((pos+i)&7);
        byte=std::uint8_t((byte&~bit)|((value>>i&1u) ? bit : 0u));
    }
    Seal(p);
    Reject(p.data,p.size);
}

// Maximum payload, including wounded lots and all optional animation fields.
State FullFrame(int expansion=3)
{
    State s{};
    s.expansion=expansion;
    s.phase=DreamRaid::Playing; s.limit=1200; s.tick=1199; s.focus=DreamTown::Lots(s)-1; s.rally=100;
    s.total=DreamTown::Lots(s); s.hq=12; s.count=s.sent=12; s.guards=4;
    for (int i=0;i<s.total;++i)
    {
        s.kind[i]=i==12 ? 1:9; s.level[i]=3;
        s.maxHp[i]=DreamRaid::Durability(s.kind[i],3); s.hp[i]=s.maxHp[i]-1;
        s.cd[i]=30; s.aim[i]=11; s.flash[i]=s.swing[i]=5;
        s.jam[i]=s.slow[i]=12; s.resist[i]=30;
    }
    for (int i=0;i<s.sent;++i)
    {
        s.units[i]=Unit{-1.f,float(DreamTown::SideOf(s)),4,254,255,67,30,5,5,12,12,5,15,66};
        ++s.deployed[4];
    }
    for (auto& g:s.guard) g=Unit{float(DreamTown::SideOf(s)),-1.f,4,255,255,11,30,5,5,12,12,5,15,10};
    s.settled=true; s.plan=3; s.wave=10;
    return s;
}

void DamageTests()
{
    const State s=FullFrame();
    const Packet p=Check(s);
    constexpr int header=97, lots=64*42, residents=12*85+4*79;
    static_assert((header+lots+residents+7)/8+2==518);
    assert(p.size==518);
    Reject(nullptr,p.size);
    Reject(p.data,-1); Reject(p.data,RaidWire::Capacity+1);
    for (int n=0;n<p.size;++n)
    {
        Reject(p.data,n);
        if (n>=3)
        {
            Packet q=p; q.size=n; Seal(q); Reject(q.data,n);
        }
    }
    for (int i=0;i<8*p.size;++i)
    {
        Packet q=p;
        q.data[i/8]^=std::uint8_t(1u<<(i&7));
        Reject(q.data,q.size);
    }
    Packet q=p;
    q.data[q.size-2]=0; ++q.size; Seal(q); Reject(q.data,q.size);
    BadField(p,0,8,1);     // unknown wire version
    BadField(p,8,11,1201); // beyond time limit
    BadField(p,30,3,DreamRaid::Victory); // intact house and grid
    BadField(p,30,3,DreamRaid::Timeout); // timer still running
    BadField(p,30,3,7);    // invalid phase
    BadField(p,33,7,65);   // invalid rally plot
    BadField(p,47,4,15);   // excessive reserves
    BadField(p,87,4,15);   // too many arrivals
    BadField(p,91,3,7);    // too many guards
    BadField(p,95,2,2);    // selected focus would be off the smaller board
    BadField(p,header,4,0); // empty kind on occupied plot
    BadField(p,header,4,1); // duplicate house
    BadField(p,header+4,2,0); // missing level on occupied plot
    BadField(p,header+7,10,1023); // current lot health exceeds maximum
    BadField(p,header+34,4,15); // jam lasts too long
    BadField(p,header+lots,4,10); // invalid unit role
    BadField(p,header+lots+4,12,2305); // position outside town bounds
    BadField(p,header+lots+44,7,69); // invalid guard target
    BadField(p,header+lots+63,4,13); // invalid disabled timer
    BadField(p,header+lots+71,3,6); // invalid heal timer
    BadField(p,header+lots+78,7,69); // invalid arc target
    BadField(p,header+lots+residents,1,1); // nonzero padding

    State bad=s;
    bad.kind[0]=DreamTown::Kinds+1; assert(!q.Encode(bad) && !q.size);
    bad=s; bad.units[0].x=std::numeric_limits<float>::quiet_NaN();
    assert(!q.Encode(bad) && !q.size);
    bad=s; bad.units[1].role=DreamTown::Roles; assert(!q.Encode(bad) && !q.size);
    bad=s; bad.count=3; assert(!q.Encode(bad) && !q.size);
    bad=s; bad.guards=99; assert(!q.Encode(bad) && !q.size);
    bad=s; bad.aim[0]=12; assert(!q.Encode(bad) && !q.size);
    bad=s; bad.sent=-1; assert(!q.Encode(bad) && !q.size);
    bad=s; bad.ready[4]=1; assert(!q.Encode(bad) && !q.size);

    // Exercise the parser after checksum verification, including alternate
    // valid payloads. Every accepted mutation must re-encode byte for byte.
    std::mt19937 rng(415);
    for (int i=0;i<8000;++i)
    {
        q=p;
        if (i%2)
        {
            q.size=3+int(rng()%(RaidWire::Capacity-2));
            for (int j=1;j<q.size-2;++j) q.data[j]=std::uint8_t(rng());
        }
        else q.data[1+rng()%(p.size-3)]^=std::uint8_t(1+rng()%255);
        Seal(q);
        State t{};
        if (RaidWire::Decode(q.data,q.size,t))
        {
            const auto result=Check(t);
            assert(result.size==q.size && !std::memcmp(result.data,q.data,q.size));
        }
        else Reject(q.data,q.size);
    }
}
}

int main()
{
    DamageTests();
    // A capture board is live even after its house falls. A regular town
    // would have finished. Check the exact 90% boundary and host/client mode.
    {
        auto s=FullFrame(0);
        s.capture=true;
        s.broken=22;
        for (int i=0;i<25;++i)
        {
            s.hp[i]=i<22 ? 0 : s.maxHp[i];
            s.slow[i]=s.jam[i]=0;
        }
        // Total durability is 13,420. Leave 1,343 and then 1,342.
        s.hp[22]=303;
        assert(DreamRaid::Percent(s)==89 && !s.hp[s.hq]);
        Packet p=Check(s);
        BadField(p,94,1,0); // Cannot relabel a live 89% capture as a town raid.
        s.hp[22]=302;
        assert(DreamRaid::Percent(s)==90);
        assert(!p.Encode(s)); // Host must already have finished.
        s.phase=DreamRaid::Victory;
        Check(s);
        s.hp[22]=303;
        assert(!p.Encode(s));
        std::puts("PASS one point below 90% and exact 90% capture boundary, destroyed headquarters and cross-mode rejection.");
    }
    // A host may settle a disconnect before the first simulation tick.
    {
        DreamTown::Town a{},b{};
        DreamTown::Start(a,123); DreamTown::Start(b,456);
        for (int& n:b.crew) n=0;
        State s{};
        assert(!DreamRaid::Begin(s,a,b) && !s.guards && !s.sent);
        Check(s);
        DreamRaid::Withdraw(s);
        assert(s.phase==DreamRaid::Retreat && !s.tick);
        assert(!DreamRaid::Settle(s,a,b).error);
        Check(s);
    }
    int frames=0,low=RaidWire::Capacity,high=0,bytes=0,finals[6]{};
    for (int id=1;id<=160;++id)
    {
        DreamTown::Town attacker{},defender{};
        DreamTown::Start(attacker,id);
        DreamTown::Start(defender,id+1000);
        if (id%3==0)
        {
            for (int i=0;i<25;++i)
            {
                defender.kind[i]=i==12 ? 1:2+i%8;
                defender.level[i]=3;
            }
        }
        if (id%4==0)
        {
            for (int& n:attacker.crew) n=1;
            attacker.crew[id%10]+=2;
        }
        State s{};
        assert(DreamRaid::Begin(s,attacker,defender,60+id%61)==0);
        while (true)
        {
            if (!(s.tick%2) || DreamRaid::Ended(s))
            {
                // Each call starts with a clean receiver, as after packet loss.
                const Packet p=Check(s);
                ++frames; bytes+=p.size;
                low=std::min(low,p.size); high=std::max(high,p.size);
            }
            if (DreamRaid::Ended(s)) break;
            assert(DreamRaid::Active(s) && s.tick<s.limit);
            if (id%10==1 && s.tick==55) DreamRaid::Withdraw(s);
            else
            {
                if (id%10==2)
                {
                    // A single drop while keeping reserves must end on the timer.
                    if (!s.tick) assert(!DreamRaid::Deploy(s,0,id%20));
                }
                else if (id%10) DreamRaid::Bot(s);
                DreamRaid::Step(s);
            }
        }
        ++finals[s.phase];
        assert(!DreamRaid::Settle(s,attacker,defender).error);
        Check(s);
    }
    for (int phase=DreamRaid::Victory;phase<=DreamRaid::Retreat;++phase) assert(finals[phase]>0);
    std::printf("PASS %d raid snapshots, %.1f bytes mean, %d..%d bytes observed, 518 worst case. "
                "Victory %d, defeat %d, timeout %d, retreat %d. Malformed and truncated frames rejected.\n",
                frames,double(bytes)/frames,low,high,finals[2],finals[3],finals[4],finals[5]);
}
