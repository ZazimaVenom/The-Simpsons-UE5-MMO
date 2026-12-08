#pragma once

// The journal uses one coordinate system for drawing and picking. Global quest
// numbers are one-based, including selections that preview a later chapter.
namespace QuestBoard
{
inline constexpr int Chapters=5, PerChapter=5, Missions=Chapters*PerChapter;
inline constexpr float Width=1280.f, Height=720.f;
struct Box
{
    float x,y,w,h;
    constexpr float CX() const { return x+.5f*w; }
    constexpr float CY() const { return y+.5f*h; }
    constexpr Box Pad(float n) const { return {x+n,y+n,w-2*n,h-2*n}; }
    constexpr Box Move(float dx,float dy) const { return {x+dx,y+dy,w,h}; }
    constexpr bool Has(float px,float py) const { return px>=x && py>=y && px<x+w && py<y+h; }
};
struct Viewport
{
    float scale,offsetX,offsetY;
    constexpr Viewport(float w,float h) :
        scale((w<=0 || h<=0)?0.f:(w/Width<h/Height?w/Width:h/Height)),
        offsetX((w-Width*scale)*.5f),offsetY((h-Height*scale)*.5f) {}
    constexpr float ToX(float x) const { return offsetX+scale*x; }
    constexpr float ToY(float y) const { return offsetY+scale*y; }
};
enum Control : int
{
    NoneSelected, ExitBook, Primary, FirstTab, LastTab=FirstTab+Chapters-1,
    FirstRow, LastRow=FirstRow+PerChapter-1, ControlCount
};
enum class Page : int { Introduction, Current, Completed, Locked };
constexpr int Focus(int n){return n<1?1:n>Missions?Missions:n;}
constexpr int Chapter(int n){return (Focus(n)-1)/PerChapter;}
constexpr int First(int c){return c*PerChapter+1;}
constexpr int TabTarget(int c,int step)
{
    return c==Chapter(step) ? Focus(step) : First(c);
}
constexpr int Cleared(int step){return step>0 ? (step>Missions?Missions:step-1) : 0;}
constexpr Page Status(int selected,int step)
{
    return selected<=Cleared(step)?Page::Completed:selected>Focus(step)?Page::Locked:
        step==0?Page::Introduction:Page::Current;
}
constexpr Box Bounds(int key)
{
    if(key>=FirstTab && key<=LastTab)return {24.f+248.f*(key-FirstTab),81,240,52};
    if(key>=FirstRow && key<=LastRow)return {36,232.f+83.f*(key-FirstRow),388,76};
    if(key==ExitBook)return {1042,14,214,49};
    if(key==Primary)return {917,617,319,61};
    return {};
}
constexpr int Pick(const Viewport& v,float x,float y)
{
    if(v.scale<=0.f)return NoneSelected;
    const float px=(x-v.offsetX)/v.scale,py=(y-v.offsetY)/v.scale;
    for(int i=ExitBook;i<ControlCount;++i)
        if(Bounds(i).Has(px,py))return i;
    return NoneSelected;
}
constexpr bool SamePress(int down,int up,int before,int after,int selection,int viewed)
{
    return down==up && up>NoneSelected && up<ControlCount &&
        (down==ExitBook || (before==after && selection==viewed));
}
}
