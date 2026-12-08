#pragma once
#include <cmath>

// A single 1280 x 720 design space for the painter, keyboard-focus rings,
// mouse targets and offline preview. Local animation never drives travel.
namespace NxtMenu
{
struct Rect
{
    float x,y,w,h;
    Rect inset(float d) const { return {x+d,y+d,w-2*d,h-2*d}; }
    Rect move(float dx,float dy) const { return {x+dx,y+dy,w,h}; }
};
enum Control : int { LoginTab,CreateTab,Join,Host,Music,Motion,Count };
struct State
{
    float clock=0;
    bool create=false,busy=false,music=true,motion=true;
    int hover=-1,pressed=-1;
    const char* notice="";
    int focus=-1;
    bool logo=true, scenic=true;
};
inline constexpr Rect Targets[]={
    {817,142,177,46},{994,142,202,46},
    {816,410,380,59},{816,482,380,59},
    {31,645,145,45},{188,645,156,45}};
inline Rect Hit(int id) { return id>=0 && id<Count ? Targets[id] : Rect{0,0,0,0}; }
inline Rect Field(int index) { return {832,index==0?239.f:330.f,348,43}; }
inline Rect InputBox(int i) { return {816,i==0?234.f:325.f,380,53}; }

template<class Canvas> inline void Draw(const State& s,Canvas& c)
{
    constexpr unsigned Ink=0x19152F,Deep=0x251B48,Light=0xFFF9EB,Yellow=0xFFDC26;
    constexpr unsigned Pink=0xFF8BAE,Mint=0x7FF5D9,Lilac=0xD5CFF6;
    const float t=s.motion?s.clock:0.f;
    if(s.scenic) c.art({0,0,1280,720},"NXT_Springfield",1.f);
    else c.box({0,0,1280,720},0x257EC4,0,1);
    const float bob=3.4f*std::sin(1.75f*t);
    if(s.logo) c.art({91,17+bob,574,261},"NXT_Logo",1.f);
    else c.text({48,90,653,80},"THE SIMPSONS NXT",42,Yellow,true,1);

    auto spark=[&](float x,float y,float phase)
    {
        const float pulse=.5f+.5f*std::sin(t*3.2f+phase);
        const float a=4.f+6.f*pulse;
        c.box({x-1.6f,y-a,3.2f,2*a},Light,2,.45f+.55f*pulse);
        c.box({x-a*.8f,y-1.6f,1.6f*a,3.2f},Light,2,.45f+.55f*pulse);
    };
    spark(69,142,.9f); spark(643,201,2.6f); spark(563,36,1.2f); spark(154,228,4.5f);

    // Violet television cabinet with a lit edge, inset screen and speaker.
    const Rect shell{769,45,474,623};
    c.box(shell.move(5,11),Ink,38,.88f);
    c.box(shell,Ink,38,1);
    c.box(shell.inset(5),0xAF80EF,34,1);
    c.box({774,59,464,604},0x6842AB,32,1);
    c.box({778,62,456,595},0x875ACD,30,1);
    c.box({792,77,428,537},0xBD91F5,23,1);
    c.box({792,73,428,537},Ink,23,1);
    c.box({796,77,420,529},Deep,20,1);
    c.box({798,79,416,52},Deep,18,1);
    c.text({817,88,379,41},s.create?"Join Springfield":"Welcome back!",23,Light,true,0);

    // The selected tab is a raised yellow key.
    c.box({813,138,387,54},Ink,14,1);
    for(int i=0;i<2;++i)
    {
        const Rect r=Hit(i);
        const bool chosen=i==int(s.create);
        const bool hot=s.hover==i && !s.busy;
        c.box(r,chosen?(hot?0xFFED7A:Yellow):(hot?0x5F4B91:0x44356A),10,1);
        c.text(r.inset(5),i?"CREATE ACCOUNT":"SIGN IN",12,chosen?Ink:Light,true,1);
    }
    for(int i=0;i<2;++i)
    {
        const Rect r=InputBox(i);
        c.text({817,r.y-29,260,24},i?"PASSWORD":"PLAYER NAME",11,Lilac,true,0);
        c.box(r.inset(-3),s.focus==i?Mint:Ink,12,1);
        c.box(r,s.busy?0xD9D2E6:Light,9,1);
    }
    for(int i=Join;i<=Host;++i)
    {
        const bool hot=s.hover==i && !s.busy;
        const bool down=s.pressed==i;
        const unsigned face=i==Join?(hot?0xFFED83:Yellow):(hot?0xFFB8CC:Pink);
        const Rect r=Hit(i);
        c.box(r.inset(-3).move(0,3),Ink,15,1);
        const Rect key=r.move(0,down?4.f:0.f);
        c.box(key,s.busy?0x796999:(i==Join?0xD29211:0xDE5488),12,1);
        const Rect fill{key.x,key.y,key.w,key.h-5};
        c.box(fill,s.busy?0xA298BF:face,12,1);
        c.box({key.x+16,key.y+3,key.w-32,2.5f},Light,2,.58f);
        c.text(fill,i==Join?"JOIN GAME":"HOST & PLAY",17,Ink,true,1);
    }
    const bool info=s.notice && s.notice[0];
    c.text({815,552,382,43}, info?s.notice:(s.busy?"Connecting...":
        (s.create?"Use a password unique to this game.":"Your progress stays with the host.")),
        12,info&&!s.busy?0xFFB7C9:Mint,true,1);
    c.box({800,626,131,22},Ink,10,1);
    c.box({808,632,10,10},s.busy?Yellow:Mint,5,.85f+.15f*std::cos(4*t));
    c.text({823,626,102,22},s.busy?"TUNING IN":"CHANNEL 6",10,Light,true,1);
    for(int i=0;i<9;++i)
    {
        const float x=958+float(i)*12;
        c.box({x,627,6,22},0xBB91F4,3,1);
        c.box({x,625,6,22},0x432765,3,1);
    }
    c.text({1080,621,124,33},"NXT   /   0.13.0",11,Light,true,2);
    for(int i=Music;i<=Motion;++i)
    {
        const bool on=i==Music?s.music:s.motion;
        const Rect r=Hit(i);
        c.box(r.move(0,3),Ink,22,.76f);
        c.box(r,Ink,22,1);
        c.box(r.inset(3),s.hover==i?0x584188:Deep,19,1);
        const float x=r.x+14;
        c.box({x,r.y+14,30,17},on?Mint:0x8F84AC,9,1);
        c.box({x+(on?15.f:3.f),r.y+16.5f,12,12},Ink,6,1);
        c.text({x+37,r.y,r.w-62,r.h},i==Music?(on?"Music on":"Music off"):(on?"Motion on":"Motion off"),
            11,Light,true,1);
    }
}
}
