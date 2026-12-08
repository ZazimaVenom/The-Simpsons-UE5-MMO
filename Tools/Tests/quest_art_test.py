"""Check both real atlas crops and the town lawn draw methods outside UE."""
from pathlib import Path
import re
from PIL import Image
from test_driver import HEADERS, compile_and_run

ROOT = Path(__file__).resolve().parents[2]
PRIVATE = HEADERS.parent / "Private"


def atlas(name, source, size, count):
    code = (PRIVATE / source).read_text(encoding="utf-8")
    body = re.search(r'Crops\[\d+\]\[4\]\s*=\s*\{(.*?)\};', code, re.S)[1]
    regions = [tuple(map(int, row)) for row in re.findall(
        r'\{\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\}', body)]
    assert len(regions) == count and f"/Art/{name}.{name}" in code
    with Image.open(ROOT / "ArtSource" / (name + ".png")) as im:
        assert im.mode == "RGBA" and im.size == size
        alpha = im.getchannel("A")
        painted = 0
        for i, (x, y, r, b) in enumerate(regions):
            assert 0 <= x < r <= im.width and 0 <= y < b <= im.height
            for u, v, w, h in regions[:i]:
                assert x >= w or y >= h or r <= u or b <= v, (name, i, "overlap")
            # A handful of alpha units of soft fringe are invisible at HUD size.
            area = sum(alpha.crop((x, y, r, b)).histogram()[32:])
            assert area > (r - x) * (b - y) // 4, (name, i, "empty cut")
            painted += area
            for edge in [(x, y, x + 2, b), (x, y, r, y + 2), (r - 2, y, r, b), (x, b - 2, r, b)]:
                # Only the tip of the saxophone's base meets the sheet boundary.
                if name == "Shop_Decor" and i == 4 and edge[1] == im.height - 2:
                    continue
                assert alpha.crop(edge).getextrema()[1] < 32, (name, i, edge)
        assert painted == sum(alpha.histogram()[32:]), (name, "lost or stray opaque pixels")
    return '\n'.join(row for row in code.splitlines() if not row.startswith('#')) + '\n'


test = r"""
#include "DreamTown.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>
using int32=int;
#define TEXT(x) x
constexpr int LOAD_NoWarn=0;
struct V {
    float X,Y;
    V operator+(V v) const { return {X+v.X,Y+v.Y}; }
    V operator-(V v) const { return {X-v.X,Y-v.Y}; }
    V operator*(float f) const { return {X*f,Y*f}; }
};
using FVector2f=V;
struct FBox2f {V low,high;};
struct UTexture2D {};
template<typename T>T* LoadObject(void*,const char*,void*,int){static T t;return &t;}
template<typename T> struct TStrongObjectPtr{
    T* obj=nullptr;
    bool IsValid()const{return obj!=nullptr;}
    void Reset(T* p){obj=p;}
    T* Get()const{return obj;}
};
enum class ESlateBrushDrawType {Image};
struct FSlateBrush{
    V size{};
    ESlateBrushDrawType DrawAs{};
    void SetResourceObject(void* p){assert(p);}
    void SetImageSize(V sz){size=sz;}
    V GetImageSize()const{return size;}
    void SetUVRegion(FBox2f rect){
        assert(rect.low.X>=0 && rect.low.Y>=0 && rect.high.X<=1 && rect.high.Y<=1);
        const float w=size.X/(rect.high.X-rect.low.X), h=size.Y/(rect.high.Y-rect.low.Y);
        assert((std::abs(w-1536)<.01f && std::abs(h-1024)<.01f) ||
               (std::abs(w-1774)<.01f && std::abs(h-887)<.01f));
    }
};
struct FMath {
    template<typename T>static T Clamp(T x,T lo,T hi){return std::clamp(x,lo,hi);}
    template<typename T>static T Min(T a,T b){return std::min(a,b);}
    template<typename T>static T Max(T a,T b){return std::max(a,b);}
    static float Sin(float v){return std::sin(v);}
};
struct FString {static int FromInt(int x){return x;}};
static int TownColour(int colour,float=1.f){return colour;}
"""
test += atlas("Quest_Clues", "QuestClues.h", (1536, 1024), 6)
test += atlas("Shop_Decor", "ShopArt.h", (1774, 887), 8)
town = (PRIVATE / "TownMap.cpp").read_text(encoding="utf-8")
assert "if (!bRival) StoryGarden(P, *Town);" in town
assert "LawnDisplays(P, *Town, bRival);" in town
test += town[town.index("constexpr float Width"):town.index("static_assert(DreamTown::Kinds")]
test += r"""
struct FPaintBoard{
    mutable int images=0,labels=0;
    void Rect(int,V,V,int)const{}
    void Text(int,V,int n,int,int)const{assert(n>=1 && n<=3);++labels;}
    void Diamond(int,V,float,int,float)const{}
    void Line(int,V,V,int,float)const{}
    void Image(int,const FSlateBrush* brush,V top,V extent)const{
        assert(brush && extent.X>0 && extent.Y>0);
        // Test all edges against the outermost road, sky and fixed footers.
        assert(top.X>40 && top.Y>66 && top.X+extent.X<810 && top.Y+extent.Y<506);
        const V mid{Width*.5f,Apex+DY*4};
        const float x=std::min(std::abs(top.X-mid.X),std::abs(top.X+extent.X-mid.X));
        const float y=std::min(std::abs(top.Y-mid.Y),std::abs(top.Y+extent.Y-mid.Y));
        assert(x+y/Pitch>Radius+24);
        ++images;
    }
"""
test += town[town.index("    static V SizeOf("):town.index("class STownMap")]
test += "struct Board { float Clock=0; FQuestClues Souvenirs; FShopArt DecorationArt;\n"
test += town[town.index("    void LawnDisplays("):town.index("    void Highlight(")]
test += r"""
};
int main(){
    Board board;
    assert(!board.Souvenirs.Icon(0) && !board.DecorationArt.Icon(1));
    board.Souvenirs.Load();
    board.DecorationArt.Load();
    assert(!board.Souvenirs.Icon(-1) && !board.Souvenirs.Icon(6));
    assert(!board.DecorationArt.Icon(0) && !board.DecorationArt.Icon(9));
    for(int i=0;i<6;++i)assert(board.Souvenirs.Icon(i));
    for(int i=1;i<=8;++i)assert(board.DecorationArt.Icon(i));
    DreamTown::Town town{};
    for(int step=0;step<=26;++step)for(int tick=0;tick<120;++tick){
        town.questStep=step;
        board.Clock=tick*.05f;
        FPaintBoard p{};
        board.StoryGarden(p,town);
        assert(p.images==std::max(0,(step-1)/5));
    }
    for(int i=0;i<3;++i)for(int j=0;j<=8;++j)for(int side=0;side<2;++side){
        DreamTown::Start(town,5);
        town.shopOwned=(1<<DreamTown::ShopItems)-1;
        if(j){
            const int item=DreamTown::ShopServices+j;
            assert(DreamTown::Product(item).art==j);
            assert(DreamTown::Shop(town,item,i,town.shopOwned,0)==DreamTown::ShopResult::Placed);
            assert(DreamTown::Decor(town,i)==j && DreamTown::Valid(town));
        }
        FPaintBoard p{};
        board.LawnDisplays(p,town,side>0);
        assert(p.images==(j?1:0) && p.labels==(j && !side?1:0));
    }
    std::puts("PASS 14 atlas crops, 3,240 chapter prize frames, 54 shop placements, empty lawns, visitor badges and road clearance.");
}
"""
compile_and_run("quest_art", test)
