// Included inside DreamTown. The published score thresholds are save data:
// changing them requires a migration to preserve earned stars and town perks.
static_assert(AfterDark::Games==7, "Migrate the event suffix before changing the lineup");
inline constexpr int NightStarTickets=8, NightPayStars=6, NightCrewStars=12;
inline constexpr int NightPayBonus=5, NightMaxStars=3*AfterDark::Games;
inline constexpr int NightTickets(int stars)
{
    return stars*NightStarTickets+(stars>=18 ? 25 : 0)+(stars>=NightMaxStars ? 50 : 0);
}
inline constexpr int NightTotal(const Town& t)
{
    int result=0;
    for (int i=0;i<AfterDark::Games;++i)
        result+=AfterDark::Stars(i,t.nightBest[i]);
    return result;
}
inline bool NightValid(const Town& t)
{
    for (int i=0;i<AfterDark::Games;++i)
    {
        if (t.nightPlays[i]<0 || t.nightPlays[i]>MaxCounter ||
            t.nightBest[i]<0 || t.nightBest[i]>AfterDark::MaxScore ||
            (!t.nightPlays[i] && t.nightBest[i]) || (t.nightScoutSeat && t.nightPlays[i])) return false;
    }
    return t.nightPending>=0 && (!t.nightPending ||
        (t.tickets==MaxTickets && t.nightPending<=NightTickets(NightTotal(t))));
}
// Called exactly once on the host when a round finishes. Returning the
// difference between lifetime entitlements pays skipped tiers exactly once.
inline int NightFinish(Town& t,int game,int score)
{
    if (!AfterDark::IsGame(game) || score<0 || score>AfterDark::MaxScore || t.nightScoutSeat || !Valid(t)) return -1;
    const int before=NightTickets(NightTotal(t));
    t.nightPlays[game]=MinI(MaxCounter,t.nightPlays[game]+1);
    t.nightBest[game]=MaxI(t.nightBest[game],score);
    const int earned=NightTickets(NightTotal(t))-before;
    t.nightPending+=earned;
    TodayDeposit(t);
    return earned;
}
