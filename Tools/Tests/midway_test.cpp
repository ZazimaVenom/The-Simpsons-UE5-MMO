// Standalone deterministic tests for the actual Krustyland simulation.
#include "DreamMidway.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>

namespace
{
using namespace DreamMidway;

bool SameRound(const State& a,const State& b)
{
    if (a.game!=b.game || a.tick!=b.tick || a.score!=b.score ||
        a.hits!=b.hits || a.misses!=b.misses || a.combo!=b.combo || a.bestCombo!=b.bestCombo ||
        a.lane!=b.lane || a.armed!=b.armed || a.feedbackLane!=b.feedbackLane ||
        a.feedback!=b.feedback || a.flash!=b.flash || a.count!=b.count ||
        a.random!=b.random || a.nextWave!=b.nextWave || a.waves!=b.waves ||
        a.previousLane!=b.previousLane || a.lock!=b.lock ||
        a.goldAt!=b.goldAt || a.decoyAt!=b.decoyAt) return false;
    for (int i=0;i<a.count;++i)
    {
        const Object& x=a.objects[i];
        const Object& y=b.objects[i];
        if (x.kind!=y.kind || x.lane!=y.lane || x.life!=y.life || x.age!=y.age) return false;
    }
    return true;
}

void Controls()
{
    State s;
    assert(!Valid(s) && !Active(s) && !Ended(s) && !Step(s) && !Act(s,1));
    assert(!Begin(s,-1) && !Begin(s,Games) && !Begin(s,INT_MAX) && !Begin(s,INT_MIN));
    assert(Bot(s)==-1 && Stars(s)==0);
    assert(!Target(-1,1) && !Target(0,0) && !Target(2,4));
    assert(!Stars(-1,MaxScore) && !Stars(0,-1) && !Stars(2,MaxScore+1));
    assert(Progress(Object{})==0.f);
    for (int g=0;g<Games;++g)
    {
        assert(*Name(g) && *Hint(g));
        for (int stars=1;stars<=3;++stars)
        {
            assert(Target(g,stars)>Target(g,stars-1));
            assert(Stars(g,Target(g,stars))==stars);
            assert(Stars(g,Target(g,stars)-1)==stars-1);
        }
        assert(Begin(s,g,0) && Valid(s));
        const State before=s;
        assert(!Begin(s,(g+1)%Games,999));
        for (int bad:std::array<int,4>{-1,Lanes,INT_MAX,INT_MIN})
            assert(!Act(s,bad));
        assert(SameRound(before,s));
        while (s.tick<Hz-1) { assert(!s.count); assert(Step(s)); }
        assert(Step(s) && s.count>0);
        State bad=s;
        bad.objects[0].kind=0; assert(!Valid(bad));
        bad=s; bad.objects[0].lane=-1; assert(!Valid(bad));
        bad=s; bad.objects[0].age=bad.objects[0].life; assert(!Valid(bad));
        bad=s; bad.count=MaxObjects+1; assert(!Valid(bad) && !Step(bad) && !Act(bad,1));
        bad=s; bad.hits=-1; assert(!Valid(bad));
        bad=s; bad.feedback=1; assert(!Valid(bad));
        bad=s; bad.score=MaxScore+1; assert(!Valid(bad));
        bad=s; bad.bestCombo=1; assert(!Valid(bad));
        bad=s; bad.tick=Duration; assert(!Valid(bad));
        while (!Ended(s)) { assert(Step(s) && Valid(s)); }
        assert(s.tick==Duration && s.misses>0 && !s.hits && !Score(s) && !Stars(s));
        const State end=s;
        assert(!Step(s) && !Act(s,1) && Bot(s)==-1 && SameRound(end,s));
    }
}

void BoothRules()
{
    State pop;
    assert(Begin(pop,0,23));
    assert(!Act(pop,0));
    while (!pop.count) assert(Step(pop));
    const auto first=pop.objects[0];
    assert(Hittable(first) && Act(pop,first.lane));
    assert(!pop.count && pop.hits==1 && pop.combo==1 && pop.bestCombo==1);
    assert(pop.score==(first.kind==Gold ? 200 : 100));
    assert(pop.feedback==1 && pop.feedbackLane==first.lane && pop.flash==6);
    assert(!Act(pop,first.lane));
    for (int i=0;i<6;++i) assert(Step(pop));
    assert(!pop.flash && !pop.feedback && pop.feedbackLane==-1);
    int traps=0, bonuses=first.kind==Gold ? 1 : 0;
    while (Active(pop))
    {
        if (pop.count)
        {
            const Object o=pop.objects[0];
            const int before=pop.score;
            const int streak=pop.combo;
            assert(Act(pop,o.lane));
            if (o.kind==Decoy)
            {
                assert(pop.feedback==2 && !pop.combo && !Hittable(o));
                assert(pop.score==(before<75 ? 0 : before-75));
                ++traps;
            }
            else
            {
                if (o.kind==Gold) ++bonuses;
                assert(pop.score==before+(o.kind==Gold ? 200 : 100)+10*(streak>5 ? 5 : streak));
            }
        }
        assert(Step(pop) && Valid(pop));
    }
    assert(traps>=6 && bonuses>=6 && pop.misses==traps);

    State drop;
    assert(Begin(drop,1,758));
    assert(Act(drop,1) && drop.armed==1 && !Act(drop,0));
    while (!drop.count) assert(Step(drop));
    assert(drop.objects[0].kind==Donut && drop.objects[1].kind==Hazard);
    const int right=drop.objects[0].lane, wrong=drop.objects[1].lane;
    State good=drop;
    if (good.lane!=right) assert(Act(good,right));
    if (drop.lane!=wrong) assert(Act(drop,wrong));
    const int deadline=drop.tick+drop.objects[0].life;
    while (drop.tick<deadline)
    {
        assert(!drop.misses && !good.hits);
        assert(Step(drop) && Step(good));
    }
    assert(drop.misses==1 && !drop.score && !drop.combo && drop.feedbackLane==wrong);
    assert(good.misses==0 && good.score==100 && good.combo==1 && good.feedbackLane==right);
    assert(drop.waves==good.waves && drop.random==good.random);

    State doors;
    assert(Begin(doors,2,51));
    while (!doors.count) assert(Step(doors));
    assert(doors.objects[0].kind==Mouse && doors.objects[1].kind==Cat);
    State miss=doors, late=doors;
    assert(Act(doors,doors.objects[0].lane) && !doors.count && doors.score==100);
    assert(Act(miss,miss.objects[1].lane) && !miss.count && miss.misses==1 && !miss.score);
    while (late.count) assert(Step(late));
    assert(late.misses==1 && !late.score && !Act(late,0));
}

void Tournament()
{
    // The same thousand owners play each booth with varying accuracy,
    // replay it with a perfect visible-prompt bot, and leave it unattended.
    for (int g=0;g<Games;++g)
    {
        int total=0, peak=0, low=MaxScore, peakCount=0, ready=0;
        bool lanes[Lanes]{};
        for (int i=0;i<1000;++i)
        {
            const std::uint32_t seed=std::uint32_t(i)*0x9e3779b9u;
            State human, repeat, pro, idle, spam;
            assert(Begin(human,g,seed) && Begin(repeat,g,seed) && Begin(pro,g,seed) &&
                   Begin(idle,g,seed) && Begin(spam,g,seed));
            const int skill=20+i%81;
            for (int n=0;n<Duration;++n)
            {
                assert(Active(human) && n==human.tick);
                const int lane=Bot(human,skill);
                assert(Bot(repeat,skill)==lane);
                if (lane>=0)
                {
                    assert(IsLane(lane));
                    lanes[lane]=true;
                    assert(Act(human,lane) && Act(repeat,lane));
                    assert(!Act(human,(lane+1)%3));
                }
                const int perfect=Bot(pro,100);
                if (perfect>=0) assert(Act(pro,perfect));
                const int chosen=n%3;
                if (Act(spam,chosen)) assert(!Act(spam,(chosen+1)%3));
                assert(Step(human) && Step(repeat) && Step(pro) && Step(idle) && Step(spam));
                assert(SameRound(human,repeat) && Valid(human) && Valid(pro) && Valid(idle) && Valid(spam));
                assert(pro.waves==spam.waves && human.waves==idle.waves && pro.waves==idle.waves);
                assert(pro.random==idle.random && spam.random==human.random);
                if (idle.count>peakCount) peakCount=idle.count;
                for (int j=0;j<human.count;++j)
                {
                    const float u=Progress(human.objects[j]);
                    assert(u>=0.f && u<1.f);
                }
            }
            assert(Ended(human) && Ended(pro) && !pro.misses && Stars(pro)==3);
            assert(!idle.score && !idle.hits && Stars(idle)==0);
            assert(human.score<=pro.score && spam.score<pro.score);
            total+=human.score;
            if (pro.score>peak) peak=pro.score;
            if (pro.score<low) low=pro.score;
            if (Stars(human)) ++ready;
        }
        assert(lanes[0] && lanes[1] && lanes[2]);
        assert(peakCount<=MaxObjects && ready>500 && ready<1000);
        std::printf("PASS %s: 1,000 mixed-skill rounds, %d scored stars, mean %d. Perfect range %d..%d, max %d objects.\n",
                    Name(g),ready,total/1000,low,peak,peakCount);
    }
}
}
int main()
{
    Controls();
    BoothRules();
    Tournament();
    std::puts("PASS Midway timing, deterministic replay, skill bots, gold targets, cart hazards, reaction windows and invalid actions.");
}
