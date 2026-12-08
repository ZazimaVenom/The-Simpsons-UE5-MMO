#include "DreamHost.h"
#include "DreamSettings.h"
#include "DreamWire.h"

void ADreamWorldMode::SendFrames()
{
    const int32 Limit=FMath::Clamp(GetDefault<UDreamSettings>()->VisibleRivals,1,DreamWire::MaxGhosts);
    TArray<const FDreamSeat*> Zones[Dream::LevelCount];
    for (const auto& Item:Seats) if (!Item.Value.bInTown && !Item.Value.MidwayId && !Item.Value.FamilyId) Zones[Item.Value.Run.level].Add(&Item.Value);
    for (const auto& Item:Seats)
    {
        const FDreamSeat& User=Item.Value;
        ADreamController* PC=User.Owner.Get();
        if (!PC || User.bInTown) continue;
        const auto& Self=User.Run;
        // A locked room and a classic scrolling camera can see different peers.
        // Include both windows without increasing the configured ghost limit.
        const float ClassicCam=Dream::CameraX(Self);
        const float RoomCam=Dream::SceneryCameraX(Self);
        const bool bHD=GetDefault<UDreamSettings>()->bRemasteredBackgrounds;
        DreamWire::Ghost Ghosts[DreamWire::MaxGhosts];
        float Distances[DreamWire::MaxGhosts]{};
        int32 N=0;
        for (const FDreamSeat* Other:Zones[Self.level])
        {
            const auto& R=Other->Run;
            if (R.id==Self.id) continue;
            const bool bRival=R.id==User.Rival;
            const bool bInClassic=R.x>=ClassicCam-20 && R.x<=ClassicCam+276;
            const bool bInRoom=R.x>=RoomCam-20 && R.x<=RoomCam+276;
            if (!bRival && ((!bInRoom && !bInClassic) || User.Rival || Other->Rival)) continue;
            const float Outside=(bHD ? bInRoom : bInClassic) ? 0.f : 1000.f;
            const float Distance=bRival ? -1000.f : Outside+FMath::Abs(R.x-Self.x)+.2f*FMath::Abs(R.y-Self.y)+(Other->bBot?300.f:0.f);
            if (N==Limit && Distance>=Distances[N-1]) continue;
            int32 At=FMath::Min(N,Limit-1);
            while (At>0 && Distance<Distances[At-1])
            {
                Ghosts[At]=Ghosts[At-1]; Distances[At]=Distances[At-1]; --At;
            }
            Distances[At]=Distance;
            Ghosts[At]={R.id,R.x,Dream::FeetY(R),Other->bBot,bRival,R.facing<0};
            N=FMath::Min(N+1,Limit);
        }
        DreamWire::Packet Frame;
        Frame.Pack(Self,Ghosts,N);
        if (Frame.ok)
        {
            TArray<uint8> Bytes;
            Bytes.Append(Frame.data,Frame.size);
            PC->ClientFrame(Bytes);
        }
    }
}
void ADreamController::ClientFrame_Implementation(const TArray<uint8>& Bytes)
{
    if (!bReady || Panel!=0) return;
    DreamWire::Reader Reader{Bytes.GetData(),Bytes.Num()};
    Dream::Runner Next{};
    DreamWire::Ghost Others[DreamWire::MaxGhosts];
    int32 Count=0;
    if (!Reader.Unpack(Next,Others,Count) || Next.race!=!Opponent.IsEmpty()) return;
    if (Self.id==Next.id && Self.level==Next.level && Self.race==Next.race && Next.age>=Self.age)
    {
        if (Next.outcome && !Self.outcome) PlayCue(Next.outcome>0?TEXT("Music_B01_06"):TEXT("Sfx_B03_07"));
        else if (Next.hp<Self.hp) PlayCue(TEXT("Sfx_B03_05"));
        else if (Next.score>Self.score) PlayCue(TEXT("Sfx_B03_09"));
        else if (Next.jumpTime>Self.jumpTime) PlayCue(TEXT("Sfx_B03_00"));
        else if (Next.cooldown>Self.cooldown) PlayCue(TEXT("Sfx_B00_17"));
    }
    Self=Next;
    Nearby.Reset(Count);
    for (int32 I=0;I<Count;++I)
    {
        const auto& G=Others[I];
        Nearby.Add(FDreamGhost{G.id,G.x,G.y,G.bot,G.rival,G.left});
    }
}
