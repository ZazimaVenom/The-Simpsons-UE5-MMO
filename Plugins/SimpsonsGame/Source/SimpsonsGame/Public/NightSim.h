#pragma once
// Springfield After Dark. The listen host advances one 50 ms tick at a
// time. No presentation calls, clocks or engine dependencies enter the rules.
#include <cstdint>

namespace AfterDark
{
inline constexpr int Hz=20, Games=7, Marathon=6, ActTicks=15*Hz, MaxScore=99999;
inline constexpr int Columns=6, Rows=4;
struct State
{
    int game=-1,tick=0,score=0,hits=0,misses=0,combo=0,bestCombo=0,flash=0,feedback=0;
    // Visible fields in wire order, starting at data[0]. Times are ticks.
    // 0  obstacle, time left, chosen trick + 1, animation time
    // 1  note count followed by (lane, time left) pairs, oldest first
    // 2  order length, filled count, time left, time limit, toppings...
    // 3  truck cell, facing, two 12-bit snow masks, star cell + 1, patches
    // 4  UFO, passenger and pad lanes, carrying, time left, limit, passenger ID
    // 5  length, matched, time left, limit, repeating, lit key + 1, matched keys...
    // All modes use [22] for feedback key + 1 and [23] for completed goals
    // in this act. Zero in a one-based slot means nothing is selected.
    int data[24]{};
    // Host-only. None of the following fields are part of a client frame.
    std::uint32_t random=0;
    int lock=0,timer=0,wave=0,previous=-1;
    int secret[5]{},seen[5]{};
};
inline constexpr bool IsGame(int g) { return g>=0 && g<Games; }
inline constexpr int Duration(int g) { return !IsGame(g) ? 0 : g==Marathon ? 6*ActTicks : 45*Hz; }
inline constexpr bool Active(const State& s) { return IsGame(s.game) && s.tick>=0 && s.tick<Duration(s.game); }
inline constexpr bool Ended(const State& s) { return IsGame(s.game) && s.tick==Duration(s.game); }
// Retain the final act and its visible results in the reliable end packet.
inline constexpr int Mode(const State& s)
{
    if (!Active(s) && !Ended(s)) return -1;
    return s.game!=Marathon ? s.game : Ended(s) ? 5 : s.tick/ActTicks;
}
inline constexpr int LocalTick(const State& s)
{
    if (Mode(s)<0) return 0;
    return s.game!=Marathon ? s.tick : Ended(s) ? ActTicks : s.tick%ActTicks;
}
inline constexpr int ActDuration(const State& s)
{
    return s.game==Marathon ? ActTicks : Duration(s.game);
}
inline constexpr const char* Name(int game)
{
    constexpr const char* Names[]={"Rooftop Rush","Sax Appeal","Donut Duty","Mr. Plow",
        "Maggie's UFO Shift","Marge's Encore","The Night Shift"};
    return IsGame(game) ? Names[game] : "Springfield After Dark";
}
inline constexpr const char* Hint(int game)
{
    constexpr const char* Tips[]={
        "Jump chimneys, duck pigeons and trick on ramps.",
        "Tap the lowest note as it crosses the line.",
        "Add the toppings in order, from left to right.",
        "Drive over snow. Clear the block for a bonus.",
        "Line up, grab a passenger, then drop them at home.",
        "Watch the lights, then repeat the pattern.",
        "Six games. Fifteen seconds each. Keep your streak!"};
    return IsGame(game)?Tips[game]:"Choose an event.";
}
inline constexpr const char* Key(int mode,int key)
{
    constexpr const char* Labels[][4]={
        {"Jump","Duck","Trick",""},{"Do","Re","Mi","Fa"},
        {"Chocolate","Pink icing","Sprinkles","Cherry"},
        {"Left","Up","Down","Right"},{"Left","Right","Grab","Drop"},
        {"Couch","TV","Sax","Pacifier"}};
    return mode>=0 && mode<6 && key>=0 && key<4 ? Labels[mode][key] : "";
}
inline constexpr int Target(int game,int stars)
{
    constexpr int Goals[Games][3]={
        {1000,2150,3200},{1300,2850,4500},{1250,2600,4400},{1250,2450,4150},
        {1000,2050,3600},{800,1600,2500},{2200,4500,6800}};
    return IsGame(game) && stars>=1 && stars<=3 ? Goals[game][stars-1] : 0;
}
inline constexpr int Stars(int game,int score)
{
    if (!IsGame(game) || score<0 || score>MaxScore) return 0;
    return int(score>=Target(game,1))+int(score>=Target(game,2))+int(score>=Target(game,3));
}
inline constexpr int Stars(const State& s) { return Stars(s.game,s.score); }

namespace Detail
{
inline std::uint32_t Mix(std::uint32_t v)
{
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;return v^(v>>16);
}
inline int Roll(State& s,int n)
{
    s.random+=0x9e3779b9u;
    return int(Mix(s.random)%std::uint32_t(n));
}
inline int Different(State& s,int previous,int choices)
{
    return previous<0 ? Roll(s,choices) : (previous+1+Roll(s,choices-1))%choices;
}
inline void Good(State& s,int key,int points)
{
    ++s.hits;
    if (++s.combo>s.bestCombo) s.bestCombo=s.combo;
    s.score+=points+(s.combo>6 ? 15 : 3*(s.combo-1));
    if (s.score>MaxScore) s.score=MaxScore;
    s.data[22]=key+1;
    s.feedback=1;s.flash=7;
}
inline void Miss(State& s,int key,int points)
{
    if (s.misses<600) ++s.misses;
    s.combo=0;
    s.score=s.score>points ? s.score-points : 0;
    s.feedback=2;s.flash=7;s.data[22]=key+1;
}
inline int Stage(const State& s) { return s.game==Marathon ? 0 : LocalTick(s)/ActTicks; }
inline void Skate(State& s)
{
    int* d=s.data;
    // A fresh obstacle always differs from the previous one.
    d[0]=Different(s,s.previous,3);
    s.previous=d[0];
    d[1]=40-6*Stage(s);
    // End on a playable obstacle with time for the full scoring window.
    const int left=ActDuration(s)-LocalTick(s);
    if (left<d[1] && left>=18) d[1]=left;
    d[2]=d[3]=0;
}
inline void RemoveNote(State& s)
{
    int* d=s.data;
    for(int i=1;i<d[0];++i)
    {
        d[2*i-1]=d[2*i+1];d[2*i]=d[2*i+2];
    }
    d[2*d[0]]=d[2*d[0]-1]=0;
    --d[0];
}
inline void Jazz(State& s)
{
    int* d=s.data;
    for (int i=0;i<d[0];++i) --d[2*i+2];
    if (d[0] && d[2]==0) { Miss(s,-1,0);RemoveNote(s); }
    const int now=LocalTick(s);
    if (now==s.timer && now+44<=ActDuration(s) && d[0]<4)
    {
        // Spawn on tick 2. The note reaches the line 38 ticks later.
        // All following targets fall on the 120 BPM beat grid.
        s.previous=Different(s,s.previous,4);
        d[1+2*d[0]]=s.previous;
        d[2+2*d[0]]=44;
        ++d[0];
        const int stage=Stage(s);
        s.timer+=stage==0 ? 20 : stage==1 ? ((s.wave%4)<2 ? 20 : 10) : (s.wave%3 ? 10 : 20);
        ++s.wave;
    }
}
inline void Order(State& s)
{
    int* d=s.data;
    d[0]=3+Stage(s);d[1]=0;
    d[2]=d[3]=132-8*Stage(s);
    for (int i=0;i<5;++i) d[i+4]=i<d[0] ? Different(s,i ? d[i+3] : s.previous,4) : 0;
    s.previous=d[3+d[0]];
}
inline bool Snow(const int* d,int p)
{
    return (d[2+p/12]&(1<<(p%12)))!=0;
}
inline void Clear(int* d,int p)
{
    d[2+p/12]&=~(1<<(p%12));
}
inline void Plow(State& s,bool first)
{
    int* d=s.data;
    if (first) { d[0]=Roll(s,24); d[1]=d[0]%Columns<3 ? 3 : 0; }
    d[2]=d[3]=4095;
    Clear(d,d[0]);
    d[5]=23;
    // Five staggered gaps break up the usual serpentine solution.
    const int gap=Roll(s,24);
    for(int i=0;i<5;++i)
    {
        const int p=(gap+i*5)%24;
        if (Snow(d,p)) { Clear(d,p);--d[5]; }
    }
    int target=Roll(s,d[5]);
    for (int p=0;p<24;++p)
        if (Snow(d,p) && target--==0) { d[4]=p+1; break; }
}
inline int Neighbour(int p,int key)
{
    switch (key)
    {
        case 0:return p%Columns>0 ? p-1 : p;
        case 1:return p>=Columns ? p-Columns : p;
        case 2:return p<Columns*(Rows-1) ? p+Columns : p;
        case 3:return p%Columns<Columns-1 ? p+1 : p;
        default:return p;
    }
}
inline void Rescue(State& s)
{
    int* d=s.data;
    d[1]=Different(s,d[0],5);
    d[2]=Different(s,d[1],5);
    d[3]=0;d[4]=d[5]=155-15*Stage(s);
    d[6]=Different(s,s.previous,4);s.previous=d[6];
}
inline void Memory(State& s,bool retry=false)
{
    int* d=s.data;
    if (!retry)
    {
        d[0]=2+(d[23]>=1)+(d[23]>=3)+(d[23]>=5);
        for(int i=0;i<d[0];++i) s.secret[i]=Different(s,i ? s.secret[i-1] : s.previous,4);
        s.previous=s.secret[d[0]-1];
    }
    d[1]=0;d[2]=d[3]=16+d[0]*18;d[4]=d[5]=0;
    for (int i=0;i<5;++i) { d[6+i]=0;s.seen[i]=-1; }
}
inline void StartAct(State& s)
{
    for(int& v:s.data) v=0;
    s.lock=0;s.timer=0;s.wave=0;s.previous=-1;
    s.flash=s.feedback=0;
    switch (Mode(s))
    {
        case 0:Skate(s);break;
        case 1:s.timer=2;break;
        case 2:Order(s);break;
        case 3:Plow(s,true);break;
        case 4:s.data[0]=2;Rescue(s);break;
        case 5:Memory(s);break;
        default:break;
    }
}
} // namespace Detail

inline bool Begin(State& s,int game,std::uint32_t seed=1u)
{
    if (!IsGame(game)) return false;
    s=State{};
    s.game=game;s.random=seed;
    Detail::StartAct(s);
    return true;
}

inline bool Valid(const State& s);

// Booleans describe accepted input, including wrong answers. Unavailable
// controls, cooldown presses and inputs outside a round are ignored.
inline bool Act(State& s,int key)
{
    if (!Active(s) || key<0 || key>=4 || s.lock || !Valid(s)) return false;
    using namespace Detail;
    int* d=s.data;
    switch (Mode(s))
    {
        case 0:
            if (key==3 || d[2]) return false;
            if (d[1]>18) { Miss(s,key,35);s.lock=6;break; }
            d[2]=key+1;d[3]=d[1];
            if (d[0]==key)
            {
                ++d[23];Good(s,key,d[1]>=4 && d[1]<=9 ? 140 : 110);
            }
            else Miss(s,key,35);
            break;
        case 1:
            if (!d[0] || d[2]>13) { Miss(s,key,40);s.lock=6;break; }
            if (key==d[1]) { ++d[23];Good(s,key,d[2]>=4 && d[2]<=8 ? 110 : 85); }
            else Miss(s,key,35);
            RemoveNote(s);s.lock=4;
            break;
        case 2:
            if (d[1]>=d[0]) return false;
            if (key!=d[4+d[1]]) { Miss(s,key,65);s.lock=6;break; }
            ++d[1];
            if (d[1]==d[0])
            {
                ++d[23];Good(s,key,105+25*d[0]);d[2]=12;
            }
            else { s.flash=5;s.feedback=1;d[22]=key+1; }
            s.lock=3;
            break;
        case 3:
        {
            const int to=Neighbour(d[0],key);
            if (to==d[0]) return false;
            const bool reverse=d[1]+key==3;
            d[0]=to;d[1]=key;s.lock=4;
            if (Snow(d,to))
            {
                const bool star=d[4]==to+1;
                if (star) d[4]=0;
                Clear(d,to);
                --d[5];
                Good(s,key,20+(star?60:0)+(d[5]==0 ? 110 : 0));
                if (!d[5]) { ++d[23];Plow(s,false);s.lock=10; }
            }
            else Miss(s,key,reverse ? 12 : 0);
            break;
        }
        case 4:
            if (key<2)
            {
                if ((key==0 && d[0]==0) || (key==1 && d[0]==4)) return false;
                d[0]+=key==0 ? -1 : 1;
            }
            else if (key==2 && !d[3] && d[0]==d[1])
            {
                d[3]=1;s.flash=6;s.feedback=1;d[22]=key+1;
            }
            else if (key==3 && d[3] && d[0]==d[2])
            {
                ++d[23];Good(s,key,190);Rescue(s);s.lock=10;break;
            }
            else { Miss(s,key,30);s.lock=6;break; }
            s.lock=3;
            break;
        case 5:
            if (!d[4]) return false;
            if (key!=s.secret[d[1]]) { Miss(s,key,30);Memory(s,true);break; }
            d[6+d[1]]=key;
            ++d[1];
            if (d[1]==d[0])
            {
                ++d[23];Good(s,key,200+65*d[0]);Memory(s);
            }
            else { s.flash=6;s.feedback=1;d[22]=key+1; }
            s.lock=4;
            break;
        default:return false;
    }
    return true;
}
inline bool Step(State& s)
{
    if (!Active(s) || !Valid(s)) return false;
    using namespace Detail;
    ++s.tick;
    if (s.lock) --s.lock;
    int* d=s.data;
    if (s.flash && !--s.flash) s.feedback=d[22]=0;
    if (Ended(s)) return true;
    if (s.game==Marathon && LocalTick(s)==0) { StartAct(s);return true; }
    switch (Mode(s))
    {
        case 0:
            if (d[3]) --d[3];
            if (!--d[1]) { if (!d[2]) Miss(s,-1,0);Skate(s); }
            break;
        case 1:Jazz(s);break;
        case 2:
            if (!--d[2]) { if (d[1]!=d[0]) Miss(s,-1,0);Order(s); }
            break;
        case 4:
            if (!--d[4]) { Miss(s,-1,0);Rescue(s); }
            break;
        case 5:
            if (!--d[2])
            {
                if (d[4]) { Miss(s,-1,0);Memory(s,true); }
                else { d[4]=1;d[5]=0;d[2]=d[3]=120+10*d[0]; }
            }
            else if (!d[4])
            {
                const int elapsed=d[3]-d[2]-8;
                const int index=elapsed/18;
                d[5]=0;
                if (elapsed>=0 && index<d[0] && elapsed%18<13)
                {
                    // Remember only the current public cue for the bot player.
                    d[5]=s.secret[index]+1;s.seen[index]=d[5]-1;
                }
            }
            break;
        default:break;
    }
    return true;
}

// A frame can stand alone after packet loss. Check every visible index and
// denominator before use, without inspecting any private scheduler fields.
inline bool Valid(const State& s)
{
    const int mode=Mode(s);
    if (mode<0 || s.score<0 || s.score>MaxScore || s.hits<0 || s.hits>600 ||
        s.misses<0 || s.misses>600 || s.combo<0 || s.combo>s.bestCombo ||
        s.bestCombo>s.hits || s.flash<0 || s.flash>7 || s.feedback<0 || s.feedback>2 ||
        bool(s.flash)!=bool(s.feedback) || (!s.hits && s.score!=0)) return false;
    const int* d=s.data;
    for (int v:s.data) if (v<0 || v>65535) return false;
    if (d[22]>4 || (!s.flash && d[22]) || d[23]>s.hits) return false;
    int used=0;
    switch(mode)
    {
        case 0:
            if (d[0]>2 || !d[1] || d[1]>40 || d[2]>3 || d[3]>18 || (d[2] ? d[3]!=d[1] : d[3]!=0)) return false;
            used=4;break;
        case 1:
            if (d[0]>4) return false;
            for(int i=0;i<d[0];++i)
                if (d[1+i*2]>3 || !d[2+i*2] || d[2+i*2]>44 ||
                    (i && d[2+i*2]<=d[i*2])) return false;
            used=1+2*d[0];break;
        case 2:
            if (d[0]<3 || d[0]>5 || d[1]>d[0] || !d[2] || d[2]>d[3] || d[3]!=132-(d[0]-3)*8) return false;
            for(int i=0;i<d[0];++i) if (d[4+i]>3) return false;
            used=4+d[0];break;
        case 3:
        {
            if (d[0]>=24 || d[1]>3 || d[2]>4095 || d[3]>4095 ||
                d[4]>24 || !d[5] || d[5]>19 || Detail::Snow(d,d[0]) ||
                (d[4] && !Detail::Snow(d,d[4]-1))) return false;
            int snow=0;
            for(int i=0;i<24;++i) snow+=int(Detail::Snow(d,i));
            if (snow!=d[5]) return false;
            used=6;break;
        }
        case 4:
            if (d[0]>4 || d[1]>4 || d[2]>4 || d[1]==d[2] || d[3]>1 ||
                !d[4] || d[4]>d[5] || (d[5]!=155 && d[5]!=140 && d[5]!=125) || d[6]>3) return false;
            used=7;break;
        case 5:
            if (d[0]<2 || d[0]>5 || d[1]>=d[0] || !d[2] || d[2]>d[3] || d[4]>1 ||
                d[5]>4 || d[3]!=(d[4] ? 120+10*d[0] : 16+18*d[0]) ||
                (d[4] ? d[5]!=0 : d[1]!=0)) return false;
            for(int i=0;i<d[1];++i) if (d[6+i]>3) return false;
            used=6+d[1];break;
        default:return false;
    }
    for(int i=used;i<22;++i) if (d[i]) return false;
    return true;
}

// All six AI players use the same controls as a human. A slower rival has
// a longer reaction time and sometimes chooses an adjacent button. No bot
// can inspect future instructions or advance the random number sequence.
inline int Bot(const State& s,int skill=80)
{
    if (!Active(s) || s.lock || !Valid(s)) return -1;
    const int level=skill<0 ? 0 : skill>100 ? 100 : skill;
    const int* d=s.data;
    const int mode=Mode(s);
    const int delay=4+(100-level)/10;
    const int now=LocalTick(s);
    if (mode>=2 && (now<delay || now%delay)) return -1;
    int k=-1;
    switch (mode)
    {
        case 0:if (!d[2] && d[1]<=6+(100-level)/10) k=d[0];break;
        case 1:if (d[0] && d[2]<=6+(100-level)/15) k=d[1];break;
        case 2:if (d[1]<d[0]) k=d[4+d[1]];break;
        case 3:
        {
            // Search the four streets for the nearest snow. Prefer a direct
            // path to the star only if it is as close as the nearest patch.
            int best=1000;
            for(int key=0;key<4;++key)
            {
                const int to=Detail::Neighbour(d[0],key);
                if (to==d[0]) continue;
                for(int p=0;p<24;++p)
                {
                    if (!Detail::Snow(d,p)) continue;
                    const int dx=to%Columns-p%Columns,dy=to/Columns-p/Columns;
                    const int dist=((dx<0 ? -dx : dx)+(dy<0 ? -dy : dy))*4-
                                int(d[4]==p+1)*2-int(key==d[1]);
                    if (dist<best) { best=dist;k=key; }
                }
            }
            break;
        }
        case 4:
        {
            const int goal=d[3] ? d[2] : d[1];
            k=d[0]<goal ? 1 : d[0]>goal ? 0 : 2+d[3];
            break;
        }
        case 5:if (d[4]) k=s.seen[d[1]];break;
        default:break;
    }
    if (k>=0)
    {
        const auto chance=Detail::Mix(std::uint32_t(s.tick)*971u+std::uint32_t(d[23])*733u+
                                  std::uint32_t(k)*101u+std::uint32_t(s.hits)*1327u);
        if (int(chance%1000u)<(100-level)*(mode==0 || mode==1 ? 6 : 2))
            k=(k+1+int((chance>>12)%2u))%(mode==0 ? 3 : 4);
    }
    return k;
}
} // namespace AfterDark
