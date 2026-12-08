"""Exercise matchmaking, frames, town visibility, directory and map picking in memory.
No UE engine, UHT, sockets, renderer, save files or crypto run in this test.
"""
from pathlib import Path
from test_driver import compile_and_run
base = Path(__file__).resolve().parents[2]/'Plugins/SimpsonsGame/Source/SimpsonsGame'
def section(file, first, stop):
    data = (base/file).read_text(encoding='utf-8')
    start = data.index(first)
    return data[start:data.index(stop,start)]
source = r"""
#include "DreamWire.h"
#include "DreamTown.h"
#include "TownFootprints.h"
#include "DreamRaid.h"
#include "DreamMidway.h"
#include "FamilyWire.h"
#include "TownWire.h"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <set>
#include <string>
#include <vector>
#include <cmath>
using int32=int;
using int64=long long;
using uint32=std::uint32_t;
using uint8=std::uint8_t;
#define TEXT(S) S
#define USTRUCT()
#define GENERATED_BODY()
#define UPROPERTY()
struct FString:std::string
{
    using std::string::string;
    FString operator/(const FString& b)const{FString r=*this; r+='/';r+=b;return r;}
    template<class... T> static FString Printf(const char*,T...){return "result";}
};
template<class T> struct TArray:std::vector<T>
{
    void Add(T t){this->push_back(t);}
    void Reserve(int n){this->reserve(n);}
    int Num()const{return int(this->size());}
    T& AddDefaulted_GetRef(){return this->emplace_back();}
    void Append(const T* data,int n){this->assign(data,data+n);}
};
template<class T> struct TWeakObjectPtr {
    T* ptr=nullptr; T* Get()const{return ptr;} bool IsValid()const{return ptr!=nullptr;}
};
struct FMath
{
    template<class T> static T Clamp(T a,T b,T c){return std::clamp(a,b,c);}
    template<class T> static T Max(T a,T b){return std::max(a,b);}
    template<class T> static T Min(T a,T b){return std::min(a,b);}
    template<class T> static T Abs(T a){return std::abs(a);}
    static int FloorToInt(float f){return int(std::floor(f));}
    static int CeilToInt(float f){return int(std::ceil(f));}
};
namespace SpringfieldClock { inline int Day(){return 20520;} }
struct FPlatformTime { static double Seconds(){return 10;} };
struct UDreamSettings
{
    int32 VisibleRivals=16,RPPerWin=20;
    bool bEnableRanked=true, bRemasteredBackgrounds=true;
    bool bEnableTownRaids=true,bEnableMidway=true;
    int32 InvasionRP=20;
    float BotMatchWait=7,BotBattleSeconds=12,BattleTimeout=180;
};
template<class T> const T* GetDefault(){static T settings;return &settings;}
"""
source += section('Public/DreamHost.h','struct FTownTarget\n','struct FDreamGhost')
source += r"""
struct ADreamController
{
    inline static int hidden=0;
    int id=0,frames=0,matches=0,results=0,maxBytes=0,rankFrames=0;
    int64 bytes=0;
    int reelMessages=0;
    void ClientMessageDream(const FString&,bool disconnect){assert(!disconnect);++reelMessages;}
    TArray<FTownTarget> directory;
    int page=0,pages=0,target=-1;
    DreamTown::Town own{},scouted{};
    void ClientTownDirectory(const TArray<FTownTarget>& rows,int p,int count){
        assert(rows.Num()<=6 && p>=0 && p<count);
        directory=rows;page=p;pages=count;
    }
    void ClientTownState(const TArray<uint8>& a,const TArray<uint8>& b,int visit,const FString& name,
                         const FString&,int,int,int,int stake){
        assert(TownWire::Decode(a.data(),a.Num(),own) && stake==20);
        if (visit) assert(!name.empty() && TownWire::Decode(b.data(),b.Num(),scouted));
        else assert(b.empty() && name.empty());
        target=visit;
    }
    void ClientFrame(const TArray<uint8>& data)
    {
        DreamWire::Reader r{data.data(),int(data.size())};
        Dream::Runner me{};
        DreamWire::Ghost others[DreamWire::MaxGhosts];
        int n=0;
        assert(r.Unpack(me,others,n));
        assert(me.id==id && !me.bot && n<=16);
        if(me.race){++rankFrames; assert(n==1 && others[0].rival);}
        for(int i=0;i<n;++i)assert(others[i].id!=id && others[i].id!=hidden);
        ++frames;bytes+=int(data.size());maxBytes=std::max(maxBytes,int(data.size()));
    }
    void ClientMatch(const FString& who,bool,const FString&){if(who.empty())++results;else ++matches;}
};
"""
source += section('Public/DreamHost.h','struct FDreamSeat\n','UCLASS()')
source += section('Private/TownNetwork.cpp','constexpr int32 PageSize','\n}\n\nvoid ADreamController::VisitTown')
source += r"""
struct ItemType {int Key;FDreamSeat Value;};
struct Table:std::vector<ItemType>
{
    FDreamSeat* Find(int id){
        int k=id>=20001?1000+id-20001:id-1;
        if (k<0 || k>=int(size())) return nullptr;
        assert((*this)[k].Key==id); return &(*this)[k].Value;
    }
};
struct ADreamWorldMode
{
    Table Seats;
    struct {
        FString key;
        double until=0;
        const double* Find(const FString& k)const{return k==key ? &until : nullptr;}
    } RecentRaids;
    int32 MatchNo=0,Bots=1000,NextBot=1,PlayerUpdates=0;
    float BotTime=0;
    void Pair(FDreamSeat&,FDreamSeat&);
    void FinishMatch(FDreamSeat&,FDreamSeat&,int32);
    void Schedule(float);
    void Simulate(float);
    void SendFrames();
    void TownDirectory(FDreamSeat&,int);
    void PushTown(FDreamSeat&,const FString& = {});
    std::set<int> restored;
    void SendRoute(FDreamSeat& s,const FString& = {}){
        assert(!s.bBot && !s.Rival && !s.Run.race && s.bInTown);
        restored.insert(s.Run.id);
    }
    void Persist(FDreamSeat& s){if(!s.bBot)++PlayerUpdates;}
};
"""
source += section('Private/DreamServer.cpp','void ADreamWorldMode::Pair(', 'void ADreamWorldMode::Tick(')
source += section('Private/DreamFrames.cpp','void ADreamWorldMode::SendFrames()', 'void ADreamController::ClientFrame_Implementation')
source += section('Private/TownNetwork.cpp','void ADreamWorldMode::PushTown(', 'void ADreamWorldMode::TownCommand(')
source += r"""
void TestDirectory(ADreamWorldMode& m)
{
    auto& s=m.Seats.back().Value;
    auto& b=m.Seats.front().Value;
    auto& pc=*s.Owner.Get();
    s.bInTown=true;
    m.TownDirectory(s,-1);
    assert(pc.page==0 && pc.pages==184 && !pc.directory[0].bBot && pc.directory[1].bBot);
    std::set<int> ids;
    for(int page=0;page<pc.pages;++page){
        m.TownDirectory(s,page);
        for(const auto& row:pc.directory){
            const auto* other=m.Seats.Find(row.Id);
            assert(other && row.Id!=s.Run.id && ids.insert(row.Id).second);
            assert(row.RP==other->Run.rp && row.bBot==other->bBot && row.Name==other->Name);
            assert(row.Defence==DreamTown::Defence(other->Town,DreamTown::HQ(other->Town)));
        }
    }
    assert(ids.size()==1099);
    m.TownDirectory(s,1000000000);
    assert(pc.page==183 && pc.directory.Num()==1);
    const auto before=b.Town;
    assert(!DreamTown::Act(b.Town,5,0,0));
    b.Town.bank=88; b.Town.box=3; b.Town.cooldown=30; b.Town.raids=b.Town.victories=2;
    assert(DreamTown::MidwayFinish(b.Town,1,3600,3,9)>0);
    b.Town.midLevel[1]=2;
    assert(DreamTown::FamilyFinish(b.Town,0,3,1250,800)>0);
    DreamTown::TodayOpen(b.Town,20520,true);
    DreamTown::TodayAdvance(b.Town,1,258);
    m.RecentRaids={ContestKey(s,b),FPlatformTime::Seconds()+73.5};
    m.TownDirectory(s,0);
    assert(pc.directory[1].Id==b.Run.id && pc.directory[1].Shield==74);
    s.Visiting=b.Run.id;
    m.PushTown(s);
    const auto& publicTown=pc.scouted;
    assert(pc.target==b.Run.id && pc.own.cash==s.Town.cash && pc.own.donuts==s.Town.donuts);
    assert(DreamTown::HasMidway(b.Town) && !DreamTown::HasMidway(publicTown));
    assert(DreamTown::FamilyTotal(b.Town)==3 && !DreamTown::FamilyTotal(publicTown) && !publicTown.familyBest[0] && !publicTown.familyTicks[0]);
    assert(!publicTown.todayDay && !publicTown.todayProgress[1] && !publicTown.todayPending);
    assert(!publicTown.cash && !publicTown.donuts && !publicTown.bank && !publicTown.box);
    assert(!publicTown.cooldown && !publicTown.training[0] && !publicTown.victories && !publicTown.raids);
    assert(publicTown.shield==74 && !b.Town.shield && b.Town.bank==88 && b.Town.training[0]>0);
    for(int p=0;p<DreamTown::Plots;++p)
        assert(DreamTown::Defence(publicTown,p)==DreamTown::Defence(b.Town,p));
    s.Visiting=30000;
    m.PushTown(s);
    assert(!s.Visiting && pc.target==0);
    b.Town=before;
    s.bInTown=false;
    m.RecentRaids={};
    std::printf("PASS 1099 unique directory targets, paged browsing, truce, private scout fields and vanished target.\n");
}
// Only the Slate geometry and brush dependencies are replaced. Test the same
// projection, camera inverse, and picking code the board uses at runtime.
namespace BoardTest {
struct FVector2f {
    float X,Y;
    FVector2f operator+(FVector2f v) const { return {X+v.X,Y+v.Y}; }
    FVector2f operator*(FVector2f v) const { return {X*v.X,Y*v.Y}; }
    FVector2f operator-(FVector2f v) const { return {X-v.X,Y-v.Y}; }
    FVector2f operator/(float s) const { return {X/s,Y/s}; }
    FVector2f operator*(float s) const { return {X*s,Y*s}; }
};
"""
source += section('Private/TownMap.cpp','constexpr float Width','static FLinearColor TownColour(')
source += section('Private/TownMap.cpp','struct FView\n','    static V Fit(')
source += r"""
};
struct FSlateBrush { V GetImageSize() const { return {380,400}; } };
struct ArtTable {
    FSlateBrush brush;
    const FSlateBrush* Building(int k) const { assert(k>0 && k<=DreamTown::Kinds); return &brush; }
};
struct FPaintBoard {
"""
source += section('Private/TownMap.cpp','    static V SizeOf(', '    void Grounded(')
source += r"""
};
struct Board {
    struct Binding { const DreamTown::Town* (*Read)(); } Bind;
    const ArtTable* Art;
"""
source += section('Private/TownMap.cpp','    int32 Hit(V P) const','    void Streets(')
source += r"""
};
void TestMap()
{
    static DreamTown::Town town{};
    static_assert(Lots==DreamTown::Plots);
    ArtTable art{};
    Board board{{nullptr},&art};
    assert(board.Hit(Centre(12))==-1);
    board.Bind.Read=[]()->const DreamTown::Town* { return &town; };
    int points=0;
    for (int expansion=0;expansion<=DreamTown::MaxExpansion;++expansion) {
        town={};town.expansion=expansion;
        const int n=DreamTown::Lots(town);
        const float k=GridFit(town);
        for (int occupied=0;occupied<=1;++occupied) {
            for(int i=0;i<n;++i) town.kind[i]=occupied ? (i%DreamTown::Kinds)+1 : 0;
            for(int i=0;i<n;++i) {
                const V c=ToMap(town,Centre(i));
                assert(c.X>=DX*k && c.X<=Width-DX*k && c.Y>=DY*k && c.Y<=Height-DY*k);
                for(float zoom : {1.f,1.4f,2.f,3.f}) {
                    FView view{zoom,{Width*.5f-c.X*zoom,Height*.5f-c.Y*zoom}};
                    view.ClampPan();
                    for(V d : {V{0,0},V{20,0},V{-20,0},V{0,13},V{0,-13}}) {
                        const V screen=ToMap(town,Centre(i)+d)*zoom+view.Pan;
                        assert(board.Hit(view.ToWorld(screen))==i);
                        ++points;
                    }
                }
            }
            assert(board.Hit({0,0})==-1 && board.Hit({Width,Height})==-1);
            if(!occupied) for(int i=n;i<DreamTown::MaxPlots;++i)
                assert(board.Hit(ToMap(town,Centre(i)))==-1);
        }
    }
    assert(points==6960);
    std::printf("PASS %d empty and occupied town clicks over 25, 36, 49 and 64 plots at four zoom levels.\n",points);
}
}
// Execute the same layout assertions as the UE raid board automation test.
namespace SpringfieldRaidBoard {
using FVector2f = BoardTest::FVector2f;
"""
source += section('Private/RaidBoard.cpp','constexpr float Width','static bool InBounds(')
source += section('Private/RaidBoard.cpp','struct FView\n','    static V Fit(')
source += '};\n'
source += section('Private/RaidBoard.cpp','static V Entry(', '// Stable slot indices')
source += r"""
}
struct FDreamRaidBoardLayoutTest {
    void TestTrue(const char*,bool ok){assert(ok);}
    void TestEqual(const char*,int actual,int expected){assert(actual==expected);}
    bool RunTest(const FString&);
};
"""
source += section('Private/RaidBoard.cpp', 'bool FDreamRaidBoardLayoutTest::RunTest(', '#endif')
source += r"""
int main()
{
    BoardTest::TestMap();
    assert(FDreamRaidBoardLayoutTest{}.RunTest({}));
    std::puts("PASS 104 raid deployment pads, spectator restrictions, zoom anchoring, HUD clearance and 174 lot centres over four town sizes.");
    ADreamWorldMode m;
    std::vector<ADreamController> people(100);
    for (int i=0;i<1100;++i)
    {
        FDreamSeat s;
        s.bBot=s.Run.bot=i<1000;
        s.Run.id=s.bBot?i+1:20001+i-1000;
        s.Name=s.bBot?"rival":"runner";
        s.Name+=std::to_string(s.Run.id);
        DreamTown::Start(s.Town,s.Run.id);
        assert(DreamTown::Valid(s.Town));
        s.Run.unlocks=511;
        Dream::Enter(s.Run,i%9);
        if(s.bBot)
        {
            for(int j=0;j<(s.Run.id*137)%175 && !s.Run.outcome;++j)
                Dream::Step(s.Run,Dream::Bot(s.Run),1.f/30.f);
        }
        else
        {
            s.Owner.ptr=&people[i-1000];s.Owner.ptr->id=s.Run.id;
            if(i<1098) s.Wait=0;
        }
        m.Seats.push_back({s.Run.id,s});
    }
    TestDirectory(m);
    int humanBot=0,humanHuman=0,botBot=0;
    for(int t=0;t<3600;++t)
    {
        // Run 98 queued humans, a delayed odd player who needs a bot, and
        // an ordinary non-ranked player. The local inputs use the same legal policy.
        if(t==120) m.Seats[1098].Value.Wait=0;
        for(int i=1000;i<1100;++i)
        {
            auto& s=m.Seats[i].Value;
            s.Controls=Dream::Bot(s.Run);s.LastMove=10;
        }
        m.Simulate(1.f/30.f);
        for(auto& it:m.Seats)
        {
            const auto& s=it.Value;
            assert(Dream::Valid(s.Run));
            if (s.Rival)
            {
                const auto* other=m.Seats.Find(s.Rival);
                assert(other && other->Rival==it.Key && other->Run.level==s.Run.level);
                if(s.bBot!=other->bBot) ++humanBot;
                else if(s.bBot)++botBot;
                else ++humanHuman;
            }
        }
        if (t%5==0 || t%5==2) m.SendFrames();
    }
    int64 bytes=0;
    int peak=0,results=0,net=0,wins=0,losses=0;
    for(const auto& p:people)
    {
        assert(p.frames==1440);
        if(p.id!=20100)assert(p.matches==1 && p.rankFrames>0 && p.results==1);
        else assert(!p.matches);
        bytes+=p.bytes;peak=std::max(peak,p.maxBytes);results+=p.results;
    }
    for(const auto& entry:m.Seats)
    {
        const auto& r=entry.Value.Run;
        net+=r.rp-1000;wins+=r.wins;losses+=r.losses;
    }
    assert(humanHuman && humanBot && botBot && wins==losses && net==0 && results==99);
    // A non-queued player opens their own neighbourhood. Their personal adventure
    // must remain still while a second player's ordinary run keeps advancing.
    auto& owner=m.Seats.back().Value;
    auto& peer=m.Seats[1098].Value;
    assert(!owner.Rival && !peer.Rival);
    Dream::Enter(owner.Run,0); Dream::Enter(peer.Run,0);
    owner.bInTown=true;
    owner.LastMove=peer.LastMove=10;
    owner.Controls.x=peer.Controls.x=1;
    const float x=owner.Run.x,age=owner.Run.age;
    const int frames=owner.Owner.Get()->frames;
    ADreamController::hidden=owner.Run.id;
    for (int i=0;i<15;++i) m.Simulate(1.f/30.f);
    m.SendFrames();
    assert(owner.Owner.Get()->frames==frames && peer.Owner.Get()->frames==frames+1);
    assert(owner.Run.age==age && owner.Run.x==x && !owner.Rival);
    assert(peer.Run.age>age && peer.Run.x>x);
    owner.bInTown=false;
    ADreamController::hidden=0;
    owner.Controls.x=1;
    m.Simulate(1.f/30.f);
    m.SendFrames();
    assert(owner.Owner.Get()->frames==frames+1);
    assert(owner.Run.age>age && owner.Run.x>x);
    std::printf("PASS opening and closing a town pauses only its owner's adventure.\n");
    // A paused runner and a player who has never started an adventure can
    // both queue from the hub. Their individual return states must survive.
    owner.bInTown=peer.bInTown=true;
    owner.bAdventure=true; peer.bAdventure=false;
    owner.Wait=peer.Wait=0;
    owner.Visiting=12;
    const auto saved=owner.Run, idle=peer.Run;
    m.Schedule(1.f/30.f);
    assert(owner.Rival==peer.Run.id && peer.Rival==owner.Run.id);
    assert(owner.Run.race && peer.Run.race && !owner.bInTown && !peer.bInTown);
    assert(owner.bReturnToTown && peer.bReturnToTown && !owner.Visiting);
    assert(owner.Wait<0 && peer.Wait<0);
    m.SendFrames();
    const int battleFrames=owner.Owner.Get()->frames;
    assert(battleFrames==frames+2 && peer.Owner.Get()->frames==frames+3);
    m.FinishMatch(owner,peer,owner.Run.id);
    assert(owner.bInTown && peer.bInTown && !owner.Rival && !peer.Rival);
    assert(owner.bAdventure && !peer.bAdventure && !owner.Run.race && !peer.Run.race);
    assert(owner.Run.rp==saved.rp+20 && peer.Run.rp==idle.rp-20);
    assert(owner.Run.x==saved.x && owner.Run.age==saved.age && owner.Run.level==saved.level);
    assert(peer.Run.x==idle.x && peer.Run.age==idle.age && peer.Run.level==idle.level);
    assert(m.restored.count(owner.Run.id) && m.restored.count(peer.Run.id));
    m.Simulate(1.f/30.f); m.SendFrames();
    assert(owner.Owner.Get()->frames==battleFrames && peer.Owner.Get()->frames==battleFrames+1);
    assert(owner.Run.age==saved.age && peer.Run.age==idle.age);
    std::printf("PASS hub matchmaking, race visibility and restoration of paused and unstarted adventures.\n");
    std::printf("PASS server logic with in-memory adapters. 100 scripted seats, 1000 bots, 120 s simulated.\n");
    std::printf("All three matchup types exercised, %d decisive matches, RP balanced.\n",wins);
    std::printf("144000 player snapshots decoded, mean %.1f bytes, peak %d bytes excluding all UE and network overhead.\n",double(bytes)/144000,peak);
}
"""
compile_and_run('scenario', source, optimise=True)
