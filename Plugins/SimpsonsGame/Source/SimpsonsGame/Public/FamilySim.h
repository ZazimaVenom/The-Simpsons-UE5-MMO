#pragma once
#include <cstddef>

// Family Road Trip. Fixed 30 Hz host simulation. All positions in 1280 x 720
// playfield units, +x right, +y down. Runner x,y is centre of feet.
namespace FamilySim
{
inline constexpr int Routes=10, Heroes=5, Hz=30, Duration=180*Hz, MaxScore=99999;
inline constexpr int MaxFloors=48, MaxProps=72, MaxDonuts=24;
inline constexpr bool IsRoute(int v){return v>=0 && v<Routes;}
inline constexpr bool IsHero(int v){return v>=0 && v<Heroes;}
enum HeroId : int { Bart,Homer,Marge,Lisa,Maggie };
enum Keys : int { Left=1,Right=2,Jump=4,Power=8 };
struct Input { int bits=0, hero=-1; }; // bitmask, hero -1 no switch or 0..4
struct State
{
    // Replicated presentation data. tick 0..5400, stars evaluated at finish.
    int route=-1, hero=0, tick=0, x=0, y=0, vx=0, vy=0, face=1;
    int hp=4, checkpoint=0, mask=0, score=0, outcome=0; // +1 won, -1 lost
    int active=0, cooldown=0, invuln=0, stun=0, floor=-1; // -1 airborne
    // Private host-only simulation counters.
    int held=0, coyote=0, buffer=0, extra=0;
};
enum FloorKind : int { Road, Ledge, Lift, Ferry, Spring };
enum PropKind : int { Donut, Flag, Cone, Patrol, Spark, Goal };
struct Surface { int x=0,y=0,w=0,kind=0; }; // left, top, width. Road extends to bottom. Others 27 high.
struct Item { int x=0,y=0,kind=0,id=0; }; // centre x,y. Donut id 0..23, Flag id 1..2. Flags and Goal give feet y.
struct Course
{
    int finish=0,par=0,count=0,items=0,donuts=0; // finish X, par in ticks, count floors, items props
    Surface floors[MaxFloors]{};
    Item props[MaxProps]{};
};
inline const char* Name(int route)
{
    constexpr const char* names[]={"School Bell Sprint","Monorail Rush","Sector 7-G","Krusty's Boardwalk","Gorge Crossing",
        "Detention Dash","Last Train Home","Night Shift","Pier Pandemonium","Beyond the Gorge"};
    return IsRoute(route)?names[route]:"Family Road Trip";
}
inline const char* HeroName(int hero)
{
    constexpr const char* names[]={"Bart","Homer","Marge","Lisa","Maggie"};
    return IsHero(hero)?names[hero]:"Family";
}
inline const char* Ability(int hero)
{
    constexpr const char* names[]={"Double jump","Power dash","Glide","Sax stun","Bubble shield"};
    return IsHero(hero)?names[hero]:"";
}
inline const char* Hint(int hero)
{
    constexpr const char* tips[]={"Jump twice to reach high ledges.","Press J to dash past hazards.","Hold J while falling to glide.",
        "Press J to stun moving hazards.","Press J to roll inside a bubble."};
    return IsHero(hero)?tips[hero]:"";
}

namespace Detail
{
inline constexpr int Clamp(int v,int lo,int hi){return v<lo?lo:(v>hi?hi:v);}
inline constexpr int Abs(int v){return v<0?-v:v;}
inline constexpr int Approach(int v,int target,int rate)
{
    return v<target?Clamp(v+rate,v,target):Clamp(v-rate,target,v);
}
// An authored beat is a piece of a route, never a randomly rolled obstacle.
// Gap comes BEFORE the platform. The last runway includes space past the tape.
struct Beat {int kind,w,y,gap,object;};
inline constexpr Beat Lane(int w,int y=570,int object=Donut,int gap=55){return {Road,w,y,gap,object};}
inline constexpr Beat StepUp(int w,int y,int gap=65){return {Ledge,w,y,gap,Donut};}
inline constexpr Beat Elevator(int w,int y,int gap=60){return {Lift,w,y,gap,Donut};}
inline constexpr Beat Shuttle(int w,int y,int gap=70){return {Ferry,w,y,gap,Donut};}
inline constexpr Beat Bounce(int y=570,int gap=60){return {Spring,240,y,gap,Donut};}
inline constexpr Beat Rest(int y=570){return {Road,440,y,55,Flag};}
inline constexpr Beat End{Road,690,570,65,Goal};
inline constexpr Beat StartLane{Road,480,570,0,Donut};
template<std::size_t N> inline constexpr Course Build(const Beat (&sequence)[N],int seconds)
{
    static_assert(N<=MaxDonuts && N*3<=MaxProps && N*2<=MaxFloors);
    Course c{};
    c.par=seconds*Hz;
    int x=0,flags=0;
    for(const Beat& b:sequence)
    {
        x+=b.gap;
        const int mid=x+b.w/2;
        c.floors[c.count++]={x,b.y,b.w,b.kind};
        if(b.object==Goal)
        {
            c.finish=x+b.w-350;
            c.props[c.items++]={c.finish,b.y,Goal,0};
        }
        else
        {
            const bool risk=b.object==Patrol || b.object==Cone || b.object==Spark;
            // High rings show the route over an obstacle. Offset rings on
            // moving cars are fixed in the air so they mark the centre line.
            c.props[c.items++]={mid,b.y-(risk?136:44),Donut,c.donuts++};
            if(b.object==Flag) c.props[c.items++]={x+105,b.y,Flag,++flags};
            if(risk)
            {
                const int h=b.object==Spark?81:(b.object==Patrol?24:19);
                c.props[c.items++]={mid,b.y-h,b.object,0};
            }
        }
        x+=b.w;
    }
    // Optional upper path over long lanes. Append after the main route so
    // the simple bot can navigate the same principal route with any hero.
    for(std::size_t i=0;i<N;++i)
    {
        const Beat& b=sequence[i];
        if(b.kind==Road && b.w>=600 && b.object!=Goal && c.donuts<MaxDonuts)
        {
            const int left=c.floors[i].x+80;
            c.floors[c.count++]={left,b.y-112,b.w-160,Ledge};
            c.props[c.items++]={left+62,b.y-158,Donut,c.donuts++};
        }
    }
    return c;
}
inline constexpr Course School=Build({
    StartLane,Lane(550,570,Cone),StepUp(250,510),StepUp(230,460),Lane(375),Rest(),
    Lane(550,570,Patrol),Elevator(260,520),StepUp(210,450),Bounce(535),Lane(650,480,Cone,115),
    Rest(),Shuttle(240,545),StepUp(285,475),Lane(550,570,Patrol),End},23);
inline constexpr Course Monorail=Build({
    StartLane,StepUp(230,510),Shuttle(260,470),Lane(550,475,Patrol),Shuttle(260,530,90),Rest(520),
    Elevator(210,495),Shuttle(220,465),StepUp(185,420,88),Lane(625,475,Cone),
    Bounce(510),Shuttle(250,415,120),Rest(480),Lane(550,490,Patrol),StepUp(275,535),Shuttle(235,540),End},24);
inline constexpr Course Plant=Build({
    StartLane,Lane(550,570,Spark),Elevator(240,515),Lane(550,455,Cone),Elevator(255,485),Rest(),
    Lane(550,570,Patrol),Bounce(),Lane(645,455,Spark,95),StepUp(220,420),Elevator(260,470),
    Lane(550,535,Cone),Rest(540),Elevator(230,495),StepUp(210,435),Lane(550,455,Spark),Lane(550,550,Patrol),End},26);
inline constexpr Course Boardwalk=Build({
    StartLane,Bounce(),StepUp(270,435,108),Lane(550,485,Patrol),Shuttle(240,505),Rest(),
    Bounce(),StepUp(265,440,126),Bounce(500),Lane(620,405,Cone,115),StepUp(230,490),
    Shuttle(210,540),Rest(),Lane(550,570,Patrol),Bounce(),Elevator(270,475,108),Lane(550,510,Cone),End},25);
inline constexpr Course Gorge=Build({
    StartLane,StepUp(210,510,93),StepUp(185,450,94),Shuttle(230,435,90),StepUp(190,520,103),Rest(),
    Elevator(220,520),Shuttle(235,485,75),Lane(550,480,Patrol),StepUp(170,450,115),Bounce(500),
    StepUp(235,395,134),Rest(455),StepUp(165,490,115),Elevator(210,485,97),Shuttle(270,510,95),
    Lane(550,550,Cone,96),StepUp(205,500,113),End},25);
inline constexpr Course Detention=Build({
    StartLane,Lane(550,570,Patrol),Lane(550,520,Cone),StepUp(155,460,110),Lane(630,505,Spark),Rest(),
    Elevator(195,515),Lane(550,490,Patrol),Bounce(540),StepUp(235,395,115),Shuttle(195,465,85),
    Lane(550,505,Cone),Rest(),Lane(550,570,Spark),StepUp(180,510,108),Elevator(195,470,90),
    Lane(625,465,Patrol),Bounce(565),StepUp(250,415,132),Lane(550,505,Cone),End},30);
inline constexpr Course LastTrain=Build({
    StartLane,Shuttle(210,535),Shuttle(195,485,90),Lane(550,450,Spark),StepUp(180,455,108),Shuttle(200,490),
    Rest(520),Lane(550,520,Patrol),Shuttle(195,475,98),StepUp(160,420,113),Elevator(200,455),
    Bounce(560),Shuttle(235,445,126),Lane(610,465,Cone),Rest(500),Shuttle(215,445,93),
    Lane(550,455,Patrol),Elevator(175,450),Shuttle(175,505,97),Lane(550,515,Spark),Shuttle(210,545),End},29);
inline constexpr Course Night=Build({
    StartLane,Lane(550,565,Spark),Elevator(210,525,90),Lane(550,510,Patrol),Elevator(185,465),
    Lane(550,425,Spark),Rest(495),Bounce(550),Lane(650,410,Cone,128),Elevator(175,445),
    Lane(550,455,Spark),Shuttle(205,535,105),Lane(550,555,Patrol),Rest(),Elevator(215,515),
    Elevator(190,480),StepUp(160,415,90),Lane(645,455,Spark),Bounce(560),Lane(550,460,Patrol,116),
    Lane(550,540,Cone),End},32);
inline constexpr Course Pandemonium=Build({
    StartLane,Bounce(),StepUp(180,420,140),Bounce(525),Shuttle(235,400,112),Lane(550,455,Patrol),
    Rest(),Lane(550,555,Cone),Bounce(),Elevator(235,435,123),Bounce(545),Lane(625,405,Spark,132),
    Shuttle(185,495,90),Rest(550),Bounce(),StepUp(230,420,143),Lane(550,455,Patrol),StepUp(160,510,116),
    Bounce(545),Shuttle(245,410,122),Lane(550,470,Cone),End},30);
inline constexpr Course Beyond=Build({
    StartLane,StepUp(160,510,115),Shuttle(195,470,90),Elevator(185,440,97),Lane(550,455,Patrol),
    StepUp(150,515,125),Rest(),Bounce(),StepUp(195,425,155),StepUp(160,380,107),
    Shuttle(180,455,105),Lane(630,495,Spark),Elevator(200,470,110),Bounce(565),
    StepUp(240,420,162),Rest(480),Lane(550,495,Cone),Shuttle(160,460,101),StepUp(145,405,104),
    Elevator(175,455,97),Shuttle(200,505,104),Lane(550,550,Patrol,94),StepUp(170,490,117),End},30);
// Triangle movement uses only integers in simulation and replay.
inline constexpr int Wave(int tick,int phase,int amplitude,int halfPeriod)
{
    const int period=halfPeriod*2;
    const int t=(Clamp(tick,0,Duration)+phase)%period;
    return amplitude-(Abs(t-halfPeriod)*2*amplitude)/halfPeriod;
}
}
inline const Course& Map(int route)
{
    using namespace Detail;
    static constexpr const Course* courses[]={&School,&Monorail,&Plant,&Boardwalk,&Gorge,
        &Detention,&LastTrain,&Night,&Pandemonium,&Beyond};
    static constexpr Course empty{};
    static_assert(sizeof(courses)/sizeof(*courses)==Routes);
    return IsRoute(route)?*courses[route]:empty;
}
inline Surface Platform(int route,int i,int tick)
{
    const Course& c=Map(route);
    if(i<0 || i>=c.count) return {};
    Surface p=c.floors[i];
    if(p.kind==Lift) p.y+=Detail::Wave(tick,i*13,26,39);
    if(p.kind==Ferry) p.x+=Detail::Wave(tick,i*17,24,43);
    return p;
}
inline Item Prop(int route,int i,int tick)
{
    const Course& c=Map(route);
    if(i<0 || i>=c.items) return {};
    Item p=c.props[i];
    if(p.kind==Patrol) p.x+=Detail::Wave(tick,i*17,49,41);
    if(p.kind==Spark) p.y+=Detail::Wave(tick,i*11,16,32);
    return p;
}
inline int CameraX(const State& s)
{
    if(!IsRoute(s.route)) return 0;
    return Detail::Clamp(s.x,350,Map(s.route).finish-580)-350;
}
inline int Donuts(const State& s)
{
    unsigned int bits=static_cast<unsigned int>(s.mask)&((1u<<Map(s.route).donuts)-1u);
    int n=0;
    while(bits!=0){bits&=bits-1u;++n;}
    return n;
}
inline int Target(int route){return (3*Map(route).donuts+4)/5;}
inline bool Active(const State& s){return IsRoute(s.route) && s.outcome==0;}
inline bool Ended(const State& s){return IsRoute(s.route) && s.outcome!=0;}
inline int Stars(const State& s)
{
    if(s.outcome!=1 || !IsRoute(s.route))return 0;
    return 1+(Donuts(s)>=Target(s.route)?1:0)+(s.tick<=Map(s.route).par?1:0);
}
inline bool Valid(const State& s)
{
    if(!IsRoute(s.route) || !IsHero(s.hero))return false;
    const Course& c=Map(s.route);
    return s.tick>=0 && s.tick<=Duration && s.x>=0 && s.x<=c.finish+40 && s.y>=0 && s.y<=768 &&
        s.vx>=-25 && s.vx<=25 && s.vy>=-32 && s.vy<=32 && (s.face==1 || s.face==-1) &&
        s.hp>=0 && s.hp<=4 && s.checkpoint>=0 && s.checkpoint<=2 &&
        s.mask>=0 && s.mask<(1<<c.donuts) && s.score>=0 && s.score<=MaxScore &&
        s.outcome>=-1 && s.outcome<=1 && s.active>=0 && s.active<=255 && s.cooldown>=0 &&
        s.cooldown<=255 && s.invuln>=0 && s.invuln<=255 && s.stun>=0 && s.stun<=255 &&
        s.floor>=-1 && s.floor<c.count;
}
inline bool Start(State& s,int route,int hero)
{
    if(!IsRoute(route) || !IsHero(hero))return false;
    s=State{};
    s.route=route;s.hero=hero;s.x=64;s.y=Map(route).floors[0].y;s.floor=0;s.extra=1;
    return true;
}

namespace Detail
{
inline void Respawn(State& s)
{
    const Course& c=Map(s.route);
    int x=64,y=c.floors[0].y;
    for(int i=0;i<c.items;++i)
    {
        const Item& p=c.props[i];
        if(p.kind==Flag && p.id==s.checkpoint) {x=p.x;y=p.y;break;}
    }
    s.x=x;s.y=y;s.vx=0;s.vy=0;s.floor=0;
    for(int i=0;i<c.count;++i)
    {
        const Surface& f=c.floors[i];
        if(f.kind==Road && x>=f.x && x<=f.x+f.w && y==f.y){s.floor=i;break;}
    }
    s.active=0;s.invuln=45;s.extra=1;s.coyote=0;s.buffer=0;
}
inline void Collect(State& s)
{
    const Course& c=Map(s.route);
    // Maggie can crawl below the lowest arc. The forgiving hurt box and
    // larger pickup radius are independent of the animation frame on screen.
    const int height=s.hero==Maggie?43:76;
    for(int i=0;i<c.items;++i)
    {
        const Item p=Prop(s.route,i,s.tick);
        if(p.kind==Flag && p.id>s.checkpoint && s.x>=p.x)
        {
            s.checkpoint=p.id;s.score+=250;
        }
        const int dx=Abs(s.x-p.x);
        if(dx>48)continue;
        if(p.kind==Donut)
        {
            if((s.mask&(1<<p.id))==0 && p.y>=s.y-height-19 && p.y<=s.y+19)
            {
                s.mask|=1<<p.id;
                s.score+=100;
            }
            continue;
        }
        if(p.kind==Flag || p.kind==Goal || s.invuln>0 ||
            (s.active>0 && (s.hero==Homer || s.hero==Maggie)) ||
            (s.stun>0 && (p.kind==Patrol || p.kind==Spark)))continue;
        const int ry=p.kind==Patrol?22:(p.kind==Spark?17:18);
        const int rx=p.kind==Patrol?43:35;
        if(dx<rx && s.y>p.y-ry && s.y-height<p.y+ry)
        {
            --s.hp;s.invuln=45;
            if(s.hp==0) {s.outcome=-1;return;}
        }
    }
}
}
inline void Step(State& s,Input input)
{
    using namespace Detail;
    if(!Active(s) || !Valid(s))return;
    if(s.tick>=Duration || s.hp==0){s.outcome=-1;return;}
    const Course& c=Map(s.route);
    const int bits=input.bits&(Left|Right|Jump|Power);
    const int pressed=bits&~s.held;
    s.held=bits;
    if(IsHero(input.hero) && input.hero!=s.hero)
    {
        s.hero=input.hero;s.active=0; // no cooldown or mid-air jump refresh
    }
    if(s.active>0)--s.active;
    if(s.invuln>0)--s.invuln;
    if(s.stun>0)--s.stun;
    if(s.cooldown>0)--s.cooldown;
    const int previous=s.tick++;
    const int oldY=s.y;
    const bool grounded=s.floor>=0;
    if(grounded)
    {
        const Surface a=Platform(s.route,s.floor,previous),b=Platform(s.route,s.floor,s.tick);
        s.x+=b.x-a.x;s.y+=b.y-a.y;
        s.coyote=4;s.extra=1;
    }
    else if(s.coyote>0)--s.coyote;
    const int dir=((bits&Right)?1:0)-((bits&Left)?1:0);
    if(dir!=0 && !(s.hero==Homer && s.active>0))s.face=dir;
    if(pressed&Jump)s.buffer=4;
    else if(s.buffer>0)--s.buffer;
    if(s.buffer>0 && s.coyote>0)
    {
        s.vy=-24;s.buffer=0;s.coyote=0;
    }
    else if(s.hero==Bart && !grounded && !s.coyote && s.extra && (pressed&(Jump|Power)))
    {
        s.vy=-23;s.buffer=0;s.extra=0;s.active=8;
    }
    if((pressed&Power) && s.cooldown==0)
    {
        if(s.hero==Homer){s.active=7;s.cooldown=45;}
        if(s.hero==Lisa){s.active=12;s.cooldown=135;s.stun=90;}
        if(s.hero==Maggie){s.active=60;s.cooldown=120;}
    }
    const bool dash=s.hero==Homer && s.active>0;
    s.vx=dash?s.face*25:Approach(s.vx,dir*11,dir==0?5:4);
    s.x=Clamp(s.x+s.vx,30,c.finish+40);
    s.vy=Clamp(s.vy+2,-32,30);
    if(s.hero==Marge && !grounded && (bits&Power) && s.vy>0)
    {
        s.vy=Clamp(s.vy,0,3);s.active=2;
    }
    if(dash && !grounded && s.vy>0)s.vy=0;
    s.y+=s.vy;
    if(s.y<180){s.y=180;s.vy=0;}
    s.floor=-1;
    if(s.vy>=0)
    {
        for(int i=0;i<c.count;++i)
        {
            const Surface f=Platform(s.route,i,s.tick);
            // All ledges are one-way. Test both endpoints of a moving
            // platform, so a rising lift cannot tunnel through a runner.
            if(s.x<f.x-8 || s.x>f.x+f.w+8 || s.y<f.y || oldY>Platform(s.route,i,previous).y)continue;
            s.floor=i;s.vy=0;s.y=f.y;s.extra=1;
        }
        if(s.floor>=0 && c.floors[s.floor].kind==Spring)
        {
            s.vy=-31;s.floor=-1;s.coyote=0;s.buffer=0;
        }
    }
    if(s.y>706)
    {
        if(--s.hp==0)s.outcome=-1;
        else Respawn(s);
    }
    else Collect(s);
    if(s.outcome==0 && s.x>=c.finish && s.floor>=0)
    {
        s.outcome=1;
        s.score+=1000+s.hp*100+(Duration-s.tick)/3+Stars(s)*250;
    }
    if(s.outcome==0 && s.tick==Duration)s.outcome=-1;
}

// The bot supplies the same button transitions as a player. No warps,
// geometry overrides, pickups, damage exceptions or special score rules.
inline Input Bot(const State& s)
{
    if(!Active(s) || !Valid(s))return {};
    Input action{Right,-1};
    const Course& c=Map(s.route);
    if(s.floor<0)
    {
        // On the long, hazard-free landing apron Bart takes a second hop
        // and Marge floats down. Both still have to land to finish.
        if(s.x>c.finish-360 && s.x<c.finish-146 && s.vy>0 &&
           ((s.hero==Bart && s.extra) || (s.hero==Marge && s.y<490)))action.bits|=Power;
        return action;
    }
    if(s.hero==Homer && s.floor==0 && !s.cooldown)action.bits|=Power;
    const Surface f=Platform(s.route,s.floor,s.tick);
    const int edge=f.x+f.w-s.x;
    if(edge<=53 && s.x<c.finish-100)action.bits|=Jump;
    for(int i=0;i<c.items;++i)
    {
        const Item p=Prop(s.route,i,s.tick);
        if(p.kind!=Patrol && p.kind!=Cone && p.kind!=Spark)continue;
        const int ahead=p.x-s.x;
        if(ahead<=0 || ahead>135 || p.x>f.x+f.w || p.y<f.y-110)continue;
        if(!s.cooldown && (s.hero==Lisa || s.hero==Maggie))action.bits|=Power;
        if(ahead<=120)action.bits|=Jump;
    }
    return action;
}
}
