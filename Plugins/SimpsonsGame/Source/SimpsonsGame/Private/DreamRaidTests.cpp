#include "DreamRaid.h"
#include "RaidWire.h"
#include "TownFootprints.h"
#include <initializer_list>

#if WITH_DEV_AUTOMATION_TESTS
#include "CoreMinimal.h"
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamLiveInvasionTest, "TheSimpsonsUE5.Towns.LiveInvasion",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamLiveInvasionTest::RunTest(const FString& Parameters)
{
    DreamTown::Town A{},B{};
    DreamTown::Start(A,1); DreamTown::Start(B,2);
    DreamRaid::State Battle{},View{};
    if (!TestTrue(TEXT("Enter a live encounter"),DreamRaid::Begin(Battle,A,B)==0)) return false;
    TestTrue(TEXT("No settlement before play"),DreamRaid::Settle(Battle,A,B).error==DreamRaid::InProgress && !A.raids);
    TestTrue(TEXT("Reject an invalid entry"),DreamRaid::Deploy(Battle,0,DreamRaid::Gates,1)!=0 && !Battle.sent);
    TestTrue(TEXT("First wave"),DreamRaid::Deploy(Battle,0,2,2)==0 && Battle.sent==2);
    TestTrue(TEXT("Rally to the house"),DreamRaid::Rally(Battle,Battle.hq)==0);
    const float X=Battle.units[0].x,Y=Battle.units[0].y;
    for (int32 I=0;I<DreamRaid::Hz;++I) DreamRaid::Step(Battle);
    TestTrue(TEXT("Still playing after one second"),DreamRaid::Active(Battle) && !A.raids);
    TestTrue(TEXT("Crew has moved"),Battle.units[0].x!=X || Battle.units[0].y!=Y);
    for (int32 I=0;I<Battle.limit && DreamRaid::Active(Battle);++I)
    {
        DreamRaid::Bot(Battle);
        DreamRaid::Step(Battle);
        if (I%2==0 || DreamRaid::Ended(Battle))
        {
            RaidWire::Packet Packet;
            if (!Packet.Encode(Battle) || !RaidWire::Decode(Packet.data,Packet.size,View) ||
                View.tick!=Battle.tick || View.phase!=Battle.phase || View.broken!=Battle.broken)
            { AddError(TEXT("The live board diverged from the host.")); return false; }
        }
    }
    if (!TestTrue(TEXT("Battle completed"),DreamRaid::Ended(Battle))) return false;
    TestTrue(TEXT("One settlement"),DreamRaid::Settle(Battle,A,B).error==0 && A.raids==1 && B.shield>0);
    TestTrue(TEXT("Duplicate settlement rejected"),DreamRaid::Settle(Battle,A,B).error==DreamRaid::AlreadySettled && A.raids==1);
    TestTrue(TEXT("Towns remain saveable"),DreamTown::Valid(A) && DreamTown::Valid(B));
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FDreamTownPlotAlignmentTest, "TheSimpsonsUE5.Towns.PlotAlignment",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter)

bool FDreamTownPlotAlignmentTest::RunTest(const FString& Parameters)
{
    for (int32 Kind=1;Kind<=DreamTown::Kinds;++Kind)
    {
        const auto& Crop=TownFootprints::Buildings[Kind-1];
        for (float Scale:{.88f,1.f,1.96f})
        {
            const auto P=TownFootprints::Place(Kind,75.f*Scale,40.f*Scale);
            const float GroundX=Crop.GroundX*P.W/Crop.Width;
            const float GroundY=Crop.GroundY*P.H/Crop.Height;
            TestTrue(TEXT("Foundation centred on the lot"),
                FMath::Abs(P.X+GroundX)<.001f && FMath::Abs(P.Y+GroundY+P.Shear*GroundX)<.001f);
            TestTrue(TEXT("Ground remains selectable"),TownFootprints::Contains(Kind,75.f*Scale,40.f*Scale,0.f,0.f));
            TestFalse(TEXT("Neighbour remains independent"),TownFootprints::Contains(Kind,75.f*Scale,40.f*Scale,75.f*Scale,40.f*Scale));
        }
    }
    return true;
}
#endif
