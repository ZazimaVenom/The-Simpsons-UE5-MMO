#pragma once
// Logical coordinates are shared by Slate paint, mouse capture and portable tests.
namespace FamilyBoard
{
inline constexpr float Width=1280.f,Height=720.f;
struct Tile
{
    float x,y,w,h;
    constexpr bool Has(float px,float py) const { return px>=x && py>=y && px<x+w && py<y+h; }
    constexpr Tile Pad(float n) const {return {x+n,y+n,w-2*n,h-2*n};}
    constexpr Tile Move(float dx,float dy) const {return {x+dx,y+dy,w,h};}
    constexpr float CX() const {return x+.5f*w;}
    constexpr float CY() const {return y+.5f*h;}
};
enum class View { Select, Run, Confirm, Won, Lost };
enum ButtonId : int
{
    Nothing, Town, Start, FirstRoute, LastRoute=FirstRoute+9,
    FirstHero, LastHero=FirstHero+4, Quit, FirstSwap, LastSwap=FirstSwap+4,
    Stay, Abandon, Routes, Retry, Next, Count
};
inline constexpr Tile Bounds(int key)
{
    if(key>=FirstRoute && key<=LastRoute)
    {
        const int i=key-FirstRoute;
        return {26.f+155.f*(i%5),122.f+158.f*(i/5),144,146};
    }
    if(key>=FirstHero && key<=LastHero) return {26.f+155.f*(key-FirstHero),471,144,152};
    if(key>=FirstSwap && key<=LastSwap) return {17.f+63.f*(key-FirstSwap),644,58,62};
    switch(key)
    {
        case Town:return {1082,15,172,48};
        case Start:return {837,607,394,64};
        case Quit:return {1152,16,111,48};
        case Stay:return {394,403,238,55};
        case Abandon:return {648,403,238,55};
        case Routes:return {302,548,199,56};
        case Retry:return {514,548,199,56};
        case Next:return {726,548,252,56};
        default:return {0,0,0,0};
    }
}
inline constexpr bool Shown(View screen,int key,bool hasNext)
{
    switch(screen)
    {
        case View::Select:return key>=Town && key<=LastHero;
        case View::Run:return key>=Quit && key<=LastSwap;
        case View::Confirm:return key==Stay || key==Abandon;
        case View::Won:return key==Routes || key==Retry || (key==Next && hasNext);
        case View::Lost:return key==Routes || key==Retry;
    }
    return false;
}
inline constexpr int Pick(View screen,float x,float y,bool hasNext)
{
    for(int key=Town;key<Count;++key)
        if(Shown(screen,key,hasNext) && Bounds(key).Has(x,y)) return key;
    return Nothing;
}
}
