#pragma once

// Krustyland booths. The host advances a fixed 20 Hz clock. Clients send
// one lane per tap and receive the public part of State, never an outcome.
// Integer timing and deterministic waves keep all three games replayable.
#include <cstdint>

namespace DreamMidway
{
inline constexpr int Games=3, Lanes=3, Hz=20, Duration=30*Hz, MaxObjects=12, MaxScore=99999;
enum Kind : int { Balloon=1, Decoy=2, Donut=3, Hazard=4, Mouse=5, Cat=6, Gold=7 };
struct Object
{
    int kind=0, lane=0, age=0, life=0;
};
struct State
{
    int game=-1, tick=0, score=0;
    int hits=0, misses=0, combo=0, bestCombo=0;
    int lane=1, armed=0;
    int feedbackLane=-1, feedback=0, flash=0;
    int count=0;
    Object objects[MaxObjects]{};

    // Private scheduling. It is intentionally independent of the player's
    // actions, so a perfect run and an idle run get the same challenges.
    std::uint32_t random=0;
    int nextWave=Hz, waves=0, previousLane=-1, lock=0;
    int goldAt=4, decoyAt=2;
};
inline constexpr bool IsGame(int v) { return v>=0 && v<Games; }
inline constexpr bool IsLane(int v) { return v>=0 && v<Lanes; }
inline bool Active(const State& s) { return IsGame(s.game) && s.tick>=0 && s.tick<Duration; }
inline bool Ended(const State& s) { return IsGame(s.game) && s.tick==Duration; }
inline int Score(const State& s) { return s.score; }
inline const char* Name(int game)
{
    constexpr const char* labels[]={"Sideshow Balloons","Donut Drop","Itchy & Scratchy"};
    return IsGame(game) ? labels[game] : "Krustyland";
}
inline const char* Hint(int game)
{
    constexpr const char* tips[]={
        "Pop balloons. Gold pays double base points. Avoid decoys.",
        "Pick a lane to catch donuts. Dodge the junk.",
        "Tap Itchy the mouse. Leave Scratchy the cat alone."};
    return IsGame(game) ? tips[game] : "Choose a booth.";
}
// Each booth has a different number of opportunities in a 30-second round.
inline constexpr int Target(int game,int stars)
{
    constexpr int goals[Games][3]={{1600,2950,4200},{1250,2350,3500},{900,1700,2450}};
    return IsGame(game) && stars>=1 && stars<=3 ? goals[game][stars-1] : 0;
}
inline constexpr int Stars(int game,int score)
{
    if (!IsGame(game) || score<0 || score>MaxScore) return 0;
    return int(score>=Target(game,1))+int(score>=Target(game,2))+int(score>=Target(game,3));
}
inline int Stars(const State& s) { return Stars(s.game,s.score); }
inline float Progress(const Object& o)
{
    if (o.life<=0 || o.age<=0) return 0.f;
    return o.age>=o.life ? 1.f : float(o.age)/float(o.life);
}
inline bool Hittable(const Object& o)
{
    return o.age>=0 && o.age<o.life && IsLane(o.lane) &&
        (o.kind==Balloon || o.kind==Gold || o.kind==Donut || o.kind==Mouse);
}
inline bool Valid(const State& s)
{
    if ((!Active(s) && !Ended(s)) || s.score<0 || s.score>MaxScore ||
        s.hits<0 || s.hits>63 || s.misses<0 || s.misses>255 ||
        s.combo<0 || s.combo>s.bestCombo || s.bestCombo>s.hits ||
        !IsLane(s.lane) || s.armed<0 || s.armed>1 ||
        (s.game!=1 && (s.armed || s.lane!=1)) || (s.game==1 && !s.armed && (s.hits || s.lane!=1)) ||
        s.feedbackLane< -1 || s.feedbackLane>=Lanes || s.feedback<0 || s.feedback>2 ||
        s.flash<0 || s.flash>6 || (s.flash>0)!=(s.feedback>0) || (s.flash>0)!=(s.feedbackLane>=0) ||
        s.count<0 || s.count>MaxObjects || (Ended(s) && s.count)) return false;
    int present=0, rodent=0;
    for (int i=0;i<s.count;++i)
    {
        const auto& o=s.objects[i];
        if (!IsLane(o.lane) || o.life<14 || o.life>40 || o.age<0 || o.age>=o.life ||
            o.age>s.tick || o.life-o.age>Duration-s.tick) return false;
        if (s.game==0 && o.kind!=Balloon && o.kind!=Decoy && o.kind!=Gold) return false;
        if (s.game==1 && o.kind!=Donut && o.kind!=Hazard) return false;
        if (s.game==2 && o.kind!=Mouse && o.kind!=Cat) return false;
        if (s.game!=1)
        {
            const int bit=1<<o.lane;
            if (present&bit) return false;
            present|=bit;
        }
        if (s.game==2)
        {
            if (o.age!=s.objects[0].age || o.life!=s.objects[0].life) return false;
            if (o.kind==Mouse) ++rodent;
        }
    }
    return s.game!=2 || !s.count || rodent==1;
}

namespace Detail
{
inline std::uint32_t Mix(std::uint32_t v)
{
    v^=v>>16; v*=0x7feb352du;
    v^=v>>15; v*=0x846ca68bu;
    return v^(v>>16);
}
inline int Roll(State& s,int choices)
{
    s.random+=0x9e3779b9u;
    return int(Mix(s.random)%std::uint32_t(choices));
}
inline void Good(State& s,int lane,int base)
{
    ++s.hits;
    if (++s.combo>s.bestCombo) s.bestCombo=s.combo;
    s.score+=base+10*(s.combo>6 ? 5 : s.combo-1);
    if (s.score>MaxScore) s.score=MaxScore;
    s.feedbackLane=lane; s.feedback=1; s.flash=6;
}
inline void Miss(State& s,int lane,int penalty)
{
    if (s.misses<255) ++s.misses;
    s.combo=0;
    s.score=s.score>penalty ? s.score-penalty : 0;
    s.feedbackLane=lane; s.feedback=2; s.flash=6;
}
inline void Spawn(State& s)
{
    const int stage=s.tick/(Duration/3);
    constexpr int rise[]={32,24,19}, popGap[]={18,14,11};
    constexpr int fallGap[]={24,18,14}, show[]={25,20,16};
    const int life=s.game==0 ? rise[stage] : s.game==1 ? 40 : show[stage];
    // Never spawn an object which would be stranded when the clock expires.
    if (life>Duration-s.tick) { s.nextWave=Duration; return; }
    const int lane=s.previousLane<0 || s.game==2 ? Roll(s,3) : (s.previousLane+1+Roll(s,2))%3;
    s.previousLane=lane;
    auto Add=[&](int kind,int index)
    {
        if (s.count<MaxObjects) s.objects[s.count++]={kind,index,0,life};
    };
    if (s.game==0)
    {
        // A bag of six contains one gold and one decoy. A lane cannot
        // repeat until its previous balloon has floated off the board.
        const int slot=s.waves%6;
        if (!slot)
        {
            s.decoyAt=1+Roll(s,5);
            s.goldAt=Roll(s,5);
            if (s.goldAt>=s.decoyAt) ++s.goldAt;
        }
        Add(slot==s.goldAt ? Gold : slot==s.decoyAt ? Decoy : Balloon,lane);
        s.nextWave=s.tick+popGap[stage];
    }
    else if (s.game==1)
    {
        // The same row lands together. A constant fall time preserves the
        // spacing at tempo changes. Later rows leave fewer safe lanes.
        Add(Donut,lane);
        const int junk=(lane+1+Roll(s,2))%3;
        Add(Hazard,junk);
        if (stage==2 || (stage==1 && Roll(s,2))) Add(Hazard,3-junk-lane);
        s.nextWave=s.tick+fallGap[stage];
    }
    else
    {
        Add(Mouse,lane);
        const int cat=(lane+1+Roll(s,2))%3;
        Add(Cat,cat);
        if (stage || Roll(s,2)) Add(Cat,3-cat-lane);
        s.nextWave=s.tick+life+5+Roll(s,5);
    }
    ++s.waves;
}
}

inline bool Begin(State& s,int game,std::uint32_t seed=1)
{
    if (!IsGame(game) || Active(s)) return false;
    s=State{};
    s.game=game; s.random=seed;
    return true;
}

// One tap, one lane. Wrong taps break the streak and briefly lock input,
// including taps on an empty lane. A miss cannot be repaired by spam.
inline bool Act(State& s,int lane)
{
    if (!Active(s) || !IsLane(lane) || s.lock || s.count<0 || s.count>MaxObjects) return false;
    if (s.game==1)
    {
        if (s.armed && lane==s.lane) return false;
        s.lane=lane; s.armed=1; s.lock=2;
        return true;
    }
    if (s.tick<Hz) return false;
    for (int i=0;i<s.count;++i)
    {
        const auto& o=s.objects[i];
        if (o.lane!=lane) continue;
        const bool hit=Hittable(o);
        if (hit) Detail::Good(s,lane,o.kind==Gold ? 200 : 100);
        else Detail::Miss(s,lane,75);
        s.lock=hit ? 3 : 6;
        if (s.game==2) s.count=0;
        else
        {
            --s.count;
            for (int j=i;j<s.count;++j) s.objects[j]=s.objects[j+1];
        }
        return true;
    }
    // Do not turn the pause between rounds into an extra missed mouse.
    if (!s.count && s.game==2) return false;
    Detail::Miss(s,lane,50); s.lock=6;
    if (s.game==2) s.count=0;
    return true;
}

inline bool Step(State& s)
{
    if (!Active(s) || s.count<0 || s.count>MaxObjects) return false;
    ++s.tick;
    if (s.lock>0) --s.lock;
    if (s.flash>0 && --s.flash==0) { s.feedback=0; s.feedbackLane=-1; }
    int write=0, donut=-1;
    bool hazard=false;
    for (int i=0;i<s.count;++i)
    {
        auto o=s.objects[i];
        if (++o.age<o.life) { s.objects[write++]=o; continue; }
        if (o.kind==Donut) donut=o.lane;
        else if (o.kind==Hazard) hazard=hazard || o.lane==s.lane;
        else if (Hittable(s.objects[i])) Detail::Miss(s,o.lane,0);
    }
    s.count=write;
    if (donut>=0)
    {
        if (s.armed && donut==s.lane) Detail::Good(s,s.lane,100);
        else Detail::Miss(s,hazard && s.armed ? s.lane : donut,hazard && s.armed ? 75 : 0);
    }
    if (s.tick==s.nextWave && s.tick<Duration) Detail::Spawn(s);
    return true;
}

// A bot considers only visible prompts. Its reaction jitters by target,
// with omissions and wrong choices at lower skill. The caller must apply
// the returned lane via Act before Step, exactly as for a human request.
inline int Bot(const State& s,int skill=75)
{
    if (!Active(s) || s.lock || s.count<0 || s.count>MaxObjects) return -1;
    skill=skill<0 ? 0 : (skill>100 ? 100 : skill);
    for (int i=0;i<s.count;++i)
    {
        const auto& o=s.objects[i];
        if (!Hittable(o)) continue;
        const auto key=Detail::Mix(std::uint32_t(s.tick-o.age)*37u+std::uint32_t(o.lane+7*s.game));
        const int react=3+(100-skill)/13+int(key%4u);
        const int wait=s.game==1 ? o.life-4-int(key%5u) : react;
        if (o.age!=wait) continue;
        const int chance=int((key>>7)%100u);
        if (chance<(100-skill)/3) return -1;
        const int chosen=chance<((100-skill)*3)/5 ? (o.lane+1+int(key&1u))%3 : o.lane;
        if (s.game==1 && s.armed && s.lane==chosen) return -1;
        return chosen;
    }
    return -1;
}
} // namespace DreamMidway
