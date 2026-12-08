"""Exercise the controller, guide draw calls and Exchange hit regions together."""
from pathlib import Path
from host_adapter import src, region, read
from test_driver import compile_and_run

src+=r'''
#include "../Private/QuestBoard.h"
#include "../Private/CrewGuide.h"
namespace SpringfieldStore {
using Box=QuestBoard::Box;
using Viewport=QuestBoard::Viewport;
using Book=DreamTown::Town;
'''
src+=region(read('Private/ShopUI.cpp'),'enum Selector : int','static int Placed(')+'}\n'
# Reuse the in-memory shop fixture and its persistence checks.
src+=region(Path(__file__).with_name('shop_host_test.py').read_text(),'namespace ShopTests {','void ShopAndDisplay(){')
src+=r'''
struct CheckStore {
    int checks=0;
    void TestTrue(const char*,bool ok){ assert(ok); ++checks; }
    bool RunTest(const FString&);
};
'''
src+=region(read('Private/ShopUI.cpp'),'bool FSpringfieldShopBoardTest::RunTest','#endif').replace('FSpringfieldShopBoardTest::','CheckStore::')
src+=r'''
struct GuideProbe final: AfterDarkDraw::Canvas {
    int depth=0,mask=0,rows=0;
    void rect(float,float,float,float,unsigned,float,float) override {}
    void segment(float,float,float,float,float,unsigned,float) override {}
    void label(float x,float y,float w,float h,const char* s,int size,unsigned,int,float) override {
        assert(*s && size>0 && x>=0 && y>=0 && w>0 && h>0 && x+w<=1280.1f && y+h<=720.1f);
    }
    void clip(float,float,float,float) override { assert(depth==0); ++depth; }
    void unclip() override { assert(depth==1); --depth; }
    void image(int i,float,float,float w,float h,float u,float v,float uw,float vh,float,float,bool) override {
        assert(i>=0 && i<14 && u>=0 && v>=0 && u+uw<=1.0001f && v+vh<=1.0001f && w>0 && h>0);
        mask|=1<<i;
        if(i==9)rows|=1<<int(v*7);
    }
};
void TestCrew(){
    CheckStore store; assert(store.RunTest({}) && store.checks==101);
    Host host;
    auto& pc=host.Join(0,"sunday");
    GuideProbe probe;
    for(int r=0;r<10;r++){
        Press(pc,EKeys::C);
        assert(pc.bShowCrewGuide && !pc.bShowShop);
        for(int k=0;k<10 && pc.CrewPage!=r;k++) Press(pc,EKeys::Right);
        assert(pc.CrewPage==r);
        Press(pc,EKeys::Left);
        assert(pc.CrewPage==(r+9)%10);
        Press(pc,EKeys::Right);
        for(int f=0;f<150;f++){
            BlockParty::Draw(probe,pc.Town,r,f/30.f,f%12,f%12);
            assert(probe.depth==0);
        }
        Press(pc,EKeys::Enter);
        assert(!pc.bShowCrewGuide && pc.CrewRequest==r);
    }
    assert((probe.mask&0x3e00)==0x3e00 && probe.rows==127);
    for(int k=0;k<=BlockParty::Train;k++){
        const auto a=BlockParty::Bounds(k);
        assert(BlockParty::Hit(a.x+a.w*.5f,a.y+a.h*.5f)==k);
    }
    Press(pc,EKeys::C); Press(pc,EKeys::B);
    assert(pc.bShowShop && !pc.bShowCrewGuide);
    using namespace SpringfieldStore;
    for(int phase=0;phase<4;++phase){
        assert(pc.Town.expansion==phase && Lots(pc.Town)==(phase+5)*(phase+5));
        for(auto view:{Viewport(1280,720),Viewport(3440,1440),Viewport(800,600),Viewport(1080,1920)}){
            auto pick=[&](int key,bool armed){
                auto a=Cell(key,false);
                return PickStore(view,view.ToX(a.CX()),view.ToY(a.CY()),pc.Town,LandItem,armed);
            };
            assert(pick(LandList,false)==LandList);
            assert(pick(ConfirmLand,false)==Blank);
            assert(pick(CardOne,false)==Blank);
            assert(pick(ConfirmLand,true)==(phase<3?ConfirmLand:Blank));
            assert(pick(Purchase,false)==(phase<3?Purchase:Blank));
        }
        host.RejectOrder(pc,LandItem,phase+1);
        const int before=pc.Town.donuts;
        Order(pc,LandItem,phase);
        assert(pc.Town.donuts==before-LandCost(phase));
        host.RejectOrder(pc,LandItem,phase);
        host.Check(pc);
    }
    assert(pc.Town.donuts==18 && Lots(pc.Town)==64);
    auto& b=host.Join(1,"starter",false);
    Order(b,LandItem,0);
    assert(!b.Town.donuts && Lots(b.Town)==36 && !ActiveKey(b.Town,LandItem,Purchase));
    host.RejectOrder(b,LandItem,1);
    host.Check(b);
    puts("PASS 1,500 guide frames, 10 training handoffs, 4 Exchange aspect ratios, 3 purchases, cap, replay and exact balance.");
}
}
int main(){ShopTests::TestCrew();}
'''
compile_and_run("crew_host",src,optimise=False)
