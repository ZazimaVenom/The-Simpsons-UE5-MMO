"""Exercise the shipped Springfield shop through controller RPCs and rejoin.
Only the initial saved balances, clock, transport and UE types are simulated.
"""
from host_adapter import src
from test_driver import compile_and_run

src += r"""
namespace ShopTests {
using namespace DreamTown;
using Record=std::vector<int>;
Record Save(Town t){
    Record result;
    Fields(t,[&](int& v){result.push_back(v);});
    assert(result.size()==FieldCount);
    return result;
}
struct Host : ADreamWorldMode {
    UDreamAccounts db;
    ADreamController people[4]{};
    Host(){
        *GetDefault<UDreamSettings>()=UDreamSettings{};
        FPlatformTime::now+=500;
        Accounts=&db;
        Seats.Reserve(64);
        LastTownSecond=FPlatformTime::now;
        NextTownRaid=NextPlanetBot=NextMidwayBot=NextNightBot=LastTownSecond+100000;
    }
    ADreamController& Join(int index,const FString& name,bool funded=true){
        auto& pc=people[index];
        pc.host=this;
        if(!db.Find(name)){
            db.Create(name,1,0);
            if(funded){
                db.towns.at(name).donuts=100;
                db.towns.at(name).tickets=500;
            }
        }
        Admit(&pc,name);
        assert(pc.bReady && pc.Panel==5 && pc.bTownReady && Seat(&pc));
        return pc;
    }
    void Check(ADreamController& pc){
        const auto& town=Seat(&pc)->Town;
        assert(Valid(town) && Save(pc.Town)==Save(town) && Save(db.towns.at(pc.UserName))==Save(town));
    }
    void RejectOrder(ADreamController& pc,int item,int spot=-1){
        const auto before=Save(Seat(&pc)->Town),saved=Save(db.towns.at(pc.UserName));
        FPlatformTime::now+=.25;
        pc.ServerShop(item,spot,pc.Town.shopOwned,pc.Town.shopDisplay);
        assert(before==Save(Seat(&pc)->Town) && saved==Save(db.towns.at(pc.UserName)));
    }
};
void Press(ADreamController& pc,EKeys::Key key){
    FPlatformTime::now+=.25;
    pc.key=key;
    pc.PlayerTick(1.f/30.f);
    pc.key=EKeys::None;
}
void Order(ADreamController& pc,int item,int spot=-1){
    FPlatformTime::now+=.25;
    pc.ServerShop(item,spot,pc.Town.shopOwned,pc.Town.shopDisplay);
}
void ShopAndDisplay(){
    Host host;
    auto& a=host.Join(0,"lisa");
    auto& b=host.Join(1,"bart",false);
    Press(a,EKeys::B);
    assert(a.bShowShop && !a.bShowQuests && !a.bShowToday);
    // Server-side funds, limits and controller ownership must remain authoritative.
    ADreamController fake{};fake.host=&host;fake.SeatId=a.SeatId;
    fake.ServerShop(1,-1,0,0);
    assert(!host.Seat(&a)->Town.shopOwned);
    b.Town.tickets=MaxTickets;
    b.Town.donuts=MaxDonuts;
    host.RejectOrder(b,ShopItems);
    host.RejectOrder(b,4);
    assert(!b.Town.tickets && b.Town.donuts==12 && !b.Town.shopOwned);
    for(int item:{INT_MIN,-1,0,ShopItems+1,INT_MAX})host.RejectOrder(a,item);
    for(int pos:{INT_MIN,-2,ShopSpots,INT_MAX})host.RejectOrder(a,5,pos);
    host.RejectOrder(a,5,1);
    host.RejectOrder(a,1,0);
    const Town start=a.Town;
    int donuts=start.donuts,tickets=start.tickets;
    for(int item=1;item<=ShopItems;++item){
        const int oldOwned=a.Town.shopOwned,oldDisplay=a.Town.shopDisplay;
        Order(a,item);
        if(item<=ShopServices)donuts-=Product(item).price;
        else tickets-=Product(item).price;
        host.Check(a);
        assert(Owned(a.Town,item) && a.Town.donuts==donuts && a.Town.tickets==tickets);
        const auto after=Save(a.Town);
        // Duplicate purchase, rapid second action and stale ownership snapshot.
        const int another=item==ShopItems ? 1 : item+1;
        a.ServerShop(another,-1,a.Town.shopOwned,a.Town.shopDisplay);
        assert(Save(a.Town)==after);
        FPlatformTime::now+=.25;
        a.ServerShop(another,-1,oldOwned,oldDisplay);
        assert(Save(a.Town)==after);
        host.RejectOrder(a,item);
        assert(Save(a.Town)==after);
    }
    assert(TrainTime(a.Town,0)==TrainTime(start,0)-2);
    assert(Income(a.Town)==Income(start)+12 && Treats(a.Town)==Treats(start)+1);
    assert(Capacity(a.Town)==Capacity(start)+2);
    assert(Decor(a.Town,0)==1 && Decor(a.Town,1)==2 && Decor(a.Town,2)==3);
    const int previous=a.Town.shopDisplay;
    Order(a,5,2);
    assert(Decor(a.Town,0)==3 && Decor(a.Town,2)==1);
    FPlatformTime::now+=.25;
    a.ServerShop(0,2,a.Town.shopOwned,previous);
    assert(Decor(a.Town,2)==1);
    Order(a,0,2);
    assert(!Decor(a.Town,2) && Owned(a.Town,5));
    Order(a,12,2);
    Order(a,11,0);
    assert(Decor(a.Town,0)==7 && Decor(a.Town,1)==2 && Decor(a.Town,2)==8);
    host.Check(a);
    assert(a.Town.tickets==tickets && a.Town.donuts==donuts);
    Press(a,EKeys::Escape);
    assert(!a.bShowShop);
    b.VisitTown(a.SeatId);
    assert(b.RivalId==a.SeatId && b.RivalTown.shopDisplay==a.Town.shopDisplay);
    assert(!b.RivalTown.donuts && !b.RivalTown.tickets && !b.RivalTown.cash);
    assert(Capacity(b.RivalTown)==Capacity(a.Town));
    b.GoHome();
    const auto collection=Save(a.Town);
    host.Logout(&a);
    auto& back=host.Join(2,"lisa");
    assert(Save(back.Town)==collection);
    host.Check(back);
    FPlatformTime::now+=.25;
    back.TownAct(5,0,0);
    assert(back.Town.training[0]==TrainTime(start,0)-2);
    FPlatformTime::now+=Payday;
    host.TickTowns(FPlatformTime::now);
    assert(back.Town.bank==Income(start)+12 && back.Town.box==Treats(start)+1);
    std::puts("PASS all 12 shop purchases, actual training and payout effects, three lawn spots, swaps, storage, scouting and relog.");
    std::puts("PASS spoofed controller and balances, invalid items and spots, duplicate orders, stale display and rapid double-click rejection.");
}
void Locks(){
    Host host;
    auto& a=host.Join(0,"homer");
    auto& b=host.Join(1,"marge");
    a.VisitTown(b.SeatId);
    assert(a.RivalId==b.SeatId);
    host.RejectOrder(a,1);
    a.GoHome();
    FPlatformTime::now+=.5;
    a.OpenFamily();
    assert(a.bShowFamily && host.Seat(&a)->bFamilyOpen);
    host.RejectOrder(a,1);
    a.CloseFamily();
    FPlatformTime::now+=.5;
    a.OpenMidway();
    assert(a.bShowMidway && host.Seat(&a)->bMidwayOpen);
    host.RejectOrder(a,1);
    a.CloseMidway();
    FPlatformTime::now+=.5;
    a.OpenPlanet();
    assert(a.bShowPlanet && host.Seat(&a)->bPlanetOpen);
    host.RejectOrder(a,1);
    a.ClosePlanet();
    FPlatformTime::now+=.5;
    a.ServerSelect(0);
    assert(a.Panel==0);
    host.RejectOrder(a,1);
    a.ServerTownView(0);
    FPlatformTime::now+=.5;
    a.VisitTown(b.SeatId);
    FPlatformTime::now+=.25;
    a.TownAct(7,HQ(b.Town),0);
    const int id=host.Seat(&a)->RaidId;
    assert(id>0 && host.Seat(&b)->RaidId==id && host.Battles.Contains(id));
    host.RejectOrder(a,1);
    host.RejectOrder(b,1);
    a.ServerRaidOrder(id,3,0,0,0);
    host.TickRaids(.1f);
    assert(!host.Seat(&a)->RaidId && !host.Seat(&b)->RaidId);
    Order(b,1);
    assert(Owned(b.Town,1) && !Owned(a.Town,1));
    host.Check(b);
    std::puts("PASS shop blocked while visiting, on a trip, at the park, on the planet, in a dream and on both sides of a live raid.");
}
}
int main(){ShopTests::ShopAndDisplay();ShopTests::Locks();}
"""
compile_and_run("shop_host",src)
