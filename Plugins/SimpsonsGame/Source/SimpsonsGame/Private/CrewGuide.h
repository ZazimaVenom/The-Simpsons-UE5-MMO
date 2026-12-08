#pragma once
#include "DreamTown.h"
#include "NightCanvas.h"
#include <string>
#include <cmath>

namespace BlockParty
{
using Surface=AfterDarkDraw::Canvas;
using std::to_string;
constexpr unsigned ink=0x0D102A, deep=0x171B40, panel=0x232B59, steel=0x394674, gold=0xFFDF3E,
    cream=0xFFF9ED, pink=0xFF93B7, mint=0x83ECDC, pale=0xC1CDEE;
constexpr int Back=10, Train=11;
struct Area
{
    float x,y,w,h;
    constexpr bool Has(float px,float py) const {return x<=px && px<x+w && y<=py && py<y+h;}
};
inline constexpr Area Bounds(int id)
{
    if (id==Back) return {1079,17,174,49};
    if (id==Train) return {877,589,356,63};
    return DreamTown::IsRole(id)?Area{26.f+164*(id%5),436.f+120*(id/5),152,109}:Area{};
}
inline constexpr int Hit(float x,float y)
{
    for (int i=0;i<=Train;++i) if(Bounds(i).Has(x,y))return i;
    return -1;
}
inline void Sprite(Surface& c,int id,int frame,float x,float foot,float d,bool flip=false)
{
    if(!DreamTown::IsRole(id)) return;
    const float w=id==0?d*.6875f:d;
    if(id<3) c.image(11+id,x-w*.5f,foot-d,w,d,0,0,1,1,0,1,flip);
    else c.image(9,x-d*.5f,foot-d*.94f,d,d,(frame+.004f)/8.f,(id-3+.004f)/7.f,.992f/8,.992f/7,0,1,flip);
}
inline void Draw(Surface& c,const DreamTown::Town& t,int selected,float time,int hover=-1,int pressed=-1)
{
    const int r=DreamTown::IsRole(selected)?selected:0;
    const auto& info=DreamTown::Roster[r];
    c.box(0,0,1280,720,deep);
    c.box(0,0,1280,82,ink);
    c.text(28,13,475,55,"SPRINGFIELD CREW",35,gold,0);
    const int distinct=DreamTown::CrewDiversity(t);
    c.text(540,14,221,54,(to_string(distinct)+" / 10 roles").c_str(),23,mint,2);
    c.text(781,14,264,54,("+$"+to_string(DreamTown::CrewBonus(t))+" per payout").c_str(),21,cream,2);
    const auto button=[&](int id,const char* label,unsigned color)
    {
        auto b=Bounds(id);
        c.box(b.x,b.y+4,b.w,b.h,ink,1,10);
        if(id==pressed && id==hover) b.y+=3;
        c.box(b.x,b.y,b.w,b.h,id==hover?cream:color,1,10);
        c.text(b.x+8,b.y,b.w-16,b.h,label,id==Train?21:18,ink);
    };
    button(Back,"C    MY TOWN",pink);
    c.box(22,96,816,326,ink,1,10);
    c.clip(26,100,808,318);
    c.image(10,26,100,808,318,0,.08f,1,.787f,0,1,false);
    const float cycle=std::fmod(time,5.f);
    const bool acting=cycle>2.4f && cycle<3.45f;
    const bool waving=cycle>=3.45f && cycle<4.45f;
    const int stride=1+(int(time*7)%4);
    const float x=cycle<2.4f?218.f+cycle*66.f:cycle<4.45f?376.4f:376.4f+(cycle-4.45f)*66.f;
    // A smooth, reversing sidewalk lap keeps a change of selection legible.
    const float step=std::sin(time*1.256637f);
    const float px=acting||waving?376.4f:cycle>=4.45f?376.4f-(cycle-4.45f)*288.f:x;
    for(int j=0;j<2;++j)
    {
        const int k=(r+1+3*j)%10;
        const float at=564.f+143*j+10*std::sin(time*2+j);
        c.box(at-43,357,86,11,ink,.25f,6);
        Sprite(c,k,j==1?stride:0,at,361+2*std::sin(time*5+j),123,true);
    }
    c.box(px-77,380,154,15,ink,.31f,8);
    Sprite(c,r,acting?5:waving?6:stride,px,386+3*std::sin(time*7),239,cycle>=4.45f);
    if(acting || waving)
    {
        const float pop=std::sin((cycle-2.4f)*1.5f);
        c.box(473,149-7*pop,315,66,ink,.93f,18);
        c.text(485,152-7*pop,291,60,info.ability,27,waving?mint:gold);
        for(int j=0;j<3;++j) c.icon(j==1?27:24,517+j*76.f,244+8*std::sin(time*6+j),35,22*step);
    }
    c.box(40,114,146,37,ink,.94f,14);
    c.text(40,114,146,37,"CREW GUIDE",16,mint);
    c.unclip();
    for(int i=0;i<10;++i)
    {
        const auto a=Bounds(i);
        const bool on=r==i;
        c.box(a.x,a.y,a.w,a.h,on?gold:hover==i?mint:steel,1,12);
        c.box(a.x+3,a.y+3,a.w-6,a.h-6,on?0x363054:panel,1,9);
        Sprite(c,i,on?stride:0,a.x+70,a.y+78,80);
        c.box(a.x+107,a.y+10,35,25,t.training[i]?pink:t.crew[i]?mint:ink,1,9);
        c.text(a.x+108,a.y+10,33,25,t.training[i]?(to_string(t.training[i])+"s").c_str():to_string(t.crew[i]).c_str(),14,t.training[i]||t.crew[i]?ink:pale);
        c.text(a.x+4,a.y+78,a.w-8,26,DreamTown::CrewName(i),17,on?gold:cream);
    }
    c.box(854,97,401,577,panel,1,16);
    c.text(878,117,351,24,("RAID KEY   "+to_string((r+1)%10)).c_str(),16,mint,0);
    c.text(875,144,357,56,info.name,39,cream,0);
    c.text(877,205,353,35,info.ability,24,gold,0);
    const std::string explanation=info.description;
    const auto split=explanation.size()>34?explanation.rfind(' ',32):std::string::npos;
    c.text(878,252,352,26,explanation.substr(0,split).c_str(),19,pale,0);
    if(split!=std::string::npos)c.text(878,278,352,26,explanation.substr(split+1).c_str(),19,pale,0);
    c.box(878,319,351,2,steel);
    c.text(878,337,350,24,"TRAINING VENUE",15,mint,0);
    c.text(878,365,351,34,DreamTown::Name(info.venue),23,cream,0);
    const int n=DreamTown::Grade(t,info.venue);
    c.text(878,404,352,27,n?("Level "+to_string(n)+"    /    "+to_string(DreamTown::TrainTime(t,r))+" seconds").c_str():"Build the venue to start training.",17,n?pale:pink,0);
    c.box(877,454,356,60,ink,1,9);
    c.text(893,458,324,52,("$"+to_string(info.cash)+"   +   "+to_string(info.donuts)+(info.donuts==1?" donut":" donuts")).c_str(),23,gold,0);
    c.text(878,530,351,37,(to_string(t.crew[r])+" ready"+(t.training[r]?"     /     "+to_string(t.training[r])+"s in class":"")).c_str(),21,mint,0);
    button(Train,"ENTER    OPEN TRAINING",gold);
    c.text(28,680,1224,30,"Left / Right to browse     |     Keep 5, 8 or 10 different roles ready for an extra $5, $10 or $15 each payout.",17,pale);
}
}
