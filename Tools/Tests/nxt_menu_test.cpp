#include "../../Plugins/SimpsonsGame/Source/SimpsonsGame/Private/NxtMenuDraw.h"
#include <cassert>
#include <cstdio>
#include <algorithm>
#include <cstring>
using namespace NxtMenu;
bool overlaps(Rect x, Rect y) {return x.x<y.x+y.w&&y.x<x.x+x.w&&x.y<y.y+y.h&&y.y<x.y+x.h;}
void check(Rect r) {
 assert(std::isfinite(r.x+r.y+r.w+r.h)&&r.w>0&&r.h>0);
 assert(r.x>=-.001f&&r.y>=-.001f&&r.x+r.w<=1280.01f&&r.y+r.h<=720.01f);
}
struct Checker {
 int backgrounds=0,logos=0,strings=0,boxes=0;
 void art(Rect r,const char *key,float a){check(r);assert(a>=0&&a<=1.0001);assert(!overlaps(r,Field(0))||r.w>=1200);if(!std::strcmp(key,"NXT_Springfield"))++backgrounds;else if(!std::strcmp(key,"NXT_Logo"))++logos;else assert(false);}
 void box(Rect r, unsigned,float radius,float a){check(r);assert(radius>=0&&a>=0&&a<=1.0001);++boxes;}
 void text(Rect r,const char* str,int pt,unsigned,bool,int align){check(r);assert(str&&*str&&pt>8&&align>=0&&align<=2);assert(!overlaps(r,Field(0))&&!overlaps(r,Field(1))); ++strings;}
};
int main(){
 for(int i=0;i<Count;++i){check(Hit(i));for(int j=i+1;j<Count;++j)assert(!overlaps(Hit(i),Hit(j)));for(int j=0;j<2;++j)assert(!overlaps(Hit(i),InputBox(j)));}
 for(int i=0;i<2;++i){auto b=InputBox(i),f=Field(i);check(b);check(f);assert(f.x>=b.x&&f.y>=b.y&&f.x+f.w<=b.x+b.w&&f.y+f.h<=b.y+b.h);}
 for(int i=0;i<10080;++i){State s; s.clock=float(i)/60.f; s.create=(i%2)!=0; s.busy=(i/2)%2!=0; s.hover=i%7-1; s.pressed=i%4==0?s.hover:-1;s.focus=i%3-1;s.music=(i/7)%2!=0; s.motion=(i/14)%2!=0; s.scenic=(i/28)%2!=0;s.logo=(i/56)%2!=0; s.notice=(i%11==0)?"Welcome to Springfield!":"";
 Checker c; Draw(s,c);assert(c.backgrounds==int(s.scenic)&&c.logos==int(s.logo)&&c.strings>=10&&c.boxes>=32);}
 std::puts("PASS 10,080 menu paints, 6 button targets and 2 field regions, no target overlaps, clipping or text intersections with editable regions. Offline geometry only.");
}
