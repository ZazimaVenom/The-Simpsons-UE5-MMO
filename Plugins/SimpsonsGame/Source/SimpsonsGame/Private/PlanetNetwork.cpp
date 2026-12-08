#include "DreamHost.h"
#include "DreamSettings.h"
#include "DreamPlanet.h"
#include "TownWire.h"
#include "Engine/World.h"
#include "HAL/PlatformTime.h"

namespace
{
// The full generated map fits inside +/- 1253. These two paired coordinates
// are reserved view commands and are never used to index the ledger.
constexpr int32 PlanetCentre=2000,PlanetExit=2001;
int32 PlanetCap() { return FMath::Clamp(GetDefault<UDreamSettings>()->PlanetClaimLimit,1,20); }
DreamPlanet::Hex PlanetCoord(int32 Key)
{
    return Key>0 ? DreamPlanet::Home(Key) : DreamPlanet::Site(-Key);
}
bool KnownPlanetKey(int32 Key,int32 N) { return Key && Key>=-N && Key<=N; }
template<class Fn> void PlanetRing(DreamPlanet::Hex Origin,int32 Radius,Fn Visit)
{
    for (int32 DQ=-Radius;DQ<=Radius;++DQ)
        for (int32 DR=FMath::Max(-Radius,-Radius-DQ);DR<=FMath::Min(Radius,Radius-DQ);++DR)
            Visit(DreamPlanet::Hex{Origin.q+DQ,Origin.r+DR});
}
}

void ADreamController::OpenPlanet()
{
    if (!bReady || bTravelPending || bConfirmLeave || bShowRaid || bShowMidway || bShowFamily || !Opponent.IsEmpty() || bShowPlanet) return;
    if (Panel!=5 || RivalId) GoHome();
    if (Panel!=5) return;
    bShowPlanet=true; bPlanetPending=false; bPlanetTyping=false;
    PlanetFilter=PlanetScoutKey=PlanetScoutVersion=0;
    PlanetHome=PlanetSelection=0; PlanetQ=PlanetR=0;
    PlanetNodes.Reset(); PlanetNotice.Reset(); PlanetKeyTime=0;
    ServerPlanetView(PlanetCentre,PlanetCentre);
    PlayCue(TEXT("Sfx_B00_23"));
}
void ADreamController::ClosePlanet()
{
    if (!bShowPlanet) return;
    bShowPlanet=bPlanetPending=bPlanetTyping=false;
    PlanetScoutKey=PlanetSelection=0;
    ServerPlanetView(PlanetExit,PlanetExit);
}
const FPlanetNode* ADreamController::FindNode(int32 Key) const
{
    for (const auto& N:PlanetNodes) if (N.Key==Key) return &N;
    return nullptr;
}
void ADreamController::MovePlanet(int32 Q,int32 R)
{
    if (!bShowPlanet || PlanetHome<=0) return;
    const int32 Bound=DreamPlanet::Extent(PlanetCount);
    Q=FMath::Clamp(Q,-Bound,Bound); R=FMath::Clamp(R,-Bound,Bound);
    if (Q==PlanetQ && R==PlanetR) return;
    PlanetQ=Q; PlanetR=R;
    bPlanetPending=true;
    if (PlanetSelection && DreamPlanet::Distance(PlanetCoord(PlanetSelection),{Q,R})>DreamPlanet::Radius)
        SelectPlanet(0);
}
void ADreamController::SelectPlanet(int32 Key)
{
    if (!bShowPlanet || (Key && !KnownPlanetKey(Key,PlanetCount))) return;
    if (Key!=PlanetSelection)
    {
        PlanetScoutKey=0; PlanetNotice.Reset();
        PlanetSelection=Key; ++PlanetRevision;
    }
}
void ADreamController::RefreshPlanet()
{
    if (!bShowPlanet || !bReady) return;
    bPlanetPending=false;
    NextPlanetQuery=FPlatformTime::Seconds()+.24;
    ServerPlanetView(PlanetQ,PlanetR);
}
void ADreamController::PlanetAction(int32 Op)
{
    if (!bShowPlanet || !bReady || bShowRaid || !PlanetHome || Op<1 || Op>9) return;
    if (bPlanetPending) RefreshPlanet();
    const auto* N=FindNode(PlanetSelection);
    if ((Op==1 || Op==2 || Op==9) && !N)
    { PlanetNotice=TEXT("Choose a marker on the globe first."); return; }
    PlanetNotice.Reset();
    ServerPlanetAction(Op,PlanetSelection,N ? N->Version : 0);
}
void ADreamController::TickPlanetInput(float Dt)
{
    if (bPlanetTyping && !WasInputKeyJustPressed(EKeys::Escape))
    {
        if (bPlanetPending && FPlatformTime::Seconds()>=NextPlanetQuery) RefreshPlanet();
        return;
    }
    if (WasInputKeyJustPressed(EKeys::Escape) || WasInputKeyJustPressed(EKeys::P) || WasInputKeyJustPressed(EKeys::T))
    { ClosePlanet(); return; }
    if (WasInputKeyJustPressed(EKeys::L)) { ClosePlanet(); TogglePanel(1); return; }
    if (WasInputKeyJustPressed(EKeys::Tab)) { ClosePlanet(); TogglePanel(2); return; }
    if (WasInputKeyJustPressed(EKeys::Home)) { PlanetAction(8); return; }
    const int32 X=int32(IsInputKeyDown(EKeys::D))-int32(IsInputKeyDown(EKeys::A));
    const int32 Y=int32(IsInputKeyDown(EKeys::S))-int32(IsInputKeyDown(EKeys::W));
    PlanetKeyTime-=Dt;
    if (!X && !Y) PlanetKeyTime=0;
    else if (PlanetKeyTime<=0)
    {
        MovePlanet(PlanetQ+X-((PlanetR&1) ? Y : 0),PlanetR+Y);
        PlanetKeyTime=.135f;
    }
    if (bPlanetPending && FPlatformTime::Seconds()>=NextPlanetQuery) RefreshPlanet();
}
void ADreamController::ClientPlanetNotice_Implementation(const FString& Message)
{
    PlanetNotice=Message;
    if (!bShowPlanet) TownNotice=Notice=Message;
}
void ADreamController::ClientPlanetFocus_Implementation(int32 Key)
{
    if (!bShowPlanet) return;
    // Zero hands control to the normal, host-validated rival scout screen.
    if (!Key) { bShowPlanet=bPlanetPending=false; PlanetScoutKey=0; return; }
    if (!KnownPlanetKey(Key,DreamPlanet::MaxSlots)) return;
    const auto H=PlanetCoord(Key);
    PlanetQ=H.q; PlanetR=H.r; PlanetSelection=Key;
    PlanetScoutKey=0; PlanetNotice.Reset(); bPlanetPending=false;
    ++PlanetRevision;
}
void ADreamController::ClientPlanetView_Implementation(int32 Q,int32 R,int32 HomeSlot,int32 Population,
    int32 Limit,bool bCaptures,const TArray<int32>& Owned,const TArray<FPlanetNode>& Nodes)
{
    if (!bReady || !bShowPlanet || !DreamPlanet::Valid(Population) || HomeSlot<=0 || HomeSlot>Population) return;
    if (!PlanetHome) { PlanetQ=Q; PlanetR=R; PlanetSelection=HomeSlot; }
    else if (PlanetQ!=Q || PlanetR!=R) return; // never rewind a drag to a delayed response
    PlanetHome=HomeSlot; PlanetCount=Population; PlanetLimit=Limit; bPlanetCaptures=bCaptures;
    PlanetOwned=Owned; PlanetNodes=Nodes;
    PlanetIncome=PlanetDonuts=0;
    for (int32 Site:Owned) { PlanetIncome+=DreamPlanet::Cash(Site); PlanetDonuts+=DreamPlanet::Donuts(Site); }
    if (PlanetScoutKey)
    {
        const auto* N=FindNode(PlanetScoutKey);
        if (!N || N->Version!=PlanetScoutVersion)
        { PlanetScoutKey=0; PlanetNotice=TEXT("Territory changed. Scout again to see the current owner."); }
    }
    ++PlanetRevision;
}
void ADreamController::ClientPlanetScout_Implementation(int32 Key,const TArray<uint8>& Bytes)
{
    if (!bShowPlanet || Key>=0 || Key!=PlanetSelection) return;
    const auto* N=FindNode(Key);
    DreamTown::Town Layout{};
    if (!N || !TownWire::Decode(Bytes.GetData(),Bytes.Num(),Layout)) return;
    PlanetScout=Layout; PlanetScoutKey=Key; PlanetScoutVersion=N->Version;
    PlanetNotice=TEXT("Scout report ready. Capture requires 90% structural damage.");
    ++PlanetRevision;
}
void ADreamController::ServerPlanetView_Implementation(int32 Q,int32 R)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr) GM->PlanetView(*S,Q,R);
}
void ADreamController::ServerPlanetAction_Implementation(int32 Op,int32 Key,int32 ExpectedVersion)
{
    auto* GM=GetWorld()->GetAuthGameMode<ADreamWorldMode>();
    if (auto* S=GM ? GM->Seat(this) : nullptr) GM->PlanetCommand(*S,Op,Key,ExpectedVersion);
}

void ADreamWorldMode::RegisterPlanet(FDreamSeat& S)
{
    if (S.Name.IsEmpty() || !bPlanetWritable) return;
    const FString Key=S.Name.ToLower();
    int32 Slot=PlanetNames.FindRef(Key);
    if (!Slot)
    {
        if (PlanetLots.Num()>=DreamPlanet::MaxSlots) return;
        FPlanetLot& Lot=PlanetLots.AddDefaulted_GetRef();
        Lot.Name=Key; Lot.bBot=S.bBot;
        Slot=PlanetLots.Num(); PlanetNames.Add(Key,Slot); bPlanetDirty=true;
    }
    auto& Lot=PlanetLots[Slot-1];
    if (Lot.bBot!=S.bBot) return;
    S.PlanetSlot=Slot; Lot.Seat=S.Run.id;
}
void ADreamWorldMode::InitPlanet()
{
    // Old saves get one stable slot per known account, including players
    // who have not returned yet. Bot counts may change without moving anyone.
    if (Accounts)
    {
        auto Profiles=Accounts->Profiles();
        Profiles.Sort([](const FDreamProfile& A,const FDreamProfile& B){return A.Name<B.Name;});
        for (const auto& P:Profiles)
        {
            if (PlanetNames.Contains(P.Name.ToLower())) continue;
            FDreamSeat Offline;
            Offline.Name=P.Name;
            RegisterPlanet(Offline);
        }
    }
    for (int32 I=1;I<=Bots;++I) if (auto* S=Seats.Find(I)) RegisterPlanet(*S);
    for (auto& Entry:Seats) if (!Entry.Value.bBot) RegisterPlanet(Entry.Value);
}
bool ADreamWorldMode::CanReach(int32 Slot,int32 Site) const
{
    if (Slot<1 || Slot>PlanetLots.Num() || Site<1 || Site>PlanetLots.Num()) return false;
    const auto Target=DreamPlanet::Site(Site);
    if (DreamPlanet::Distance(DreamPlanet::Home(Slot),Target)<=DreamPlanet::HomeReach) return true;
    for (int32 Owned:PlanetLots[Slot-1].Owned)
        if (DreamPlanet::Distance(DreamPlanet::Site(Owned),Target)<=DreamPlanet::Reach(Owned)) return true;
    return false;
}
void ADreamWorldMode::ClaimSite(int32 Site,int32 Slot)
{
    if (Site<1 || Site>PlanetLots.Num() || Slot<0 || Slot>PlanetLots.Num() || !bPlanetWritable) return;
    auto& Post=PlanetLots[Site-1];
    if (Post.Owner==Slot || Post.Battle) return;
    if (Post.Owner)
    {
        auto& Previous=PlanetLots[Post.Owner-1];
        Previous.Owned.Remove(Site);
        if (Slot)
            if (auto* S=Seats.Find(Previous.Seat))
                if (auto* PC=S->Owner.Get())
                    PC->ClientPlanetNotice(FString::Printf(TEXT("%s was taken by %s."),UTF8_TO_TCHAR(DreamPlanet::Name(Site)),*PlanetLots[Slot-1].Name));
    }
    Post.Owner=Slot;
    if (Slot) PlanetLots[Slot-1].Owned.AddUnique(Site);
    Post.Protection=Slot ? FMath::Clamp(GetDefault<UDreamSettings>()->PlanetProtectionSeconds,30,3600) : 0;
    Post.YieldSeconds=0;
    Post.Version=Post.Version>=2000000000 ? 1 : Post.Version+1;
    bPlanetDirty=true;
}
void ADreamWorldMode::TickPlanet(int32 Seconds)
{
    if (Seconds<=0 || !PlanetLots.Num()) return;
    for (auto& Post:PlanetLots)
    {
        if (Post.Protection>0) { Post.Protection=FMath::Max(0,Post.Protection-Seconds); bPlanetDirty=true; }
    }
    for (auto& Entry:Seats)
    {
        auto& S=Entry.Value;
        if (S.PlanetSlot<=0 || S.PlanetSlot>PlanetLots.Num() || S.bHoldingDefence) continue;
        auto& Home=PlanetLots[S.PlanetSlot-1];
        if (Home.Seat!=S.Run.id) continue;
        for (int32 Site:Home.Owned)
        {
            auto& Post=PlanetLots[Site-1];
            if (Post.Owner!=S.PlanetSlot) continue;
            Post.YieldSeconds+=Seconds;
            if (Seconds%60) bPlanetDirty=true;
            const int32 Minutes=Post.YieldSeconds/60;
            Post.YieldSeconds%=60;
            if (!Minutes) continue;
            auto& T=S.Town;
            if (T.bank<DreamTown::Storage(T))
                T.bank=FMath::Min(DreamTown::Storage(T),T.bank+DreamPlanet::Cash(Site)*Minutes);
            if (T.box<DreamTown::BoxSize(T))
                T.box=FMath::Min(DreamTown::BoxSize(T),T.box+DreamPlanet::Donuts(Site)*Minutes);
        }
        if (S.bPlanetOpen && !S.bBot && S.bInTown && !S.RaidId) PushPlanet(S);
    }
}

void ADreamWorldMode::PlanetView(FDreamSeat& S,int32 Q,int32 R)
{
    if (S.bBot || !S.Owner.IsValid()) return;
    if (Q==PlanetExit && R==PlanetExit)
    {
        S.bPlanetOpen=S.bPlanetPending=false;
        S.PlanetScout=0; S.PlanetHash=0;
        return;
    }
    if (!S.bInTown || S.Rival || S.MidwayId || S.FamilyId || S.bFamilyOpen || S.PlanetSlot<1 || S.PlanetSlot>PlanetLots.Num()) return;
    const bool bHome=Q==PlanetCentre && R==PlanetCentre;
    const int32 Bound=DreamPlanet::Extent(PlanetLots.Num());
    if (!bHome && (Q< -Bound || Q>Bound || R< -Bound || R>Bound)) return;
    const auto H=bHome ? DreamPlanet::Home(S.PlanetSlot) : DreamPlanet::Hex{Q,R};
    const double Now=FPlatformTime::Seconds();
    S.bPlanetOpen=true; S.PlanetQ=H.q; S.PlanetR=H.r; S.Visiting=0;
    if (bHome) S.PlanetHash=0;
    // Keep the latest camera request when several packets arrive together.
    if (Now-S.LastPlanetView<.18) { S.bPlanetPending=true; return; }
    PushPlanet(S);
}

void ADreamWorldMode::PushPlanet(FDreamSeat& S)
{
    ADreamController* PC=S.Owner.Get();
    if (!PC || !S.bPlanetOpen || !S.bInTown || S.Rival || S.MidwayId || S.FamilyId || S.bFamilyOpen || S.PlanetSlot<1 || S.PlanetSlot>PlanetLots.Num()) return;
    const double Now=FPlatformTime::Seconds();
    S.LastPlanetView=Now; S.bPlanetPending=false;
    const int32 Population=PlanetLots.Num();
    const auto& Owned=PlanetLots[S.PlanetSlot-1].Owned;
    const bool bCaptures=GetDefault<UDreamSettings>()->bEnableTownRaids && bPlanetWritable;
    TArray<FPlanetNode> Nodes;
    Nodes.Reserve(100);
    uint32 Hash=2166136261u;
    auto Add=[&Hash](int32 Value) { Hash=(Hash^uint32(Value))*16777619u; };
    Add(S.PlanetQ); Add(S.PlanetR); Add(Population); Add(PlanetCap()); Add(bCaptures ? 1 : 0);
    for (int32 Site:Owned) Add(Site);
    PlanetRing({S.PlanetQ,S.PlanetR},DreamPlanet::Radius,[&](DreamPlanet::Hex H)
    {
        const int32 TownId=DreamPlanet::HomeAt(H);
        const int32 SiteId=TownId ? 0 : DreamPlanet::SiteAt(H);
        const int32 Id=TownId ? TownId : SiteId;
        if (Id<=0 || Id>Population) return;
        const auto& Cell=PlanetLots[Id-1];
        auto& N=Nodes.AddDefaulted_GetRef();
        N.Key=TownId ? Id : -Id;
        N.Owner=TownId ? Id : Cell.Owner;
        if (N.Owner>0)
        {
            const auto& Lot=PlanetLots[N.Owner-1];
            N.Name=Lot.Name; N.bBot=Lot.bBot;
            if (auto* Other=Seats.Find(Lot.Seat))
            {
                N.bOnline=Other->bBot || Other->Owner.IsValid();
                N.RP=Other->Run.rp;
                if (TownId)
                {
                    N.bBusy=Other->Rival || Other->RaidId;
                    N.Shield=Other->Town.shield;
                    N.Level=DreamTown::Grade(Other->Town,1);
                    if (Other!=&S)
                    {
                        const FString PairName=S.Name<Other->Name ? S.Name / Other->Name : Other->Name / S.Name;
                        if (const double* Until=RecentRaids.Find(PairName))
                            N.Shield=FMath::Max(N.Shield,FMath::CeilToInt(float(*Until-Now)));
                    }
                }
            }
        }
        if (TownId)
        {
            N.bReach=true;
            N.Version=Cell.Seat;
        }
        else
        {
            N.Level=DreamPlanet::Tier(Id); N.Version=Cell.Version;
            N.Shield=Cell.Protection; N.bBusy=Cell.Battle!=0;
            N.bReach=CanReach(S.PlanetSlot,Id);
        }
        Add(N.Key); Add(N.Owner); Add(N.RP); Add(N.Level); Add(N.Version);
        Add((N.Shield+4)/5); Add(N.bBusy ? 1 : 0); Add(N.bOnline ? 1 : 0); Add(N.bReach ? 1 : 0);
    });
    // Public identity is immutable per slot. Omit unchanged regions, including
    // idle cameras on other continents. Never send every bot's town layout.
    if (S.PlanetHash && S.PlanetHash==Hash) return;
    S.PlanetHash=Hash;
    PC->ClientPlanetView(S.PlanetQ,S.PlanetR,S.PlanetSlot,Population,PlanetCap(),bCaptures,Owned,Nodes);
}

void ADreamWorldMode::PlanetCommand(FDreamSeat& S,int32 Op,int32 Key,int32 ExpectedVersion)
{
    auto* PC=S.Owner.Get();
    if (!PC || !S.bInTown || !S.bPlanetOpen || S.bBot || S.Rival || S.MidwayId || S.FamilyId || S.bFamilyOpen || S.PlanetSlot<1 ||
        S.PlanetSlot>PlanetLots.Num() || Op<1 || Op>9) return;
    const double Now=FPlatformTime::Seconds();
    if (Now-S.LastPlanetAction<.12) return;
    S.LastPlanetAction=Now;
    auto Say=[PC](const TCHAR* Message){PC->ClientPlanetNotice(Message);};
    const auto& Home=PlanetLots[S.PlanetSlot-1];
    if (Home.Seat!=S.Run.id) return;
    auto Focus=[&](int32 Dest)
    {
        if (!Dest) { Say(TEXT("No matching destination is available. Try another search.")); return; }
        const auto H=PlanetCoord(Dest);
        S.PlanetQ=H.q; S.PlanetR=H.r; S.PlanetHash=0;
        PC->ClientPlanetFocus(Dest);
        PushPlanet(S);
    };
    if (Op>=3 && Op<=8)
    {
        if (Op==8) { Focus(S.PlanetSlot); return; }
        int32 First=0,Next=0;
        const int32 Current=KnownPlanetKey(Key,PlanetLots.Num()) ? (Key>0 ? Key : -Key) : 0;
        auto Consider=[&](int32 Id)
        {
            if (!First || Id<First) First=Id;
            if (Id>Current && (!Next || Id<Next)) Next=Id;
        };
        if (Op==3) { for (int32 Site:Home.Owned) Consider(Site); }
        else if (Op==4 || Op==5)
        {
            for (const auto& Item:Seats)
            {
                const auto& Other=Item.Value;
                if (&Other==&S || !Other.PlanetSlot || Other.bBot!=(Op==5) ||
                    (!Other.bBot && !Other.Owner.IsValid())) continue;
                Consider(Other.PlanetSlot);
            }
        }
        else
        {
            // Cycle reachable posts by tier so new arrivals find easy sites first.
            int32 BestRank=0,NextRank=0;
            const int32 Cursor=Key<0 && Current ? (DreamPlanet::Tier(Current)-1)*DreamPlanet::MaxSlots+Current : 0;
            auto Candidate=[&](DreamPlanet::Hex H)
            {
                const int32 Id=DreamPlanet::SiteAt(H);
                if (Id<1 || Id>PlanetLots.Num()) return;
                const auto& Post=PlanetLots[Id-1];
                if (Post.Battle || Post.Protection || Post.Owner==S.PlanetSlot || (Post.Owner==0)!=(Op==6)) return;
                const int32 Rank=(DreamPlanet::Tier(Id)-1)*DreamPlanet::MaxSlots+Id;
                if (!BestRank || Rank<BestRank) { First=Id; BestRank=Rank; }
                if (Rank>Cursor && (!NextRank || Rank<NextRank)) { Next=Id; NextRank=Rank; }
            };
            PlanetRing(DreamPlanet::Home(S.PlanetSlot),DreamPlanet::HomeReach,Candidate);
            for (int32 Id:Home.Owned) PlanetRing(DreamPlanet::Site(Id),DreamPlanet::Reach(Id),Candidate);
        }
        const int32 Destination=Next ? Next : First;
        Focus(Op==4 || Op==5 ? Destination : -Destination);
        return;
    }
    if (!KnownPlanetKey(Key,PlanetLots.Num()) ||
        DreamPlanet::Distance({S.PlanetQ,S.PlanetR},PlanetCoord(Key))>DreamPlanet::Radius)
    { Say(TEXT("Move closer to inspect that marker.")); return; }
    if (S.RaidId) { Say(TEXT("Finish the live invasion first.")); return; }
    if (Key>0)
    {
        if (Op==9) return;
        if (Key==S.PlanetSlot) { PC->ClientPlanetFocus(0); S.bPlanetOpen=false; return; }
        const auto& Lot=PlanetLots[Key-1];
        auto* Target=Seats.Find(Lot.Seat);
        if (!Target || Target==&S || Lot.Seat!=ExpectedVersion || Target->PlanetSlot!=Key ||
            (!Target->bBot && !Target->Owner.IsValid()))
        { Say(TEXT("This town is offline or has reconnected. Refresh the map.")); PushPlanet(S); return; }
        if (Op==1)
        {
            if (Now-S.LastView<.1) return;
            S.bPlanetOpen=false;
            PC->ClientPlanetFocus(0);
            ViewTown(S,Lot.Seat);
        }
        else if (!StartRaid(S,*Target))
        { Say(TEXT("Raid unavailable. Check the shield, crew, recovery and race status.")); PushPlanet(S); }
        return;
    }
    const int32 Site=-Key;
    const auto& Post=PlanetLots[Site-1];
    if (Post.Version!=ExpectedVersion)
    { Say(TEXT("The owner has changed. Scout this outpost again.")); PushPlanet(S); return; }
    if (Op==1)
    {
        DreamTown::Town Layout{};
        DreamPlanet::Garrison(Site,Layout);
        TownWire::Packet Packet;
        if (!Packet.Encode(Layout)) return;
        TArray<uint8> Bytes;
        Bytes.Append(Packet.data,Packet.size);
        S.PlanetScout=Site; S.PlanetScoutVersion=Post.Version;
        PC->ClientPlanetScout(Key,Bytes);
    }
    else if (Op==2)
    {
        if (S.PlanetScout!=Site || S.PlanetScoutVersion!=Post.Version)
        { Say(TEXT("Scout this outpost before deploying.")); return; }
        if (StartCapture(S,Site,Post.Version)) S.PlanetScout=0;
    }
    else if (Op==9)
    {
        if (Post.Owner!=S.PlanetSlot || Post.Battle || !bPlanetWritable)
        { Say(TEXT("Only an uncontested post you own can be released.")); return; }
        ClaimSite(Site,0);
        PushPlanet(S);
        Say(TEXT("Outpost released. Its land is open to all crews."));
    }
}
