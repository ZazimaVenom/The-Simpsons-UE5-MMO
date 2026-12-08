#include "TownWire.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSpringfieldStoryRewards,"TheSimpsonsUE5.Quests.Rewards",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSpringfieldStoryRewards::RunTest(const FString&)
{
    DreamTown::Town Home{};
    DreamTown::Start(Home,17);
    TestTrue(TEXT("Begin the story once"),DreamTown::BeginStory(Home) && !DreamTown::BeginStory(Home));
    const int32 CashBefore=Home.cash;
    const int32 IncomeBefore=DreamTown::Income(Home);
    DreamTown::Tick(Home,DreamTown::Payday);
    TestTrue(TEXT("Collect the first clue"),DreamTown::Act(Home,6,0,0)==DreamTown::Ok && Home.questStep==2);
    TestTrue(TEXT("Fund the town"),Home.cash==CashBefore+IncomeBefore+DreamTown::Quest(1).cash);
    TestTrue(TEXT("No extra award for an empty till"),DreamTown::Act(Home,6,0,0)==DreamTown::NoIncome && Home.questStep==2);
    TestTrue(TEXT("Build the bakery"),DreamTown::Act(Home,1,0,4)==DreamTown::Ok && Home.questStep==3);
    TestTrue(TEXT("Purchase the bus service"),DreamTown::Shop(Home,1,-1,0,0)==DreamTown::ShopResult::Bought);
    TestTrue(TEXT("Do not charge twice"),DreamTown::Shop(Home,1,-1,0,0)==DreamTown::ShopResult::Stale);
    Home.tickets=DreamTown::Product(5).price;
    TestTrue(TEXT("Place a newly owned fountain"),DreamTown::Shop(Home,5,-1,Home.shopOwned,0)==DreamTown::ShopResult::Bought &&
        DreamTown::Decor(Home,0)==1);
    TownWire::Packet Packet{};
    DreamTown::Town View{};
    TestTrue(TEXT("Replicate the collection"),Packet.Encode(Home) && TownWire::Decode(Packet.data,Packet.size,View) &&
        View.questStep==3 && DreamTown::Owned(View,1) && DreamTown::Decor(View,0)==1);
    return true;
}
#endif
