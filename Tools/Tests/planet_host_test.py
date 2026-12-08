"""Exercise the plugin's real planet commands, ownership and live captures.

Only the Unreal containers, controller transport, disk access and time source
are replaced. The production rules choose outcomes and grant rewards, with
no test call to force a capture result or inject a battle snapshot.
"""
from host_adapter import src, read, region
from test_driver import compile_and_run

src += 'namespace PlanetSlate {\n'
src += region(read('Private/PlanetUI.cpp'),'static bool Coordinate(', 'static FString Duration(')
src += '}\n'
src += r"""
namespace PlanetTest {
void Coordinates(){
    int n=0;
    assert(PlanetSlate::Coordinate(" -451 ",n) && n==-451);
    assert(PlanetSlate::Coordinate("+24",n) && n==24);
    assert(PlanetSlate::Coordinate("0",n) && !n);
    for(const char* value:{"", "   ", "2147483648","3.5","1x","-","+","--4","4 2","Infinity"}){
        n=44;
        assert(!PlanetSlate::Coordinate(value,n) && n==44);
    }
    std::puts("PASS production planet coordinate parser, signed input and rejected malformed jumps.");
}

struct Host:ADreamWorldMode {
    UDreamAccounts db;
    std::array<ADreamController,5> people{};
    Host(){
        FPlatformTime::now+=5000;
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        NextPlanetBot=FPlatformTime::now+100000;
        LastTownSecond=FPlatformTime::now;
        NextTownRaid=LastTownSecond+10000;
        Accounts=&db;
        Seats.Reserve(11000);
    }
    ADreamController& Join(int index,const FString& name){
        auto& pc=people.at(index);
        pc.host=this;
        if(!db.Find(name))db.Create(name,1,0);
        Admit(&pc,name);
        assert(pc.bReady && pc.bTownReady && pc.Panel==5 && Seat(&pc));
        assert(Seat(&pc)->PlanetSlot>0);
        return pc;
    }
    FPlanetLot& Lot(int slot){
        assert(PlanetLots.IsValidIndex(slot-1));
        return PlanetLots[slot-1];
    }
    void Advance(int ticks,bool economy=false){
        for(int i=0;i<ticks;++i){
            FPlatformTime::now+=.1;
            if(economy)TickTowns(FPlatformTime::now);
            TickRaids(.1f);
            TickMidway(.1f);
        }
    }
    void Finish(int id){
        for(int i=0;i<1300 && Battles.Contains(id);++i) Advance(1);
        assert(!Battles.Contains(id));
    }
    void SendCrew(ADreamController& pc,int gate){
        const int id=pc.RaidId;
        assert(id && pc.bShowRaid && pc.Raid.capture && DreamRaid::Active(pc.Raid));
        assert(!pc.Raid.sent && pc.Raid.total>0 && pc.RaidStakeRP==0);
        pc.RaidAmount=3;
        for(int r:{2,0,1}){
            pc.RaidRole=r;
            pc.DeployRaid(gate);
            Advance(3);
        }
        assert(pc.Raid.sent==6 && pc.Raid.tick>0 && pc.Raid.tick<20);
        Advance(3);
        assert(pc.bShowRaid && DreamRaid::Active(pc.Raid));
        Finish(id);
        assert(pc.Raid.capture && DreamRaid::Ended(pc.Raid));
        assert(pc.RaidRP==0 && pc.bRaidWon==(pc.Raid.phase==DreamRaid::Victory));
        assert(pc.bRaidWon==(DreamRaid::Percent(pc.Raid)>=DreamRaid::CapturePercent));
    }
};
"""
src += r"""
void JoinBots(Host& h,int n){
    for(int i=h.Bots+1;i<=n;++i){
        auto& s=h.Seats.Add(i);
        s.bBot=s.Run.bot=true;
        s.Name=FString::Printf("bot_%04d",i);
        s.Run.id=i;
        DreamTown::Start(s.Town,i);
        Dream::Enter(s.Run,i%9);
    }
    h.Bots=n;
    h.InitPlanet();
}
void Tap(ADreamController& pc,EKeys::Key key){
    FPlatformTime::now+=.5;
    pc.key=key;
    pc.PlayerTick(1.f/30.f);
    pc.key=EKeys::None;
}
void Action(ADreamController& pc,int op,int key=0){
    FPlatformTime::now+=.5;
    if(key)pc.SelectPlanet(key);
    pc.PlanetAction(op);
}
void Direct(ADreamController& pc,int op,int key,int version){
    FPlatformTime::now+=.5;
    pc.ServerPlanetAction(op,key,version);
}
void Update(ADreamController& pc,int q,int r){
    FPlatformTime::now+=.5;
    pc.MovePlanet(q,r);
    pc.RefreshPlanet();
}
void Compare(const ADreamController& pc,const Host& h){
    std::set<int> expected, received;
    DreamPlanet::Hex centre{pc.PlanetQ,pc.PlanetR};
    for(int i=1;i<=h.PlanetLots.Num();++i){
        if(DreamPlanet::Distance(DreamPlanet::Home(i),centre)<=DreamPlanet::Radius) expected.insert(i);
        if(DreamPlanet::Distance(DreamPlanet::Site(i),centre)<=DreamPlanet::Radius) expected.insert(-i);
    }
    for(const auto& n:pc.PlanetNodes){
        assert(received.insert(n.Key).second);
        const int id=std::abs(n.Key);
        assert(id>0 && id<=pc.PlanetCount);
        const auto& l=h.PlanetLots[id-1];
        if(n.Key>0){
            assert(n.Owner==id && n.Name==l.Name && n.Version==l.Seat && n.bBot==l.bBot);
            assert(n.bOnline==(l.Seat!=0));
        }else{
            assert(n.Owner==l.Owner && n.Version==l.Version);
            assert(n.bReach==h.CanReach(pc.PlanetHome,id));
            assert(n.Level==DreamPlanet::Tier(id));
            assert(n.Name==(n.Owner?h.PlanetLots[n.Owner-1].Name:FString()));
        }
    }
    assert(expected==received && pc.PlanetNodes.Num()<165);
}
void Expansion(){
    Host h;
    // Legacy accounts, a large configured bot population and a new signup.
    h.db.Create("bart",1,0);h.db.Create("marge",1,0);
    JoinBots(h,1000);
    assert(h.PlanetLots.Num()==1002 && h.PlanetNames.Num()==1002);
    auto& a=h.Join(0,"bart");
    auto& b=h.Join(1,"lisa");
    assert(h.PlanetLots.Num()==1003 && h.Seat(&a)->PlanetSlot==1 && h.Seat(&b)->PlanetSlot==1003);
    Tap(a,EKeys::P);
    assert(a.bShowPlanet && a.PlanetHome==1 && a.PlanetCount==1003 && a.PlanetSelection==1);
    assert(a.FindNode(2) && !a.FindNode(2)->bOnline && a.FindNode(2)->Name=="marge");
    assert(!b.bShowPlanet && b.PlanetNodes.IsEmpty());
    Compare(a,h);
    const int rev=a.PlanetRevision;
    h.TickPlanet(2);
    assert(a.PlanetRevision==rev); // no identical payload to a stationary viewer
    const auto old=a.PlanetNodes;
    int peak=a.PlanetNodes.Num();
    const int bound=DreamPlanet::Extent(a.PlanetCount);
    for(int r=-bound;r<=bound;r+=6)
        for(int q=-bound;q<=bound;q+=6){
            Update(a,q,r);
            Compare(a,h);
            peak=std::max(peak,a.PlanetNodes.Num());
        }
    const int before=a.PlanetRevision;
    a.ClientPlanetView(0,0,a.PlanetHome,a.PlanetCount,a.PlanetLimit,true,a.PlanetOwned,old);
    assert(a.PlanetRevision==before); // stale delayed response
    const int lastQ=a.PlanetQ,lastR=a.PlanetR;
    a.ServerPlanetView(INT_MIN,INT_MAX);
    assert(h.Seat(&a)->PlanetQ==lastQ && h.Seat(&a)->PlanetR==lastR);
    // Coalesced drag requests must settle at the last valid position.
    Update(a,1,1);
    a.MovePlanet(2,3); a.RefreshPlanet();
    a.MovePlanet(-2,4);a.RefreshPlanet();
    assert(h.Seat(&a)->bPlanetPending);
    FPlatformTime::now+=1;
    h.TickPlanet(1);
    assert(!h.Seat(&a)->bPlanetPending && a.PlanetQ==-2 && a.PlanetR==4);
    Compare(a,h);
    Action(a,4);
    assert(a.PlanetSelection==1003 && a.FindNode(1003) && a.FindNode(1003)->bOnline);
    Action(a,5);
    assert(a.PlanetSelection==3 && a.FindNode(3)->bBot);
    Tap(a,EKeys::Home);
    assert(a.PlanetSelection==a.PlanetHome && !a.PlanetQ && !a.PlanetR);
    const auto original=DreamPlanet::Home(a.PlanetHome);
    // Stable names and slots through late joins, larger bot count and repeat initialization.
    JoinBots(h,10000);
    h.InitPlanet();
    h.TickPlanet(1);
    assert(h.Seat(&a)->PlanetSlot==1 && h.Seat(&b)->PlanetSlot==1003);
    assert(h.PlanetLots.Num()==10003 && h.PlanetNames.Num()==10003 && a.PlanetCount==10003);
    assert(!DreamPlanet::Distance(original,DreamPlanet::Home(a.PlanetHome)));
    assert(h.Seats.FindChecked(10000).PlanetSlot==10003);
    Compare(a,h);
    Update(a,INT_MIN,INT_MAX);
    assert(a.PlanetQ==-DreamPlanet::Extent(10003) && a.PlanetR==DreamPlanet::Extent(10003));
    Compare(a,h);
    Tap(a,EKeys::L);
    assert(!a.bShowPlanet && !h.Seat(&a)->bPlanetOpen && a.Panel==1);
    Tap(a,EKeys::P);
    assert(a.bShowPlanet && a.Panel==5);
    Tap(a,EKeys::Escape);
    assert(!a.bShowPlanet && a.Panel==5);
    std::printf("PASS stable registry through expansion from 1,000 to 10,000 bots plus three accounts. Camera region peak %d markers on the 1,003-town sweep.\n",peak);
}
void TownCompetition(){
    Host h;
    auto& a=h.Join(0,"lisa");
    auto& b=h.Join(1,"milhouse");
    JoinBots(h,2);
    const int slot=h.Seat(&b)->PlanetSlot;
    Tap(a,EKeys::P);
    assert(a.FindNode(slot)->bOnline && !a.FindNode(slot)->bBot);
    const int old=b.SeatId;
    const int prize=DreamTown::MidwayFinish(h.Seat(&b)->Town,0,4500,3,17);
    assert(prize>0);
    h.PushTown(*h.Seat(&b));
    assert(b.Town.tickets==prize && b.Town.midCombo==17);
    Action(a,1,slot);
    assert(!a.bShowPlanet && !h.Seat(&a)->bPlanetOpen && a.RivalId==b.SeatId);
    assert(a.RivalName==b.UserName && a.RivalTown.cash==0 && a.RivalTown.bank==0);
    assert(!DreamTown::HasMidway(a.RivalTown) && !a.RivalTown.todayDay);
    assert(!a.RivalTown.todayPending && !a.RivalTown.todayProgress[2]);
    h.Logout(&b);
    auto& joined=h.Join(2,"milhouse");
    assert(joined.Town.tickets==prize && joined.Town.midCombo==17);
    assert(joined.SeatId!=old && h.Seat(&joined)->PlanetSlot==slot);
    Tap(a,EKeys::P);
    assert(a.FindNode(slot)->Version==joined.SeatId && a.bShowPlanet);
    Direct(a,2,slot,old);
    assert(!a.RaidId && !joined.RaidId && !h.Battles.Num());
    Action(a,2,slot);
    assert(a.RaidId && a.bShowPlanet && a.bShowRaid && !a.Raid.capture);
    assert(joined.bRaidDefender && joined.RaidId==a.RaidId);
    const int rpa=a.Self.rp,rpb=joined.Self.rp;
    h.Advance(15);
    a.RetreatRaid();
    assert(!h.Battles.Num() && a.RaidRP==-20 && joined.RaidRP==20);
    assert(a.Self.rp==rpa-20 && joined.Self.rp==rpb+20);
    a.CloseRaid();
    assert(!a.bShowRaid && a.bShowPlanet && !a.PlanetScoutKey);
    h.TickTowns(FPlatformTime::now+80);
    FPlatformTime::now+=80;
    Action(a,5);
    const int bot=a.PlanetSelection;
    assert(a.FindNode(bot)->bBot && a.FindNode(bot)->bOnline);
    Action(a,2,bot);
    assert(a.RaidId && a.bShowRaid && !a.Raid.capture);
    assert(h.Battles.FindChecked(a.RaidId).Defender==h.Lot(bot).Seat);
    a.RetreatRaid();a.CloseRaid(true);
    assert(!a.bShowRaid && !a.bShowPlanet && a.bOpenRivals);
    std::puts("PASS human and bot scouting, stale seat rejection, live town invasion, defence, balanced RP and planet return.");
}
"""
src += r"""
void Captures(){
    Host h;
    auto& a=h.Join(0,"bart");
    auto& b=h.Join(1,"lisa");
    auto& post=h.Lot(1);
    const int oldVersion=post.Version,oldSeat=a.SeatId;
    const int rpa=a.Self.rp,rpb=b.Self.rp;
    Direct(a,1,-1,oldVersion);
    assert(!h.Seat(&a)->PlanetScout);
    Tap(a,EKeys::P);Tap(b,EKeys::P);
    Direct(a,1,INT_MIN,oldVersion);Direct(a,1,INT_MAX,oldVersion);
    Direct(a,2,-1,oldVersion);
    assert(!h.Seat(&a)->PlanetScout && h.Battles.Num()==0 && !post.Owner);
    Action(a,6);
    assert(a.PlanetSelection==-1 && a.FindNode(-1)->bReach);
    Action(a,1,-1);Action(b,1,-1);
    assert(a.PlanetScoutKey==-1 && a.PlanetScoutVersion==oldVersion);
    DreamTown::Town expected{};
    DreamPlanet::Garrison(1,expected);
    for(int i=0;i<DreamTown::Plots;++i){
        assert(a.PlanetScout.kind[i]==expected.kind[i]);
        assert(a.PlanetScout.level[i]==expected.level[i]);
    }
    // The actual server must reject an invasion while disabled, even if the client has a report.
    auto* settings=GetDefault<UDreamSettings>();
    settings->bEnableTownRaids=false;
    Action(a,2,-1);
    h.TickPlanet(1);
    assert(h.Battles.Num()==0 && !a.bPlanetCaptures);
    settings->bEnableTownRaids=true;
    h.TickPlanet(1);
    assert(a.bPlanetCaptures);
    Action(a,2,-1);
    const int id=a.RaidId;
    assert(id && post.Battle==id && h.Battles.FindChecked(id).Site==1);
    assert(!h.Battles.FindChecked(id).Defender && h.Seats.Num()==2);
    h.FinishCapture(id);
    Action(b,2,-1);
    assert(post.Battle==id && !b.RaidId && h.Battles.Num()==1);
    h.SendCrew(a,2);
    assert(a.bRaidWon && a.RaidLoot>0 && a.Self.rp==rpa);
    assert(a.Town.todayProgress[2]==DreamTown::TodayGoal(a.Town,2) && a.Town.tickets==16);
    assert(!post.Battle && post.Owner==1 && post.Version==oldVersion+1 && post.Protection==180);
    assert(post.Owned.Num()==1 && post.Owned.Contains(1) && a.PlanetOwned.Contains(1));
    assert(a.PlanetIncome==DreamPlanet::Cash(1) && a.PlanetDonuts==DreamPlanet::Donuts(1));
    int cash=h.Seat(&a)->Town.cash;
    h.FinishCapture(id);
    assert(post.Owned.Num()==1 && h.Seat(&a)->Town.cash==cash);
    assert(h.Seat(&a)->Town.tickets==16 && h.db.towns.at(a.UserName).tickets==16);
    a.CloseRaid();
    assert(a.bShowPlanet && !a.PlanetScoutKey);
    Action(a,3);
    assert(a.PlanetSelection==-1);
    Direct(b,2,-1,oldVersion);
    assert(!b.RaidId && !b.PlanetScoutKey && b.FindNode(-1)->Owner==1);
    Action(b,1,-1);Action(b,2,-1);
    assert(!b.RaidId && !post.Battle);
    const int bank=h.Seat(&a)->Town.bank,box=h.Seat(&a)->Town.box;
    h.TickPlanet(59);
    assert(h.Seat(&a)->Town.bank==bank && h.Seat(&a)->Town.box==box && post.YieldSeconds==59);
    h.TickPlanet(1);
    assert(h.Seat(&a)->Town.bank==bank+DreamPlanet::Cash(1));
    assert(h.Seat(&a)->Town.box==box+DreamPlanet::Donuts(1));
    h.TickPlanet(120);
    assert(post.Protection==0 && post.YieldSeconds==0);
    assert(h.SavePlanet() && !h.bPlanetDirty);
    h.TickPlanet(11);
    assert(h.bPlanetDirty && post.YieldSeconds==11);
    h.Logout(&a);
    assert(!post.Seat && post.Owner==1);
    h.TickPlanet(60);
    assert(post.YieldSeconds==11 && !b.FindNode(1)->bOnline);
    auto& back=h.Join(2,"bart");
    Tap(back,EKeys::P);
    assert(back.SeatId!=oldSeat && back.PlanetHome==1 && back.PlanetOwned.Contains(1));
    assert(post.Seat==back.SeatId && post.YieldSeconds==11);
    Action(b,7);assert(b.PlanetSelection==-1);
    Action(b,1,-1);Action(b,2,-1);
    assert(b.RaidId && post.Battle==b.RaidId && !back.RaidId);
    Direct(back,9,-1,post.Version);
    assert(post.Owner==1 && post.Battle);
    h.SendCrew(b,2);
    assert(b.bRaidWon && b.Self.rp==rpb && back.Self.rp==rpa);
    assert(post.Owner==2 && post.Version==oldVersion+2 && post.YieldSeconds==0);
    assert(post.Owned.IsEmpty() && h.Lot(2).Owned.Contains(1));
    b.CloseRaid();h.TickPlanet(1);
    assert(!back.PlanetIncome && back.PlanetOwned.IsEmpty());
    Direct(back,9,-1,post.Version);
    assert(post.Owner==2);
    settings->PlanetClaimLimit=1;
    FPlatformTime::now+=100;
    h.TickTowns(FPlatformTime::now);
    Action(b,1,-2);Action(b,2,-2);
    assert(!b.RaidId && b.PlanetLimit==1 && post.Owner==2);
    Action(b,9,-1);
    assert(!post.Owner && post.Version==oldVersion+3 && !post.Protection && !post.YieldSeconds);
    assert(!b.PlanetIncome && b.PlanetOwned.IsEmpty() && h.Lot(2).Owned.IsEmpty());
    std::puts("PASS starter captures, contested lock, shield, income, offline pause, reconnection, ownership transfer, claim cap and release.");
}
void TerritoryBounds(){
    Host h;
    auto& a=h.Join(0,"marge");JoinBots(h,1000);
    Tap(a,EKeys::P);
    const int far=1001;
    assert(!h.CanReach(a.PlanetHome,far) && !a.FindNode(-far));
    Direct(a,1,-far,h.Lot(far).Version);
    assert(!h.Seat(&a)->PlanetScout);
    auto p=DreamPlanet::Site(far);
    Update(a,p.q,p.r);
    Action(a,1,-far);assert(a.PlanetScoutKey==-far && !a.FindNode(-far)->bReach);
    Action(a,2,-far);assert(!a.RaidId && !h.Lot(far).Battle);
    Tap(a,EKeys::Home);
    Action(a,1,-1);Action(a,2,-1);
    assert(a.RaidId && h.Lot(1).Battle==a.RaidId);
    h.Logout(&a);
    assert(!h.Battles.Num() && !h.Lot(1).Battle && !h.Lot(1).Owner && !h.Lot(1).Seat);
    auto& back=h.Join(1,"marge");
    assert(h.Seat(&back)->PlanetSlot==1 && h.Lot(1).Owned.IsEmpty());
    std::puts("PASS distant scouting, range enforcement, abandoned capture settlement and reconnect.");
}
void RetakeHumanPost(){
    Host h;
    auto& a=h.Join(0,"bart");
    JoinBots(h,2);
    auto& bot=h.Seats.FindChecked(1);
    auto& post=h.Lot(1);
    Tap(a,EKeys::P);Action(a,1,-1);Action(a,2,-1);
    h.SendCrew(a,2);a.CloseRaid();
    assert(a.bRaidWon && post.Owner==a.PlanetHome);
    auto* cfg=GetDefault<UDreamSettings>();
    cfg->bBotsMayInvadePlayers=true;
    FPlatformTime::now+=180;
    h.TickPlanet(180);
    assert(post.Protection==0 && !h.StartCapture(bot,1,post.Version)); // login grace
    FPlatformTime::now+=cfg->BotGraceSeconds;
    cfg->bBotsMayInvadePlayers=false;
    assert(!h.StartCapture(bot,1,post.Version));
    cfg->bBotsMayInvadePlayers=true;
    assert(h.StartCapture(bot,1,post.Version));
    assert(bot.RaidId && bot.RaidId==post.Battle && !a.RaidId && !a.bShowRaid);
    const int cash=h.Seat(&a)->Town.cash, prevRP=a.Self.rp, botRP=bot.Run.rp;
    h.Finish(bot.RaidId);
    assert(!post.Battle && post.Owner==bot.PlanetSlot && h.Lot(bot.PlanetSlot).Owned.Contains(1));
    assert(bot.Town.todayProgress[2]==DreamTown::TodayGoal(bot.Town,2) && bot.Town.tickets==16);
    assert(post.Owned.IsEmpty() && post.Protection==cfg->PlanetProtectionSeconds);
    h.TickPlanet(1);
    assert(!a.PlanetIncome && a.PlanetOwned.IsEmpty() && a.FindNode(-1)->bBot);
    assert(h.Seat(&a)->Town.cash==cash && a.Self.rp==prevRP && bot.Run.rp==botRP);
    std::puts("PASS bots respect human grace and host settings, then win a live garrison battle without locking the owner's town.");
}
void NewCrewCapture(){
    Host h;
    auto& pc=h.Join(0,"sparky");
    auto& seat=*h.Seat(&pc);
    auto& town=seat.Town;
    // All seven new specialists on one outing, each with exactly one
    // trained resident. Finish through real deployment and host settlement.
    town.cash=5000;town.donuts=80;
    int plot=0;
    for(int kind:{4,6,7,8,5}) assert(DreamTown::Act(town,1,plot++,kind)==0);
    for(int r=DreamTown::LegacyRoles;r<DreamTown::Roles;++r)
        assert(DreamTown::Act(town,5,0,r)==0);
    DreamTown::Tick(town,25);
    h.PushTown(seat);
    assert(DreamTown::CrewDiversity(pc.Town)==10);
    const int prior=pc.Self.rp;
    Tap(pc,EKeys::P);Action(pc,1,-1);Action(pc,2,-1);
    assert(pc.bShowRaid && pc.Raid.capture && pc.RaidId);
    int id=pc.RaidId;
    for(int r:{5,8,3,4,6,7,9}){
        pc.RaidRole=r;pc.RaidAmount=3;pc.DeployRaid(2);
        h.Advance(2);
        assert(pc.Raid.deployed[r]==1 && pc.Raid.ready[r]==0);
    }
    assert(pc.Raid.sent==7);
    h.Finish(id);
    assert(pc.Raid.capture && DreamRaid::Ended(pc.Raid) && pc.bRaidWon);
    assert(DreamRaid::Percent(pc.Raid)>=90 && h.Lot(1).Owner==seat.PlanetSlot);
    assert(seat.Run.rp==prior && pc.Self.rp==prior && pc.RaidRP==0);
    for(int i=0;i<pc.Raid.sent;++i){
        const auto& resident=pc.Raid.units[i];
        assert(town.crew[resident.role]==(resident.hp>0 ? 1 : 0));
    }
    std::puts("PASS all seven new specialists deploy together, claim a planet outpost and return survivors without changing RP.");
}
void BotTerritories(){
    Host h;JoinBots(h,1000);
    h.NextPlanetBot=FPlatformTime::now;
    std::set<int> starts,sites;
    int peak=0,waves=0;
    for(int t=0;t<1800;++t){
        h.Advance(1,true);
        peak=std::max(peak,h.Battles.Num());
        std::set<int> locks,busy;
        for(const auto& pair:h.Battles){
            const auto& m=pair.Value;
            const auto& bot=h.Seats.FindChecked(m.Attacker);
            assert(!bot.MidwayId);
            assert(bot.bBot && bot.RaidId==m.Id && m.Site>0 && m.State.capture && bot.bAttacking);
            assert(locks.insert(m.Site).second && busy.insert(m.Attacker).second);
            assert(h.Lot(m.Site).Battle==m.Id && m.PreviousOwner==h.Lot(m.Site).Owner);
            if(starts.insert(m.Id).second){
                assert(h.CanReach(bot.PlanetSlot,m.Site));
                sites.insert(m.Site);
            }
            if(m.State.sent>0)++waves;
        }
    }
    h.NextPlanetBot=FPlatformTime::now+500;
    h.Advance(1250,true);
    assert(peak>1 && waves>0 && !h.Battles.Num() && h.Seats.Num()==1000 && sites.size()>20);
    int owners=0,claims=0,owned=0,rounds=0;
    for(int i=1;i<=1000;++i){
        auto& bot=h.Seats.FindChecked(i);
        assert(!bot.RaidId && bot.Run.rp==1000);
        for(int plays:bot.Town.midPlays)rounds+=plays;
        const auto& lot=h.Lot(i);
        assert(!lot.Battle && lot.Owned.Num()<=GetDefault<UDreamSettings>()->PlanetClaimLimit);
        if(lot.Owner){
            ++claims;
            assert(h.Lot(lot.Owner).Owned.Contains(i));
        }
        if(lot.Owned.Num())++owners;
        for(int site:lot.Owned){ ++owned; assert(h.Lot(site).Owner==i); }
    }
    assert(owned==claims && owners>1 && rounds>0);
    std::printf("PASS %d full midway games while planet captures were running.\n",rounds);
    std::printf("PASS 1,000 bots, %d real capture attempts, %d simultaneous, %d owned sites held by %d bots. No RP from outposts.\n",
        int(starts.size()),peak,claims,owners);
}
}
int main(){
    using namespace PlanetTest;
    Coordinates();Expansion();TownCompetition();Captures();TerritoryBounds();RetakeHumanPost();BotTerritories();NewCrewCapture();
}
"""
compile_and_run('planet_host',src)
