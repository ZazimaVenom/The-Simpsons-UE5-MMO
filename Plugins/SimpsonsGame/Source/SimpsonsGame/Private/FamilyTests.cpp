#include "FamilySim.h"
#include "TownWire.h"
#include "RaidWire.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSimpsonsFamilyProgression, "TheSimpsonsUE5.Family.RoadTrip",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FSimpsonsFamilyProgression::RunTest(const FString&)
{
    DreamTown::Town Home{};
    DreamTown::Start(Home,17);
    Home.cash=5000;
    TestTrue(TEXT("No early permits"),DreamTown::Act(Home,1,0,10)==DreamTown::RouteLocked);
    for (int32 Route=0;Route<FamilySim::Routes;++Route)
    {
        FamilySim::State Run{};
        if (!TestTrue(TEXT("Start route"),FamilySim::Start(Run,Route,Route%FamilySim::Heroes))) return false;
        for (int32 Tick=0;Tick<FamilySim::Duration && FamilySim::Active(Run);++Tick)
            FamilySim::Step(Run,FamilySim::Bot(Run));
        if (!TestTrue(TEXT("Reach the goal"),Run.outcome==1)) return false;
        TestTrue(TEXT("New stars"),DreamTown::FamilyFinish(Home,Route,FamilySim::Stars(Run),Run.score,Run.tick)>0);
        TestTrue(TEXT("Replay cannot double-pay"),DreamTown::FamilyFinish(Home,Route,FamilySim::Stars(Run),Run.score,Run.tick)==0);
        if (Route<5 || Route==9)
        {
            const int32 Site=Route==9 ? 5 : Route;
            TestTrue(TEXT("Build the new landmark"),DreamTown::Act(Home,1,Site,10+Site)==DreamTown::Ok);
        }
    }
    TownWire::Packet Snapshot{};
    DreamTown::Town Copy{};
    TestTrue(TEXT("Replicate the town"),Snapshot.Encode(Home) && TownWire::Decode(Snapshot.data,Snapshot.size,Copy));
    TestTrue(TEXT("Keep town rewards"),DreamTown::Grade(Copy,15)==1 && DreamTown::FamilyTotal(Copy)==DreamTown::FamilyTotal(Home));
    return true;
}
#endif
