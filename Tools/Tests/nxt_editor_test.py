"""Compile the actual editor menu checks with SlateRenderer's global Rect declaration."""
from test_driver import HEADERS, compile_and_run

menu = (HEADERS.parent / 'Private/NxtMenu.cpp').read_text(encoding='utf-8')
start = menu.index('bool FNxtFrontDoorTest::RunTest(')
body = menu[start:menu.index('#endif',start)]
source = r"""
#include <cassert>
#include <cstdio>
#include "../Private/NxtMenuDraw.h"
#include "NxtSound.h"

// UE 5.8 SlateCore/Public/Rendering/SlateRenderer.h forward-declares this type.
struct Rect;
struct FString {};
using int32 = int;
#define TEXT(x) x
struct FNxtFrontDoorTest {
    int checks=0;
    void TestTrue(const char*,bool ok) { assert(ok); ++checks; }
    bool RunTest(const FString&);
};
"""
source += body
source += r"""
int main()
{
    FNxtFrontDoorTest test;
    assert(test.RunTest(FString{}));
    assert(test.checks==35);
    std::puts("PASS NXT editor menu test with global Slate Rect forward declaration, 35 assertions.");
}
"""
compile_and_run('nxt_editor_test',source)
