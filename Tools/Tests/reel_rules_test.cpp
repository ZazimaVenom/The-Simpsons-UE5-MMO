#include "DreamTown.h"
#include "DreamSim.h"
#include <cassert>
#include <climits>
#include <cstdio>

namespace
{
using namespace DreamTown;

void Thresholds()
{
    Town t{};
    Start(t,741);
    static_assert(Dream::LevelCount==ReelCount && ReelCount==9);
    for (int invalid : {INT_MIN,-1,ReelCount,INT_MAX})
    {
        assert(!ReelGoal(invalid,1) && !ReelStars(invalid,9999));
        assert(ReelFinish(t,invalid,2000)==-1);
    }
    for (int score : {INT_MIN,-1,0,ReelMaxScore+1,INT_MAX})
        assert(ReelFinish(t,0,score)==-1 && !ReelStars(0,score));
    assert(!ReelTotal(t) && !t.tickets);
    for (int level=0;level<ReelCount;++level)
    {
        assert(!ReelGoal(level,0) && !ReelGoal(level,4));
        assert(ReelTarget(level,0)==1);
        for (int tier=1;tier<=3;++tier)
        {
            const int goal=ReelGoal(level,tier);
            assert(ReelStars(level,goal-1)==tier-1 && ReelStars(level,goal)==tier);
            assert(ReelTarget(level,goal-1)==goal);
            assert(ReelFinish(t,level,goal)==5);
            assert(ReelFinish(t,level,goal+1)==0 && t.reelBest[level]==goal+1);
            assert(ReelFinish(t,level,goal)==0 && t.reelBest[level]==goal+1);
            assert(ReelTotal(t)==level*3+tier && Valid(t));
        }
        assert(!ReelTarget(level,t.reelBest[level]));
    }
    assert(ReelTotal(t)==27 && t.tickets==135 && !t.reelPending);
    Start(t,49);
    t.tickets=MaxTickets-3;
    for (int i=0;i<ReelCount;++i) assert(ReelFinish(t,i,ReelGoal(i,3))==15);
    assert(t.tickets==MaxTickets && t.reelPending==132 && TodayBalance(t)==MaxTickets+132);
    assert(Shop(t,5,-1,0,0)==ShopResult::Bought && t.tickets==MaxTickets && t.reelPending==117);
    assert(Shop(t,5,-1,0,0)==ShopResult::Stale && t.reelPending==117);
    assert(ReelFinish(t,0,ReelMaxScore)==0 && t.reelPending==117);
    t.tickets-=140;TodayDeposit(t);
    assert(t.tickets==MaxTickets-23 && !t.reelPending && Valid(t));
}

// Prove every target can be reached by human-equivalent digital controls.
// The server steps at 30 Hz. Do not inject positions, health, points or clocks.
void Play()
{
    constexpr float dt=1.f/30.f;
    int clears=0;
    for (int i=0;i<ReelCount;++i)
    {
        int best=0;
        for (int sample=1;sample<=150;++sample)
        {
            Dream::Runner r{};
            r.id=sample;
            Dream::Enter(r,i);
            for (int tick=0;tick<9001 && !r.outcome && !r.doorLeft;++tick)
            {
                auto input=Dream::Bot(r);
                input.x=Dream::SignTo(0,input.x,.001f);
                input.y=Dream::SignTo(0,input.y,.001f);
                Dream::Step(r,input,dt);
            }
            assert(Dream::Valid(r));
            if (r.outcome!=1 && !r.doorLeft) continue;
            assert(r.score>0 && ReelStars(i,r.score)>0 && r.score==r.best);
            ++clears;
            if (r.score>best) best=r.score;
            // Holding at a door, or stepping an already won run, never
            // reissues the finish bonus or alters the winning score.
            for (int tick=0;tick<60;++tick)
            {
                Dream::Step(r,{},dt);
                assert(r.score==r.best && (!i ? r.doorLeft!=0 : r.outcome==1));
            }
        }
        assert(ReelStars(i,best)==3);
    }
    assert(clears>=1000);
    std::printf("PASS %d digital clears in 1,350 trials, all nine three-star targets reachable, frozen door bonuses.\n",clears);
}
}
int main()
{
    Thresholds();
    Play();
    std::puts("PASS all 27 Dream Reels targets, 135 tickets, record improvements and full-wallet shop purchases.");
}
