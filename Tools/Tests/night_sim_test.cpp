#include "NightSim.h"

#include <cassert>
#include <climits>
#include <cstdio>
#include <initializer_list>

namespace
{
using namespace AfterDark;
void Advance(State& s,int count)
{
    for (int i=0;i<count;++i) assert(Step(s) && Valid(s));
}

void Contracts()
{
    static_assert(Hz==20 && Games==7 && Duration(0)==900 && Duration(6)==1800);
    State s{};
    assert(!Active(s) && !Ended(s) && !Valid(s) && !Step(s) && Bot(s)==-1);
    for (int bad:{INT_MIN,-1,Games,INT_MAX})
    {
        assert(!Begin(s,bad) && !IsGame(bad) && !Duration(bad) && !Stars(bad,9000));
        assert(!*Key(bad,0) && !*Key(0,bad) && !Target(bad,1) && !Target(0,bad));
    }
    for (int game=0;game<Games;++game)
    {
        assert(Begin(s,game,0) && Valid(s) && *Name(game) && *Hint(game));
        for (int tier=1;tier<=3;++tier)
        {
            const int goal=Target(game,tier);
            assert(Stars(game,goal-1)==tier-1 && Stars(game,goal)==tier);
        }
        assert(!Stars(game,-1) && !Stars(game,MaxScore+1));
        for (int key=0;key<4;++key)
            assert(bool(*Key(Mode(s),key))==(Mode(s)!=0 || key<3));
        for(int key:{INT_MIN,-1,4,INT_MAX}) assert(!Act(s,key) && !s.tick && !s.misses);
        for(int index=0;index<24;++index)
        {
            State bad=s;
            bad.data[index]=65535;
            assert(!Valid(bad) && Bot(bad)==-1 && !Act(bad,0) && !Step(bad));
            bad.data[index]=-1;
            assert(!Valid(bad));
        }
        for(int value:{INT_MIN,-1,INT_MAX})
        {
            State bad=s;
            bad.tick=value;
            assert(!Valid(bad) && Mode(bad)==-1 && !LocalTick(bad));
            bad=s;bad.score=value;
            assert(!Valid(bad));
        }
    }
}

void RooftopsAndJazz()
{
    State s{};
    assert(Begin(s,0,81));
    const int target=s.data[0];
    assert(!Act(s,3) && Act(s,target) && s.misses==1 && !s.score);
    Advance(s,34);
    assert(s.data[1]==6 && Act(s,target) && s.score==140 && s.hits==1);
    assert(!Act(s,target) && s.hits==1);
    Advance(s,6);
    assert(s.data[0]!=target && !s.data[2]);
    Advance(s,22);
    assert(Act(s,(s.data[0]+1)%3) && !Act(s,s.data[0]) && !s.combo && s.misses==2);
    Advance(s,18);
    assert(s.misses==2); // One miss per obstacle after committing.
    Advance(s,40);
    assert(s.misses==3 && !s.data[22]);

    assert(Begin(s,1,63));
    Advance(s,2);
    assert(s.data[0]==1 && s.data[2]==44);
    int played=0;
    while (Active(s))
    {
        if (s.data[0] && s.data[2]==6)
        {
            assert(s.tick%10==0 && (played || s.tick==40));
            const int lane=s.data[1];
            assert(Act(s,lane) && !Act(s,lane) && s.data[22]==lane+1);
            ++played;
        }
        Advance(s,1);
    }
    assert(!s.misses && played==s.hits && played>=50 && Stars(s)==3);
    assert(Begin(s,1,63));
    Advance(s,46);
    assert(s.misses==1 && !s.score && s.feedback==2 && !s.data[22]);
}

void OrdersAndSnow()
{
    State s{};
    assert(Begin(s,2,123));
    int* d=s.data;
    const int n=d[0];
    assert(n==3 && Act(s,(d[4]+1)%4) && !d[1] && !s.score);
    Advance(s,6);
    for (int i=0;i<n;++i)
    {
        assert(Act(s,d[4+i]) && d[1]==i+1 && !Act(s,d[4+i]));
        if (i<n-1) { assert(!s.score && !s.hits);Advance(s,3); }
    }
    assert(s.score==180 && d[23]==1);
    Advance(s,11);
    assert(!Act(s,0));
    Advance(s,1);
    assert(!d[1] && d[2]==d[3]);
    Advance(s,d[2]);
    assert(s.misses==2 && !d[1] && !s.combo);

    assert(Begin(s,3,123));
    const int patches=d[5];
    const auto drive=[&](int key)
    {
        assert(Act(s,key) && !Act(s,key));
        Advance(s,4);
    };
    while (d[0]>=Columns) drive(1);
    while (d[0]%Columns) drive(0);
    assert(!Act(s,0) && !Act(s,1));
    for (int y=0;y<Rows && !d[23];++y)
    {
        if (y) drive(2);
        for (int x=1;x<Columns && !d[23];++x) drive(y%2 ? 0 : 3);
    }
    assert(d[23]==1 && s.hits==patches && d[5]>=18 && d[4] && s.score>0);
}

void UFOAndMemory()
{
    State s{};
    assert(Begin(s,4,901));
    int* d=s.data;
    assert(d[0]!=d[1] && d[1]!=d[2] && Act(s,2) && s.misses==1 && !d[3]);
    Advance(s,6);
    const auto fly=[&](int goal)
    {
        while (d[0]!=goal)
        {
            assert(Act(s,d[0]<goal ? 1 : 0));
            Advance(s,3);
        }
    };
    fly(d[1]);
    assert(Act(s,2) && d[3] && !s.score && !Act(s,3));
    Advance(s,3);
    fly(d[2]);
    assert(Act(s,3) && s.score==190 && !d[3] && d[23]==1);
    Advance(s,d[4]);
    assert(s.misses==2 && !d[3] && !s.combo);

    assert(Begin(s,5,238));
    int memory[5]{};
    const auto watch=[&](bool retry)
    {
        const int length=d[0];
        int lamps=0;
        while (!d[4])
        {
            assert(!Act(s,0));
            for (int i=6;i<11;++i) assert(!d[i]); // No pattern in advance.
            if (d[5])
            {
                const int index=lamps/13;
                assert(index<length);
                if (retry || lamps%13) assert(memory[index]==d[5]-1);
                else memory[index]=d[5]-1;
                ++lamps;
            }
            Advance(s,1);
        }
        assert(lamps==length*13 && !d[5]);
    };
    watch(false);
    assert(Act(s,(memory[0]+1)%4) && !s.score && !d[4]);
    watch(true);
    assert(Act(s,memory[0]) && !Act(s,memory[1]) && d[1]==1 && d[6]==memory[0]);
    Advance(s,4);
    assert(Act(s,memory[1]) && s.score==330 && d[0]==3 && !d[1] && !d[4]);
    watch(false);
    Advance(s,d[2]);
    assert(s.misses==2 && !d[4]);
    watch(true);
}

// Every point comes from a normal button press. Test several input profiles
// across entire runs and replay each expert run with only its public key log.
void Trials()
{
    constexpr int samples=80;
    int trials=0;
    for (int g=0;g<Games;++g)
    {
        for (int sample=0;sample<samples;++sample)
        {
            const auto seed=std::uint32_t(sample)*2654435769u;
            for (int profile:{-3,-2,-1,35,68,100})
            {
                State s{},copy{};
                assert(Begin(s,g,seed) && Begin(copy,g,seed));
                int acts=0;
                while (Active(s))
                {
                    assert(Valid(s));
                    if (g==Marathon)
                    {
                        assert(Mode(s)==s.tick/ActTicks && LocalTick(s)==s.tick%ActTicks);
                        if (!LocalTick(s))
                        {
                            assert(!s.data[23] && !s.flash);
                            ++acts;
                        }
                    }
                    if (profile==-3) { for (int k=0;k<4;++k) Act(s,k); }
                    else if (profile==-2) Act(s,s.tick%4);
                    else if (profile>=0)
                    {
                        const int k=Bot(s,profile);
                        assert(k>=-1 && k<=3);
                        if (k>=0) Act(s,k);
                        if (profile==100)
                        {
                            if (k>=0) assert(Act(copy,k));
                            assert(Step(copy));
                        }
                    }
                    assert(Valid(s) && Step(s));
                }
                assert(Ended(s) && Valid(s) && s.tick==Duration(g) && LocalTick(s)==ActDuration(s));
                if (g==Marathon) assert(acts==6 && Mode(s)==5);
                if (profile<0) assert(!Stars(s));
                if (profile==-1) assert(!s.score && !s.hits);
                if (profile==100)
                {
                    assert(Stars(s)==3 && copy.score==s.score && s.hits==copy.hits && s.misses==copy.misses);
                    for(int i=0;i<24;++i) assert(s.data[i]==copy.data[i]);
                }
                const int score=s.score;
                assert(!Step(s) && !Act(s,0) && Bot(s)==-1 && s.score==score);
                ++trials;
            }
        }
    }
    std::printf("PASS %d complete After Dark runs, 6 timed acts, 7 three-star routes, idle and input-flood checks.\n",trials);
}
}
int main()
{
    Contracts();
    RooftopsAndJazz();
    OrdersAndSnow();
    UFOAndMemory();
    Trials();
}
