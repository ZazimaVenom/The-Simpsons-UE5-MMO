#include "NightWire.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>

namespace
{
bool Same(const AfterDark::State& a,const AfterDark::State& b)
{
    return a.game==b.game && a.tick==b.tick && a.score==b.score && a.hits==b.hits &&
        a.misses==b.misses && a.combo==b.combo && a.bestCombo==b.bestCombo &&
        a.flash==b.flash && a.feedback==b.feedback && std::equal(a.data,a.data+24,b.data);
}
void ExpectBad(const NightWire::Packet& p,const AfterDark::State& keep)
{
    auto output=keep;
    assert(!NightWire::Decode(p.data,p.size,output));
    assert(Same(keep,output));
}
void Reseal(NightWire::Packet& p)
{
    MidwayWire::Detail::Put16(p.data+p.size-2,MidwayWire::Detail::Checksum(p.data,p.size-2));
}
}

int main()
{
    using namespace AfterDark;
    int frames=0,bytes=0,peak=0;
    for (int game=0;game<Games;++game)
    {
        State sim{};
        assert(Begin(sim,game,0x46757373u));
        do
        {
            NightWire::Packet p{};
            assert(p.Encode(sim));
            State got{};
            assert(NightWire::Decode(p.data,p.size,got) && Same(sim,got));
            assert(got.random==0 && !got.lock && !got.timer && !got.wave && got.previous==-1);
            for (int i=0;i<5;++i) assert(!got.secret[i] && !got.seen[i]);
            auto hidden=sim;
            hidden.random^=0x7fd12312u;
            hidden.lock=137;
            hidden.secret[3]=88;
            hidden.seen[4]=223;
            NightWire::Packet other{};
            assert(other.Encode(hidden) && other.size==p.size && !std::memcmp(other.data,p.data,p.size));
            ++frames;
            bytes+=p.size;
            peak=std::max(peak,p.size);
            if (sim.tick%97==0)
            {
                for (int n=0;n<p.size;++n)
                {
                    auto bad=p;
                    bad.size=n;
                    ExpectBad(bad,got);
                    for (int bit=0;bit<8;++bit)
                    {
                        bad=p;
                        bad.data[n]^=std::uint8_t(1u<<bit);
                        ExpectBad(bad,got);
                    }
                }
                auto bad=p;
                bad.data[1]|=7;
                Reseal(bad);
                ExpectBad(bad,got);
                bad=p;
                bad.data[1]|=192;
                Reseal(bad);
                ExpectBad(bad,got);
                bad=p;
                bad.data[5]=bad.data[6]=bad.data[7]=128;
                Reseal(bad);
                ExpectBad(bad,got);
                bad=p;
                bad.data[5]=128;
                bad.data[6]=0;
                Reseal(bad);
                ExpectBad(bad,got);
                bad=p;
                bad.data[bad.size-2]=0;
                ++bad.size;
                Reseal(bad);
                ExpectBad(bad,got);
            }
            if (Ended(sim)) break;
            const int input=Bot(sim,90);
            if (input>=0) Act(sim,input);
            assert(Step(sim));
        } while (true);
    }
    NightWire::Packet p{};
    State out{};
    assert(!p.Encode(out) && p.size==0);
    assert(!NightWire::Decode(nullptr,20,out));
    assert(!NightWire::Decode(p.data,NightWire::Capacity+1,out));
    assert(Begin(out,3,53));
    out.hits=out.combo=out.bestCombo=600;
    out.score=MaxScore;
    assert(p.Encode(out));
    State result{};
    assert(NightWire::Decode(p.data,p.size,result) && Same(out,result));
    out.data[2]=65536;
    assert(!p.Encode(out) && p.size==0);
    assert(peak<=40 && bytes<frames*29);
    std::printf("PASS %d standalone After Dark frames, %.1f B mean, %d B peak, hidden state and corruptions.\n",
        frames,double(bytes)/frames,peak);
}
