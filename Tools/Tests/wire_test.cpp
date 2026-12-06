#include "DreamWire.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
int main()
{
    using namespace DreamWire;
    std::mt19937 rng(43);
    int largest=0;
    for (int i=0; i<5000; ++i)
    {
        Dream::Runner r{}; r.id=i+20001; r.bot=true;
        Dream::Enter(r,i%9);
        r.rp=1000000000; r.wins=i; r.losses=20000+i;
        for(int j=0;j<i%500;++j) Dream::Step(r,Dream::Bot(r),1.f/30.f);
        Packet p;
        Ghost a[MaxGhosts]{}, b[MaxGhosts]{};
        int n=i%(MaxGhosts+1);
        for(int j=0;j<n;++j) a[j]={100000+j,7.25f*j,-8.125f*j,j%2==0,j==0,j%3==0};
        p.Pack(r,a,n);
        assert(p.ok);
        if(p.size>largest) largest=p.size;
        Dream::Runner q{};
        int m=0;
        Reader reader{p.data,p.size};
        assert(reader.Unpack(q,b,m) && m==n);
        Packet q2;
        q2.Pack(q,b,m);
        assert(q2.ok && q2.size==p.size && !std::memcmp(q2.data,p.data,p.size));
        for(int j=0;j<n;++j)
            assert(a[j].id==b[j].id && a[j].x==b[j].x && std::abs(a[j].y-b[j].y)<=.125f && a[j].rival==b[j].rival);
        Reader cut{p.data,p.size-1}; assert(!cut.Unpack(q,b,m));
        if(i<100) for (int j=0;j<p.size;++j)
        { Reader shortPacket{p.data,j}; assert(!shortPacket.Unpack(q,b,m)); }
        for (int k=0;k<15;++k) p.data[rng()%p.size]=std::uint8_t(rng());
        Reader fuzz{p.data,p.size}; (void)fuzz.Unpack(q,b,m);
    }
    for(int v : {0,-1,1,127,128,65535,std::numeric_limits<int>::max(),std::numeric_limits<int>::min()})
    {
        Packet p; p.Number(v); Reader rd{p.data,p.size}; assert(rd.Number()==v && rd.ok);
    }
    std::printf("PASS 5000 snapshots, truncation, corruption safety, signed integer boundaries; max observed %d bytes.\n",largest);
}
