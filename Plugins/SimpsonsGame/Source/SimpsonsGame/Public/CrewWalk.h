#pragma once
#include "DreamTown.h"
#include <cmath>

// Cosmetic street population. The only network input is a town snapshot.
// Long rectangular circuits follow intersections on each purchased parcel.
// Both axes are covered, including the service road around the outside.
namespace CrewWalk
{
// Upper bound for a fully upgraded house, housing perks and 63 treehouses.
inline constexpr int Seats=18+6*(DreamTown::MaxPlots-1);
static_assert(DreamTown::MaxPlots==64 && DreamTown::Roles==10);
struct Position
{
    float col=0, row=0;
    bool left=false, paused=false;
    int frame=0;
};
inline Position At(int slot,double clock,int side)
{
    if(side<DreamTown::Side || side>DreamTown::MaxSide || slot<0 || slot>=Seats || !std::isfinite(clock) || clock<0) return {};
    const int routes=2*((side+2)/2);
    const int circuit=slot%routes;
    const bool across=(circuit&1)==0;
    const int lane=(circuit/2)*2<side?(circuit/2)*2:side-1;
    // Spread the next wave through the largest gaps. No walker changes
    // route or speed when another role trains on this circuit.
    const double half=double(side)+1.2;
    const double length=half*2;
    const double offset=double(slot/routes)*.61803398875*length+double(circuit)*1.957+.31;
    const double rate=.34+.025*((circuit*5+3)%7);
    const double progress=std::fmod(clock*rate+offset,length);
    const bool back=progress>=half;
    const double section=back?progress-half:progress;
    const bool stop=section>=side && section<side+.2;
    const float dist=float(section<side?section:stop?double(side):section-.2);
    const float edge=float(side);
    const float along=dist<edge ? dist:edge;
    const float bend=dist>edge ? dist-edge:0;
    const float a=(back?edge-along:along)-.5f;
    const float b=float(lane)+(back?1-bend:bend)-.5f;
    const bool heading=dist<=edge ? back : !back;
    const int frame=stop ? 0:1+(int(std::fmod(progress*17,4.))%4);
    return {across?a:b,across?b:a,across?heading:!heading,stop,frame};
}
struct Resident
{
    int role=-1;
    double joined=-100;
};
struct Crowd
{
    Resident people[Seats]{};
    int seen[DreamTown::Roles]{};
    int count=0;
    bool known=false, visiting=false;

    void Reset()
    {
        for(auto& person:people) person=Resident{};
        for(int& v:seen) v=0;
        count=0;known=false;
    }
    int FirstFree() const
    {
        for(int slot=0;slot<Seats;++slot) if(people[slot].role<0) return slot;
        return -1;
    }
    // Find an empty street slot near the graduation venue. This keeps
    // neighbours on their existing routes without teleporting the graduate.
    int Welcome(const DreamTown::Town& town,int role,double clock) const
    {
        const int venue=DreamTown::Required(role);
        int best=-1, grade=0;
        for(int i=0;i<DreamTown::Lots(town);++i)
            if(town.kind[i]==venue && town.level[i]>grade) { best=i;grade=town.level[i]; }
        if(best<0) return FirstFree();
        float distance=1000;
        int selected=-1;
        for(int i=0;i<Seats;++i)
        {
            if(people[i].role>=0) continue;
            const auto p=At(i,clock,DreamTown::SideOf(town));
            const float dx=p.col-float(DreamTown::Col(best)),dy=p.row-float(DreamTown::Row(best));
            // Prefer the near pavement, where the roof won't cover the arrival.
            const float d=dx*dx+dy*dy+(dx+dy<0?2.f:0.f);
            if(d<distance) { distance=d;selected=i; }
        }
        return selected;
    }
    void Sync(const DreamTown::Town& town,bool guest,double clock)
    {
        if(guest!=visiting) { Reset();visiting=guest; }
        bool changed=!known;
        for(int r=0;r<DreamTown::Roles;++r) if(town.crew[r]!=seen[r]) changed=true;
        if(!changed) return;
        // Only remove seats belonging to the role that departed. At launch,
        // interleave the classes so the first circuit is not one large group.
        for(int i=Seats-1;i>=0;--i)
        {
            auto& person=people[i];
            const int r=person.role;
            if(r>=0 && seen[r]>town.crew[r]) { --seen[r]; --count; person=Resident{}; }
        }
        bool adding=true;
        while(adding && count<Seats)
        {
            adding=false;
            for(int r=0;r<DreamTown::Roles && count<Seats;++r)
            {
                if(seen[r]>=town.crew[r]) continue;
                const bool arrival=known && !guest;
                const int slot=arrival?Welcome(town,r,clock):FirstFree();
                if(slot<0) return;
                people[slot]={r,arrival?clock:-100.};
                ++seen[r];++count;
                adding=true;
            }
        }
        known=true;
    }
};
}
