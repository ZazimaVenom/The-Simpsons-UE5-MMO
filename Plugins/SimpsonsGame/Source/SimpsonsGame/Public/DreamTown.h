#pragma once

// Portable Springfield rules. These functions have no clocks, random devices,
// allocations or platform dependencies. The host supplies elapsed seconds,
// identities and bot seeds. An invalid command never mutates either town.
#include <cstdint>

namespace DreamTown
{
inline constexpr int Side=5, Plots=Side*Side, Kinds=9, Roles=3, MaxLevel=3;
inline constexpr int FieldCount=68;
inline constexpr int MaxCash=1000000, MaxDonuts=10000, MaxCounter=1000000000;
inline constexpr int Payday=30, RaidWait=75, Protection=150;
struct Town
{
    int cash=0, donuts=0;
    int kind[Plots]{}, level[Plots]{};
    int crew[Roles]{}, training[Roles]{};
    int shield=0, cooldown=0, bank=0, box=0, clock=0;
    int raids=0, holds=0, victories=0, losses=0, defeats=0;
};
struct Result
{
    int error=0, won=0, attack=0, defence=0, loot=0;
};
template<class F> inline void Fields(Town& t,F visit)
{
    // Version 1. Keep the order stable across the save and owner snapshots.
    visit(t.cash); visit(t.donuts);
    for (int& v:t.kind) visit(v);
    for (int& v:t.level) visit(v);
    for (int& v:t.crew) visit(v);
    for (int& v:t.training) visit(v);
    visit(t.shield); visit(t.cooldown); visit(t.bank); visit(t.box); visit(t.clock);
    visit(t.raids); visit(t.holds); visit(t.victories); visit(t.losses); visit(t.defeats);
}
inline constexpr bool IsPlot(int i) { return i>=0 && i<Plots; }
inline constexpr bool IsRole(int i) { return i>=0 && i<Roles; }
inline constexpr int MinI(int a,int b) { return a<b ? a:b; }
inline constexpr int MaxI(int a,int b) { return a>b ? a:b; }
inline int AbsI(int n) { return n<0 ? -n:n; }
inline int Dist(int a,int b) { return AbsI(a/Side-b/Side)+AbsI(a%Side-b%Side); }
inline std::uint32_t Mix(std::uint32_t v)
{
    v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; return v^(v>>16);
}

inline const char* Name(int k)
{
    constexpr const char* Names[]={"Open lot","Simpsons house","Kwik-E-Mart","Springfield Elementary",
        "Lard Lad Donuts","Treehouse","Android's Dungeon","Power plant","Barney's Bowlarama","Police station"};
    return k>=0 && k<=Kinds ? Names[k]:"Unknown building";
}
inline const char* Perk(int k)
{
    constexpr const char* Text[]={
        "Choose a building to fill this lot.",
        "Sets the upgrade limit. Adds crew space, income and storage.",
        "Earns cash every 30 seconds. A nearby power plant boosts sales.",
        "Trains Pranksters and adds crew space.",
        "Bakes donuts every 30 seconds for specialist training.",
        "Guards nearby lots and houses two more crew per level.",
        "Trains Brainiacs who outsmart civic buildings.",
        "Boosts nearby shops, donut production and storage.",
        "Trains Mascots and earns cash from games.",
        "Guards its own lot and surrounding lots within two steps."
    };
    return k>=0 && k<=Kinds ? Text[k]:"";
}
inline const char* CrewName(int r)
{
    constexpr const char* Names[]={"Pranksters","Brainiacs","Mascots","Mixed crew"};
    return r>=0 && r<=Roles ? Names[r]:"Unknown crew";
}
inline const char* Specialty(int r)
{
    constexpr const char* Text[]={"Strong at the mart, donut shop and bowling alley.",
        "Strong at the school, power plant and police station.",
        "Strong at the house, treehouse and comic shop.",
        "Deploy up to twelve crew in waves from the edge of town."};
    return r>=0 && r<=Roles ? Text[r]:"";
}
enum ErrorCode : int
{
    Ok=0, BadTown, BadCommand, BadPlot, EmptyLot, Occupied, NoHouse, BadKind,
    NotEnoughCash, Limit, HouseFirst, NoSale, BadRole, NeedBuilding, Busy,
    FullCrew, NeedDonuts, NoIncome, TrainingHere, Rehouse, SelfVisit, Protected,
    Resting, NoCrew, BadSquad, FullWallet
};
inline const char* Message(int e)
{
    constexpr const char* Messages[]={
        "Done.","Town data is unavailable.","Unknown town command.","Pick a lot on the map.",
        "Select a building first.","That lot is already occupied.","Each town has one Simpsons house.",
        "Choose a building from the catalogue.","Collect or earn more cash first.",
        "This building is already at level 3.","Upgrade the Simpsons house first.",
        "The Simpsons house must stay in town.","Choose a crew role.",
        "Build the matching training venue first.","That class is still training.",
        "Crew housing is full. Upgrade a school, treehouse or house.",
        "Collect more donuts for this class.","Nothing ready to collect yet.",
        "Wait for training to finish before selling this venue.",
        "Build more crew housing before selling this lot.","Choose someone else's town.",
        "That neighbourhood is protected.","Your crew is still recovering.",
        "Train members of this crew before invading.","Choose a squad for the invasion.",
        "Your wallet is full. Spend some earnings first."
    };
    return e>=0 && e<=FullWallet ? Messages[e]:"Town command failed.";
}
inline int HQ(const Town& t)
{
    for (int i=0;i<Plots;++i) if (t.kind[i]==1) return i;
    return -1;
}
inline int Count(const Town& t,int k)
{
    int n=0; for (int v:t.kind) if (v==k) ++n; return n;
}
inline int Grade(const Town& t,int k)
{
    int best=0;
    for (int i=0;i<Plots;++i) if (t.kind[i]==k) best=MaxI(best,t.level[i]);
    return best;
}
inline int Cost(int k,int newLevel=1)
{
    constexpr int Base[]={0,260,95,115,130,90,155,210,180,200};
    if (k<1 || k>Kinds || newLevel<1 || newLevel>MaxLevel) return 0;
    if (k==1 && newLevel==1) return 0;
    return (Base[k]*(newLevel==1 ? 2:newLevel==2 ? 3:5))/2;
}
inline int SellValue(const Town& t,int plot)
{
    if (!IsPlot(plot) || t.kind[plot]<=1) return 0;
    int invested=0;
    for (int n=1;n<=MaxLevel && n<=t.level[plot];++n) invested+=Cost(t.kind[plot],n);
    return invested/2;
}
inline int Required(int r) { return r==0 ? 3:r==1 ? 6:r==2 ? 8:0; }
inline int TrainCost(int r) { return r==0 ? 25:r==1 ? 32:r==2 ? 40:0; }
inline int TrainDonuts(int r) { return r==1 ? 1:r==2 ? 2:0; }
inline int TrainTime(const Town& t,int r)
{
    if (!IsRole(r)) return 0;
    return (r==0 ? 16:r==1 ? 21:25)-4*MaxI(0,Grade(t,Required(r))-1);
}
inline int Capacity(const Town& t)
{
    int n=6;
    for (int i=0;i<Plots;++i)
    {
        if (t.kind[i]==1) n+=3*t.level[i];
        else if (t.kind[i]==3) n+=t.level[i];
        else if (t.kind[i]==5) n+=2*t.level[i];
    }
    return n;
}
inline int Total(const Town& t) { return t.crew[0]+t.crew[1]+t.crew[2]; }
inline int Reserved(const Town& t)
{
    int n=Total(t); for (int v:t.training) if (v>0) ++n; return n;
}
inline int Storage(const Town& t) { return 600+Grade(t,1)*400+Grade(t,7)*300; }
inline int BoxSize(const Town& t) { return 18+Grade(t,1)*12+Grade(t,7)*10; }
inline int Power(const Town& t,int p)
{
    if (!IsPlot(p)) return 0;
    int strength=0;
    for (int i=0;i<Plots;++i)
        if (t.kind[i]==7 && Dist(p,i)<=2) strength=MaxI(strength,t.level[i]);
    return strength;
}
inline int Income(const Town& t)
{
    constexpr int Yield[]={0,16,25,2,6,0,9,5,15,1};
    int n=0;
    for (int i=0;i<Plots;++i)
    {
        const int k=t.kind[i];
        if (k<1 || k>Kinds) continue;
        n+=t.level[i]*Yield[k];
        if (k==2 || k==6 || k==8) n+=Power(t,i)*4;
    }
    return n;
}
inline int Treats(const Town& t)
{
    int n=Grade(t,1);
    for (int i=0;i<Plots;++i)
        if (t.kind[i]==4) n+=2*t.level[i]+Power(t,i);
    return n;
}

inline bool Valid(const Town& t)
{
    if (t.cash<0 || t.cash>MaxCash || t.donuts<0 || t.donuts>MaxDonuts ||
        t.clock<0 || t.clock>=Payday || t.shield<0 || t.shield>86400 ||
        t.cooldown<0 || t.cooldown>86400 || t.bank<0 || t.bank>2700 || t.box<0 || t.box>84 ||
        t.raids<0 || t.raids>MaxCounter || t.holds<0 || t.holds>MaxCounter ||
        t.victories<0 || t.victories>MaxCounter || t.losses<0 || t.losses>MaxCounter ||
        t.defeats<0 || t.defeats>MaxCounter || t.raids!=MinI(MaxCounter,t.victories+t.losses)) return false;
    const int home=HQ(t);
    if (home<0 || Count(t,1)!=1) return false;
    for (int i=0;i<Plots;++i)
        if (t.kind[i]<0 || t.kind[i]>Kinds || t.level[i]<0 || t.level[i]>MaxLevel ||
            ((t.kind[i]==0)!=(t.level[i]==0)) || t.level[i]>t.level[home]) return false;
    for (int j=0;j<Roles;++j)
        if (t.crew[j]<0 || t.crew[j]>160 || t.training[j]<0 || t.training[j]>25 ||
            (t.training[j] && !Grade(t,Required(j)))) return false;
    return Reserved(t)<=Capacity(t);
}

inline void Start(Town& t,int seed)
{
    t=Town{};
    t.cash=520; t.donuts=12;
    t.crew[0]=3; t.crew[1]=2; t.crew[2]=1;
    // Vary the starter block while retaining equal budgets, crew and output.
    const std::uint32_t u=Mix(std::uint32_t(seed));
    constexpr int Cross[]={7,13,17,11};
    const int turn=int(u&3u);
    t.kind[12]=1; t.kind[Cross[turn]]=2; t.kind[Cross[(turn+1)%4]]=3;
    constexpr int Corners[]={6,8,18,16};
    t.kind[Corners[(turn+int((u>>2)&3u))%4]]=5;
    for (int i=0;i<Plots;++i) if (t.kind[i]) t.level[i]=1;
}
inline void Tick(Town& t,int seconds)
{
    if (seconds<=0) return;
    t.shield=MaxI(0,t.shield-seconds);
    t.cooldown=MaxI(0,t.cooldown-seconds);
    for (int i=0;i<Roles;++i)
    {
        if (t.training[i]<=0) continue;
        t.training[i]=MaxI(0,t.training[i]-seconds);
        if (t.training[i]==0) ++t.crew[i];
    }
    const std::int64_t elapsed=std::int64_t(t.clock)+seconds;
    const std::int64_t periods=elapsed/Payday;
    t.clock=int(elapsed%Payday);
    if (periods)
    {
        // Preserve already earned stock when selling a storage upgrade.
        if (t.bank<Storage(t)) t.bank+=int(periods*Income(t)>Storage(t)-t.bank ?
            Storage(t)-t.bank : periods*Income(t));
        if (t.box<BoxSize(t)) t.box+=int(periods*Treats(t)>BoxSize(t)-t.box ?
            BoxSize(t)-t.box : periods*Treats(t));
    }
}

inline int Act(Town& t,int op,int plot,int arg)
{
    if (!Valid(t)) return BadTown;
    if (op<1 || op>6) return BadCommand;
    if (op<=4 && !IsPlot(plot)) return BadPlot;
    if (op>=2 && op<=4 && !t.kind[plot]) return EmptyLot;
    switch (op)
    {
    case 1:
        if (arg==1) return NoHouse;
        if (arg<2 || arg>Kinds) return BadKind;
        if (t.kind[plot]) return Occupied;
        if (t.cash<Cost(arg)) return NotEnoughCash;
        t.cash-=Cost(arg); t.kind[plot]=arg; t.level[plot]=1; return Ok;
    case 2:
    {
        const int lv=t.level[plot]+1;
        if (lv>MaxLevel) return Limit;
        if (t.kind[plot]!=1 && lv>Grade(t,1)) return HouseFirst;
        const int cost=Cost(t.kind[plot],lv);
        if (t.cash<cost) return NotEnoughCash;
        t.cash-=cost; ++t.level[plot]; return Ok;
    }
    case 3:
        if (!IsPlot(arg)) return BadPlot;
        if (t.kind[arg]) return Occupied;
        t.kind[arg]=t.kind[plot]; t.level[arg]=t.level[plot];
        t.kind[plot]=t.level[plot]=0; return Ok;
    case 4:
    {
        if (t.kind[plot]==1) return NoSale;
        for (int r=0;r<Roles;++r)
            if (Required(r)==t.kind[plot] && t.training[r] && Count(t,t.kind[plot])==1) return TrainingHere;
        Town proposed=t;
        proposed.cash=MinI(MaxCash,t.cash+SellValue(t,plot));
        proposed.kind[plot]=proposed.level[plot]=0;
        if (Capacity(proposed)<Reserved(t)) return Rehouse;
        t=proposed; return Ok;
    }
    case 5:
        if (!IsRole(arg)) return BadRole;
        if (!Grade(t,Required(arg))) return NeedBuilding;
        if (t.training[arg]) return Busy;
        if (Reserved(t)>=Capacity(t)) return FullCrew;
        if (t.cash<TrainCost(arg)) return NotEnoughCash;
        if (t.donuts<TrainDonuts(arg)) return NeedDonuts;
        t.cash-=TrainCost(arg); t.donuts-=TrainDonuts(arg);
        t.training[arg]=TrainTime(t,arg); return Ok;
    case 6:
    {
        if (!t.bank && !t.box) return NoIncome;
        const int cash=MinI(MaxCash-t.cash,t.bank), box=MinI(MaxDonuts-t.donuts,t.box);
        if (!cash && !box) return FullWallet;
        t.cash+=cash; t.bank-=cash; t.donuts+=box; t.box-=box; return Ok;
    }
    default: return BadCommand;
    }
}

inline int Specialist(int k)
{
    if (k==2 || k==4 || k==8) return 0;
    if (k==3 || k==7 || k==9) return 1;
    if (k==1 || k==5 || k==6) return 2;
    return -1;
}
inline int Defence(const Town& t,int plot)
{
    if (!IsPlot(plot) || !t.kind[plot]) return 0;
    int cover=0;
    for (int i=0;i<Plots;++i)
    {
        if (i==plot) continue;
        if (t.kind[i]==5 && Dist(i,plot)<=2) cover+=t.level[i]+1;
        if (t.kind[i]==9 && Dist(i,plot)<=2) cover+=2*t.level[i]+1;
        if (t.kind[i]==1 && Dist(i,plot)==1) cover+=1;
    }
    const int site=t.kind[plot]==1 ? 2:t.kind[plot]==9 ? 2:t.kind[plot]==5 ? 1:0;
    // Strong clusters have a ceiling so every legal layout remains contestable.
    return 13+t.level[plot]+Grade(t,1)+MinI(6,Total(t)/2)+MinI(4,cover)+site;
}
inline void AddOne(int& n) { if (n<MaxCounter) ++n; }
// Evaluate the actual lot pattern for utility bonuses. Equal candidates are
// resolved by the bot's host-provided seed, so streets do not all look alike.
inline int BotPlot(const Town& t,int k,std::uint32_t seed)
{
    int best=-1, value=-1;
    for (int i=0;i<Plots;++i)
    {
        if (t.kind[i]) continue;
        int score=int(Mix(seed^std::uint32_t(i)*2654435761u)%7u);
        if (k==9 || k==5 || k==7)
        {
            for (int j=0;j<Plots;++j)
            {
                if (!t.kind[j] || Dist(i,j)>2) continue;
                if (k==7)
                {
                    const int kind=t.kind[j];
                    if (kind==2 || kind==4 || kind==6 || kind==8) score+=6;
                }
                else score+=t.kind[j]==1 ? 5:2;
            }
        }
        else if (k==2 || k==4 || k==6 || k==8) score+=Power(t,i)*5;
        if (score>value) { value=score; best=i; }
    }
    return best;
}
inline void Bot(Town& t,int seed)
{
    if (!Valid(t)) return;
    const std::uint32_t u=Mix(std::uint32_t(seed)+std::uint32_t(t.raids)*1367u);
    if (t.bank || t.box) (void)Act(t,6,0,0);

    // Keep a small reserve, then establish the three training venues before
    // spending excess income on upgrades and additional lots.
    if (Total(t)<4 && Reserved(t)<Capacity(t))
    {
        for (int j=0;j<Roles;++j)
        {
            const int r=(int(u%3u)+j)%Roles;
            if (Act(t,5,0,r)==Ok) return;
        }
    }
    constexpr int Order[3][8]={{2,3,4,6,8,9,7,5},{3,2,6,4,9,8,5,7},{2,3,8,4,7,6,9,5}};
    for (int k:Order[u%3u])
    {
        if (Count(t,k)) continue;
        const int p=BotPlot(t,k,u);
        if (p>=0 && Act(t,1,p,k)==Ok) return;
        break;
    }
    if (Reserved(t)<MinI(12,Capacity(t)))
    {
        int first=int((u>>8)%3u);
        for (int i=0;i<Roles;++i)
            if (t.crew[i]<t.crew[first] && !t.training[i] && Grade(t,Required(i))) first=i;
        if (Act(t,5,0,first)==Ok) return;
    }
    const int house=HQ(t);
    if (t.level[house]<MaxLevel)
    {
        if (Act(t,2,house,0)==Ok) return;
        // Accumulate enough cash for the next tier instead of repeatedly
        // buying smaller extras. The core commercial lots remain productive.
        if (Count(t,2) && Count(t,3) && Count(t,4)) return;
    }
    const int start=int((u>>16)%std::uint32_t(Plots));
    for (int j=0;j<Plots;++j)
    {
        const int i=(start+j)%Plots;
        if (t.kind[i] && t.level[i]<t.level[house] && Act(t,2,i,0)==Ok) return;
    }
    for (int j=0;j<8;++j)
    {
        const int k=2+(int(u%8u)+j)%8;
        if (Count(t,k)>=3) continue;
        const int p=BotPlot(t,k,u);
        if (p>=0 && Act(t,1,p,k)==Ok) return;
    }
    if (Reserved(t)<Capacity(t)) (void)Act(t,5,0,int(u%3u));
}
} // namespace DreamTown
