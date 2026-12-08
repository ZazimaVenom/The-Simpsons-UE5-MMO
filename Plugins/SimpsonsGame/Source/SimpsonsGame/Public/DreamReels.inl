// Included inside namespace DreamTown. Only scores from completed adventures
// are recorded. A positive score is also the receipt for the first star.
// Published thresholds are part of the save format since stars derive from
// best scores. If the targets ever change, migrate the receipts alongside them.
inline constexpr bool IsReel(int level) { return level>=0 && level<ReelCount; }
inline constexpr int ReelGoal(int level,int star)
{
    // Column 1 is a clear, column 2 a solid run and column 3 a clean run.
    constexpr int Goals[ReelCount][3]={
        {1,2600,3200}, {1,5500,6050}, {1,6100,6650}, {1,3250,3600}, {1,4200,4700},
        {1,2400,2950}, {1,2350,2850}, {1,7600,8150}, {1,7850,8300}
    };
    return IsReel(level) && star>=1 && star<=3 ? Goals[level][star-1] : 0;
}
inline constexpr int ReelStars(int level,int score)
{
    if (!IsReel(level) || score<=0 || score>ReelMaxScore) return 0;
    return 1+int(score>=ReelGoal(level,2))+int(score>=ReelGoal(level,3));
}
inline constexpr int ReelTarget(int level,int best)
{
    return ReelGoal(level,ReelStars(level,best)+1);
}
inline constexpr int ReelTotal(const Town& t)
{
    int count=0;
    for (int level=0;level<ReelCount;++level) count+=ReelStars(level,t.reelBest[level]);
    return count;
}
inline bool ReelValid(const Town& t)
{
    for (int value:t.reelBest) if (value<0 || value>ReelMaxScore) return false;
    return t.reelPending>=0 && (!t.reelPending ||
        (t.tickets==MaxTickets && t.reelPending<=ReelTotal(t)*ReelStarTickets));
}
// Called on the host only at the first door touch or the frame of a clear.
// A better finish at the same star count can still improve the personal best.
inline int ReelFinish(Town& t,int level,int score)
{
    if (!IsReel(level) || score<=0 || score>ReelMaxScore || !Valid(t)) return -1;
    int& best=t.reelBest[level];
    if (score<=best) return 0;
    const int payout=(ReelStars(level,score)-ReelStars(level,best))*ReelStarTickets;
    best=score;
    t.reelPending+=payout;
    TodayDeposit(t);
    return payout;
}
