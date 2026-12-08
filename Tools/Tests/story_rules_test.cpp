#include "TownWire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <climits>
#include <initializer_list>
using namespace DreamTown;

static void CheckCatalogue()
{
    int cash=0,tickets=0;
    for(int i=1;i<=QuestCount;++i)
    {
        const auto& q=Quest(i);
        assert(*QuestArc(i) && *QuestChapter(i) && *q.speaker && *q.action && *q.story);
        assert(std::strlen(q.action)<=23 && std::strlen(q.story)<=145 && std::strlen(q.objective)<=65 && std::strlen(q.guide)<=130);
        assert(q.goal>0 && q.goal<=StoryMask && q.destination>=1 && q.destination<=7);
        for(int j=1;j<i;++j) assert(std::strcmp(Quest(j).title,q.title)!=0);
        cash+=q.cash; tickets+=q.tickets;
    }
    assert(cash==3030 && tickets==235);
    for(int i=1;i<=ShopItems;++i)
    {
        assert(*Product(i).name && *Product(i).description && Product(i).price>0);
        for(int j=1;j<i;++j) assert(std::strcmp(Product(j).name,Product(i).name)!=0);
    }
}
static void Payouts()
{
    Town t{};Start(t,1);
    Tick(t,30); assert(Act(t,6,0,0)==Ok && !t.questStep);
    assert(BeginStory(t) && !BeginStory(t));
    t.cash=MaxCash-1;t.donuts=MaxDonuts-1;t.tickets=MaxTickets;
    Tick(t,30); assert(Act(t,6,0,0)==Ok && t.questStep==2 && Valid(t));
    assert(t.questCash==Quest(1).cash && t.questTickets==Quest(1).tickets);
    assert(Act(t,1,0,4)==Ok && t.questStep==3 && t.questCash==35 && Valid(t));
    const int held=TodayBalance(t);
    assert(Shop(t,5,-1,0,0)==ShopResult::Bought && TodayBalance(t)==held-15 && Valid(t));
    t.donuts=MaxDonuts-1;
    Tick(t,30); assert(Act(t,6,0,0)==Ok && t.questStep==4 && Valid(t));
    assert(Act(t,5,0,0)==Ok && t.questStep==5);
    assert(Act(t,5,0,0)==Busy && t.questStep==5);
    assert(FamilyFinish(t,0,1,250,1200)==10 && t.questStep==6 && Valid(t));
    assert(Act(t,1,1,10)==Ok && t.questStep==7);
    StoryPoints(t,49);assert(QuestDoneUnits(t)==49);
    StoryPoints(t,INT_MAX);assert(t.questStep==8 && QuestDoneUnits(t)==0 && Valid(t));
    assert(Act(t,1,2,6)==Ok && t.questStep==9);
    assert(Act(t,5,0,1)==Ok && t.questStep==10);
    assert(FamilyFinish(t,1,1,200,1500)==10 && t.questStep==11);
    StoryPark(t,2,500,3); StoryPark(t,0,0,0); assert(t.questStep==11);
    for(int g=0;g<3;++g){StoryPark(t,g,0,1);assert(t.questStep==12+g);}
    assert(MidwayUpgrade(t,0)==Ok && t.questStep==15);
    StoryPark(t,0,275,2); StoryPark(t,1,224,2);
    assert(t.questStep==15 && QuestDoneUnits(t)==499);
    StoryPark(t,2,1,1); assert(t.questStep==16);
    assert(Act(t,2,HQ(t),0)==Ok && t.questStep==17);
    assert(Act(t,1,3,11)==Ok && t.questStep==18);
    assert(Act(t,1,4,7)==Ok && t.questStep==19);
    assert(FamilyFinish(t,2,1,200,1500)==10 && t.questStep==20);
    assert(Act(t,1,5,12)==Ok && t.questStep==21);
    StoryPoints(t,100);assert(t.questStep==22);
    assert(FamilyFinish(t,3,1,200,1500)==10 && t.questStep==23);
    assert(Act(t,1,19,13)==Ok && t.questStep==24);
    assert(FamilyFinish(t,4,1,200,1500)==10 && t.questStep==25);
    Tick(t,30); assert(Act(t,6,0,0)==Ok && t.questStep==26 && Valid(t));
    const int final=TodayBalance(t);
    StoryPoints(t,1000); StoryPark(t,2,1000,25); StoryMilestones(t);
    assert(t.questStep==26 && final==TodayBalance(t) && !BeginStory(t));
    // A full town can take a delivery objective without selling anything.
    Start(t,7);assert(BeginStory(t));
    for(int i=0;i<Plots;++i) if(!t.kind[i]) {t.kind[i]=2;t.level[i]=1;}
    for(int n=0;n<2;++n){Tick(t,30);assert(Act(t,6,0,0)==Ok);}
    assert(t.questStep==3 && Count(t,4)==0 && Valid(t));
    // Completing a detour while trips are closed can't force a locked
    // permit or a locked course when the host subsequently reopens trips.
    Start(t,3);t.questStep=5;StoryModes(t,true,false);
    StoryPoints(t,100);assert(t.questStep==6);
    StoryModes(t,true,true);
    assert(QuestFor(t).destination==1);
    Tick(t,30);assert(Act(t,6,0,0)==Ok && t.questStep==7);
    t.questStep=10;assert(QuestFor(t).destination==4);
    StoryPoints(t,100);assert(t.questStep==11);

}
static void Shopping()
{
    Town t{};Start(t,12);
    const int capacity=Capacity(t),money=Income(t),treats=Treats(t),seconds=TrainTime(t,0);
    assert(Shop(t,5,-1,0,0)==ShopResult::Funds && Shop(t,5,0,0,0)==ShopResult::Locked);
    for(int bad:{INT_MIN,-5,-1,0,13,INT_MAX}) assert(Shop(t,bad,-1,0,0)==ShopResult::Invalid);
    for(int spot:{INT_MIN,-2,3,INT_MAX}) assert(Shop(t,1,spot,0,0)==ShopResult::Invalid);
    t.tickets=500;t.donuts=100;
    for(int id=1;id<=12;++id)
    {
        const int d=t.donuts,k=t.tickets,prev=t.shopOwned,layout=t.shopDisplay;
        assert(Shop(t,id,-1,prev,layout)==ShopResult::Bought && Owned(t,id));
        assert(Shop(t,id,-1,prev,layout)==ShopResult::Stale);
        assert(Shop(t,id,-1,t.shopOwned,t.shopDisplay)==ShopResult::Already);
        assert(t.donuts==d-(id<=4?Product(id).price:0) && t.tickets==k-(id>4?Product(id).price:0));
        assert(Valid(t));
    }
    assert(TrainTime(t,0)==seconds-2 && Capacity(t)==capacity+2 && Income(t)==money+12 && Treats(t)==treats+1);
    assert(Decor(t,0)==1 && Decor(t,1)==2 && Decor(t,2)==3);
    assert(Shop(t,5,1,t.shopOwned,t.shopDisplay)==ShopResult::Placed && Decor(t,0)==2 && Decor(t,1)==1);
    assert(Shop(t,12,2,t.shopOwned,t.shopDisplay)==ShopResult::Placed && Decor(t,2)==8);
    assert(Shop(t,0,2,t.shopOwned,t.shopDisplay)==ShopResult::Stored && Decor(t,2)==0 && Owned(t,12));
    const int funds=t.tickets;
    for(int i=0;i<50000;++i)
    {
        const unsigned mix=Mix(static_cast<unsigned>(i));
        const int item=static_cast<int>(mix%14)-1, slot=static_cast<int>((mix>>12)%6)-2;
        (void)Shop(t,item,slot,t.shopOwned,t.shopDisplay);
        assert(Valid(t) && t.tickets==funds && t.shopOwned==4095);
    }
    Start(t,3);BeginStory(t);t.donuts=100;t.tickets=500;
    for(int i=0;i<12;++i)ShopBot(t,i);
    assert(t.shopOwned==4095 && Valid(t) && Decor(t,0)>0 && Decor(t,1)>0 && Decor(t,2)>0);
}
int main()
{
    CheckCatalogue();Payouts();Shopping();
    std::puts("PASS 25 missions, $3030 and 235 tickets, capped wallets, previous wins, full lots, all 12 shop items, 50000 layout commands and bot purchases.");
}
