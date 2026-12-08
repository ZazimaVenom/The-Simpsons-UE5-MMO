"""Exercise the After Dark editor assertion body without linking Slate."""
from test_driver import HEADERS, compile_and_run

mod=HEADERS.parent
ui=(mod/'Private/NightUI.cpp').read_text()
src=r'''
#include "../Private/NightBoard.h"
#include <cassert>
#include <cmath>
#include <algorithm>
#include <cstdio>
struct Rect;
struct FString {};
using int32=int;
struct FVector2f {
    float X,Y;
    FVector2f(float x,float y):X(x),Y(y){}
    FVector2f operator+(FVector2f q)const{return {X+q.X,Y+q.Y};}
    FVector2f operator-(FVector2f q)const{return {X-q.X,Y-q.Y};}
    FVector2f operator*(float q)const{return {X*q,Y*q};}
    FVector2f operator/(float q)const{return {X/q,Y/q};}
};
struct FMath {static float Min(float a,float b){return std::min(a,b);}static float Max(float a,float b){return std::max(a,b);}};
namespace NightSlate {
using V=FVector2f;
''' + ui[ui.index('struct FLayout'):ui.index('static FLayout Fit')] + r'''
}
#define TEXT(x) x
struct FNxtAfterDarkTest {
    int checks=0;
    void TestTrue(const char*,bool ok) { assert(ok); ++checks; }
    bool RunTest(const FString&);
};
''' + ui[ui.index('bool FNxtAfterDarkTest::RunTest'):ui.rindex('#endif')] + '''
int main(){
    FNxtAfterDarkTest t;
    assert(t.RunTest({}) && t.checks==188);
    std::printf("PASS After Dark automation body under portable geometry adapter, %d assertions.\\n",t.checks);
}
'''
compile_and_run('night_editor_test',src)
