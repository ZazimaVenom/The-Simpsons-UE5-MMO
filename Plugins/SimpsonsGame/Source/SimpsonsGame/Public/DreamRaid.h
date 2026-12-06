#pragma once

// Fixed-step, host-owned town raids. No actors, random draws, wall clocks or
// heap allocations. Projection to isometric screen coordinates belongs to UI.
#include "DreamTown.h"
#include <cmath>

namespace DreamRaid
{
inline constexpr int Hz=10, MaxUnits=12, MaxGuards=4, MaxWave=3, Gates=20, FirstDrop=20*Hz;
enum Phase : int { Idle, Playing, Victory, Defeat, Timeout, Retreat };
enum Error : int { NotPlaying=101, InvalidGate, InvalidWave, RallyBusy, AlreadySettled, InProgress };
struct Unit
{
    float x=0, y=0;
    int role=0, hp=0, maxHp=0, target=-1, cd=0, flash=0, swing=0;
};
struct State
{
    int tick=0, limit=0, phase=Idle, focus=-1, rally=0;
    int ready[3]{}, sent=0, deployed[3]{}, count=0, guards=0;
    int total=0, broken=0, hq=-1;
    bool capture=false;
    int hp[25]{}, maxHp[25]{}, kind[25]{}, level[25]{};
    int flash[25]{}, cd[25]{}, aim[25]{}, swing[25]{};
    Unit units[MaxUnits]{}, guard[MaxGuards]{};

    // Host-only progression and tactical decisions, never supplied by a client.
    int bonus[3]{}, nextWave=10, wave=0, plan=-1;
    bool settled=false;
};
inline bool Active(const State& s) { return s.phase==Playing; }
inline bool Ended(const State& s) { return s.phase>=Victory && s.phase<=Retreat; }
// Planet posts use total structural damage. Partial damage counts even
// when the final building survives, and taking only the HQ never bypasses it.
inline constexpr int CapturePercent=90;
inline int Percent(const State& s)
{
    if (!s.capture) return s.total ? s.broken*100/s.total : 0;
    int capacity=0,damage=0;
    for (int p=0;p<DreamTown::Plots;++p)
    {
        capacity+=s.maxHp[p];
        damage+=s.maxHp[p]-s.hp[p];
    }
    return capacity ? damage*100/capacity : 0;
}
inline bool Won(const State& s)
{
    return s.capture ? Percent(s)>=CapturePercent :
        (DreamTown::IsPlot(s.hq) && (!s.hp[s.hq] || s.broken*2>=s.total));
}
inline int Casualties(const State& s) { return s.sent-s.count; }
inline int Reserve(const State& s)
{
    return DreamTown::MinI(MaxUnits-s.sent,s.ready[0]+s.ready[1]+s.ready[2]);
}
inline int Available(const State& s,int role)
{
    return DreamTown::IsRole(role) ? DreamTown::MinI(MaxUnits-s.sent,s.ready[role]) : 0;
}

// Clockwise from the north-west corner. Tile centres range over [0,4].
inline float GateX(int gate)
{
    return gate<5 ? float(gate) : gate<10 ? 4.65f : gate<15 ? float(14-gate) : -.65f;
}
inline float GateY(int gate)
{
    return gate<5 ? -.65f : gate<10 ? float(gate-5) : gate<15 ? 4.65f : float(19-gate);
}
inline const char* Message(int code)
{
    switch (code)
    {
    case NotPlaying: return "This invasion has ended.";
    case InvalidGate: return "Choose an entry point at the edge of town.";
    case InvalidWave: return "Choose a wave from your remaining crew.";
    case RallyBusy: return "Your rally is recharging.";
    case AlreadySettled: return "This result has already been applied.";
    case InProgress: return "The invasion is still in progress.";
    default: return DreamTown::Message(code);
    }
}
inline int Begin(State& s,const DreamTown::Town& a,const DreamTown::Town& b,int seconds=100);
inline int Deploy(State& s,int role,int gate,int amount=1);
inline int Rally(State& s,int plot);
inline void Withdraw(State& s);
inline void Step(State& s);
inline void Bot(State& s);
inline DreamTown::Result Settle(State& s,DreamTown::Town& a,DreamTown::Town& b);

inline float Range(int kind)
{
    return kind==1 ? 1.55f : kind==5 ? 2.05f : kind==9 ? 2.45f : 0.f;
}
inline int Durability(int kind,int level)
{
    if (kind<=0 || kind>DreamTown::Kinds || level<=0) return 0;
    const int base=kind==1 ? 640 : kind==5 || kind==9 ? 350 : kind==2 || kind==4 ? 255 : 295;
    return base+(level-1)*(kind==1 ? 150 : 85);
}
inline int Begin(State& s,const DreamTown::Town& a,const DreamTown::Town& b,int seconds)
{
    using namespace DreamTown;
    if (Active(s) || (Ended(s) && !s.settled)) return Busy;
    if (&a==&b) return SelfVisit;
    if (!Valid(a) || !Valid(b)) return BadTown;
    if (a.cooldown) return Resting;
    if (b.shield) return Protected;
    if (!Total(a)) return NoCrew;

    s=State{};
    s.phase=Playing;
    s.limit=MaxI(60,MinI(120,seconds))*Hz;
    s.hq=HQ(b);
    for (int r=0;r<Roles;++r)
    {
        s.ready[r]=MinI(MaxUnits,a.crew[r]);
        s.bonus[r]=Grade(a,1)-1+MaxI(0,Grade(a,Required(r))-1);
    }
    for (int p=0;p<Plots;++p)
    {
        s.aim[p]=-1;
        if (!b.kind[p]) continue;
        ++s.total;
        s.kind[p]=b.kind[p];
        s.level[p]=b.level[p];
        s.maxHp[p]=s.hp[p]=Durability(b.kind[p],b.level[p]);
    }
    // Sample the actual resident crew in proportion to each class. Guards
    // start at distinct junctions around the house and remain local to this raid.
    s.guards=MinI(MaxGuards,(Total(b)+2)/3);
    for (int g=0;g<s.guards;++g)
    {
        Unit& u=s.guard[g];
        const int member=(2*g+1)*Total(b)/(2*s.guards);
        u.role=member<b.crew[0] ? 0 : member<b.crew[0]+b.crew[1] ? 1 : 2;
        u.x=float(s.hq%Side)+(g==0 || g==3 ? -.5f : .5f);
        u.y=float(s.hq/Side)+(g<2 ? -.5f : .5f);
        u.hp=u.maxHp=(u.role==2 ? 90 : 60)+8*(Grade(b,1)-1)+4*Grade(b,Required(u.role));
    }
    return Ok;
}

inline int BeginCapture(State& s,const DreamTown::Town& a,const DreamTown::Town& b,int seconds=100)
{
    const int error=Begin(s,a,b,seconds);
    if (!error) s.capture=true;
    return error;
}

// Keep individuals on distinct tracks along the street so a wave remains
// readable. The same offset is used for every junction on that unit's route.
inline float Track(int index)
{
    return float((index*5)%MaxUnits-6)*.022f;
}
inline int Deploy(State& s,int role,int gate,int amount)
{
    if (!Active(s)) return NotPlaying;
    if (!DreamTown::IsRole(role)) return DreamTown::BadRole;
    if (gate<0 || gate>=Gates) return InvalidGate;
    if (amount<1 || amount>MaxWave || amount>Available(s,role)) return InvalidWave;
    for (int j=0;j<amount;++j)
    {
        const int i=s.sent++;
        Unit& u=s.units[i];
        u.role=role;
        const float stagger=float((i*7)%MaxUnits-6)*.052f;
        u.x=GateX(gate)+((gate/5)%2 ? 0.f : stagger);
        u.y=GateY(gate)+((gate/5)%2 ? stagger : 0.f);
        u.hp=u.maxHp=(role==0 ? 72 : role==1 ? 58 : 126)+8*s.bonus[role];
        ++s.count;
        ++s.deployed[role];
        --s.ready[role];
    }
    return DreamTown::Ok;
}
inline int Rally(State& s,int plot)
{
    if (!Active(s)) return NotPlaying;
    if (!DreamTown::IsPlot(plot)) return DreamTown::BadPlot;
    if (s.hp[plot]<=0) return DreamTown::EmptyLot;
    if (s.rally) return RallyBusy;
    s.rally=10*Hz;
    s.focus=plot;
    return DreamTown::Ok;
}
inline void Withdraw(State& s) { if (Active(s)) s.phase=Retreat; }

namespace Detail
{
inline float Distance2(float x,float y,float tx,float ty)
{
    return (tx-x)*(tx-x)+(ty-y)*(ty-y);
}
inline float ToLot(const Unit& u,int p) { return Distance2(u.x,u.y,float(p%5),float(p/5)); }
inline float Between(const Unit& u,const Unit& v) { return Distance2(u.x,u.y,v.x,v.y); }
inline float NearLane(float p,float track) { return std::floor(p-track)+.5f+track; }
inline void Approach(float& p,float goal,float step)
{
    if (std::abs(p-goal)<=step) p=goal;
    else p+=p<goal ? step : -step;
}

// Follow the street grid between lots. Change direction at junctions and
// choose the axis with the most distance left. Never walk through buildings.
// A retarget halfway down a block can reverse direction on that same street.
inline void Walk(Unit& u,float x,float y,float track,float speed,float reach)
{
    const float sx=NearLane(u.x,track), sy=NearLane(u.y,track);
    const bool onX=std::abs(sx-u.x)<.0001f, onY=std::abs(sy-u.y)<.0001f;
    if (!onX && !onY)
    {
        // Entry from one of the four outside edges.
        if (std::abs(u.y-sy)<std::abs(u.x-sx)) Approach(u.y,sy,speed);
        else Approach(u.x,sx,speed);
        return;
    }
    const float dx=x-u.x, dy=y-u.y;
    const bool horizontal=onY && (!onX || std::abs(dx)>std::abs(dy));
    float& p=horizontal ? u.x : u.y;
    const float delta=horizontal ? dx : dy;
    // Advance to the next junction unless the target is already within
    // reach of this street. Projecting the junction from the destination
    // avoids oscillation when a target lies midway between parallel roads.
    const float across=horizontal ? dy : dx;
    const float goal=std::abs(across)<=reach ? p+delta : NearLane(p+delta,track);
    const float lane=NearLane(p,track);
    const float dir=goal<p ? -1.f : 1.f;
    const float crossing=(lane-p)*dir>.0001f ? lane : lane+dir;
    Approach(p,std::abs(goal-p)<std::abs(crossing-p) ? goal : crossing,speed);
}
inline int ClosestCrew(const State& s,float x,float y,float radius)
{
    int best=-1;
    float score=radius*radius+1.f;
    for (int i=0;i<s.sent;++i)
    {
        const Unit& u=s.units[i];
        if (!u.hp) continue;
        const float d=Distance2(u.x,u.y,x,y);
        if (d>radius*radius) continue;
        // Mascots draw attention from nearby defenders.
        const float priority=d-(u.role==2 ? .32f : 0.f);
        if (priority<score) { best=i; score=priority; }
    }
    return best;
}
inline int Choose(const State& s,const Unit& u)
{
    if (s.focus>=0) return s.focus;
    // Neighbours intercept only in their immediate vicinity. A rally can
    // therefore break a skirmish and send the entire wave to a chosen lot.
    int target=-1;
    float weight=u.role==1 ? 1.85f : .88f;
    for (int j=0;j<s.guards;++j)
    {
        if (!s.guard[j].hp) continue;
        const float d=Between(u,s.guard[j]);
        if (d<weight) { weight=d; target=25+j; }
    }
    if (target>=0) return target;
    weight=1000.f;
    for (int p=0;p<25;++p)
    {
        if (!s.hp[p]) continue;
        const float d=ToLot(u,p);
        const float priority=d-(DreamTown::Specialist(s.kind[p])==u.role ? 1.1f : 0.f)
                             -(s.kind[p]==5 || s.kind[p]==9 ? .36f : 0.f)
                             -(u.target==p ? .45f : 0.f);
        if (priority<weight) { weight=priority; target=p; }
    }
    return target;
}
inline void Hit(Unit& u,int damage)
{
    u.hp=DreamTown::MaxI(0,u.hp-damage);
    u.flash=5;
    if (!u.hp) { u.target=-1; u.swing=0; }
}
inline void Age(Unit& u)
{
    if (u.flash) --u.flash;
    if (u.swing) --u.swing;
    if (u.cd) --u.cd;
}
inline void Attack(State& s,int index)
{
    Unit& u=s.units[index];
    if (!u.hp) return;
    u.target=Choose(s,u);
    const int p=u.target;
    if (p<0) return;
    const bool building=p<25;
    const float tx=building ? float(p%5) : s.guard[p-25].x;
    const float ty=building ? float(p/5) : s.guard[p-25].y;
    const float reach=(u.role==1 ? 1.18f : .51f)+(building ? .2f : 0.f);
    if (Distance2(u.x,u.y,tx,ty)>reach*reach)
    {
        Walk(u,tx,ty,Track(index),u.role==0 ? .064f : u.role==1 ? .052f : .043f,reach);
        return;
    }
    if (u.cd) return;
    u.cd=u.role==0 ? 9 : u.role==1 ? 13 : 15;
    u.swing=5;
    const int power=(u.role==0 ? 8 : u.role==1 ? 10 : 14)+s.bonus[u.role];
    if (!building)
    {
        Hit(s.guard[p-25],power);
        return;
    }
    const int damage=power+(DreamTown::Specialist(s.kind[p])==u.role ? 4 : 0);
    s.hp[p]=DreamTown::MaxI(0,s.hp[p]-damage);
    s.flash[p]=5;
    if (!s.hp[p])
    {
        ++s.broken;
        s.aim[p]=-1;
        s.swing[p]=0;
        if (s.focus==p) s.focus=-1;
    }
    if (Won(s)) s.phase=Victory;
}
inline void Intercept(State& s,Unit& g)
{
    if (!g.hp) return;
    g.target=ClosestCrew(s,g.x,g.y,10.f);
    if (g.target<0) return;
    Unit& u=s.units[g.target];
    const float reach=g.role==1 ? 1.08f : .57f;
    if (Between(g,u)>reach*reach)
    {
        Walk(g,u.x,u.y,0.f,g.role==0 ? .054f : .042f,reach);
        return;
    }
    if (g.cd) return;
    g.cd=g.role==0 ? 11 : 15;
    g.swing=5;
    Hit(u,(g.role==0 ? 6 : g.role==1 ? 7 : 9)+s.level[s.hq]-1);
    if (!u.hp) --s.count;
}
inline void Defend(State& s,int p)
{
    const float range=Range(s.kind[p]);
    if (!range || !s.hp[p]) return;
    s.aim[p]=ClosestCrew(s,float(p%5),float(p/5),range);
    if (s.aim[p]<0 || s.cd[p]) return;
    Unit& u=s.units[s.aim[p]];
    s.swing[p]=5;
    s.cd[p]=s.kind[p]==1 ? 19 : s.kind[p]==5 ? 16 : 13;
    // Damaged buildings respond more slowly until they go offline.
    s.cd[p]+=8*(s.maxHp[p]-s.hp[p])/s.maxHp[p];
    Hit(u,(s.kind[p]==1 ? 14 : s.kind[p]==5 ? 15 : 16)+2*(s.level[p]-1));
    if (!u.hp) --s.count;
}
} // namespace Detail

inline void Step(State& s)
{
    if (!Active(s)) return;
    ++s.tick;
    if (s.rally) --s.rally;
    if (s.rally<=3*Hz) s.focus=-1;
    if (!s.sent && s.tick>=FirstDrop) { s.phase=Retreat; return; }
    for (int p=0;p<25;++p)
    {
        if (s.flash[p]) --s.flash[p];
        if (s.swing[p]) --s.swing[p];
        if (s.cd[p]) --s.cd[p];
    }
    for (int i=0;i<s.sent;++i) Detail::Age(s.units[i]);
    for (int j=0;j<s.guards;++j) Detail::Age(s.guard[j]);
    for (int i=0;i<s.sent && Active(s);++i) Detail::Attack(s,i);
    if (!Active(s)) return;
    for (int g=0;g<s.guards;++g) Detail::Intercept(s,s.guard[g]);
    for (int p=0;p<25;++p) Detail::Defend(s,p);
    if (!s.count && !Reserve(s)) s.phase=Defeat;
    else if (s.tick>=s.limit) s.phase=Timeout;
}

// Bot planning issues only the commands available to a human. Pick an
// approach with fewer overlapping defences, then reinforce in visible waves.
// Large towns favour a direct route to the house, small towns a quick pair
// of exposed lots. A broken objective triggers a fresh evaluation.
inline void Bot(State& s)
{
    if (!Active(s) || s.tick<s.nextWave) return;
    if (s.plan<0 || !s.hp[s.plan])
    {
        float best=100000.f;
        for (int p=0;p<25;++p)
        {
            if (!s.hp[p]) continue;
            if (!s.capture && s.total>=7 && p!=s.hq) continue;
            float cost=float(s.hp[p])*.008f;
            // A post is won by sustained damage. Shut down nearby defenders
            // first, then sweep the remaining lots instead of fixating on HQ.
            if (s.capture && Range(s.kind[p])) cost-=s.kind[p]==1 ? 2.f : 5.f;
            for (int j=0;j<25;++j)
            {
                const float range=Range(s.kind[j]);
                if (j!=p && range && s.hp[j] &&
                    Detail::Distance2(float(p%5),float(p/5),float(j%5),float(j/5))<=range*range)
                    cost+=.5f*float(s.level[j]);
            }
            if (s.count)
            {
                float nearest=100.f;
                for (int n=0;n<s.sent;++n)
                    if (s.units[n].hp && Detail::ToLot(s.units[n],p)<nearest)
                        nearest=Detail::ToLot(s.units[n],p);
                cost+=nearest*.55f;
            }
            if (cost<best) { s.plan=p; best=cost; }
        }
    }
    if (s.plan<0) return;
    const int p=s.plan;
    int gate=0;
    float best=100000.f;
    for (int g=0;g<Gates;++g)
    {
        const float gx=GateX(g), gy=GateY(g);
        float cost=Detail::Distance2(gx,gy,float(p%5),float(p/5));
        for (int j=0;j<25;++j)
        {
            const float range=Range(s.kind[j]);
            if (range && s.hp[j] && Detail::Distance2(gx,gy,float(j%5),float(j/5))<range*range)
                cost+=.7f*float(s.level[j]);
        }
        if (cost<best) { best=cost; gate=g; }
    }
    if (Reserve(s))
    {
        int role=DreamTown::Specialist(s.kind[p]);
        if (s.wave==0 && Available(s,2)) role=2;
        else if (!Available(s,role))
        {
            role=0;
            for (int r=1;r<3;++r)
                if (Available(s,r)>Available(s,role)) role=r;
        }
        const int amount=DreamTown::MinI(MaxWave,Available(s,role));
        if (Deploy(s,role,gate,amount)==0) ++s.wave;
    }
    if (s.count && !s.rally) (void)Rally(s,p);
    // A cluster of defensive buildings calls for a tighter wave interval.
    int defences=0;
    for (int j=0;j<25;++j)
        if (s.hp[j] && Range(s.kind[j])>0.f) ++defences;
    s.nextWave=s.tick+(Reserve(s) ? (defences>=4 ? 16 : 24) : 8);
}

inline DreamTown::Result Settle(State& s,DreamTown::Town& a,DreamTown::Town& b)
{
    using namespace DreamTown;
    if (s.settled) return {AlreadySettled};
    if (!Ended(s)) return {InProgress};
    if (&a==&b) return {SelfVisit};
    if (!Valid(a) || !Valid(b)) return {BadTown};
    // The towns can earn income and finish training during an invasion.
    // Never overwrite those changes with the launch-time snapshots.
    int lost[Roles]{};
    for (int i=0;i<s.sent;++i)
        if (!s.units[i].hp) ++lost[s.units[i].role];
    for (int r=0;r<Roles;++r)
        if (a.crew[r]<lost[r]) return {BadTown};
    for (int p=0;p<Plots;++p)
        if (b.kind[p]!=s.kind[p] || b.level[p]!=s.level[p]) return {BadTown};

    Result result{};
    result.won=s.phase==Victory ? 1 : 0;
    result.attack=s.broken;
    result.defence=s.total-s.broken;
    a.cooldown=RaidWait;
    a.shield=0;
    b.shield=result.won ? Protection : RaidWait;
    AddOne(a.raids);
    for (int r=0;r<Roles;++r) a.crew[r]-=lost[r];
    if (result.won)
    {
        AddOne(a.victories);
        AddOne(b.defeats);
        const int room=MaxCash-a.cash;
        const int prize=MinI(room,25+5*s.broken+(!s.hp[s.hq] ? 10 : 0));
        const int take=MinI(room-prize,MinI(75,b.bank/5));
        b.bank-=take;
        result.loot=prize+take;
        a.cash+=result.loot;
    }
    else
    {
        AddOne(a.losses);
        AddOne(b.holds);
        b.cash=MinI(MaxCash,b.cash+20);
    }
    s.settled=true;
    return result;
}
} // namespace DreamRaid
