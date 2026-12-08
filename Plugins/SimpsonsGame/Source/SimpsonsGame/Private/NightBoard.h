#pragma once
#include "NightPlay.h"
#include <string>

// One logical coordinate space for card layout, pointer targets and gameplay.
// No engine calls here. The host is the only source of scores and inventory.
namespace AfterDarkDraw
{
struct View
{
    AfterDark::State s{};
    int selected=0, best[7]{}, plays[7]{}, leaders[7]{}, tickets=0, pending=0, total=0, earned=0, hover=-1, pressed=-1;
    std::string champions[7]{}, notice;
    float time=0, lead=0;
    bool busy=false, confirm=false;
};
enum Action { NoAction=-1, Card=0, Start=7, Leave=8, Browse=9, Quit=10, Resume=11, Pad=12 };
struct Area
{
    float x,y,w,h;
    bool has(float a,float b) const { return a>=x && b>=y && a<x+w && b<y+h; }
};
inline Area Bounds(int id,int mode=-1)
{
    if(id>=0 && id<6) return {28.f+293*(id%3),101.f+220*(id/3),277,203};
    if(id==6) return {28,542,863,90};
    if(id>=Pad && id<Pad+4)
    {
        const int n=mode==0?3:4;
        if(id-Pad<n) return {25.f+888.f/n*(id-Pad),600,888.f/n-8,77};
    }
    switch(id)
    {
        case Start: return {933,579,303,62};
        case Leave: return {1093,20,161,49};
        case Browse: return {933,507,303,52};
        case Quit: return {651,396,219,55};
        case Resume: return {410,396,219,55};
        default: return {};
    }
}
inline int Hit(const View& v,float x,float y)
{
    if(v.busy) return NoAction;
    if(AfterDark::Active(v.s) && v.confirm)
        return Bounds(Quit).has(x,y)?Quit:Bounds(Resume).has(x,y)?Resume:NoAction;
    if(Bounds(Leave).has(x,y)) return Leave;
    if(AfterDark::Active(v.s))
    {
        for(int i=0;i<4;++i) if(Bounds(Pad+i,AfterDark::Mode(v.s)).has(x,y)) return Pad+i;
    }
    else
    {
        if(Bounds(Start).has(x,y)) return Start;
        if(AfterDark::Ended(v.s)) return Bounds(Browse).has(x,y)?Browse:NoAction;
        for(int i=0;i<7;++i) if(Bounds(i).has(x,y)) return i;
    }
    return NoAction;
}
namespace Marquee
{
using std::to_string;
constexpr unsigned ink=0x100F29, dark=0x191739, panel=0x272456, chalk=0xFFFAEA,
    lemon=0xFFE044, rose=0xFF8DBB, ice=0x66F0DA, mauve=0xBAAAFF, haze=0xC7C7EF;
constexpr unsigned palette[]={ice,rose,lemon,0xB99BFF};
constexpr int hero[]={0,3,1,1,4,2}, prop[]={0,22,29,13,16,21,26};
constexpr const char* subtitle[]={"SKATE","RHYTHM","KITCHEN","PUZZLE","RESCUE","MEMORY","MARATHON"};
constexpr const char* tips[][2]={
    {"Jump chimneys, duck pigeons","and trick on ramps."},
    {"Tap the matching key when","a note reaches its ring."},
    {"Follow each order from left","to right. Finish every topping."},
    {"Drive over snow. Clear the","whole block for a bonus."},
    {"Grab a passenger, then fly","to the pad and drop them off."},
    {"Watch the lights, then play","the same sequence back."},
    {"Six games, 15 seconds each.","Keep your streak going!"}};
inline void Button(Canvas& c,const View& v,int id,const char* title,unsigned col)
{
    const auto r=Bounds(id);
    const bool hot=v.hover==id && !v.busy;
    const float y=r.y+((hot && v.pressed==id)?3:0);
    c.box(r.x,r.y+4,r.w,r.h,0x080B20,1,12);
    c.box(r.x,y,r.w,r.h,hot?chalk:col,v.busy?.42f:1,12);
    c.text(r.x+8,y,r.w-16,r.h,title,id==Start?23:17,ink);
}
inline void Rating(Canvas& c,float x,float y,float d,int n,float t)
{
    for(int i=0;i<3;++i)
        c.icon(24,x+(i-1)*d,y,d*.94f,i<n?6*std::sin(t*3+i):0.f,i<n?1.f:.25f);
}
inline void Cards(Canvas& c,const View& v,int g)
{
    for(int i=0;i<=6;++i)
    {
        const Area r=Bounds(i);
        const bool chosen=g==i, hot=v.hover==i;
        const unsigned colour=chosen?lemon:hot?ice:0x47437A;
        const float x=r.x,y=r.y, t=v.time;
        const int n=AfterDark::Stars(i,v.best[i]);
        c.box(x-3,y,r.w+6,r.h+8,0x080B20,1,14);
        c.box(x-3,y-3,r.w+6,r.h+6,colour,1,14);
        c.box(x+1,y+1,r.w-2,r.h-2,chosen?0x3A2857:dark,1,10);
        if(i==6)
        {
            c.icon(26,x+56,y+45,80,4*std::sin(t*2));
            c.text(x+112,y+7,325,41,AfterDark::Name(i),32,chosen?lemon:chalk,0);
            c.text(x+113,y+48,307,27,"90 SEC    /    SIX GAMES IN ONE",16,ice,0);
            for(int j=0;j<6;++j) c.icon(prop[j],x+443+46*j,y+45+4*std::sin(t*3+j),48);
            Rating(c,x+780,y+45,39,n,t);
            continue;
        }
        c.clip(x+4,y+4,269,143);
        c.scene(i,x+4,y+2,269,150);
        const float lift=chosen || hot ? 4*std::sin(t*3+i):0;
        c.pose(hero[i],chosen?10:(int(t*2+i)%8==1?1:0),x+116,y+83+lift,145);
        c.icon(prop[i],x+200,y+99-lift,78,7*std::sin(t*2+i));
        c.unclip();
        c.box(x+12,y+12,100,24,ink,.91f,10);
        c.text(x+17,y+12,90,24,subtitle[i],13,ice);
        if(chosen) c.icon(39,x+249,y+26,36);
        c.text(x+12,y+149,166,48,AfterDark::Name(i),20,chosen?lemon:chalk,0);
        Rating(c,x+226,y+173,25,n,t);
    }
    c.text(30,651,856,36,v.notice.empty()?"Choose an event with Left / Right or click a poster.    Enter to play.    Every game is free.":v.notice.c_str(),17,
        v.notice.empty()?haze:lemon);
}
inline void Leader(Canvas& c,const View& v,int g,float y)
{
    c.box(934,y,301,76,ink,1,13);
    c.icon(26,967,y+38,48);
    c.text(998,y+9,222,22,"ONLINE RECORD",14,ice,0);
    if(v.leaders[g]>0)
    {
        c.text(998,y+32,141,31,v.champions[g].c_str(),18,chalk,0);
        c.text(1142,y+32,79,31,to_string(v.leaders[g]).c_str(),18,lemon,2);
    }
    else c.text(998,y+32,222,31,"Set the first score",18,chalk,0);
}
inline void Goals(Canvas& c,int g,int score,float y)
{
    for(int i=0;i<3;++i)
    {
        const int target=AfterDark::Target(g,i+1);
        const float x=934+i*103.f;
        c.box(x,y,95,69,ink,1,9);
        c.icon(24,x+47,y+21,34,0,score>=target?1:.32f);
        c.text(x,y+38,95,25,to_string(target).c_str(),18,score>=target?lemon:chalk);
    }
}
inline void Lobby(Canvas& c,const View& v,int g)
{
    Cards(c,v,g);
    c.text(934,114,222,23,subtitle[g],16,ice,0);
    c.text(1120,114,115,23,g==6?"90 SEC":"45 SEC",16,rose,2);
    c.text(933,139,303,48,AfterDark::Name(g),32,chalk,0);
    for(int i=0;i<2;++i) c.text(934,194+i*25.f,301,25,tips[g][i],19,haze,0);
    c.text(934,259,190,26,("Best  "+to_string(v.best[g])).c_str(),18,lemon,0);
    c.text(1119,259,116,26,(to_string(v.plays[g])+(v.plays[g]==1?" play":" plays")).c_str(),16,haze,2);
    Goals(c,g,v.best[g],295);
    Leader(c,v,g,376);
    c.text(934,469,301,23,"+8 tickets per new star",18,lemon,0);
    c.box(934,508,301,7,ink,1,3);
    c.box(934,508,301*v.total/21.f,7,ice,1,3);
    const char* next=v.total<6?"6 stars    +$5 per town payout":v.total<12?"12 stars    +1 crew capacity":
        v.total<18?"18 stars    +25 bonus tickets":v.total<21?"21 stars    +50 bonus tickets":"All star rewards collected!";
    c.text(934,524,301,34,next,17,chalk,0);
    Button(c,v,Start,v.busy?"Opening...":"ENTER     PLAY",lemon);
    c.text(934,649,301,28,v.pending?"Spend to collect held tickets":"Shop in town or Krustyland",15,haze);
}
inline void Game(Canvas& c,const View& v,int g)
{
    const auto& s=v.s;
    const int m=AfterDark::Mode(s);
    const int left=AfterDark::Duration(g)-s.tick;
    c.box(21,91,888,498,0x7057A4,1,6);
    c.clip(25,95,880,490);
    c.ox=25;c.oy=95;
    AfterDarkDraw::Play(c,s,v.time,v.lead);
    c.ox=c.oy=0;
    c.unclip();
    const int n=m==0?3:4;
    for(int i=0;i<n;++i)
    {
        auto r=Bounds(Pad+i,m);
        if(v.pressed==Pad+i) r.y+=3;
        c.box(r.x,r.y+4,r.w,r.h,0x080B20,1,12);
        const bool flash=s.flash>0 && s.data[22]==i+1;
        c.box(r.x,r.y,r.w,r.h,flash?(s.feedback==2?0xFF6079:chalk):(v.hover==Pad+i?chalk:palette[i]),1,12);
        c.box(r.x+13,r.y+16,45,45,ink,1,11);
        c.text(r.x+13,r.y+16,45,45,to_string(i+1).c_str(),26,chalk);
        c.text(r.x+67,r.y,r.w-79,r.h,AfterDark::Key(m,i),23,ink);
    }
    c.text(25,684,880,26,m==0?"Tap a button or press 1 to 3.     Up to jump    /    Down to duck    /    Right to trick":
        m==4?"Tap a button or press 1 to 4.     Left and Right to move    /    Up to grab    /    Down to drop":
        "Tap a button or press 1 to 4.     Arrow keys from left to right     Left    Up    Down    Right",15,haze);
    c.text(934,113,173,28,g==6?("ACT  "+to_string(m+1)+" / 6").c_str():subtitle[m],16,ice,0);
    c.text(1110,109,123,35,(to_string((left+19)/20)+" s").c_str(),25,left<=100?rose:chalk,2);
    c.box(934,154,300,8,ink);
    c.box(934,154,300.f*left/AfterDark::Duration(g),8,left<=100?rose:ice);
    c.text(934,184,300,24,"SCORE",16,haze,0);
    c.text(931,207,304,66,to_string(s.score).c_str(),58,lemon,0);
    Goals(c,g,s.score,286);
    c.text(934,368,143,29,("Streak  "+to_string(s.combo)).c_str(),19,ice,0);
    c.text(1077,368,158,29,("Best  "+to_string(v.best[g])).c_str(),17,haze,2);
    c.box(934,415,301,2,0x514A80);
    c.text(934,435,301,34,AfterDark::Name(m),23,chalk,0);
    for(int i=0;i<2;++i) c.text(934,479+25.f*i,301,25,tips[m][i],19,haze,0);
    if(g==6)
    {
        c.text(934,566,301,27,m<5?"UP NEXT":"FINAL ACT",16,rose,0);
        c.text(934,597,301,36,m<5?AfterDark::Name(m+1):"Finish strong!",22,chalk,0);
        c.box(934,650,300,6,ink);
        c.box(934,650,300.f*(AfterDark::ActTicks-AfterDark::LocalTick(s))/AfterDark::ActTicks,6,rose);
    }
    else c.icon(prop[m],1084,605,115,6*std::sin(v.time*3));
}
inline void Result(Canvas& c,const View& v,int g)
{
    const int n=AfterDark::Stars(v.s);
    c.scene(g==6?1:g,25,95,877,490);
    c.box(25,95,877,490,ink,.51f);
    for(int i=0;i<14;++i)
    {
        const float a=i*2.4f+v.time*.4f;
        c.icon(37,461+350*std::cos(a),333+191*std::sin(a),44+9*std::sin(a*5),a*40,.82f);
    }
    c.box(198,156,529,366,ink,.94f,28);
    c.text(218,178,489,43,n==3?"Springfield superstar!":n?"That's a wrap!":"That's a rehearsal!",32,chalk);
    Rating(c,463,283,95,n,v.time);
    c.text(223,334,480,87,to_string(v.s.score).c_str(),76,lemon);
    c.text(219,433,489,54,v.earned?("+"+to_string(v.earned)+" tickets").c_str():"Beat a new star target to earn tickets",26,ice);
    c.text(27,612,876,46,("Hits  "+to_string(v.s.hits)+"      Misses  "+to_string(v.s.misses)+"      Longest streak  "+to_string(v.s.bestCombo)).c_str(),22,chalk);
    c.text(934,117,301,31,"PERSONAL BEST",17,ice,0);
    c.text(932,152,303,64,to_string(v.best[g]).c_str(),54,chalk,0);
    Goals(c,g,v.best[g],235);
    Leader(c,v,g,327);
    c.text(934,421,301,45,("Your stars    "+to_string(v.total)+" / 21").c_str(),22,lemon);
    Button(c,v,Browse,"CHOOSE EVENT",ice);
    Button(c,v,Start,"ENTER     RETRY",lemon);
}
}
inline void Board(Canvas& c,const View& v)
{
    using namespace Marquee;
    const bool running=AfterDark::Active(v.s), done=AfterDark::Ended(v.s);
    const int g=running || done?v.s.game:(AfterDark::IsGame(v.selected)?v.selected:0);
    c.box(0,0,1280,720,ink);
    c.box(0,0,1280,83,0x221B4B);
    c.box(0,81,1280,2,0x7654A0);
    c.icon(28,56,41,66,90*v.time);
    c.text(106,8,545,24,"S P R I N G F I E L D    /    A F T E R   D A R K",14,rose,0);
    c.text(105,30,526,43,(running||done)?AfterDark::Name(g):"Tonight's lineup",36,chalk,0);
    c.icon(24,700,42,44,6*std::sin(v.time*3));
    c.text(729,16,123,50,(to_string(v.total)+" / 21").c_str(),25,lemon,0);
    c.icon(25,891,42,54,-8);
    c.text(927,v.pending?10.f:17.f,143,v.pending?33.f:49.f,(to_string(v.tickets)+" tickets").c_str(),21,chalk,0);
    if(v.pending) c.text(927,42,143,25,(to_string(v.pending)+" held for you").c_str(),15,ice,0);
    Button(c,v,Leave,running?"ESC   END":"T   MY TOWN",rose);
    c.box(916,95,339,593,panel,1,17);
    if(running) Game(c,v,g);
    else if(done) Result(c,v,g);
    else Lobby(c,v,g);
    if(v.confirm && running)
    {
        c.box(0,0,1280,720,ink,.81f);
        c.box(365,241,550,252,mauve,1,22);
        c.box(369,245,542,244,dark,1,19);
        c.text(393,268,494,51,"End this round?",33,chalk);
        c.text(393,322,494,27,"Your score and tickets for this run will be lost.",18,haze);
        c.text(393,350,494,25,"The clock keeps running.",16,rose);
        Button(c,v,Resume,"ESC   KEEP PLAYING",ice);
        Button(c,v,Quit,"ENTER   END ROUND",rose);
    }
}
}
