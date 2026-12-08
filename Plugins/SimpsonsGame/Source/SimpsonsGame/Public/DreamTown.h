#pragma once

// Portable Springfield rules. These functions have no clocks, random devices,
// allocations or platform dependencies. The host supplies elapsed seconds,
// identities and bot seeds. An invalid command never mutates either town.
#include <cstdint>
#include "NightSim.h"

namespace DreamTown
{
inline constexpr int Side=5, Plots=Side*Side, Kinds=15, LegacyRoles=3, Roles=10, MaxLevel=3;
inline constexpr int CrewLimit=160, MaxTrainSeconds=25;
inline constexpr int RetireOp=8; // Command 7 is reserved for the raid request.
inline constexpr int MidwayGames=3, MaxTickets=9999, MaxMidScore=99999, MaxMidCombo=600;
inline constexpr int LegacyFieldCount=68, MidwayFieldCount=LegacyFieldCount+2+4*MidwayGames;
inline constexpr int TodayFieldCount=6, TodaySaveFieldCount=MidwayFieldCount+TodayFieldCount;
inline constexpr int FamilyCourses=10, FamilyStarTickets=10, FamilyMaxScore=99999, FamilyMaxTicks=5400;
inline constexpr int FamilyFieldCount=3*FamilyCourses+1, FamilySaveFieldCount=TodaySaveFieldCount+FamilyFieldCount;
inline constexpr int QuestFieldCount=4, ShopFieldCount=2, StorySaveFieldCount=FamilySaveFieldCount+QuestFieldCount+ShopFieldCount;
inline constexpr int ReelCount=9, ReelFieldCount=ReelCount+1, ReelSaveFieldCount=StorySaveFieldCount+ReelFieldCount;
inline constexpr int NightFieldCount=2*AfterDark::Games+1, NightSaveFieldCount=ReelSaveFieldCount+NightFieldCount;
#include "TownGrid.inl"
inline constexpr int CrewFieldCount=2*(Roles-LegacyRoles), CrewSaveFieldCount=NightSaveFieldCount+CrewFieldCount;
inline constexpr int LandFieldCount=1+2*(MaxPlots-Plots), FieldCount=CrewSaveFieldCount+LandFieldCount;
static_assert(NightSaveFieldCount==150 && CrewSaveFieldCount==164 && FieldCount==243, "A changed town format requires new account and bot readers");
inline constexpr int ReelStarTickets=5, ReelMaxScore=1000000;
inline constexpr int MaxCash=1000000, MaxDonuts=10000, MaxCounter=1000000000;
inline constexpr int Payday=30, RaidWait=75, Protection=150;
struct Town
{
    int cash=0, donuts=0;
    int kind[MaxPlots]{}, level[MaxPlots]{}, expansion=0;
    int crew[Roles]{}, training[Roles]{};
    int shield=0, cooldown=0, bank=0, box=0, clock=0;
    int raids=0, holds=0, victories=0, losses=0, defeats=0;
    int tickets=0, midBest[MidwayGames]{}, midLevel[MidwayGames]{1,1,1};
    int midPlays[MidwayGames]{}, midStars[MidwayGames]{}, midCombo=0;
    int todayDay=0, todayProgress[3]{}, todayPending=0, todayMode=0;
    int familyStars[FamilyCourses]{}, familyBest[FamilyCourses]{}, familyTicks[FamilyCourses]{};
    int familyPending=0;
    int questStep=0, questProgress=0, questCash=0, questTickets=0;
    int shopOwned=0, shopDisplay=0;
    int reelBest[ReelCount]{}, reelPending=0;
    int nightBest[AfterDark::Games]{}, nightPlays[AfterDark::Games]{}, nightPending=0;
    // Transient only. A scout may see one more defender than the layout allows.
    bool nightScoutSeat=false;
};
struct Result
{
    int error=0, won=0, attack=0, defence=0, loot=0;
};
template<class F> inline void LegacyFields(Town& t,F visit)
{
    // Save format 2 and wire version 1. This prefix must remain byte-for-byte stable.
    visit(t.cash); visit(t.donuts);
    for (int p=0;p<Plots;++p) visit(t.kind[p]);
    for (int p=0;p<Plots;++p) visit(t.level[p]);
    for (int r=0;r<LegacyRoles;++r) visit(t.crew[r]);
    for (int r=0;r<LegacyRoles;++r) visit(t.training[r]);
    visit(t.shield); visit(t.cooldown); visit(t.bank); visit(t.box); visit(t.clock);
    visit(t.raids); visit(t.holds); visit(t.victories); visit(t.losses); visit(t.defeats);
}
template<class F> inline void MidwayFields(Town& t,F visit)
{
    visit(t.tickets);
    for (int& v:t.midBest) visit(v);
    for (int& v:t.midLevel) visit(v);
    for (int& v:t.midPlays) visit(v);
    for (int& v:t.midStars) visit(v);
    visit(t.midCombo);
}
template<class F> inline void TodayFields(Town& t,F visit)
{
    visit(t.todayDay);
    for (int& p:t.todayProgress) visit(p);
    visit(t.todayPending);
    visit(t.todayMode);
}
template<class F> inline void FamilyFields(Town& t,F visit)
{
    for (int& v:t.familyStars) visit(v);
    for (int& v:t.familyBest) visit(v);
    for (int& v:t.familyTicks) visit(v);
    visit(t.familyPending);
}
inline void ClearFamily(Town& t)
{
    FamilyFields(t,[](int& v){ v=0; });
}
template<class F> inline void QuestFields(Town& t,F visit)
{
    visit(t.questStep); visit(t.questProgress);
    visit(t.questCash); visit(t.questTickets);
}
inline void ClearQuests(Town& t)
{
    QuestFields(t,[](int& v){ v=0; });
}
template<class F> inline void ShopFields(Town& t,F visit)
{
    visit(t.shopOwned); visit(t.shopDisplay);
}
template<class F> inline void ReelFields(Town& t,F visit)
{
    for (int& v:t.reelBest) visit(v);
    visit(t.reelPending);
}
inline void ClearReels(Town& t)
{
    ReelFields(t,[](int& v){ v=0; });
}
template<class F> inline void NightFields(Town& t,F visit)
{
    for (int& v:t.nightBest) visit(v);
    for (int& v:t.nightPlays) visit(v);
    visit(t.nightPending);
}
template<class F> inline void CrewFields(Town& t,F visit)
{
    // Seven additional counts, then seven clocks. Nothing is inserted in
    // front of the account and bot records from versions 2 through 8.
    for (int r=LegacyRoles;r<Roles;++r) visit(t.crew[r]);
    for (int r=LegacyRoles;r<Roles;++r) visit(t.training[r]);
}
template<class F> inline void LandFields(Town& t,F visit)
{
    visit(t.expansion);
    for (int p=Plots;p<MaxPlots;++p) visit(t.kind[p]);
    for (int p=Plots;p<MaxPlots;++p) visit(t.level[p]);
}
inline bool QuestValid(const Town& t);
inline bool Owned(const Town& t,int item);
inline void StoryMilestones(Town& t);
inline void StoryAction(Town& t,int op,int arg,int beforeCash,int beforeDonuts);
inline void StoryPoints(Town& t,int score);
inline bool ShopValid(const Town& t);
template<class F> inline void Fields(Town& t,F visit)
{
    LegacyFields(t,visit);
    MidwayFields(t,visit);
    TodayFields(t,visit);
    FamilyFields(t,visit);
    QuestFields(t,visit);
    ShopFields(t,visit);
    ReelFields(t,visit);
    NightFields(t,visit);
    CrewFields(t,visit);
    LandFields(t,visit);
}
inline void ClearMidway(Town& t)
{
    t.tickets=t.midCombo=0;
    for (int i=0;i<MidwayGames;++i)
    {
        t.midLevel[i]=1;
        t.midBest[i]=t.midPlays[i]=t.midStars[i]=0;
    }
}
inline bool HasMidway(const Town& t)
{
    if (t.tickets || t.midCombo) return true;
    for (int i=0;i<MidwayGames;++i)
        if (t.midLevel[i]!=1 || t.midBest[i] || t.midPlays[i] || t.midStars[i]) return true;
    return false;
}
inline constexpr bool IsPlot(int i) { return i>=0 && i<MaxPlots; }
inline constexpr bool IsRole(int i) { return i>=0 && i<Roles; }
inline constexpr int MinI(int a,int b) { return a<b ? a:b; }
inline constexpr int MaxI(int a,int b) { return a>b ? a:b; }
inline int AbsI(int n) { return n<0 ? -n:n; }
inline int Dist(int a,int b) { return AbsI(Row(a)-Row(b))+AbsI(Col(a)-Col(b)); }
inline std::uint32_t Mix(std::uint32_t v)
{
    v^=v>>16; v*=0x7feb352du; v^=v>>15; v*=0x846ca68bu; return v^(v>>16);
}

// Channel 6's Springfield Today. The host supplies the UTC day and accepted
// events. Completed counters are their own receipt, including the sweep bonus.
inline constexpr int TodayBonus=24, TodayMaxDay=2932896;
inline int TodayReward(int slot) { return slot>=0 && slot<3 ? 8+slot*4 : 0; }
inline int TodayVariant(const Town& t,int slot)
{
    if (t.todayDay<=0 || t.todayDay>TodayMaxDay || slot<0 || slot>=3) return 0;
    // Shift the second and third rows every 3 and 9 days for 27 distinct cards.
    const int day=t.todayDay;
    return (day + (slot==1 ? day/3 : slot==2 ? day/9 : 0))%3;
}
inline int TodayGoal(const Town& t,int slot)
{
    const int v=TodayVariant(t,slot);
    if (slot==0) return v==0 ? 2 : v==1 ? 3 : 100;
    if (slot==1) return 300+v*150;
    if (slot==2) return t.todayMode ? 4 : 750+v*375;
    return 0;
}
inline const char* TodayName(const Town& t,int slot)
{
    constexpr const char* Headline[3][3]={
        {"Kwik-E Payday","Class Clown","Cash Register"},
        {"Dream Weaver","Extra Credit","Grade A"},
        {"Sideshow Special","Clown College","Krusty's Jackpot"}
    };
    if (slot<0 || slot>2) return "";
    if (slot==2 && t.todayMode) return "Mayor's Orders";
    return Headline[slot][TodayVariant(t,slot)];
}
inline const char* TodayHint(const Town& t,int slot)
{
    if (slot==0)
    {
        constexpr const char* TownJobs[]={"Collect town earnings twice.",
            "Start training or collect income 3 times.","Collect $100 from town payouts."};
        return TownJobs[TodayVariant(t,slot)];
    }
    if (slot==1) return "Score in dreams, ranked races or Family Road Trip.";
    if (slot==2) return t.todayMode ? "Build or upgrade, or collect income 4 times." :
        "Score at the park, win a raid or take a post.";
    return "";
}
inline int TodayDestination(const Town& t,int slot)
{
    if (slot==0) return TodayVariant(t,0)==1 ? 1 : 0;
    if (slot==1) return 2;
    return slot==2 && !t.todayMode ? 3 : 0;
}
inline int TodayCompleted(const Town& t)
{
    int n=0;
    for (int slot=0;slot<3;++slot) if (t.todayProgress[slot]==TodayGoal(t,slot)) ++n;
    return n;
}
inline bool TodayValid(const Town& t)
{
    // At most 60 tickets per calendar day. The upper bound doubles as
    // overflow protection for the held balance and stale purchase check.
    if (t.todayDay<0 || t.todayDay>TodayMaxDay || t.todayMode<0 || t.todayMode>1 ||
        t.todayPending<0 || t.todayPending>t.todayDay*60 ||
        (t.todayPending && t.tickets!=MaxTickets) || (!t.todayDay && t.todayMode)) return false;
    for (int i=0;i<3;++i)
        if (t.todayProgress[i]<0 || t.todayProgress[i]>(t.todayDay ? TodayGoal(t,i) : 0)) return false;
    return true;
}
inline void ClearToday(Town& t)
{
    t.todayDay=t.todayPending=t.todayMode=0;
    for (int& p:t.todayProgress) p=0;
}
inline void TodayOpen(Town& t,int day,bool park)
{
    if (day<=0 || day>TodayMaxDay || day<t.todayDay) return;
    if (t.todayDay<day)
    {
        t.todayDay=day;
        t.todayMode=park ? 0 : 1;
        for (int& p:t.todayProgress) p=0;
    }
    else if (!park && !t.todayMode)
    {
        // Closing the park mid-day switches to a reachable alternative, never
        // resets a paid stamp and never switches back before the next issue.
        const int previous=TodayGoal(t,2);
        t.todayProgress[2]=t.todayProgress[2]*4/previous;
        t.todayMode=1;
    }
}
// The shop compares the full balance so an old request cannot be replayed
// when held tickets immediately refill the visible wallet after a purchase.
inline int TodayBalance(const Town& t) { return t.tickets+t.todayPending+t.familyPending+t.questTickets+t.reelPending+t.nightPending; }
inline void TodayDeposit(Town& t)
{
    const int amount=MinI(t.todayPending,MaxTickets-t.tickets);
    t.tickets+=amount;
    t.todayPending-=amount;
    const int family=MinI(t.familyPending,MaxTickets-t.tickets);
    t.tickets+=family;
    t.familyPending-=family;
    const int story=MinI(t.questTickets,MaxTickets-t.tickets);
    t.tickets+=story;
    t.questTickets-=story;
    const int reels=MinI(t.reelPending,MaxTickets-t.tickets);
    t.tickets+=reels;
    t.reelPending-=reels;
    const int night=MinI(t.nightPending,MaxTickets-t.tickets);
    t.tickets+=night;
    t.nightPending-=night;
}

// All five heroes share a route record. The server awards only improvements
// to the star record, even if a different hero beats the best time or score.
inline bool FamilyUnlocked(const Town& t,int course)
{
    return course>=0 && course<FamilyCourses && (course==0 || t.familyStars[course-1]>0);
}
inline int FamilyTotal(const Town& t)
{
    int sum=0;
    for (int stars:t.familyStars) sum+=stars;
    return sum;
}
inline bool FamilyValid(const Town& t)
{
    for (int i=0;i<FamilyCourses;++i)
    {
        const int stars=t.familyStars[i], score=t.familyBest[i], ticks=t.familyTicks[i];
        if (stars<0 || stars>3 || score<0 || score>FamilyMaxScore || ticks<0 || ticks>FamilyMaxTicks) return false;
        if (stars ? (!ticks || !FamilyUnlocked(t,i)) : (ticks || score)) return false;
    }
    return t.familyPending>=0 && t.familyPending<=FamilyTotal(t)*FamilyStarTickets &&
           (!t.familyPending || t.tickets==MaxTickets);
}
inline bool Valid(const Town& t);
#include "DreamReels.inl"
#include "NightAwards.inl"
// Called only for a host-simulated clear. Returns -1 for rejected results,
// zero on a replay without a new star, otherwise tickets earned (incl. held).
inline int FamilyFinish(Town& t,int course,int stars,int score,int ticks)
{
    if (!FamilyUnlocked(t,course) || stars<1 || stars>3 || score<0 || score>FamilyMaxScore ||
        ticks<1 || ticks>FamilyMaxTicks || !Valid(t)) return -1;
    const int award=MaxI(0,stars-t.familyStars[course])*FamilyStarTickets;
    t.familyStars[course]=MaxI(stars,t.familyStars[course]);
    t.familyBest[course]=MaxI(score,t.familyBest[course]);
    if (!t.familyTicks[course] || ticks<t.familyTicks[course]) t.familyTicks[course]=ticks;
    t.familyPending+=award;
    TodayDeposit(t);
    StoryPoints(t,score);
    StoryMilestones(t);
    return award;
}
inline void TodayAdvance(Town& t,int slot,int units)
{
    if (!t.todayDay || slot<0 || slot>=3 || units<=0) return;
    const int goal=TodayGoal(t,slot);
    int& progress=t.todayProgress[slot];
    if (progress>=goal) return;
    progress+=MinI(units,goal-progress);
    if (progress==goal)
    {
        t.todayPending+=TodayReward(slot);
        if (TodayCompleted(t)==3) t.todayPending+=TodayBonus;
        TodayDeposit(t);
    }
}
inline void TodayVictory(Town& t)
{
    if (!t.todayMode) TodayAdvance(t,2,TodayGoal(t,2));
}
inline void TodayAction(Town& t,int op,int collected)
{
    if (!t.todayDay) return;
    if (op==5 && TodayVariant(t,0)==1) TodayAdvance(t,0,3);
    if (op==6) TodayAdvance(t,0,TodayVariant(t,0)==2 ? collected : 1);
    if (t.todayMode && (op==1 || op==2 || op==6)) TodayAdvance(t,2,op==6 ? 1 : 4);
}

inline const char* Name(int k)
{
    constexpr const char* Names[]={"Open lot","Simpsons house","Kwik-E-Mart","Springfield Elementary",
        "Lard Lad Donuts","Treehouse","Android's Dungeon","Power plant","Barney's Bowlarama","Police station",
        "Springfield Library","Monorail Station","Burns Research Lab","Krusty Burger",
        "Springfield Observatory","Channel 6 Studios"};
    return k>=0 && k<=Kinds ? Names[k]:"Unknown building";
}
inline const char* Perk(int k)
{
    constexpr const char* Text[]={
        "Choose a building to fill this lot.",
        "Sets the upgrade limit. Adds crew space, income and storage.",
        "Trains Penny. Earns cash every 30s, with a bonus near power.",
        "Trains Pranksters and Taffy. Adds crew space.",
        "Trains Sprinkle and bakes donuts every 30 seconds.",
        "Trains Buster, guards nearby lots and houses two crew per level.",
        "Trains Brainiacs and Dottie. Earns cash from comics.",
        "Trains Sparky. Boosts nearby shops, donut production and storage.",
        "Trains Mascots and Otto Jr. Earns cash from games.",
        "Guards its own lot and surrounding lots within two steps.",
        "Study hall adds one crew space and cuts Brainiac training by 2s per level.",
        "Earns fares plus $3 per level for each occupied lot one step away.",
        "Provides power within one step and produces a donut per level.",
        "Serves a donut per level and earns extra cash near a power source.",
        "Watches over lots up to three steps away and guards against invasions.",
        "Broadcasts from town. Earns an extra $6 per level for each different Road Trip landmark."
    };
    return k>=0 && k<=Kinds ? Text[k]:"";
}
#include "CrewRoster.inl"
enum ErrorCode : int
{
    Ok=0, BadTown, BadCommand, BadPlot, EmptyLot, Occupied, NoHouse, BadKind,
    NotEnoughCash, Limit, HouseFirst, NoSale, BadRole, NeedBuilding, Busy,
    FullCrew, NeedDonuts, NoIncome, TrainingHere, Rehouse, SelfVisit, Protected,
    Resting, NoCrew, BadSquad, FullWallet, NeedTickets, BoothMaxed, RouteLocked, AlreadyBuilt, CrewChanged, LastResident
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
        "Crew full. Add housing or retire a resident to make room.",
        "Collect more donuts for this class.","Nothing ready to collect yet.",
        "Wait for training to finish before selling this venue.",
        "Build more crew housing before selling this lot.","Choose someone else's town.",
        "That neighbourhood is protected.","Your crew is still recovering.",
        "Train members of this crew before invading.","Choose a squad for the invasion.",
        "Your wallet is full. Spend some earnings first.",
        "Earn more tickets in Krustyland first.","This booth is already at level 3.",
        "Win the corresponding Family Road Trip course first.","Your town already has that landmark.",
        "Your ready crew changed. Check the new count before retiring someone.",
        "Keep at least one trained resident in town."
    };
    return e>=0 && e<=LastResident ? Messages[e]:"Town command failed.";
}
inline int HQ(const Town& t)
{
    for (int i=0;i<Lots(t);++i) if (t.kind[i]==1) return i;
    return -1;
}
inline int Count(const Town& t,int k)
{
    int n=0; for (int i=0;i<Lots(t);++i) if (t.kind[i]==k) ++n; return n;
}
inline int Grade(const Town& t,int k)
{
    int best=0;
    for (int i=0;i<Lots(t);++i) if (t.kind[i]==k) best=MaxI(best,t.level[i]);
    return best;
}
// Always derive permits from host-owned course records. Scouts can see the
// buildings even when the owner's private records have been stripped.
inline constexpr int PermitRoute(int k) { return k==15 ? 9 : k>=10 && k<=14 ? k-10 : -1; }
inline bool Permitted(const Town& t,int k)
{
    return k>=1 && k<=Kinds && (k<=9 || t.familyStars[PermitRoute(k)]>0);
}
inline int Encore(const Town& t,int k)
{
    return k>=10 && k<=14 && t.familyStars[k-5]>0 ? 6 : 0;
}
inline int Cost(int k,int newLevel=1)
{
    constexpr int Base[]={0,260,95,115,130,90,155,210,180,200,110,165,230,190,245,320};
    if (k<1 || k>Kinds || newLevel<1 || newLevel>MaxLevel) return 0;
    if (k==1 && newLevel==1) return 0;
    return (Base[k]*(newLevel==1 ? 2:newLevel==2 ? 3:5))/2;
}
inline int SellValue(const Town& t,int plot)
{
    if (!OpenLot(t,plot) || t.kind[plot]<=1) return 0;
    int invested=0;
    for (int n=1;n<=MaxLevel && n<=t.level[plot];++n) invested+=Cost(t.kind[plot],n);
    return invested/2;
}
inline int TrainTime(const Town& t,int r)
{
    if (!IsRole(r)) return 0;
    return Roster[r].seconds-4*MaxI(0,Grade(t,Required(r))-1)-(r==1 ? 2*Grade(t,10) : 0)-(Owned(t,1)?2:0);
}
inline int Capacity(const Town& t)
{
    int n=Owned(t,3) ? 8:6;
    if (t.nightScoutSeat || NightTotal(t)>=NightCrewStars) ++n;
    for (int i=0;i<Lots(t);++i)
    {
        if (t.kind[i]==1) n+=3*t.level[i];
        else if (t.kind[i]==3 || t.kind[i]==10) n+=t.level[i];
        else if (t.kind[i]==5) n+=2*t.level[i];
    }
    return MinI(CrewLimit,n);
}
inline int Total(const Town& t)
{
    int n=0;
    for (int count:t.crew) n+=count;
    return n;
}
inline int Reserved(const Town& t)
{
    int n=Total(t); for (int v:t.training) if (v>0) ++n; return n;
}
// Strip every private score and receipt. If a deployed defender occupies the
// bonus slot, preserve just that public fact without publishing any records.
inline void ClearNight(Town& t)
{
    const bool bonus=t.nightScoutSeat || NightTotal(t)>=NightCrewStars;
    NightFields(t,[](int& v){ v=0; });
    t.nightScoutSeat=false;
    t.nightScoutSeat=bonus && Total(t)>Capacity(t);
}
inline int Storage(const Town& t) { return 600+Grade(t,1)*400+Grade(t,7)*300; }
inline int BoxSize(const Town& t) { return 18+Grade(t,1)*12+Grade(t,7)*10; }
inline int Power(const Town& t,int p)
{
    if (!OpenLot(t,p)) return 0;
    int strength=0;
    for (int i=0;i<Lots(t);++i)
        if ((t.kind[i]==7 && Dist(p,i)<=2) || (t.kind[i]==12 && Dist(p,i)<=1)) strength=MaxI(strength,t.level[i]);
    return strength;
}
inline int Income(const Town& t)
{
    constexpr int Yield[]={0,16,25,2,6,0,9,5,15,1,7,14,8,19,6,12};
    int n=0;
    for (int i=0;i<Lots(t);++i)
    {
        const int k=t.kind[i];
        if (k<1 || k>Kinds) continue;
        n+=t.level[i]*(Yield[k]+Encore(t,k));
        if (k==2 || k==6 || k==8 || k==13) n+=Power(t,i)*4;
        if (k==11)
        {
            for (int j=0;j<Lots(t);++j) if (t.kind[j] && Dist(i,j)==1) n+=3*t.level[i];
        }
        if (k==15)
        {
            for (int j=10;j<=14;++j) if (Grade(t,j)) n+=6*t.level[i];
        }
    }
    return n+CrewBonus(t)+(Owned(t,2)?12:0)+(NightTotal(t)>=NightPayStars ? NightPayBonus : 0);
}
inline int Treats(const Town& t)
{
    int n=Grade(t,1)+(Owned(t,4)?1:0);
    for (int i=0;i<Lots(t);++i)
        if (t.kind[i]==4) n+=2*t.level[i]+Power(t,i);
        else if (t.kind[i]==12 || t.kind[i]==13) n+=t.level[i];
    return n;
}

inline bool Valid(const Town& t)
{
    if (t.expansion<0 || t.expansion>MaxExpansion || t.cash<0 || t.cash>MaxCash || t.donuts<0 || t.donuts>MaxDonuts ||
        t.clock<0 || t.clock>=Payday || t.shield<0 || t.shield>86400 ||
        t.cooldown<0 || t.cooldown>86400 || t.bank<0 || t.bank>2700 || t.box<0 || t.box>84 ||
        t.raids<0 || t.raids>MaxCounter || t.holds<0 || t.holds>MaxCounter ||
        t.victories<0 || t.victories>MaxCounter || t.losses<0 || t.losses>MaxCounter ||
        t.defeats<0 || t.defeats>MaxCounter || t.raids!=MinI(MaxCounter,t.victories+t.losses)) return false;
    if (!TodayValid(t) || !FamilyValid(t) || !QuestValid(t) || !ShopValid(t) || !ReelValid(t) || !NightValid(t) ||
        t.tickets<0 || t.tickets>MaxTickets || t.midCombo<0 || t.midCombo>MaxMidCombo) return false;
    for (int i=0;i<MidwayGames;++i)
        if (t.midLevel[i]<1 || t.midLevel[i]>3 || t.midPlays[i]<0 || t.midPlays[i]>MaxCounter ||
            t.midBest[i]<0 || t.midBest[i]>MaxMidScore || t.midStars[i]<0 || t.midStars[i]>3 ||
            (!t.midPlays[i] && (t.midBest[i] || t.midStars[i]))) return false;
    const int home=HQ(t);
    if (home<0 || Count(t,1)!=1) return false;
    for (int i=0;i<Lots(t);++i)
        if (t.kind[i]<0 || t.kind[i]>Kinds || t.level[i]<0 || t.level[i]>MaxLevel ||
            ((t.kind[i]==0)!=(t.level[i]==0)) || t.level[i]>t.level[home]) return false;
    for (int i=Lots(t);i<MaxPlots;++i)
        if (t.kind[i] || t.level[i]) return false;
    for (int j=0;j<Roles;++j)
        if (t.crew[j]<0 || t.crew[j]>CrewLimit || t.training[j]<0 || t.training[j]>MaxTrainSeconds ||
            (t.training[j] && !Grade(t,Required(j)))) return false;
    return Reserved(t)<=Capacity(t) && (!t.nightScoutSeat || Total(t)==Capacity(t));
}

// Both UE .sav and bot JSON use this checked path. An explicit version and
// exact length distinguish old towns from a truncated current-format payload.
template<class F> inline bool RestoreFields(Town& out,int format,int count,F read)
{
    if (!((format==2 && count==LegacyFieldCount) || (format==3 && count==MidwayFieldCount) ||
          (format==4 && count==TodaySaveFieldCount) || (format==5 && count==FamilySaveFieldCount) ||
          (format==6 && count==StorySaveFieldCount) || (format==7 && count==ReelSaveFieldCount) ||
          (format==8 && count==NightSaveFieldCount) || (format==9 && count==FieldCount))) return false;
    Town checked{};
    int index=0;
    bool ok=true;
    auto next=[&](int& v)
    {
        if (ok) ok=index<count && read(index,v);
        ++index;
    };
    LegacyFields(checked,next);
    if (format>=3) MidwayFields(checked,next);
    if (format>=4) TodayFields(checked,next);
    if (format>=5) FamilyFields(checked,next);
    if (format>=6) { QuestFields(checked,next); ShopFields(checked,next); }
    if (format>=7) ReelFields(checked,next);
    if (format>=8) NightFields(checked,next);
    if (format>=9) { CrewFields(checked,next); LandFields(checked,next); }
    if (!ok || index!=count || !Valid(checked)) return false;
    // The original three town schemas predate the road trip buildings.
    if (format<5)
        for (int kind:checked.kind) if (kind>9) return false;
    // Owner saves, unlike scout packets, must carry every unlock record.
    for (int k=10;k<=Kinds;++k)
    {
        const int copies=Count(checked,k);
        if (copies>1 || (copies && !Permitted(checked,k))) return false;
    }
    out=checked;
    return true;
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
    for (int i=0;i<Lots(t);++i) if (t.kind[i]) t.level[i]=1;
}
inline void Tick(Town& t,int seconds)
{
    if (seconds<=0) return;
    t.shield=MaxI(0,t.shield-seconds);
    t.cooldown=MaxI(0,t.cooldown-seconds);
    // A long catch-up tick can cross a payday before a new recruit joins.
    // All classes take less than one period, so only the first payout may
    // differ from the final income. A recruit ready on payday counts.
    const int untilPay=Payday-t.clock;
    int later=0;
    for (int i=0;i<Roles;++i)
    {
        if (t.training[i]<=0) continue;
        if (!t.crew[i] && t.training[i]>untilPay && t.training[i]<=seconds) ++later;
        t.training[i]=MaxI(0,t.training[i]-seconds);
        if (t.training[i]==0) ++t.crew[i];
    }
    const std::int64_t elapsed=std::int64_t(t.clock)+seconds;
    const std::int64_t periods=elapsed/Payday;
    t.clock=int(elapsed%Payday);
    if (periods)
    {
        // Preserve already earned stock when selling a storage upgrade.
        const int diverse=CrewDiversity(t);
        const std::int64_t cash=periods*Income(t)-CrewBonusFor(diverse)+CrewBonusFor(diverse-later);
        if (t.bank<Storage(t)) t.bank+=int(cash>Storage(t)-t.bank ? Storage(t)-t.bank : cash);
        if (t.box<BoxSize(t)) t.box+=int(periods*Treats(t)>BoxSize(t)-t.box ?
            BoxSize(t)-t.box : periods*Treats(t));
    }
}

inline int ApplyTownCommand(Town& t,int op,int plot,int arg)
{
    if (!Valid(t)) return BadTown;
    if ((op<1 || op>6) && op!=RetireOp) return BadCommand;
    if (op<=4 && !OpenLot(t,plot)) return BadPlot;
    if (op>=2 && op<=4 && !t.kind[plot]) return EmptyLot;
    switch (op)
    {
    case 1:
        if (arg==1) return NoHouse;
        if (arg<2 || arg>Kinds) return BadKind;
        if (t.kind[plot]) return Occupied;
        if (!Permitted(t,arg)) return RouteLocked;
        if (arg>=10 && Count(t,arg)) return AlreadyBuilt;
        if (t.cash<Cost(arg)) return NotEnoughCash;
        t.cash-=Cost(arg); t.kind[plot]=arg; t.level[plot]=1; TodayAction(t,op,0); return Ok;
    case 2:
    {
        const int lv=t.level[plot]+1;
        if (lv>MaxLevel) return Limit;
        if (t.kind[plot]!=1 && lv>Grade(t,1)) return HouseFirst;
        const int cost=Cost(t.kind[plot],lv);
        if (t.cash<cost) return NotEnoughCash;
        t.cash-=cost; ++t.level[plot]; TodayAction(t,op,0); return Ok;
    }
    case 3:
        if (!OpenLot(t,arg)) return BadPlot;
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
        t.training[arg]=TrainTime(t,arg); TodayAction(t,op,0); return Ok;
    case 6:
    {
        if (!t.bank && !t.box) return NoIncome;
        const int cash=MinI(MaxCash-t.cash,t.bank), box=MinI(MaxDonuts-t.donuts,t.box);
        if (!cash && !box) return FullWallet;
        t.cash+=cash; t.bank-=cash; t.donuts+=box; t.box-=box; TodayAction(t,op,cash); return Ok;
    }
    case RetireOp:
        if (!IsRole(arg)) return BadRole;
        if (plot<=0 || t.crew[arg]!=plot) return CrewChanged;
        if (Total(t)<=1) return LastResident;
        // No refund. An in-progress trainee still owns its reserved slot.
        --t.crew[arg];
        return Ok;
    default: return BadCommand;
    }
}

inline int Act(Town& t,int op,int plot,int arg)
{
    const int cash=t.cash,donuts=t.donuts;
    const int result=ApplyTownCommand(t,op,plot,arg);
    if (result==Ok && op!=RetireOp) StoryAction(t,op,arg,cash,donuts);
    return result;
}
inline int Specialist(int k)
{
    if (k==2 || k==4 || k==8 || k==11 || k==13) return 0;
    if (k==3 || k==7 || k==9 || k==10 || k==12) return 1;
    if (k==1 || k==5 || k==6 || k==14 || k==15) return 2;
    return -1;
}
inline int Defence(const Town& t,int plot)
{
    if (!OpenLot(t,plot) || !t.kind[plot]) return 0;
    int cover=0;
    for (int i=0;i<Lots(t);++i)
    {
        if (i==plot) continue;
        if (t.kind[i]==5 && Dist(i,plot)<=2) cover+=t.level[i]+1;
        if (t.kind[i]==14 && Dist(i,plot)<=3) cover+=t.level[i];
        if (t.kind[i]==9 && Dist(i,plot)<=2) cover+=2*t.level[i]+1;
        if (t.kind[i]==1 && Dist(i,plot)==1) cover+=1;
    }
    const int site=t.kind[plot]==1 ? 2:t.kind[plot]==9 ? 2:t.kind[plot]==5 ? 1:0;
    // Strong clusters have a ceiling so every legal layout remains contestable.
    return 13+t.level[plot]+Grade(t,1)+MinI(6,Total(t)/2)+MinI(4,cover)+site;
}
inline void AddOne(int& n) { if (n<MaxCounter) ++n; }
inline constexpr bool IsMidwayGame(int game) { return game>=0 && game<MidwayGames; }
inline int MidwayCost(const Town& t,int game)
{
    if (!IsMidwayGame(game)) return 0;
    return t.midLevel[game]==1 ? 40 : t.midLevel[game]==2 ? 85 : 0;
}
inline int MidwayReward(const Town& t,int game,int score,int stars)
{
    if (!IsMidwayGame(game) || score<=0 || score>MaxMidScore || stars<1 || stars>3 ||
        t.midLevel[game]<1 || t.midLevel[game]>3 || t.tickets<0 || t.tickets>=MaxTickets) return 0;
    // Require a star to prevent passive rounds from paying out. Every 250
    // points earns one ticket up to twelve. A star adds four.
    // Pay the nearest whole ticket after the 25% or 50% booth bonus.
    const int base=MinI(12,score/250)+stars*4;
    return MinI(MaxTickets-t.tickets,(base*(3+t.midLevel[game])+2)/4);
}
// Only the host settles a completed round. None of these arguments are client rewards.
inline int MidwayFinish(Town& t,int game,int score,int stars,int combo)
{
    if (!IsMidwayGame(game) || score<0 || score>MaxMidScore || stars<0 || stars>3 ||
        combo<0 || combo>MaxMidCombo || (!score && stars) || !Valid(t)) return 0;
    const int reward=MidwayReward(t,game,score,stars);
    AddOne(t.midPlays[game]);
    t.midBest[game]=MaxI(t.midBest[game],score);
    t.midStars[game]=MaxI(t.midStars[game],stars);
    t.midCombo=MaxI(t.midCombo,combo);
    const int before=TodayBalance(t);
    t.tickets+=reward;
    if (!t.todayMode) TodayAdvance(t,2,score);
    return TodayBalance(t)-before;
}
inline int MidwayUpgrade(Town& t,int game)
{
    if (!IsMidwayGame(game)) return BadCommand;
    if (!Valid(t)) return BadTown;
    const int cost=MidwayCost(t,game);
    if (!cost) return BoothMaxed;
    if (t.tickets<cost) return NeedTickets;
    t.tickets-=cost;
    TodayDeposit(t);
    ++t.midLevel[game];
    StoryMilestones(t);
    return Ok;
}
inline int MidwayTrade(Town& t,int prize)
{
    if (prize!=0 && prize!=1) return BadCommand;
    if (!Valid(t)) return BadTown;
    const int price=prize ? 45 : 30;
    if (t.tickets<price) return NeedTickets;
    // Exchanges are atomic. No ticket charge for a partially fitting prize.
    if (prize ? (t.donuts>MaxDonuts-5) : (t.cash>MaxCash-150)) return FullWallet;
    t.tickets-=price;
    TodayDeposit(t);
    if (prize) t.donuts+=5;
    else t.cash+=150;
    return Ok;
}
inline int MidwayBotShop(Town& t,int seed)
{
    if (!Valid(t)) return BadTown;
    const auto choice=Mix(std::uint32_t(seed));
    int next=-1;
    // Improve the cheapest booth first, breaking ties by bot and round.
    for (int n=0;n<MidwayGames;++n)
    {
        const int game=(int(choice%MidwayGames)+n)%MidwayGames;
        if (MidwayCost(t,game) && (next<0 || t.midLevel[game]<t.midLevel[next])) next=game;
    }
    if (next>=0) return MidwayUpgrade(t,next);
    const int prize=int((choice>>8)&1u);
    const int result=MidwayTrade(t,prize);
    if (result==Ok) return Ok;
    return MidwayTrade(t,1-prize);
}

// Evaluate the actual lot pattern for utility bonuses. Equal candidates are
// resolved by the bot's host-provided seed, so streets do not all look alike.
inline int BotPlot(const Town& t,int k,std::uint32_t seed)
{
    int best=-1, value=-1;
    for (int i=0;i<Lots(t);++i)
    {
        if (t.kind[i]) continue;
        int score=int(Mix(seed^std::uint32_t(i)*2654435761u)%7u);
        if (k==9 || k==5 || k==7 || k==12 || k==11 || k==14)
        {
            for (int j=0;j<Lots(t);++j)
            {
                if (!t.kind[j] || Dist(i,j)>(k==14 ? 3 : k==11 || k==12 ? 1 : 2)) continue;
                if (k==7 || k==12)
                {
                    const int kind=t.kind[j];
                    if (kind==2 || kind==4 || kind==6 || kind==8 || kind==13) score+=6;
                }
                else score+=t.kind[j]==1 ? 5:2;
            }
        }
        else if (k==2 || k==4 || k==6 || k==8 || k==13) score+=Power(t,i)*5;
        if (score>value) { value=score; best=i; }
    }
    return best;
}
// Look for an affordable unfilled role before reinforcing a busy class.
// Tie breaks rotate with each planning pass. In a full town, only a duplicate
// may retire, and the replacement must be affordable in the same transaction.
inline bool BotTrain(Town& t,std::uint32_t seed)
{
    int next=-1, donor=-1;
    const int start=int(seed%Roles);
    for (int step=0;step<Roles;++step)
    {
        const int role=(start+step)%Roles;
        if (t.crew[role]>1 && (donor<0 || t.crew[role]>t.crew[donor])) donor=role;
        if (t.training[role] || t.cash<TrainCost(role) || t.donuts<TrainDonuts(role) ||
            (next>=0 && t.crew[role]>=t.crew[next]) || !Grade(t,Required(role))) continue;
        next=role;
    }
    if (next<0) return false;
    if (Reserved(t)<Capacity(t)) return Act(t,5,0,next)==Ok;
    if (donor<0 || t.crew[next]) return false;
    Town plan=t;
    if (Act(plan,RetireOp,plan.crew[donor],donor)!=Ok || Act(plan,5,0,next)!=Ok) return false;
    t=plan;
    return true;
}
inline void Bot(Town& t,int seed)
{
    if (!Valid(t)) return;
    const std::uint32_t u=Mix(std::uint32_t(seed)+std::uint32_t(t.raids)*1367u);
    if (t.bank || t.box) (void)Act(t,6,0,0);

    // Rebuild a depleted roster before spending savings on construction.
    if (Reserved(t)<4 && BotTrain(t,u)) return;
    constexpr int Order[3][8]={{2,3,4,6,8,9,7,5},{3,2,6,4,9,8,5,7},{2,3,8,4,7,6,9,5}};
    for (int k:Order[u%3u])
    {
        if (Count(t,k)) continue;
        const int p=BotPlot(t,k,u);
        if (p>=0 && Act(t,1,p,k)==Ok) return;
        break;
    }
    // Even a mature, full bot town can trade a duplicate shop for a new
    // landmark. Stage both ordinary town commands before committing either.
    for (int k=10;k<=Kinds;++k)
    {
        if (!Permitted(t,k) || Count(t,k)) continue;
        Town plan=t;
        int p=BotPlot(plan,k,u);
        if (p<0)
        {
            for (int j=0;j<Lots(t);++j)
            {
                const int duplicate=plan.kind[j];
                if (duplicate<2 || duplicate>9 || Count(plan,duplicate)<2) continue;
                if (Act(plan,4,j,0)==Ok) { p=j; break; }
            }
        }
        if (p>=0 && Act(plan,1,p,k)==Ok) { t=plan; return; }
    }
    if ((Reserved(t)<MinI(12,Capacity(t)) || CrewDiversity(t)<Roles) && BotTrain(t,u>>8)) return;
    const int house=HQ(t);
    if (t.level[house]<MaxLevel)
    {
        if (Act(t,2,house,0)==Ok) return;
        // Accumulate enough cash for the next tier instead of repeatedly
        // buying smaller extras. The core commercial lots remain productive.
        if (Count(t,2) && Count(t,3) && Count(t,4)) return;
    }
    // Grow in rings only when the town is nearly full. Keep a small donut
    // reserve for specialist training and route every purchase through Expand.
    const int price=LandCost(t.expansion);
    if (price && t.level[house]==MaxLevel && Count(t,0)<=2 && t.donuts>=price+4 &&
        Expand(t,t.expansion)) return;
    const int start=int((u>>16)%std::uint32_t(Lots(t)));
    for (int j=0;j<Lots(t);++j)
    {
        const int i=(start+j)%Lots(t);
        if (t.kind[i] && t.level[i]<t.level[house] && Act(t,2,i,0)==Ok) return;
    }
    for (int j=0;j<8;++j)
    {
        const int k=2+(int(u%8u)+j)%8;
        if (Count(t,k)>=(Lots(t)+6)/8) continue;
        const int p=BotPlot(t,k,u);
        if (p>=0 && Act(t,1,p,k)==Ok) return;
    }
    if (Reserved(t)<Capacity(t)) (void)BotTrain(t,u);
}

#include "SpringfieldQuests.inl"
} // namespace DreamTown
