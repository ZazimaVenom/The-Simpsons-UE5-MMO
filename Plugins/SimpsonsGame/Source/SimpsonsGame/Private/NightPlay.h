#pragma once
#include "NightSim.h"
#include "NightCanvas.h"
#include <cmath>
#include <cstdio>

// 880 x 490 local space. Only visible public state selects targets and actions.
// Local animation moves the scenery independently of dropped network frames.
namespace AfterDarkDraw
{
namespace PlayDetail
{
using State=AfterDark::State;
constexpr unsigned Ink=0x140F30, Violet=0x292059, Pearl=0xFFFCE8, Gold=0xFFDD32;
constexpr unsigned Ice=0x64F8DB, Bubble=0xFF89B2, Red=0xFF5973, Dim=0xBDC0E5;
constexpr unsigned Notes[4]={Ice,Bubble,Gold,0xBD9BFF};
constexpr float Pi=3.14159265f;
inline float Cap(float x,float lo,float hi) {return x<lo ? lo : x>hi ? hi : x;}
inline float Beat(float x){return .5f+.5f*std::sin(x);}
inline float Loop(float x){return x-std::floor(x);}
inline float Flash(const State& s){return Cap(float(s.flash)/7.f,0,1);}
inline int Stand(float t){return int(Loop(t*1.1f)*2);}
inline float Timer(int a,int b){return b>0 ? Cap(float(a)/float(b),0,1) : 0.f;}

template<class C> inline void Pill(C& c,float x,float y,float w,float h,unsigned col,float opacity=1.f)
{
    const float r=h*.5f;
    c.box(x+r,y,w-h,h,col,opacity);
    c.disc(x+r,y+r,r,col,opacity);
    c.disc(x+w-r,y+r,r,col,opacity);
}

template<class C> inline void Label(C& c,float x,float y,float w,const char* name,unsigned color)
{
    Pill(c,x,y+3,w,40,Ink,.60f);
    Pill(c,x,y,w,40,Ink);
    Pill(c,x+3,y+3,w-6,34,color);
    c.text(x+10,y+1,w-20,37,name,16,Ink);
}

template<class C> inline void Dial(C& c,float x,float y,float w,float progress,unsigned color)
{
    c.box(x,y,w,14,Ink);
    c.box(x+3,y+3,w-6,8,0x4E4672);
    const float width=(w-6)*progress;
    if (width>.1f)
    {
        c.box(x+3,y+3,width,8,progress<.2f ? Red : color);
        c.box(x+3,y+3,width,2,Pearl,.54f);
    }
}

template<class C> inline void Stars(C& c,float x,float y,float power,float radius)
{
    if (power<=0.f) return;
    for(int i=0;i<5;++i)
    {
        const float a=2*Pi*float(i)/5.f-.92f, r=(1.f-.65f*power)*radius;
        c.icon(24,x+std::cos(a)*r,y+std::sin(a)*r,11+16*power,45*power+float(i*45),power);
    }
}

template<class C> inline void PaintSkate(C& c,const State& s,float t,float lead)
{
    const int* d=s.data;
    const int need=d[0], action=d[2];
    const float dist=Cap(float(d[1])-lead,0,40);
    const float focus=200.f+(dist-6.f)*17.5f;
    const bool committed=action!=0, correct=action==need+1;
    const bool live=!committed && d[1]<=18;
    const float f=Flash(s), light=Beat(t*10);
    const float scrolling=(float(AfterDark::LocalTick(s))+lead)*17.5f;
    // Scrolling roof cap, parapet and tiled eight-storey facade.
    c.box(0,375,880,115,Ink);
    c.box(0,379,880,18,0xEE9E75);
    c.box(0,380,880,4,0xFFEEAC);
    c.box(0,400,880,90,0x763664);
    c.box(0,400,880,12,0x421E54);
    for(int i=0;i<7;++i)
    {
        const float x=148.f*float(i)-148.f*Loop(scrolling/148.f);
        if(x>0.f && x<877.f) c.box(x,379,3,19,0x7D3955);
        const float from=Cap(x+21.f,0,880), to=Cap(x+125.f,0,880);
        if(to-from<11.f) continue;
        c.box(from,422,to-from,68,Ink);
        c.box(from+4.f,426,to-from-8.f,64,0x3F3468);
        c.box(from+4.f,430,to-from-8.f,4,0x9C73BD);
        if (x>1 && x<755) c.box(x+61,432,6,58,Ink);
    }
    if(!committed)
    {
        c.box(95,379,315,17,live ? Ice : Gold,.78f);
        for(int i=0;i<5;++i)
            c.line(105.f+62*i,394,121.f+62*i,381,4,Ink,.5f);
    }
    // One prompt anchored at the roofline. Its timing cursor matches the
    // horizontal projection of the sprite and the full server input window.
    const unsigned signal=committed ? (correct?Ice:Bubble) : live?Ice:Gold;
    Pill(c,186,430,508,40,Ink);
    c.box(216,448,448,5,0x70679D);
    c.box(216,445,202,11,Ice);
    c.box(280,438,4,24,Ink);
    const float marker=216+11.2f*dist;
    c.disc(marker,450,11,Ink);
    c.disc(marker,450,7,signal);
    const int kind=need==1 ? 2 : need==2 ? 3 : 1;
    const float size=need==1 ? 100.f : need==2 ? 128.f : 104.f;
    const float y=need==1 ? 268.f+4.f*std::sin(t*10) : need==2 ? 324.f : 330.f;
    c.icon(kind,focus,y,size,need==1 ? 6.f*std::sin(t*12) : 0.f);
    const float jump=committed ? std::sin(Pi*Cap(dist/15.f,0,1)) : 0.f;
    const float up=(action==1 ? 147.f : action==3 ? 114.f : 0.f)*jump;
    const float lean=action==2 ? 27.f : 0.f;
    const float ground=354.f-up+2.f*std::sin(t*10.f);
    const float wheel=action==3 ? 360.f*Cap(1-dist/15.f,0,1) : action==1 ? -10.f*jump : 0.f;
    Pill(c,136+25*jump,365,128-50*jump,11,Ink,.4f);
    for(int i=0;i<3;++i)
    {
        const float k=Loop(t*3.f+i*.25f);
        c.box(100-54*k,ground-6-i*14,17+25*k,3,Pearl,.9f-.7f*k);
    }
    c.icon(0,200,ground+3.f,145.f,wheel);
    c.pose(0,action==1 || action==3 ? 10 : Stand(t),200,ground-66.f+lean*.5f,148.f-lean*1.65f);
    if(action==3) Stars(c,200,ground,.85f*jump,108);
    if(!correct && f>0 && s.feedback==2) c.icon(27,256,ground-122,43,-12,f);
    constexpr const char* upNext[]={"CHIMNEY    /    JUMP","PIGEON    /    DUCK","RAMP    /    TRICK"};
    constexpr const char* rightNow[]={"1     JUMP NOW","2     DUCK NOW","3     TRICK NOW"};
    const int id=need>=0 && need<3 ? need : 0;
    Label(c,299,22,282,committed ? (correct?"NAILED IT!":"NEXT ONE!") :
          live?rightNow[id]:upNext[id],signal);
    if(live)
    {
        const float px=Cap(focus,78,799);
        c.disc(px,y-size*.5f-27,19+2*light,Ink);
        c.disc(px,y-size*.5f-27,16,Ice);
        c.text(px-18,y-size*.5f-45,36,36,need==0?"1":need==1?"2":"3",17,Ink);
    }
}

template<class C> inline void PaintJazz(C& c,const State& s,float t,float lead)
{
    const auto* d=s.data;
    const float f=Flash(s);
    constexpr float x0=349.f, step=136.f;
    constexpr const char* names[]={"1    DO","2    RE","3    MI","4    FA"};
    c.disc(141,340,109,0xE25BE9,.12f);
    Pill(c,64,391,136,14,Ink,.36f);
    c.pose(3,11,140,306+3.f*std::sin(t*6),242);
    for(int i=0;i<3;++i)
    {
        const float k=Loop(.64f*t+.327f*i);
        c.icon(4+(i+1)%4,191.f+46.f*std::sin(2.f*k+i),250.f-173.f*k,35.f+13.f*k,
               11.f*std::sin(k*7.f),.85f*(1-k*k));
    }
    for(int i=0;i<16;++i)
    {
        const float h=9.f+36.f*Beat(t*8.f+i*1.2f)*Beat(t*2.4f+.71f*i);
        c.box(24.f+14.f*i,463-h,10,h,Notes[(i/4)%4],.84f);
    }
    c.box(278,16,550,458,Ink,.91f);
    c.box(278,15,550,5,0xAE64DB);
    for(int i=0;i<4;++i)
    {
        const float x=x0+step*i;
        const bool hit=s.flash>0 && d[22]==i+1;
        const unsigned accent=hit && s.feedback==2 ? Red:Notes[i];
        c.box(x-64,24,128,389,accent,hit?.16f+f*.22f:.10f);
        c.box(x-64,293,128,117,accent,.16f);
        c.box(x-64,293,128,3,accent,.7f);
        c.disc(x,356,36,accent,hit?.6f:.2f);
        c.disc(x,356,31,Ink);
        c.disc(x,356,26,accent,hit?1.f:.4f);
        c.disc(x,356,22,Ink);
        c.box(x-64,418,128,48,accent);
        c.box(x-64,462,128,5,Ink,.24f);
        c.text(x-63,419,126,43,names[i],15,Ink);
        if(hit && s.feedback==1) Stars(c,x,356,f,75);
    }
    for(int row=0;row<5;++row)
        c.line(285,47+59.f*row,820,47+59.f*row,1.5f,Pearl,.13f);
    for(int i=0;i<d[0] && i<4;++i)
    {
        const int lane=d[1+2*i], ticks=d[2+2*i];
        if(lane<0 || lane>3) continue;
        const float x=x0+step*lane;
        const float y=356.f+7.9f*(6.f-Cap(float(ticks)-lead,0,44));
        if (ticks<=13) c.disc(x,y,35.f+3*Beat(t*13.f),Notes[lane],.66f);
        c.icon(4+lane,x,y,66);
    }
    const bool cue=f>0.f && s.feedback!=0;
    Label(c,31,26,202,cue?(s.feedback==1?"IN THE GROOVE!":"OFF BEAT"):"HIT THE RINGS",cue?(s.feedback==1 ? Ice:Bubble):Gold);
}

template<class C> inline void PaintDonut(C& c,const State& s,float t)
{
    const auto* d=s.data;
    const float f=Flash(s);
    const int need=d[0]>=3 && d[0]<=5 ? d[0]:3;
    const int done=d[1]>=0 && d[1]<=need ? d[1]:0;
    const bool good=s.feedback==1 && f>0;
    const unsigned tone=s.feedback==2 && f>0 ? Red:Gold;
    c.pose(1,good?10:Stand(t),145,302+2.f*std::sin(t*3),284);
    // The serving counter sits in front of Homer and behind the plate.
    c.box(0,369,880,121,Ink);
    c.box(0,373,880,50,0xFFC889);
    c.box(0,373,880,5,Pearl);
    c.box(0,423,880,7,0xDB7E67);
    c.box(0,436,880,54,0xA03768);
    c.box(0,436,880,7,0x732554);
    for(int i=0;i<5;++i) c.box(14.f+45*i,448,29,42,Bubble,.54f);
    // The order rail has raised recipe cards. A punched dot means served.
    c.box(252,29,606,142,Ink,.83f);
    c.box(252,24,606,8,0xFFCC78);
    c.box(252,31,606,4,Ink);
    const float start=555.f-57.f*(need-1);
    for(int i=0;i<need;++i)
    {
        const float x=start+114.f*i;
        const bool active=done==i, used=done>i;
        const float y=active ? 45.f-3*Beat(t*8) : 48.f;
        c.box(x-52,y,104,112,Ink);
        c.box(x-48,y+4,96,104,active?tone:used?0x92D3C8:Pearl);
        c.disc(x,y+11,5,Ink);
        c.icon(9+d[4+i],x,y+58,active?81.f:72.f,0,used?.55f:1.f);
        if(used)
        {
            c.disc(x+32,y+89,14,Ink);
            c.line(x+25,y+89,x+30,y+94,4,Ice);
            c.line(x+30,y+94,x+39,y+83,4,Ice);
        }
    }
    // The donut is a plate plus the exact accumulation of toppings served.
    const float center=484.f, h=305.f+3.f*std::sin(t*3.f);
    Pill(c,348,390,272,34,Ink);
    Pill(c,356,394,256,22,Ice);
    const float diameter=223.f+8.f*f;
    c.icon(8,center,h,diameter);
    // Layer from glaze to garnishes even if a recipe starts with cherries.
    // Repeated toppings pulse when served, without hiding earlier details.
    for(int layer=0;layer<4;++layer)
        for(int i=0;i<done;++i)
            if(d[4+i]==layer)
            {
                c.icon(32+layer,center,h,diameter);
                break;
            }
    if(done<need)
    {
        const int next=d[4+done];
        c.disc(738,295,91,Ink);
        c.disc(738,295,86,tone);
        c.disc(738,295,78,0x452758);
        c.icon(9+next,738,295+4*std::sin(t*5),123,-5.f*std::sin(t*3.f));
        Label(c,636,373,204,AfterDark::Key(2,next),tone);
    }
    else c.icon(39,738,295,156+8*Beat(9*t));
    if(good) Stars(c,center,h,f,156.f);
    Label(c,25,43,206,done==0?"NEW ORDER":done==need?"ORDER UP!":"NEXT TOPPING",done==0?Bubble:Ice);
    Dial(c,253,449,604,Timer(d[2],d[3]),Ice);
}

template<class C> inline void PaintPlow(C& c,const State& s,float t)
{
    const auto* d=s.data;
    const float f=Flash(s);
    constexpr float ox=26,oy=44,step=100;
    constexpr int width=AfterDark::Columns, height=AfterDark::Rows;
    c.box(ox-9,oy-9,width*step+18,height*step+23,Ink,.83f);
    c.box(ox-5,oy-5,width*step+10,height*step+10,0x8EE1FF);
    c.box(ox,oy,width*step,height*step,Ink);
    for(int cell=0;cell<width*height;++cell)
    {
        const float x=ox+step*(.5f+float(cell%width)), y=oy+step*(.5f+float(cell/width));
        const bool snow=(d[2+cell/12]&(1<<(cell%12)))!=0;
        const bool active=cell==d[0], bonus=d[4]==cell+1;
        const unsigned color=active ? Gold : snow ? (bonus ? 0xFFEC99:0xB1E4FF) : 0x413F6A;
        c.box(x-48,y-48,96,96,color);
        if(snow)
        {
            c.box(x-48,y-48,96,7,Pearl,.68f);
            c.icon(14,x,y+5,93);
            if(bonus)
            {
                c.disc(x,y-5,30,Ink);
                c.icon(24,x,y-6,60+7*Beat(6*t),9*std::sin(4*t));
            }
        }
        else if(!active)
        {
            c.box(x-48,y+42,96,6,Ink,.26f);
            c.box(x-34,y-2,23,4,Dim,.75f);
            c.box(x+11,y-2,23,4,Dim,.75f);
        }
        else
        {
            c.box(x-42,y-42,84,84,s.feedback==2 && f>0 ? 0x893958 : 0x384677);
            const float angle=d[1]==1 ? -90.f : d[1]==2 ? 90.f : 0.f;
            c.icon(13,x,y,97,angle,1.f,d[1]==0);
            if(s.feedback==1 && f>.5f)
            {
                const float k=(1-f)*16;
                for(int j=0;j<3;++j)
                    c.disc(x-34.f+float(j*34),y-32.f-k,2.7f,Pearl,f);
            }
        }
    }
    // A roadside sign keeps the block count off the playable grid.
    char block[32]{}, remaining[16]{};
    std::snprintf(block,sizeof(block),"BLOCK  %d",d[23]+1);
    std::snprintf(remaining,sizeof(remaining),"%d",d[5]);
    c.box(743,284,16,150,Ink);
    c.box(747,284,5,150,0x8E79A4);
    c.box(651,104,203,208,Ink);
    c.box(657,110,191,196,0x1D5278);
    c.box(661,114,183,188,Ice);
    c.box(665,118,175,180,0x124867);
    c.text(666,133,173,26,block,17,Ice);
    c.text(669,162,167,86,remaining,67,Pearl);
    c.text(668,258,169,28,"TO CLEAR",17,Pearl);
    c.icon(14,752,100,105);
    c.icon(15,695,409,80,-6);
    c.icon(15,813,398,99,5);
    if(d[4]) Label(c,654,324,197,"STAR  +60",Gold);
    else Label(c,654,324,197,"STAR TAKEN",Ice);
    for(int i=0;i<20;++i)
    {
        const float x=646+212*Loop(i*.6113f+.026f*t);
        const float y=9+468*Loop(i*.3927f+(.10f+.023f*(i%4))*t);
        if(y<89 || y>370) c.disc(x,y,1.6f+float(i%3),Pearl,.84f);
    }
}

template<class C> inline void PaintRescue(C& c,const State& s,float t)
{
    const auto* d=s.data;
    constexpr const char* rescue[]={"FIND BART","FIND HOMER","FIND MARGE","FIND LISA"};
    const int passenger=d[6]>=0 && d[6]<4 ? d[6] : 0;
    const bool carrying=d[3]!=0;
    const int target=carrying?d[2]:d[1];
    const bool linedUp=d[0]==target;
    const bool saved=s.feedback==1 && s.flash && d[22]==4;
    const float f=Flash(s), pulse=Beat(8*t);
    const unsigned color=linedUp?Ice:Gold;
    constexpr float start=106.f, step=167.f;
    const float x=start+step*d[0], y=149.f+5*std::sin(4*t);
    const float beacon=start+step*target;
    // Lane borders sit behind the beam so the selected column stays obvious
    // even when the landing pad and the UFO are two or more streets apart.
    for(int i=0;i<5;++i)
    {
        const float lane=start+step*i;
        const bool here=i==d[0], goal=i==target;
        const unsigned laneColor=goal ? color : here?Ice:Ink;
        c.box(lane-79,85,158,350,laneColor,goal?.12f:here?.09f:.07f);
        c.box(lane-79,430,158,7,laneColor,goal || here?1.f:.5f);
        if(goal)
        {
            c.box(lane-79,85,158,5,color);
            c.box(lane-79,85,4,352,color,.66f);
            c.box(lane+75,85,4,352,color,.66f);
        }
        if(!goal && i!=d[2])
        {
            c.disc(lane,399,9,Ink,.66f);
            c.disc(lane,399,4,here?Ice:Pearl,.76f);
        }
    }
    if(carrying || linedUp)
    {
        c.icon(18,x,266,265,0,.78f+.2f*pulse);
        for(int i=0;i<7;++i)
        {
            const float p=Loop(1.25f*t+.1415f*i);
            c.disc(x+(.5f-p)*std::sin(i*3.7f+t)*65,366-176*p,2.5f,Ice,.86f);
        }
    }
    c.icon(19,start+step*d[2],383,145,0,carrying ? 1.f:.78f);
    if(!carrying)
    {
        Pill(c,beacon-42,398,84,11,Ink,.47f);
        c.pose(passenger,Stand(t),beacon,348+2*std::sin(5*t),133);
    }
    else
    {
        c.disc(x,255,55,Ice,.23f);
        c.pose(passenger,10,x,255+5*std::sin(5*t),108);
    }
    if(!linedUp || !carrying)
    {
        const float arrowY=(carrying?300.f:257.f)+7*pulse;
        c.line(beacon-13,arrowY-10,beacon,arrowY+3,11,Ink);
        c.line(beacon,arrowY+3,beacon+13,arrowY-10,11,Ink);
        c.line(beacon-13,arrowY-12,beacon,arrowY+1,6,color);
        c.line(beacon,arrowY+1,beacon+13,arrowY-12,6,color);
    }
    c.disc(x,y,72,Ice,.09f+.09f*pulse);
    c.icon(16,x,y,155,3.3f*std::sin(t*3.2f));
    c.disc(x,y-23,23,Ink);
    c.disc(x,y-23,20,0x95E7F9);
    c.pose(4,Stand(t),x,y-24,46);
    if(saved) Stars(c,x,292,f,92);
    Label(c,294,20,292,saved?"SAFE AT HOME!":linedUp?(carrying?"4     DROP NOW":"3     GRAB NOW"):
        carrying?"FLY TO THE PAD":rescue[passenger],saved?Bubble:color);
    if(!linedUp && !saved)
    {
        const float direction=d[0]<target ? 1.f : -1.f;
        const float tail=440+direction*(174+7*pulse);
        c.line(tail,40,tail+direction*35,40,6,Gold);
        c.line(tail+direction*21,27,tail+direction*35,40,6,Gold);
        c.line(tail+direction*21,53,tail+direction*35,40,6,Gold);
    }
    Dial(c,26,456,828,Timer(d[4],d[5]),Ice);
}

template<class C> inline void PaintMemory(C& c,const State& s,float t)
{
    const auto* d=s.data;
    const int count=d[0], done=d[1];
    const bool watch=!d[4], retry=watch && s.feedback==2 && s.flash>0;
    const bool cleared=watch && s.feedback==1 && s.flash>0;
    const int elapsed=d[3]-d[2]-8;
    const int current=watch ? (elapsed>=0 ? elapsed/18:-1) : done;
    const int bright=watch ? d[5]-1 : s.flash>0 ? d[22]-1 : -1;
    const float f=Flash(s);
    const unsigned color=retry?Bubble:watch?Gold:Ice;
    Pill(c,126,435,100,13,Ink,.38f);
    c.pose(2,cleared?10:Stand(t),173,332+2*std::sin(t*4),265);
    if(cleared) Stars(c,131,215,f,97);
    // Watch shows just the live cue. The row below only repeats the
    // player's own successful inputs, never upcoming symbols.
    Label(c,393,36,288,retry?"TRY AGAIN":cleared?"GREAT EAR!":watch?"WATCH THE LIGHTS":"YOUR TURN!",color);
    for(int i=0;i<4;++i)
    {
        const float x=304.f+155.f*i;
        const bool lit=bright==i;
        const float y=229.f-(lit?13+4*Beat(9*t):0);
        const unsigned keyColor=Notes[i];
        if(lit)
        {
            c.disc(x,y,94,keyColor,.22f);
            c.disc(x,y,82,keyColor,.29f);
        }
        c.box(x-71,y-78,142,175,Ink);
        c.box(x-66,y-73,132,165,lit?Pearl:keyColor);
        c.box(x-66,y+80,132,12,Ink,.35f);
        c.box(x-61,y-68,122,112,lit?keyColor:Violet);
        c.icon(20+i,x,y-12,lit?127.f:108.f,lit ? -4.f*std::sin(t*10) : 0.f,
            lit || !watch ? 1.f:.61f);
        char title[32]{};
        std::snprintf(title,sizeof(title),"%d  %s",i+1,AfterDark::Key(5,i));
        c.text(x-65,y+44,130,36,title,15,Ink);
        if(watch && !lit) c.box(x-71,y-78,142,175,Ink,.26f);
        c.disc(x,y-95,14,Ink);
        c.disc(x,y-95,10,lit?Pearl:0x675A8D);
        if(lit && !watch) Stars(c,x,y,f,87);
    }
    const float first=536.5f-41.f*(count-1);
    for(int i=0;i<count && i<5;++i)
    {
        const float x=first+82.f*i;
        const bool now=i==current;
        c.disc(x,392,34,Ink);
        c.disc(x,392,30,now?color:Violet);
        if(!watch && i<done) c.icon(20+d[6+i],x,392,49);
        else if(watch && current>i) c.disc(x,392,9,Gold);
        else
        {
            char number[12]{};
            std::snprintf(number,sizeof(number),"%d",i+1);
            c.text(x-26,366,52,52,number,19,now?Ink:Dim);
        }
    }
    Dial(c,232,450,608,Timer(d[2],d[3]),color);
}
} // namespace PlayDetail

// Optional fractional ticks since the last received frame smooth the two
// scrolling games. Only the authoritative snapshot can open an input window.
template<class Canvas> inline void Play(Canvas& c,const AfterDark::State& s,float time,float leadTicks=0.f)
{
    const int mode=AfterDark::Mode(s);
    if(mode<0 || mode>=6) return;
    const float lead=PlayDetail::Cap(leadTicks,0.f,1.9f);
    c.bg(mode);
    switch(mode)
    {
        case 0:PlayDetail::PaintSkate(c,s,time,lead);break;
        case 1:PlayDetail::PaintJazz(c,s,time,lead);break;
        case 2:PlayDetail::PaintDonut(c,s,time);break;
        case 3:PlayDetail::PaintPlow(c,s,time);break;
        case 4:PlayDetail::PaintRescue(c,s,time);break;
        case 5:PlayDetail::PaintMemory(c,s,time);break;
        default:break;
    }
}
} // namespace AfterDarkDraw
