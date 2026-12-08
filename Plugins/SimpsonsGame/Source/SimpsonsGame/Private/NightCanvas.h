#pragma once
// Shared by the Slate renderer, portable layout checks and preview capture.
// All coordinates are logical pixels. UV rectangles are fractional, unflipped.
namespace AfterDarkDraw
{
inline constexpr const char* Sheets[]={"Night_Sky","Night_Plow","Night_Space","Night_Icons",
    "Trip_Bart","Trip_Homer","Trip_Marge","Trip_Lisa","Trip_Maggie","Crew_Cast","Crew_Green","Bart","FairyLisa","Germ"};
struct Canvas
{
    float ox=0,oy=0;
    virtual ~Canvas()=default;
    virtual void rect(float x,float y,float w,float h,unsigned rgb,float opacity,float radius)=0;
    virtual void segment(float x,float y,float x2,float y2,float thickness,unsigned rgb,float opacity)=0;
    virtual void label(float x,float y,float w,float h,const char* str,int size,unsigned rgb,int align,float opacity)=0;
    virtual void image(int sheet,float x,float y,float w,float h,float u,float v,float uw,float vh,float degrees,float opacity,bool flip)=0;
    virtual void clip(float,float,float,float) {}
    virtual void unclip() {}
    void box(float x,float y,float w,float h,unsigned rgb,float opacity=1,float radius=0)
    { if(w>0 && h>0 && opacity>0) rect(ox+x,oy+y,w,h,rgb,opacity,radius); }
    void line(float x,float y,float x2,float y2,float thickness,unsigned rgb,float opacity=1)
    { segment(ox+x,oy+y,ox+x2,oy+y2,thickness,rgb,opacity); }
    void disc(float x,float y,float r,unsigned rgb,float opacity=1)
    { box(x-r,y-r,2*r,2*r,rgb,opacity,r); }
    void text(float x,float y,float w,float h,const char* str,int size,unsigned rgb,int align=1,float opacity=1)
    { if(str && *str) label(ox+x,oy+y,w,h,str,size,rgb,align,opacity); }
    void icon(int id,float x,float y,float d,float angle=0,float opacity=1,bool flip=false)
    {
        if(id<0 || id>=40) return;
        image(3,ox+x-d*.5f,oy+y-d*.5f,d,d,((id%8)+.005f)/8,((id/8)+.005f)/5,.99f/8,.99f/5,angle,opacity,flip);
    }
    void pose(int hero,int frame,float x,float y,float d,bool flip=false,float opacity=1)
    {
        if(hero<0 || hero>=5 || frame<0 || frame>=12) return;
        image(hero+4,ox+x-d*.5f,oy+y-d*.5f,d,d,((frame%4)+.004f)/4,((frame/4)+.004f)/3,.992f/4,.992f/3,0,opacity,flip);
    }
    void scene(int mode,float x,float y,float w,float h)
    {
        if(mode>=0 && mode<6)
            image(mode/2,x+ox,y+oy,w,h,.055f,.006f+.5f*(mode%2),.89f,.488f,0,1,false);
    }
    void bg(int mode) { scene(mode,0,0,880,490); }
};
}
