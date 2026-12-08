"""Exercise the production host, live raid RPCs, disconnects and race handoff.

The synchronous transport and in-memory account store come from host_adapter.
No UE process, credentials, sockets, graphics or actual save files are used.
"""
from test_driver import compile_and_run
from host_adapter import src

src += r"""
struct Host: ADreamWorldMode {
    UDreamAccounts db;
    std::vector<ADreamController> controllers;
    explicit Host(int bots=3,int players=3):controllers(players){
        FPlatformTime::now+=1000;
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        GetDefault<UDreamSettings>()->InvasionRP=17;
        Bots=bots;NextHuman=20001+players;
        LastTownSecond=FPlatformTime::now;
        NextTownRaid=LastTownSecond+10000;
        Accounts=&db;
        Seats.reserve(bots+players);
        for(int i=0;i<bots+players;++i){
            const bool bot=i<bots;
            const int id=bot?i+1:20001+i-bots;
            auto& s=Seats.Add(id);
            s.bBot=s.Run.bot=bot;s.Run.id=id;
            s.Name=FString::Printf(bot?"bot_%04d":"player_%d",id);
            if(!bot){
                auto& pc=controllers[i-bots];
                pc.host=this;pc.SeatId=id;pc.bReady=true;pc.Panel=5;
                pc.UserName=s.Name;
                s.Owner=&pc;
                db.Create(s.Name,1,0);
            }
            Dream::Enter(s.Run,0);
            DreamTown::Start(s.Town,id);
            Persist(s);
        }
    }
    FDreamSeat& operator[](int id){return Seats.FindChecked(id);}
    void Scout(FDreamSeat& a, int id){
        FPlatformTime::now+=1;
        if(id>0 && !a.bInTown)a.Owner->ServerTownView(0);
        a.Owner->ServerTownView(id);
    }
    void Cmd(FDreamSeat& a,int op,int plot,int arg,int target,int kind,int level){
        FPlatformTime::now+=1;
        a.Owner->ServerTownAct(op,plot,arg,target,kind,level);
    }
    int Begin(FDreamSeat& a,FDreamSeat& b){
        Scout(a,b.Run.id);
        FPlatformTime::now+=.25;
        a.Owner->TownAct(7,DreamTown::HQ(b.Town),0);
        const int id=a.RaidId;
        assert(id && b.RaidId==id && a.bAttacking && !b.bAttacking);
        assert(Battles.Contains(id) && DreamRaid::Active(Battles.FindChecked(id).State));
        return id;
    }
    void Advance(int ticks){
        for(int i=0;i<ticks;++i){
            FPlatformTime::now+=.1;
            TickRaids(.1f);
            TickMidway(.1f);
        }
    }
    void Finish(int id){
        for(int i=0;i<1300 && Battles.Contains(id);++i) Advance(1);
        assert(!Battles.Contains(id));
    }
    void Order(FDreamSeat& a,int id,int op,int arg=0,int gate=0,int amount=1){
        Advance(2);
        a.Owner->ServerRaidOrder(id,op,arg,gate,amount);
    }
};
using State=std::vector<int>;
State Snapshot(FDreamSeat& s) {
    State out{s.Run.rp,s.Run.wins,s.Run.losses,s.Run.pages,s.Run.unlocks};
    DreamTown::Fields(s.Town,[&](int& n){out.push_back(n);});
    return out;
}
void TestCrewTown(){
    using namespace DreamTown;
    Host h(0,2);
    auto& a=h[20001]; auto& b=h[20002];
    a.Town.cash=8000; a.Town.donuts=200; b.Town.donuts=200;
    h.Scout(a,0);h.Scout(b,0);
    auto& pc=*a.Owner.Get();
    auto& rival=*b.Owner.Get();
    // A starter house can buy land. Only the observed tier can be paid
    // for, even if a duplicate request arrives after the throttle expires.
    for (int step=0;step<MaxExpansion;++step){
        const int price=LandCost(step);
        const int funds=b.Town.donuts;
        FPlatformTime::now+=.5;
        rival.ServerShop(LandItem,step,0,0);
        assert(b.Town.expansion==step+1 && b.Town.donuts==funds-price);
        assert(rival.Town.expansion==step+1 && h.db.towns.at(b.Name).expansion==step+1);
        const auto after=Snapshot(b);
        FPlatformTime::now+=.5;
        rival.ServerShop(LandItem,step,0,0);
        assert(Snapshot(b)==after);
    }
    h.Cmd(b,3,12,63,0,1,1);
    assert(HQ(b.Town)==63 && HQ(rival.Town)==63);
    auto before=Snapshot(a);
    h.Cmd(a,1,63,6,0,0,0);
    assert(Snapshot(a)==before); // same number still unowned in the attacker's 5x5 town
    int lot=0;
    for(int kind:{4,6,7,8,5}){
        h.Cmd(a,1,lot,kind,0,0,0);
        assert(a.Town.kind[lot]==kind && pc.Town.kind[lot]==kind);
        ++lot;
    }
    for(int role=LegacyRoles;role<Roles;++role){
        const int cash=a.Town.cash, donuts=a.Town.donuts;
        h.Cmd(a,5,0,role,0,0,0);
        assert(a.Town.cash==cash-TrainCost(role) && a.Town.donuts==donuts-TrainDonuts(role));
        assert(pc.Town.training[role]==TrainTime(a.Town,role));
        assert(h.db.towns.at(a.Name).training[role]==a.Town.training[role]);
        before=Snapshot(a);
        h.Cmd(a,5,0,role,0,0,0);
        assert(Snapshot(a)==before);
    }
    h.Scout(b,a.Run.id);
    assert(rival.RivalId==a.Run.id && !rival.RivalTown.cash);
    for(int timer:rival.RivalTown.training) assert(!timer);
    before=Snapshot(b);
    h.Cmd(b,RetireOp,3,0,0,0,0);
    assert(Snapshot(b)==before); // never dismiss staff while visiting a neighbour
    FPlatformTime::now+=26.;
    h.TickTowns(FPlatformTime::now);
    assert(CrewDiversity(a.Town)==Roles && CrewDiversity(pc.Town)==Roles);
    assert(CrewDiversity(rival.RivalTown)==Roles && CrewBonus(a.Town)==15);
    for(int role=LegacyRoles;role<Roles;++role)
        assert(pc.Town.crew[role]==1 && !pc.Town.training[role]);
    h.Scout(b,0);
    FPlatformTime::now+=1;
    pc.TownAct(RetireOp,pc.Town.crew[0],0);
    assert(a.Town.crew[0]==2 && pc.Town.crew[0]==2 && h.db.towns.at(a.Name).crew[0]==2);
    before=Snapshot(a);
    h.Cmd(a,RetireOp,3,0,0,0,0);
    h.Cmd(a,RetireOp,1,Roles,0,0,0);
    assert(Snapshot(a)==before);
    const int id=h.Begin(a,b);
    assert(pc.Raid.hq==63 && DreamRaid::GateCount(pc.Raid)==32 && pc.Raid.expansion==3);
    const auto locked=Snapshot(a);
    h.Cmd(a,RetireOp,2,0,0,0,0);
    assert(Snapshot(a)==locked);
    h.Order(a,id,1,9,32);
    assert(!h.Battles.FindChecked(id).State.sent);
    h.Advance(2);
    for (int role=LegacyRoles;role<Roles;++role){
        constexpr EKeys::Key input[]={EKeys::Four,EKeys::Five,EKeys::Six,EKeys::Seven,EKeys::Eight,EKeys::Nine,EKeys::Zero};
        pc.key=input[role-LegacyRoles];pc.PlayerTick(1.f/30.f);pc.key=EKeys::None;
        assert(pc.RaidRole==role);pc.RaidAmount=1;
        pc.DeployRaid(31);
        h.Advance(2);
        assert(pc.Raid.deployed[role]==1 && pc.Raid.units[role-LegacyRoles].role==role);
        assert(rival.Raid.deployed[role]==1);
    }
    pc.FocusRaid(63);h.Advance(2);
    assert(pc.Raid.focus==63 && rival.Raid.focus==63);
    pc.RetreatRaid();h.Finish(id);
    assert(pc.Raid.phase==DreamRaid::Retreat && pc.RaidRP==-17 && rival.RaidRP==17);
    assert(Valid(a.Town) && Valid(b.Town) && HQ(b.Town)==63);
    std::puts("PASS ten role owner/scout snapshots, purchases through 8x8, stale retirement, last gate and rally on lot 64.");
}
void TestInvalidAndStale();
void TestMatches();
void TestRaces();
void TestCountdown();
void TestBots();
void TestDisconnect();
void TestDelivery();
void TestIdle();
void TestDirectoryRPC();
int main(){
    TestCrewTown(); TestInvalidAndStale(); TestMatches(); TestCountdown(); TestRaces(); TestBots(); TestDirectoryRPC(); TestDisconnect(); TestDelivery(); TestIdle();
    std::puts("PASS town authority methods in memory. UE replication, sockets and disk I/O were not run.");
}
"""
src += r"""
void TestDirectoryRPC(){
    Host h(1000,100);
    auto& seat=h[20100];
    auto& pc=*seat.Owner.Get();
    pc.ServerTownBrowse(1);
    assert(pc.TownTargets.IsEmpty() && pc.TownRevision==0);
    h.Scout(seat,0);
    assert(pc.TargetPages==184 && pc.TargetPage==0 && pc.TownTargets.Num()==6);
    const int first=pc.TownRevision;
    pc.ServerTownBrowse(1);
    assert(pc.TargetPage==0 && pc.TownRevision==first); // too soon
    auto browse=[&](int page){
        FPlatformTime::now+=.25;
        pc.ServerTownBrowse(page);
    };
    std::set<int> seen;
    int humans=0,bots=0;
    for(int p=0;p<184;++p){
        browse(p);
        assert(pc.TargetPage==p && pc.TargetPages==184 && pc.TownRevision==first+p+1);
        assert(pc.TownTargets.Num()==(p==183 ? 1 : 6));
        for(const auto& row:pc.TownTargets){
            const auto& other=h[row.Id];
            assert(row.Id!=seat.Run.id && seen.insert(row.Id).second);
            assert(row.Name==other.Name && row.bBot==other.bBot && row.RP==other.Run.rp);
            if(row.bBot) ++bots; else ++humans;
        }
    }
    assert(humans==99 && bots==1000 && seen.size()==1099);
    browse(std::numeric_limits<int>::min());assert(pc.TargetPage==0);
    browse(std::numeric_limits<int>::max());assert(pc.TargetPage==183);
    // With two rivals now racing the last page disappears. A refresh of its
    // previous number must land on a populated page of the smaller directory.
    h.Pair(h[20001],h[1]);
    browse(183);
    assert(pc.TargetPage==182 && pc.TargetPages==183 && pc.TownTargets.Num()==5);
    browse(0);
    for(const auto& row:pc.TownTargets)assert(row.Id!=20001 && row.Id!=1);
    h.Scout(seat,-1);
    assert(seat.bInTown); // a legacy close cannot create or resume an adventure
    seat.bInTown=false; // simulate an accepted level launch
    const int closed=pc.TownRevision;
    browse(1);assert(pc.TownRevision==closed);
    std::puts("PASS directory RPCs for 1,099 unique rivals on 184 pages, throttling, page bounds and a shrinking roster.");
}
void TestInvalidAndStale(){
    Host h;
    auto& a=h[20001]; auto& b=h[20002]; auto& c=h[20003];
    const auto before=Snapshot(a);
    h.Cmd(a,1,0,4,0,0,0);
    assert(Snapshot(a)==before); // no open town
    h.Scout(a,0);
    assert(a.bInTown && !a.Visiting && a.Owner->bTownReady);
    int revision=a.Owner->TownRevision;
    a.Owner->ServerTownView(0);
    a.Owner->ServerTownBrowse(0);
    assert(a.Owner->TownRevision==revision); // duplicate home and browse are cheap
    a.Owner->ServerTownView(-1);
    assert(a.bInTown && !a.bAdventure && a.Owner->TownRevision==revision && a.Owner->Panel==5);
    // Simulate the result of a successful launch. The separate navigation
    // test exercises the complete ServerSelect round trip.
    a.bAdventure=true; a.bInTown=false;
    a.Owner->ServerTownView(0);
    assert(a.Owner->Panel==5 && !a.Owner->bTravelPending);
    assert(a.bInTown && a.Owner->TownRevision==revision+1); // re-entry still gets the owner snapshot
    a.Owner->bQueued=true;
    for(int panel:{1,2,5}){
        a.Owner->Panel=panel;
        const auto rev=a.Owner->TownRevision;
        h.PushTown(a);
        h.TownDirectory(a,0);
        assert(a.Owner->TownRevision==rev+2 && a.Owner->bTownReady && a.Owner->bQueued);
    }
    a.Owner->bQueued=false;
    a.Owner->Panel=0;
    const auto awayRevision=a.Owner->TownRevision;
    h.PushTown(a);
    h.TownDirectory(a,0);
    assert(a.Owner->TownRevision==awayRevision); // late hub replies during a run
    a.Owner->Panel=5;
    h.Scout(a,b.Run.id);
    assert(a.Visiting==b.Run.id && a.Owner->RivalId==b.Run.id);
    a.Owner->ServerTownView(0);
    assert(!a.Visiting && !a.Owner->RivalId);
    // A stale edit and a duplicate placement must not charge for a second build.
    h.Cmd(a,1,0,4,0,0,0);
    assert(a.Town.kind[0]==4 && a.Town.cash==before[5]-DreamTown::Cost(4));
    auto built=Snapshot(a);
    a.Owner->ServerTownAct(1,1,4,0,0,0);
    assert(Snapshot(a)==built); // same-frame second paid command is rate-limited
    h.Cmd(a,1,0,4,0,0,0);
    h.Cmd(a,4,0,0,0,3,1);
    h.Cmd(a,4,0,0,0,4,2);
    h.Cmd(a,99,0,0,0,4,1);
    h.Cmd(a,1,-1,4,0,0,0);
    h.Cmd(a,2,std::numeric_limits<int>::max(),4,0,0,0);
    h.Cmd(a,5,-1,99,0,0,0);
    h.Cmd(a,7,12,0,a.Run.id,1,1);
    assert(Snapshot(a)==built);
    assert(!h.StartRaid(a,a));
    assert(Snapshot(a)==built);
    h.Scout(a,b.Run.id);
    assert(a.bInTown && a.Visiting==b.Run.id);
    const auto other=Snapshot(b),third=Snapshot(c);
    h.Cmd(a,7,12,0,b.Run.id,7,1);
    h.Cmd(a,7,12,0,b.Run.id,1,2);
    h.Cmd(a,7,12,0,c.Run.id,1,1);
    h.Cmd(a,7,12,0,9999999,1,1);
    h.Cmd(a,7,-1,0,b.Run.id,1,1);
    h.Cmd(a,7,DreamTown::Plots,0,b.Run.id,1,1);
    h.Cmd(a,7,12,99,b.Run.id,1,1);
    h.Cmd(a,4,12,0,b.Run.id,1,1);
    assert(Snapshot(a)==built && Snapshot(b)==other && Snapshot(c)==third);
    // Defender moves the building after scouting. The old map cannot authorize a hit.
    assert(DreamTown::Act(b.Town,3,12,0)==0);
    const auto moved=Snapshot(b);
    h.Cmd(a,7,12,0,b.Run.id,1,1);
    assert(Snapshot(a)==built && Snapshot(b)==moved && !a.RaidId && !b.RaidId);
    GetDefault<UDreamSettings>()->bEnableTownRaids=false;
    h.Cmd(a,7,0,0,b.Run.id,1,1);
    assert(Snapshot(a)==built && Snapshot(b)==moved && !a.RaidId && !b.RaidId);
    std::puts("PASS invalid commands, self-raid, disabled raids, stale layout and wrong target.");
}
void SetEasyTown(FDreamSeat& a,FDreamSeat& b){
    a.Town.crew[0]=6;a.Town.crew[1]=3;a.Town.crew[2]=3;
    a.Town.level[12]=3;
    b.Town=DreamTown::Town{};
    b.Town.kind[12]=1;b.Town.kind[0]=2;
    b.Town.level[12]=b.Town.level[0]=1;
    b.Town.bank=500;b.Town.cash=240;b.Town.donuts=7;
    assert(DreamTown::Valid(a.Town) && DreamTown::Valid(b.Town));
}
void SendCrew(Host& h,FDreamSeat& a,int id){
    for(int role : {0,1,2,0,1,2,0,1,2}){
        h.Order(a,id,1,role,role);
    }
    assert(h.Battles.FindChecked(id).State.sent==9);
}
void TestMatches(){
    for(bool wins:{false,true})for(bool bot:{false,true}){
        Host h;
        auto& a=h[20001];auto& b=h[bot?1:20002];auto& c=h[20003];
        if(wins) SetEasyTown(a,b);
        else{
            a.Town.crew[0]=a.Town.crew[1]=0;
            a.Town.crew[2]=1;
        }
        const auto before=Snapshot(a),target=Snapshot(b);
        const int id=h.Begin(a,b);
        assert(h.Battles.Num()==1 && h.RecentRaids.Num()==0);
        assert(Snapshot(a)==before && Snapshot(b)==target);
        // Waiting for the first deployment has no automatic victory or fee.
        h.Advance(15);
        auto& raid=h.Battles.FindChecked(id).State;
        assert(raid.tick==15 && !raid.sent && raid.limit==100*DreamRaid::Hz);
        assert(Snapshot(a)==before && Snapshot(b)==target);
        h.Scout(c,b.Run.id);
        h.Cmd(c,7,12,0,b.Run.id,1,1);
        h.Cmd(a,7,12,0,b.Run.id,1,1);
        assert(h.Battles.Num()==1 && !c.RaidId && b.RaidId==id);
        if(wins) SendCrew(h,a,id);
        else h.Order(a,id,1,2,0);
        h.Finish(id);
        const int delta=wins?17:-17;
        assert(!a.RaidId && !b.RaidId && !a.bAttacking && !b.bAttacking);
        assert(a.Run.rp==1000+delta && b.Run.rp==1000-delta);
        assert(a.Run.wins==int(wins) && a.Run.losses==int(!wins));
        assert(a.Town.tickets==(wins?16:0) && !b.Town.tickets);
        assert(DreamTown::TodayCompleted(a.Town)==int(wins));
        assert(b.Run.losses==a.Run.wins && b.Run.wins==a.Run.losses);
        assert(a.Town.raids==1 && a.Town.victories==int(wins) && a.Town.losses==int(!wins));
        assert(b.Town.defeats==int(wins) && b.Town.holds==int(!wins));
        assert(a.Town.cooldown>0 && b.Town.shield>0);
        assert(a.Owner->Self.rp==a.Run.rp && a.Owner->Self.wins==a.Run.wins);
        assert(DreamRaid::Ended(a.Owner->Raid) && (a.Owner->Raid.phase==DreamRaid::Victory)==wins);
        assert(h.db.accounts.at(a.Name).RP==a.Run.rp && h.db.towns.at(a.Name).raids==1);
        if(!bot){
            assert(h.db.accounts.at(b.Name).RP==b.Run.rp);
            assert(DreamRaid::Ended(b.Owner->Raid) && b.Owner->Raid.phase==a.Owner->Raid.phase);
        }
        a.Owner->CloseRaid();
        const auto a1=Snapshot(a),b1=Snapshot(b),c1=Snapshot(c);
        h.Scout(c,b.Run.id); h.Cmd(c,7,12,0,b.Run.id,1,1);
        h.Scout(a,b.Run.id); h.Cmd(a,7,12,0,b.Run.id,1,1);
        h.Scout(a,c.Run.id); h.Cmd(a,7,12,0,c.Run.id,1,1);
        h.FinishRaid(id);h.Order(a,id,3);
        assert(Snapshot(a)==a1 && Snapshot(b)==b1 && Snapshot(c)==c1 && h.Battles.Num()==0);
        if(wins){
            a.Town.cooldown=0;b.Town.shield=0;
            h.Scout(a,b.Run.id);
            auto ready=Snapshot(a);auto exposed=Snapshot(b);
            h.Cmd(a,7,12,0,b.Run.id,1,1);
            assert(Snapshot(a)==ready && Snapshot(b)==exposed && h.Battles.Num()==0);
        }
    }
    std::puts("PASS live player and bot defences, real crew victories and defeats, +/-17 RP, repeated commands and pair limits.");
}
void TestCountdown(){
    Host h(0);
    GetDefault<UDreamSettings>()->RepeatRaidSeconds=300;
    auto& a=h[20001];auto& b=h[20002];auto& c=h[20003];
    SetEasyTown(a,b);
    h.Scout(b,0);h.Scout(c,b.Run.id);
    const int id=h.Begin(a,b);
    auto& preview=a.Owner->RivalTown;
    assert(preview.kind[0]==2 && !preview.cash && !preview.bank && !preview.donuts);
    SendCrew(h,a,id);h.Finish(id);
    assert(a.Town.victories==1 && b.Town.defeats==1);
    assert(a.Owner->Self.rp==1017 && b.Owner->Self.rp==983);
    assert(a.Owner->Self.wins==1 && b.Owner->Self.losses==1);
    a.Owner->CloseRaid(); b.Owner->CloseRaid();
    h.ViewTown(a,b.Run.id);
    assert(a.Town.cooldown==75 && b.Town.shield==150 && preview.shield==300);
    h.LastTownSecond=FPlatformTime::now;
    auto advance=[&](int seconds){FPlatformTime::now+=seconds;h.TickTowns(FPlatformTime::now);};
    auto blocked=[&](FDreamSeat& from,FDreamSeat& to,int plot,int kind){
        const auto x=Snapshot(from),y=Snapshot(to);
        assert(from.Visiting==to.Run.id);
        from.Owner->ServerTownAct(7,plot,0,to.Run.id,kind,1);
        assert(Snapshot(from)==x && Snapshot(to)==y && h.Battles.Num()==0);
    };
    advance(74);
    assert(a.Town.cooldown==1 && b.Town.shield==76 && preview.shield==226);
    h.ViewTown(a,c.Run.id);
    blocked(a,c,12,1);
    advance(1);assert(!a.Town.cooldown);
    h.ViewTown(a,b.Run.id);
    advance(74);
    assert(b.Town.shield==1 && c.Owner->RivalTown.shield==1);
    blocked(c,b,0,2);
    advance(1);
    assert(!b.Town.shield && !c.Owner->RivalTown.shield && preview.shield==150);
    blocked(a,b,0,2);
    h.ViewTown(b,a.Run.id);
    assert(b.Owner->RivalTown.shield==150);
    advance(149);
    assert(preview.shield==1 && h.RecentRaids.Num()==1);
    blocked(a,b,0,2);
    advance(1);
    assert(!preview.shield && !b.Owner->RivalTown.shield && h.RecentRaids.Num()==0);
    a.Owner->ServerTownAct(7,0,0,b.Run.id,2,1);
    const int rematch=a.RaidId;
    assert(rematch && rematch!=id && a.Town.raids==1);
    h.Order(a,id,3);
    assert(a.RaidId==rematch); // a delayed surrender must never end a new raid
    h.Order(a,rematch,1);h.Order(a,rematch,3);h.Finish(rematch);
    assert(a.Town.raids==2 && b.Town.holds+b.Town.defeats==2 && h.RecentRaids.Num()==1);
    assert(a.Run.rp+b.Run.rp==2000 && a.Owner->Self.rp==a.Run.rp && b.Owner->Self.rp==b.Run.rp);
    std::puts("PASS protection at 74/75, 149/150 and 299/300 seconds, rematch and stale battle ID.");
}
void TestRaces(){
    Host h;
    auto& a=h[20001];auto& b=h[20002];auto& c=h[1];
    h.Scout(a,b.Run.id);h.Pair(b,c);
    const auto a0=Snapshot(a),b0=Snapshot(b);
    h.Cmd(a,7,12,0,b.Run.id,1,1);
    assert(Snapshot(a)==a0 && Snapshot(b)==b0 && !a.RaidId);
    assert(!h.StartRaid(c,a));
    assert(Snapshot(a)==a0 && Snapshot(b)==b0);
    h.FinishMatch(b,c,b.Run.id);
    assert(b.Run.rp==1020 && c.Run.rp==980);
    const int id=h.Begin(a,b);
    a.Owner->ServerQueue(); b.Owner->ServerQueue();
    a.Owner->ServerSelect(0);
    h.Schedule(.1f);
    assert(a.Wait<0 && b.Wait<0 && !a.Rival && !b.Rival && a.bInTown && a.RaidId==id);
    h.Order(a,id,1);h.Order(a,id,3);h.Finish(id);
    assert(a.Town.raids==1 && std::abs(b.Run.rp-1020)==17);
    const int last=b.Run.rp;
    h.Pair(b,c); h.FinishMatch(b,c,c.Run.id);
    assert(b.Run.rp==last-20 && c.Run.rp==1000);
    std::puts("PASS racing seats and invading seats protected from competing activities. Raid RP survives race restoration.");
}
void TestBots(){
    Host h(24);
    const double start=FPlatformTime::Seconds();
    h.LastTownSecond=start;h.NextTownRaid=start+2;
    auto* cfg=GetDefault<UDreamSettings>();
    cfg->BotInvasionSeconds=2;
    cfg->BotGraceSeconds=60;
    cfg->bBotsMayInvadePlayers=false;
    for(auto& row:h.Seats)row.Value.LastBotAttack=start;
    auto totals=[&](){
        int againstPlayers=0,againstBots=0;
        for(const auto& row:h.Seats){
            const auto& s=row.Value;assert(DreamTown::Valid(s.Town));
            if(s.bBot)againstBots+=s.Town.defeats+s.Town.holds;
            else againstPlayers+=s.Town.defeats+s.Town.holds;
        }
        return std::pair{againstPlayers,againstBots};
    };
    bool botBot=false,botPlayer=false;
    int peak=0;
    auto simulate=[&](int seconds){
        for(int i=0;i<seconds*10;++i){
            h.Advance(1);h.TickTowns(FPlatformTime::now);
            peak=std::max(peak,h.Battles.Num());
            std::set<int> population;
            for(const auto& entry:h.Battles){
                const auto& match=entry.Value;
                const auto& a=h[match.Attacker];
                const auto& b=h[match.Defender];
                assert(!a.MidwayId);
                assert(a.bBot && a.bAttacking && !b.bAttacking && a.RaidId==entry.Key && b.RaidId==entry.Key);
                assert(population.insert(match.Attacker).second && population.insert(match.Defender).second);
                if(match.State.sent && match.State.tick>10){
                    if(b.bBot)botBot=true;
                    else{
                        botPlayer=true;
                        assert(b.Owner->bRaidDefender && b.Owner->RaidId==entry.Key);
                        assert(b.Owner->Raid.tick<=match.State.tick && b.Owner->Raid.tick>=match.State.tick-2);
                    }
                }
            }
        }
    };
    simulate(120);
    assert(totals().first==0 && totals().second>0 && botBot && !botPlayer);
    cfg->bBotsMayInvadePlayers=true;
    for(auto& row:h.Seats)row.Value.LastBotAttack=FPlatformTime::Seconds();
    simulate(50);assert(totals().first==0 && !botPlayer);
    simulate(450);assert(totals().first>0 && botPlayer && peak>1);
    // Drain in-flight battles before asserting the disabled scheduling policy.
    h.NextTownRaid=FPlatformTime::now+500;
    simulate(125);
    assert(!h.Battles.Num());
    int wins=0,losses=0,net=0,raids=0;
    for(const auto& row:h.Seats){
        const auto& s=row.Value;
        wins+=s.Run.wins;losses+=s.Run.losses;net+=s.Run.rp-1000;raids+=s.Town.raids;
    }
    assert(net==0 && wins==losses && wins==raids && raids==totals().first+totals().second);
    cfg->bEnableTownRaids=false;
    h.NextTownRaid=FPlatformTime::now;
    const auto stopped=totals();simulate(180);assert(totals()==stopped && !h.Battles.Num());
    std::printf("PASS %d live bot attacks on humans and %d on bots, peak %d simultaneous battles. Grace and disabled settings respected.\n",stopped.first,stopped.second,peak);
}
void TestDisconnect(){
    for(bool attackerLeaves : {false,true}){
        Host h(0,2);
        auto& a=h[20001];auto& b=h[20002];
        SetEasyTown(a,b);
        const auto aname=a.Name,bname=b.Name;
        const int id=h.Begin(a,b);
        SendCrew(h,a,id);
        auto* leaving=attackerLeaves?a.Owner.Get():b.Owner.Get();
        h.Logout(leaving);
        assert(!leaving->SeatId && !h.Seat(leaving));
        if(attackerLeaves){
            assert(!h.Battles.Num() && !h.Seats.Contains(20001) && !h[20002].RaidId);
            assert(h.db.accounts.at(aname).RP==983 && h.db.accounts.at(bname).RP==1017);
            assert(h.db.towns.at(aname).losses==1 && h.db.towns.at(bname).holds==1);
        }else{
            assert(h.Battles.Num()==1 && h[20002].bHoldingDefence && !h[20002].Owner.IsValid());
            assert(h.Online(bname)); // signing in again cannot duplicate the defending seat
            h.Finish(id);
            assert(!h.Seats.Contains(20002) && !h.Online(bname) && !h[20001].RaidId);
            assert(h.db.accounts.at(aname).RP==1017 && h.db.accounts.at(bname).RP==983);
            assert(h.db.towns.at(aname).victories==1 && h.db.towns.at(bname).defeats==1);
        }
        h.Logout(leaving);h.Advance(20);
        assert(h.Seats.Num()==1 && h.Battles.Num()==0 && h.db.saves>0);
        h.Admit(leaving,attackerLeaves?aname:bname);
        assert(h.Seat(leaving) && h.Seat(leaving)->Run.rp==983 && h.Seats.Num()==2);
        assert(!h.Seat(leaving)->RaidId && leaving->Self.rp==983);
    }
    // Leaving in either seat order exercises the adapter's compacting map.
    // A stale attacker reference after releasing a held defender is unsafe.
    for(bool reversed : {true,false}){
        Host h(0,2);
        auto& a=h[reversed?20002:20001];auto& b=h[reversed?20001:20002];
        auto* attacker=a.Owner.Get();auto* defender=b.Owner.Get();
        const auto aname=a.Name,bname=b.Name;
        const int id=h.Begin(a,b);
        h.Order(a,id,1);
        h.Logout(defender);
        assert(h.Battles.Num()==1 && h.Seats.Num()==2 && h.Online(bname));
        h.Logout(attacker);
        assert(!h.Battles.Num() && !h.Seats.Num() && !attacker->SeatId && !defender->SeatId);
        assert(h.db.accounts.at(aname).RP==983 && h.db.accounts.at(bname).RP==1017);
        assert(h.db.towns.at(aname).losses==1 && h.db.towns.at(bname).holds==1);
        assert(!h.Online(aname) && !h.Online(bname) && h.db.saves>=2);
    }
    std::puts("PASS attacker, defender and double disconnects, held seat, single settlement, saved ratings and clean rejoin.");
}
void TestIdle(){
    Host h(0,2);
    auto& a=h[20001];auto& b=h[20002];
    GetDefault<UDreamSettings>()->InvasionSeconds=75;
    const int id=h.Begin(a,b);
    auto& pc=*a.Owner.Get();
    assert(pc.Raid.limit==750);
    const auto before=Snapshot(a),other=Snapshot(b);
    auto tap=[&](EKeys::Key key){pc.key=key;pc.PlayerTick(1.f/30.f);pc.key=EKeys::None;};
    tap(EKeys::Two);assert(pc.RaidRole==1);
    tap(EKeys::Three);assert(pc.RaidRole==2);
    tap(EKeys::One);assert(pc.RaidRole==0);
    tap(EKeys::L);tap(EKeys::Tab);
    assert(pc.bShowRaid && pc.Panel==5 && a.bInTown);
    tap(EKeys::Escape);assert(pc.bConfirmRetreat);
    pc.DeployRaid(1);assert(!h.Battles.FindChecked(id).State.sent);
    tap(EKeys::Escape);assert(!pc.bConfirmRetreat && pc.bShowRaid);
    // Thirty world ticks per second must produce ten raid ticks per second.
    for(int i=0;i<30*19;++i){
        FPlatformTime::now+=1./30.;
        h.TickRaids(1.f/30.f);
    }
    const auto& live=h.Battles.FindChecked(id).State;
    assert(live.tick==190 && !live.sent && Snapshot(a)==before && Snapshot(b)==other);
    h.Advance(DreamRaid::FirstDrop-190);
    assert(!h.Battles.Num() && !a.RaidId && !b.RaidId && pc.Raid.phase==DreamRaid::Retreat);
    assert(a.Town.losses==1 && b.Town.holds==1 && pc.RaidRP==-17);
    tap(EKeys::Escape);assert(!pc.bShowRaid && !pc.RaidId && pc.Panel==5);
    std::puts("PASS 30 Hz world clock, host duration setting, crew hotkeys, modal input and no-deployment deadline.");
}
void TestDelivery(){
    Host h(0,3);
    auto& a=h[20001];auto& b=h[20002];auto& c=h[20003];
    auto& sender=*a.Owner.Get();auto& defender=*b.Owner.Get();
    h.Scout(b,0);
    defender.ServerSelect(0);
    assert(!b.bInTown && b.bAdventure && defender.Panel==0);
    const int id=h.Begin(a,b);
    assert(sender.bShowRaid && !sender.bRaidDefender && sender.RaidId==id);
    assert(!defender.bShowRaid && defender.bRaidDefender && defender.RaidId==id && defender.Panel==0);
    assert(!c.Owner->RaidId && sender.RaidStakeRP==17 && defender.RaidStakeRP==17);
    defender.key=EKeys::V;defender.PlayerTick(1.f/30.f);defender.key=EKeys::None;
    assert(b.bInTown && defender.bShowRaid && defender.bCanResume);
    auto& raid=h.Battles.FindChecked(id).State;
    const auto initial=Snapshot(a),other=Snapshot(b);
    h.Order(b,id,1);h.Order(b,id,3);h.Order(c,id,1);h.Order(a,id+1,1);
    h.Order(a,id,1,-1);h.Order(a,id,1,0,-1);h.Order(a,id,1,0,20);
    h.Order(a,id,1,0,1,0);h.Order(a,id,1,0,1,4);h.Order(a,id,1,0,1,INT32_MAX);
    h.Order(a,id,2,-1);h.Order(a,id,2,25);h.Order(a,id,99);
    // Neither side may change the battle's layout mid-flight.
    h.Cmd(b,3,12,0,0,1,1);
    assert(Snapshot(a)==initial && Snapshot(b)==other && !raid.sent && raid.focus<0);
    h.Advance(2);
    sender.RaidRole=0;sender.RaidAmount=2;
    sender.DeployRaid(0);
    assert(raid.sent==2 && raid.units[0].role==0 && raid.units[1].role==0);
    sender.ServerRaidOrder(id,1,0,2,1);
    assert(raid.sent==2); // rate limited
    h.Advance(2);
    sender.FocusRaid(12);
    assert(raid.focus==12 && raid.rally>0);
    RaidWire::Packet old;
    assert(old.Encode(raid));
    TArray<uint8> delayed; delayed.Append(old.data,old.size);
    const float x=raid.units[0].x, y=raid.units[0].y;
    h.Advance(12);
    assert(raid.units[0].x!=x || raid.units[0].y!=y);
    const int latest=sender.Raid.tick;
    assert(latest>0 && latest==defender.Raid.tick && sender.Raid.sent==2 && defender.Raid.sent==2);
    sender.ClientRaidFrame(id,delayed);sender.ClientRaidFrame(id+1,delayed);
    delayed[1]^=4;
    sender.ClientRaidFrame(id,delayed);
    assert(sender.Raid.tick==latest && sender.RaidId==id && !c.Owner->RaidId);
    h.Order(a,id,3);h.Finish(id);
    assert(sender.Raid.phase==DreamRaid::Retreat && sender.RaidRP==-17 && defender.RaidRP==17);
    delayed[1]^=4;
    sender.ClientRaidFrame(id,delayed);
    assert(sender.Raid.phase==DreamRaid::Retreat && sender.bShowRaid && sender.RaidRP==-17);
    sender.CloseRaid();defender.CloseRaid();
    assert(!sender.bShowRaid && !defender.bShowRaid && !sender.RaidId && defender.RaidId==id);
    defender.WatchRaid();
    assert(defender.bShowRaid && defender.Raid.phase==DreamRaid::Retreat && defender.RaidRP==17);
    defender.CloseRaid();
    FPlatformTime::now+=1;defender.ResumeAdventure();
    assert(!b.bInTown && defender.Panel==0 && b.Run.rp==1017);
    std::puts("PASS defender watch and resume, order validation, gated waves, rally, late snapshots and retreat.");
}
"""
compile_and_run('town_host', src, optimise=True)
