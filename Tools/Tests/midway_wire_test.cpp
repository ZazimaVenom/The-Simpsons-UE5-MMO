// Portable tests for the actual owner-only Krustyland snapshot codec.
#include "MidwayWire.h"
#include <array>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>
#include <random>

namespace
{
using DreamMidway::State;
using MidwayWire::Packet;

Packet RoundTrip(const State& s)
{
    Packet p;
    assert(p.Encode(s));
    assert(p.size==MidwayWire::BaseBytes+2*s.count && p.size<=MidwayWire::Capacity);
    State t{};
    t.random=0xffu; t.nextWave=33; t.lock=4; t.waves=9;
    t.previousLane=2; t.goldAt=1; t.decoyAt=3;
    assert(MidwayWire::Decode(p.data,p.size,t));
    assert(t.game==s.game && t.tick==s.tick && t.score==s.score && t.count==s.count);
    assert(t.hits==s.hits && t.misses==s.misses && t.combo==s.combo && t.bestCombo==s.bestCombo);
    assert(t.feedback==s.feedback && t.feedbackLane==s.feedbackLane && t.flash==s.flash);
    assert(t.lane==s.lane && t.armed==s.armed);
    const State defaults{};
    assert(t.random==defaults.random && t.nextWave==defaults.nextWave && t.lock==defaults.lock);
    assert(t.waves==defaults.waves && t.previousLane==defaults.previousLane);
    assert(t.goldAt==defaults.goldAt && t.decoyAt==defaults.decoyAt);
    for (int i=0;i<s.count;++i)
    {
        const auto& a=s.objects[i];
        const auto& b=t.objects[i];
        assert(a.kind==b.kind && a.age==b.age && a.life==b.life && a.lane==b.lane);
    }
    for (int i=s.count;i<DreamMidway::MaxObjects;++i) assert(t.objects[i].kind==0);
    Packet again;
    assert(again.Encode(t) && again.size==p.size);
    assert(std::memcmp(again.data,p.data,p.size)==0);
    return p;
}

void Reject(const std::uint8_t* data,int count)
{
    State before{};
    before.tick=451; before.score=200; before.random=0xabcdu;
    before.objects[2].lane=2;
    std::array<unsigned char,sizeof(State)> saved{};
    std::memcpy(saved.data(),&before,sizeof(before));
    assert(!MidwayWire::Decode(data,count,before));
    assert(std::memcmp(saved.data(),&before,sizeof(before))==0);
}

void Reseal(Packet& p)
{
    const auto crc=MidwayWire::Detail::Checksum(p.data,p.size-2);
    p.data[p.size-2]=std::uint8_t(crc);
    p.data[p.size-1]=std::uint8_t(crc>>8);
}

void InvalidField(Packet p,int offset,int width,unsigned value)
{
    for (int i=0;i<width;++i)
    {
        auto& dst=p.data[(offset+i)/8];
        const unsigned mask=1u<<((offset+i)%8);
        dst=std::uint8_t((unsigned(dst)&~mask) | (((value>>i)&1u)?mask:0u));
    }
    Reseal(p);
    Reject(p.data,p.size);
}

void BoundaryChecks()
{
    const std::uint8_t digits[]={'1','2','3','4','5','6','7','8','9'};
    assert(MidwayWire::Detail::Checksum(digits,9)==0x29b1u);
    State full{};
    full.game=1; full.tick=540; full.lane=2; full.armed=1;
    full.score=DreamMidway::MaxScore;
    full.hits=63; full.bestCombo=63; full.combo=62; full.misses=255;
    full.feedbackLane=2; full.feedback=2; full.flash=6;
    full.count=DreamMidway::MaxObjects;
    for (int i=0;i<full.count;++i)
        full.objects[i]={i%3 ? DreamMidway::Hazard : DreamMidway::Donut,i%3,39-10*(i/3),40};
    const Packet p=RoundTrip(full);
    assert(p.size==MidwayWire::Capacity);
    Reject(nullptr,p.size);
    Reject(p.data,INT_MIN); Reject(p.data,INT_MAX); Reject(p.data,p.size+1);
    for (int n=0;n<p.size;++n) Reject(p.data,n);
    for (int bit=0;bit<p.size*8;++bit)
    {
        Packet broken=p;
        broken.data[bit/8]^=std::uint8_t(1u<<(bit%8));
        Reject(broken.data,broken.size);
    }
    // Syntactically complete frames with a new CRC must still pass the rules.
    InvalidField(p,0,8,0);               // unsupported version
    InvalidField(p,8,10,601);            // clock overrun
    InvalidField(p,8,10,600);            // terminal frame with live objects
    InvalidField(p,18,2,3);              // unsupported booth
    InvalidField(p,20,4,0);              // trailing objects
    InvalidField(p,20,4,15);             // impossible object count
    InvalidField(p,24,17,100000);         // over score limit
    InvalidField(p,41,2,3);              // fourth lane
    InvalidField(p,43,1,0);              // unarmed moving cart
    InvalidField(p,44,2,0);              // no lane for visible feedback
    InvalidField(p,46,2,3);              // unsupported feedback type
    InvalidField(p,56,6,1);              // combo larger than hits
    InvalidField(p,68,6,2);              // combo larger than best
    InvalidField(p,74,3,7);              // excess flash duration
    InvalidField(p,77,3,1);              // noncanonical padding
    InvalidField(p,80,3,DreamMidway::Cat);
    InvalidField(p,83,2,3);
    InvalidField(p,85,6,40);             // object past expiration
    InvalidField(p,91,5,31);             // invalid lifetime
    State zero{};
    assert(DreamMidway::Begin(zero,0));
    Packet empty=RoundTrip(zero);
    assert(empty.size==MidwayWire::BaseBytes);
    empty.size+=2;
    Reseal(empty);
    Reject(empty.data,empty.size);
    Packet scratch=p;
    full.count=INT_MAX; assert(!scratch.Encode(full) && !scratch.size);
    full.count=1; full.objects[0].age=INT_MIN; assert(!scratch.Encode(full));
    assert(!scratch.Encode(State{}));
    State finalFrame{};
    finalFrame.game=2; finalFrame.tick=DreamMidway::Duration;
    finalFrame.score=65535; RoundTrip(finalFrame);
    finalFrame.score=65536; RoundTrip(finalFrame);
    finalFrame.score=0; RoundTrip(finalFrame);
}

void Scenario()
{
    int bytes=0, frames=0, peak=0, kinds=0;
    std::mt19937 rng(4955);
    for (int game=0;game<DreamMidway::Games;++game)
    {
        for (int n=0;n<120;++n)
        {
            State s{};
            assert(DreamMidway::Begin(s,game,std::uint32_t(rng())));
            while (true)
            {
                const auto p=RoundTrip(s);
                for (int k=0;k<s.count;++k) kinds|=1<<s.objects[k].kind;
                if ((s.tick&1)==0)
                {
                    bytes+=p.size; ++frames;
                    if (peak<p.size) peak=p.size;
                }
                if (DreamMidway::Ended(s)) break;
                int lane=-1;
                if (n%6==1) lane=int(rng()%3);
                if (n%6>=2) lane=DreamMidway::Bot(s,(n%6-1)*25);
                if (lane>=0) (void)DreamMidway::Act(s,lane);
                assert(DreamMidway::Step(s));
            }
        }
    }
    assert(kinds==0xfe);
    std::printf("PASS %d Midway frames sampled at 10 Hz across 360 rounds. %.2f bytes mean, %d peak, %d capacity, excluding RPC overhead. CRC, field, length and stale-output checks passed.\n",
        frames,double(bytes)/frames,peak,MidwayWire::Capacity);
}
}
int main()
{
    BoundaryChecks();
    Scenario();
}
