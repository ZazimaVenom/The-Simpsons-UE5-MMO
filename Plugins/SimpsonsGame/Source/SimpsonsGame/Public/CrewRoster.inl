// Included in DreamTown. Role IDs are permanent save, sprite and RPC keys.
// The venue check is shared by training, town planning, venue sales and raids.
struct CrewInfo
{
    const char* name;
    const char* ability;
    const char* description;
    int venue, cash, donuts, seconds;
};
inline constexpr CrewInfo Roster[]={
    {"Pranksters","Shop Hop","Extra damage to shops, bowling and the monorail.",3,25,0,16},
    {"Brainiacs","Pop Quiz","Outsmart schools, power, police, libraries and labs.",6,32,1,21},
    {"Mascots","Showtime","Draw attention. Strong against homes, comics, towers and TV.",8,40,2,25},
    {"Sprinkle","Donut Dash","Heals the most injured nearby teammate.",4,38,2,22},
    {"Sparky","Chain Reaction","An electric arc jumps to a second target.",7,46,2,25},
    {"Buster","Lights Out","Briefly disables a guard or building defence.",5,35,1,20},
    {"Penny","Special Delivery","Lands two quick hits on the same target.",2,28,0,15},
    {"Taffy","Bubble Trouble","Sticky gum slows enemy movement and attacks.",3,30,1,17},
    {"Otto Jr.","Pinball Roll","A rolling strike also hits nearby targets.",8,44,2,24},
    {"Dottie","Pep Rally","A cheer boosts nearby teammates' damage.",6,36,1,19}
};
static_assert(sizeof(Roster)/sizeof(*Roster)==Roles, "Update the roster and crew save schema together");
// Queue timers must always fit the save field and finish before the next
// full income interval, even with no upgrades. With every upgrade the
// training action must still leave an active (positive) countdown.
static_assert(MaxTrainSeconds<Payday);
static_assert([]() constexpr {
    for (int r=0;r<Roles;++r)
    {
        const auto& entry=Roster[r];
        const int discount=(MaxLevel-1)*4+2+(r==1 ? 2*MaxLevel : 0);
        if (entry.venue<2 || entry.venue>Kinds || entry.cash<1 || entry.donuts<0 ||
            entry.seconds<=discount || entry.seconds>MaxTrainSeconds) return false;
    }
    return true;
}(), "Training times, fees and venues must match the host rules");
inline constexpr const char* CrewName(int r)
{
    return IsRole(r) ? Roster[r].name : r==Roles ? "Mixed crew" : "Unknown crew";
}
inline constexpr const char* AbilityName(int r) { return IsRole(r) ? Roster[r].ability : ""; }
inline constexpr const char* Specialty(int r)
{
    return IsRole(r) ? Roster[r].description : r==Roles ?
        "Deploy up to twelve crew in waves from the edge of town." : "";
}
inline constexpr int Required(int r) { return IsRole(r) ? Roster[r].venue : 0; }
inline constexpr int TrainCost(int r) { return IsRole(r) ? Roster[r].cash : 0; }
inline constexpr int TrainDonuts(int r) { return IsRole(r) ? Roster[r].donuts : 0; }
inline int CrewDiversity(const Town& t)
{
    int n=0;
    for (int count:t.crew) if (count>0) ++n;
    return n;
}
inline constexpr int CrewBonusFor(int n) { return n>=10 ? 15 : n>=8 ? 10 : n>=5 ? 5 : 0; }
inline int CrewBonus(const Town& t) { return CrewBonusFor(CrewDiversity(t)); }
// Ordinal indexing accounts for every trained resident, including duplicates.
inline int CrewAt(const Town& t,int ordinal)
{
    if (ordinal<0) return -1;
    for (int r=0;r<Roles;++r)
    {
        if (ordinal<t.crew[r]) return r;
        ordinal-=t.crew[r];
    }
    return -1;
}
