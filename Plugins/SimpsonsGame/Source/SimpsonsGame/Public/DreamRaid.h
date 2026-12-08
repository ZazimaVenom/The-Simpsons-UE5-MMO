#pragma once

// Fixed-step, host-owned town raids. No actors, random draws, wall clocks or
// heap allocations. Projection to isometric screen coordinates belongs to UI.
#include "DreamTown.h"
#include <cmath>

namespace DreamRaid
{
inline constexpr int Hz=10, MaxUnits=12, MaxGuards=4, MaxWave=3, Gates=20, MaxGates=4*DreamTown::MaxSide, FirstDrop=20*Hz;
enum Phase : int { Idle, Playing, Victory, Defeat, Timeout, Retreat };
enum Error : int { NotPlaying=101, InvalidGate, InvalidWave, RallyBusy, AlreadySettled, InProgress };
struct Unit
{
    float x=0, y=0;
    int role=0, hp=0, maxHp=0, target=-1, cd=0, flash=0, swing=0;
    // Public effect clocks in simulation ticks. Link points to a teammate
    // for Sprinkle and to a second enemy for Sparky while swing is active.
    int jam=0, slow=0, heal=0, cheer=0, link=-1;
    // Host only. A receiver cannot extend a jam or choose a second hit.
    int resist=0, delivery=0, recipient=-1;
};
struct State
{
    int tick=0, limit=0, phase=Idle, focus=-1, rally=0;
    int ready[DreamTown::Roles]{}, sent=0, deployed[DreamTown::Roles]{}, count=0, guards=0;
    int total=0, broken=0, hq=-1, expansion=0;
    bool capture=false;
    int hp[DreamTown::MaxPlots]{}, maxHp[DreamTown::MaxPlots]{}, kind[DreamTown::MaxPlots]{}, level[DreamTown::MaxPlots]{};
    int flash[DreamTown::MaxPlots]{}, cd[DreamTown::MaxPlots]{}, aim[DreamTown::MaxPlots]{}, swing[DreamTown::MaxPlots]{}, jam[DreamTown::MaxPlots]{}, slow[DreamTown::MaxPlots]{};
    Unit units[MaxUnits]{}, guard[MaxGuards]{};

    // Host-only progression and tactical decisions, never supplied by a client.
    int bonus[DreamTown::Roles]{}, resist[DreamTown::MaxPlots]{}, nextWave=10, wave=0, plan=-1;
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
    for (int p=0;p<DreamTown::Lots(s);++p)
    {
        capacity+=s.maxHp[p];
        damage+=s.maxHp[p]-s.hp[p];
    }
    return capacity ? damage*100/capacity : 0;
}
inline bool Won(const State& s)
{
    return s.capture ? Percent(s)>=CapturePercent :
        (DreamTown::OpenLot(s,s.hq) && (!s.hp[s.hq] || s.broken*2>=s.total));
}
inline int Casualties(const State& s) { return s.sent-s.count; }
inline int Reserve(const State& s)
{
    int sum=0;
    for (int n:s.ready) sum+=n;
    return DreamTown::MinI(MaxUnits-s.sent,sum);
}
inline int Available(const State& s,int role)
{
    return DreamTown::IsRole(role) ? DreamTown::MinI(MaxUnits-s.sent,s.ready[role]) : 0;
}

// A new row and column add one gate to each edge. The inner lots keep
// their stable numbers after an expansion. Only the outer ring gets gates.
inline int GateCount(const State& s) { return 4*DreamTown::SideOf(s); }
inline float GateXFor(int n,int gate)
{
    return gate<n ? float(gate) : gate<2*n ? float(n)-.35f : gate<3*n ? float(3*n-1-gate) : -.65f;
}
inline float GateYFor(int n,int gate)
{
    return gate<n ? -.65f : gate<2*n ? float(gate-n) : gate<3*n ? float(n)-.35f : float(4*n-1-gate);
}
inline float GateX(const State& s,int gate) { return GateXFor(DreamTown::SideOf(s),gate); }
inline float GateY(const State& s,int gate) { return GateYFor(DreamTown::SideOf(s),gate); }
inline float GateX(int gate) { return GateXFor(DreamTown::Side,gate); }
inline float GateY(int gate) { return GateYFor(DreamTown::Side,gate); }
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
    return kind==1 ? 1.55f : kind==5 ? 2.05f : kind==9 ? 2.45f : kind==14 ? 3.f : 0.f;
}
inline int Durability(int kind,int level)
{
    if (kind<=0 || kind>DreamTown::Kinds || level<=0) return 0;
    const int base=kind==1 ? 640 : kind==5 || kind==9 || kind==14 ? 350 : kind==2 || kind==4 ? 255 : 295;
    return base+(level-1)*(kind==1 ? 150 : 85);
}
// Separate curves for home and visiting crews. The original three rows
// retain the original attack, interception and building reach values.
namespace Detail
{
struct Profile
{
    int hp, guardHp, power, guardPower, delay, guardDelay;
    float stride, guardStride, reach, guardReach;
};
inline constexpr Profile Stats[]={
    {72, 60, 8,6, 9,11,.064f,.054f, .51f, .57f},
    {58, 60,10,7,13,15,.052f,.042f,1.18f,1.08f},
    {126,90,14,9,15,15,.043f,.042f, .51f, .57f},
    {68, 58, 7,5,15,17,.051f,.045f,1.02f, .96f}, // Sprinkle
    {63, 58,10,7,14,16,.052f,.043f,1.12f,1.03f}, // Sparky
    {84, 69, 9,6,15,16,.062f,.051f, .68f, .72f}, // Buster
    {67, 56, 7,5,12,14,.079f,.067f, .54f, .61f}, // Penny
    {71, 58,10,6,14,15,.057f,.048f,1.06f,1.00f}, // Taffy
    {106,79,12,8,17,18,.046f,.041f, .82f, .76f}, // Otto Jr.
    {73, 61, 7,5,13,14,.056f,.047f, .95f, .88f}  // Dottie
};
static_assert(sizeof(Stats)/sizeof(Stats[0])==DreamTown::Roles);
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
    s.expansion=b.expansion;
    s.limit=MaxI(60,MinI(120,seconds))*Hz;
    s.hq=HQ(b);
    for (int r=0;r<Roles;++r)
    {
        s.ready[r]=MinI(MaxUnits,a.crew[r]);
        s.bonus[r]=Grade(a,1)-1+MaxI(0,Grade(a,Required(r))-1);
    }
    for (int p=0;p<Lots(s);++p)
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
        u.role=CrewAt(b,member);
        u.x=float(Col(s.hq))+(g==0 || g==3 ? -.5f : .5f);
        u.y=float(Row(s.hq))+(g<2 ? -.5f : .5f);
        u.hp=u.maxHp=Detail::Stats[u.role].guardHp+8*(Grade(b,1)-1)+4*Grade(b,Required(u.role));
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
    if (gate<0 || gate>=GateCount(s)) return InvalidGate;
    if (amount<1 || amount>MaxWave || amount>Available(s,role)) return InvalidWave;
    for (int j=0;j<amount;++j)
    {
        const int i=s.sent++;
        Unit& u=s.units[i];
        u.role=role;
        const float stagger=float((i*7)%MaxUnits-6)*.052f;
        u.x=GateX(s,gate)+((gate/DreamTown::SideOf(s))%2 ? 0.f : stagger);
        u.y=GateY(s,gate)+((gate/DreamTown::SideOf(s))%2 ? stagger : 0.f);
        u.hp=u.maxHp=Detail::Stats[role].hp+8*s.bonus[role];
        ++s.count;
        ++s.deployed[role];
        --s.ready[role];
    }
    return DreamTown::Ok;
}
inline int Rally(State& s,int plot)
{
    if (!Active(s)) return NotPlaying;
    if (!DreamTown::OpenLot(s,plot)) return DreamTown::BadPlot;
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
inline float ToLot(const Unit& u,int p) { return Distance2(u.x,u.y,float(DreamTown::Col(p)),float(DreamTown::Row(p))); }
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
    float weight=Stats[u.role].reach>=.95f ? 1.85f : .88f;
    for (int j=0;j<s.guards;++j)
    {
        if (!s.guard[j].hp) continue;
        const float d=Between(u,s.guard[j]);
        if (d<weight) { weight=d; target=DreamTown::MaxPlots+j; }
    }
    if (target>=0) return target;
    weight=1000.f;
    for (int p=0;p<DreamTown::Lots(s);++p)
    {
        if (!s.hp[p]) continue;
        const float d=ToLot(u,p);
        const float priority=d-(DreamTown::Specialist(s.kind[p])==u.role ? 1.1f : 0.f)
                             -(s.kind[p]==5 || s.kind[p]==9 || s.kind[p]==14 ? .36f : 0.f)
                             -(u.target==p ? .45f : 0.f)
                             -(u.role==5 && Range(s.kind[p])>0.f && !s.jam[p] ? 1.7f : 0.f);
        if (priority<weight) { weight=priority; target=p; }
    }
    return target;
}
inline void Hit(Unit& u,int damage)
{
    u.hp=DreamTown::MaxI(0,u.hp-damage);
    u.flash=5;
    if (!u.hp)
    {
        u.target=u.link=u.recipient=-1;
        u.swing=u.jam=u.slow=u.heal=u.cheer=u.resist=u.delivery=0;
    }
}
inline void Age(Unit& u,int tick)
{
    if (u.flash) --u.flash;
    if (u.swing && !--u.swing) u.link=-1;
    if (u.heal) --u.heal;
    if (u.cheer) --u.cheer;
    if (u.resist) --u.resist;
    if (u.jam) --u.jam;
    if (u.slow) --u.slow;
    if (u.cd && !u.jam && (!u.slow || !(tick&1))) --u.cd;
}

// An attacker's enemy IDs are lots 0..63 then the garrison. For a defender
// they are just the visiting slots. All extra hits use this one resolver, so
// a falling guard, a collapsed lot or a victory is counted exactly once.
inline bool Location(const State& s,bool defending,int id,float& x,float& y)
{
    if (id<0) return false;
    if (!defending && id<DreamTown::MaxPlots)
    {
        x=float(DreamTown::Col(id)); y=float(DreamTown::Row(id));
        return s.hp[id]>0;
    }
    if (defending ? id>=s.sent : id>=DreamTown::MaxPlots+s.guards) return false;
    const Unit& v=defending ? s.units[id] : s.guard[id-DreamTown::MaxPlots];
    x=v.x; y=v.y;
    return v.hp>0;
}
inline void Damage(State& s,bool defending,int id,int power)
{
    if (defending || id>=DreamTown::MaxPlots)
    {
        Unit& v=defending ? s.units[id] : s.guard[id-DreamTown::MaxPlots];
        if (!v.hp) return;
        Hit(v,power);
        if (defending && !v.hp) --s.count;
        return;
    }
    if (!s.hp[id]) return;
    s.hp[id]=DreamTown::MaxI(0,s.hp[id]-power);
    s.flash[id]=5;
    if (!s.hp[id])
    {
        ++s.broken;
        s.aim[id]=-1;
        s.swing[id]=s.slow[id]=s.jam[id]=s.resist[id]=0;
        if (s.focus==id) s.focus=-1;
    }
    if (Won(s)) s.phase=Victory;
}
inline void Support(State& s,Unit& u,bool defending)
{
    Unit* team=defending ? s.guard : s.units;
    const int count=defending ? s.guards : s.sent;
    int lowest=-1;
    for (int i=0;i<count;++i)
    {
        Unit& v=team[i];
        if (!v.hp || &u==&v || Between(u,v)>1.65f*1.65f) continue;
        // A second cheer refreshes the duration, never stacks the bonus.
        if (u.role==9) v.cheer=15;
        else if (v.hp<v.maxHp && (lowest<0 || v.hp*team[lowest].maxHp<team[lowest].hp*v.maxHp))
            lowest=i;
    }
    if (lowest>=0)
    {
        Unit& v=team[lowest];
        v.hp=DreamTown::MinI(v.maxHp,v.hp+(defending ? 6 : 9));
        v.heal=5;
        u.link=lowest;
    }
}
inline void Disrupt(State& s,bool defending,int id,int role)
{
    const auto mark=[role](int& jam,int& slow,int& resist)
    {
        if (role==7) slow=12;
        else if (!resist)
        {
            jam=12;
            // Three scouts cannot keep a single target offline forever.
            resist=38;
        }
    };
    if (defending || id>=DreamTown::MaxPlots)
    {
        Unit& v=defending ? s.units[id] : s.guard[id-DreamTown::MaxPlots];
        if (v.hp) mark(v.jam,v.slow,v.resist);
    }
    else if (s.hp[id] && Range(s.kind[id])>0.f) mark(s.jam[id],s.slow[id],s.resist[id]);
}
inline void Strike(State& s,Unit& u,bool defending,int target,float x,float y,bool repeat=false)
{
    const Profile& profile=Stats[u.role];
    int power=defending ? profile.guardPower+s.level[s.hq]-1 : profile.power+s.bonus[u.role];
    if (u.cheer) power+=defending ? 2 : 3;
    if (!defending && target<DreamTown::MaxPlots && DreamTown::Specialist(s.kind[target])==u.role) power+=4;
    u.swing=5; u.link=-1;
    Damage(s,defending,target,power);
    if (!Active(s)) return;
    if (u.role==3 || u.role==9) Support(s,u,defending);
    else if (u.role==5 || u.role==7) Disrupt(s,defending,target,u.role);
    else if (u.role==6 && !repeat)
    {
        u.delivery=3;
        u.recipient=target;
    }
    else if (u.role==4 || u.role==8)
    {
        const int lots=DreamTown::Lots(s);
        const int end=defending ? s.sent : lots+s.guards;
        float closest=1.65f*1.65f;
        for (int slot=0;slot<end && Active(s);++slot)
        {
            float tx=0,ty=0;
            const int i=defending || slot<lots ? slot : DreamTown::MaxPlots+slot-lots;
            if (i==target || !Location(s,defending,i,tx,ty)) continue;
            const float d=Distance2(x,y,tx,ty);
            if (u.role==4 && d<closest) { closest=d; u.link=i; }
            if (u.role==8 && d<=1.15f*1.15f) Damage(s,defending,i,power/2);
        }
        if (u.link>=0) Damage(s,defending,u.link,(power*2+1)/3);
    }
}
inline void TakeTurn(State& s,Unit& u,bool defending,float track)
{
    if (!u.hp || u.jam) return;
    const Profile& profile=Stats[u.role];
    const float reach=defending ? profile.guardReach : profile.reach;
    if (u.delivery && !--u.delivery)
    {
        // Special Delivery gets a second beat, but only on the original
        // recipient. Moving away, dropping or finishing the target cancels it.
        float x=0,y=0;
        const int id=u.recipient;
        u.recipient=-1;
        const float range=reach+(!defending && id<DreamTown::MaxPlots ? .2f : 0.f);
        if (Location(s,defending,id,x,y) && Distance2(u.x,u.y,x,y)<=range*range)
        {
            u.target=id;
            Strike(s,u,defending,id,x,y,true);
            return;
        }
    }
    const int next=defending ? ClosestCrew(s,u.x,u.y,12.f) : Choose(s,u);
    // Finish drawing a cast at the original target, even when a new rally
    // or a collapsed building has already changed the next walking goal.
    if (!u.swing || u.role<DreamTown::LegacyRoles) u.target=next;
    float x=0,y=0;
    if (!Location(s,defending,next,x,y)) return;
    const float range=reach+(!defending && next<DreamTown::MaxPlots ? .2f : 0.f);
    if (Distance2(u.x,u.y,x,y)>range*range)
    {
        const float speed=defending ? profile.guardStride : profile.stride;
        Walk(u,x,y,track,u.slow ? speed*.5f : speed,range);
        return;
    }
    if (u.cd) return;
    u.cd=defending ? profile.guardDelay : profile.delay;
    u.target=next;
    Strike(s,u,defending,next,x,y);
}
inline void Attack(State& s,int index) { TakeTurn(s,s.units[index],false,Track(index)); }
inline void Intercept(State& s,Unit& g) { TakeTurn(s,g,true,0.f); }
inline void Defend(State& s,int p)
{
    const float range=Range(s.kind[p]);
    if (!range || !s.hp[p] || s.jam[p]) return;
    s.aim[p]=ClosestCrew(s,float(DreamTown::Col(p)),float(DreamTown::Row(p)),range);
    if (s.aim[p]<0 || s.cd[p]) return;
    Unit& u=s.units[s.aim[p]];
    s.swing[p]=5;
    s.cd[p]=s.kind[p]==1 ? 19 : s.kind[p]==5 ? 16 : s.kind[p]==14 ? 20 : 13;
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
    for (int p=0;p<DreamTown::Lots(s);++p)
    {
        if (s.flash[p]) --s.flash[p];
        if (s.swing[p]) --s.swing[p];
        if (s.resist[p]) --s.resist[p];
        if (s.jam[p]) --s.jam[p];
        if (s.slow[p]) --s.slow[p];
        if (s.cd[p] && !s.jam[p] && (!s.slow[p] || !(s.tick&1))) --s.cd[p];
    }
    for (int i=0;i<s.sent;++i) Detail::Age(s.units[i],s.tick);
    for (int j=0;j<s.guards;++j) Detail::Age(s.guard[j],s.tick);
    for (int i=0;i<s.sent && Active(s);++i) Detail::Attack(s,i);
    if (!Active(s)) return;
    for (int g=0;g<s.guards;++g) Detail::Intercept(s,s.guard[g]);
    for (int p=0;p<DreamTown::Lots(s);++p) Detail::Defend(s,p);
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
        for (int p=0;p<DreamTown::Lots(s);++p)
        {
            if (!s.hp[p]) continue;
            if (!s.capture && s.total>=7 && p!=s.hq) continue;
            float cost=float(s.hp[p])*.008f;
            // A post is won by sustained damage. Shut down nearby defenders
            // first, then sweep the remaining lots instead of fixating on HQ.
            if (s.capture && Range(s.kind[p])) cost-=s.kind[p]==1 ? 2.f : 5.f;
            for (int j=0;j<DreamTown::Lots(s);++j)
            {
                const float range=Range(s.kind[j]);
                if (j!=p && range && s.hp[j] &&
                    Detail::Distance2(float(DreamTown::Col(p)),float(DreamTown::Row(p)),float(DreamTown::Col(j)),float(DreamTown::Row(j)))<=range*range)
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
    for (int g=0;g<GateCount(s);++g)
    {
        const float gx=GateX(s,g), gy=GateY(s,g);
        float cost=Detail::Distance2(gx,gy,float(DreamTown::Col(p)),float(DreamTown::Row(p)));
        for (int j=0;j<DreamTown::Lots(s);++j)
        {
            const float range=Range(s.kind[j]);
            if (range && s.hp[j] && Detail::Distance2(gx,gy,float(DreamTown::Col(j)),float(DreamTown::Row(j)))<range*range)
                cost+=.7f*float(s.level[j]);
        }
        if (cost<best) { best=cost; gate=g; }
    }
    if (Reserve(s))
    {
        int role=DreamTown::Specialist(s.kind[p]);
        bool expanded=false;
        for (int r=3;r<DreamTown::Roles;++r) expanded|=Available(s,r)>0;
        if (expanded)
        {
            // Pair support with an established front line. Prefer a fresh
            // role over repeating the same wave when the roster permits it.
            int score=-1000;
            for (int r=0;r<DreamTown::Roles;++r)
            {
                if (!Available(s,r)) continue;
                int value=(r==DreamTown::Specialist(s.kind[p]) ? 7 : 0)-12*s.deployed[r];
                if (r==2 && !s.wave) value+=18;
                if (r==5 && Range(s.kind[p])>0.f) value+=11;
                if (r==3 || r==9) value+=s.count>=2 ? 9 : -14;
                if (r==4 || r==8) value+=s.guards>=2 ? 8 : 3;
                if (r==6 && !s.count) value+=6;
                if (r==7 && s.guards) value+=5;
                if (value>score) { score=value; role=r; }
            }
        }
        else if (s.wave==0 && Available(s,2)) role=2;
        else if (!Available(s,role))
        {
            role=0;
            for (int r=1;r<DreamTown::Roles;++r)
                if (Available(s,r)>Available(s,role)) role=r;
        }
        const int waveSize=(role==3 || role==9) && s.count ? 1 : MaxWave;
        const int amount=DreamTown::MinI(waveSize,Available(s,role));
        if (Deploy(s,role,gate,amount)==0) ++s.wave;
    }
    if (s.count && !s.rally) (void)Rally(s,p);
    // A cluster of defensive buildings calls for a tighter wave interval.
    int defences=0;
    for (int j=0;j<DreamTown::Lots(s);++j)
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
    if (s.expansion!=b.expansion) return {BadTown};
    for (int p=0;p<Lots(s);++p)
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
