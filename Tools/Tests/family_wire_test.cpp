#include "FamilyWire.h"
#include <algorithm>
#include <cassert>
#include <climits>
#include <cstdio>
#include <cstring>

namespace
{
using namespace FamilyWire;
using namespace FamilySim;

void Verify(const View& v)
{
    Packet p;
    assert(p.Encode(v) && p.size==BaseBytes+PeerBytes*v.count);
    View back{};
    assert(Decode(p.data,p.size,back));
    assert(back.count==v.count && back.state.route==v.state.route && back.state.hero==v.state.hero);
    assert(back.state.x==v.state.x && back.state.y==v.state.y && back.state.face==v.state.face);
    assert(back.state.mask==v.state.mask && back.state.score==v.state.score && back.state.floor==v.state.floor);
    assert(back.state.tick==v.state.tick && back.state.outcome==v.state.outcome && back.state.hp==v.state.hp);
    assert(back.state.vx==v.state.vx && back.state.vy==v.state.vy && back.state.active==v.state.active);
    assert(back.state.cooldown==v.state.cooldown && back.state.invuln==v.state.invuln && back.state.stun==v.state.stun);
    assert(back.state.checkpoint==v.state.checkpoint && !back.state.held && !back.state.coyote && !back.state.extra && !back.state.buffer);
    for (int i=0;i<v.count;++i)
    {
        const auto& a=v.peers[i]; const auto& b=back.peers[i];
        assert(a.id==b.id && a.hero==b.hero && a.x==b.x && a.y==b.y && a.bot==b.bot);
        assert(a.vx==b.vx && a.vy==b.vy && a.face==b.face && a.active==b.active && a.floor==b.floor);
    }
    Packet two;
    assert(two.Encode(back) && two.size==p.size && !std::memcmp(p.data,two.data,p.size));
}
void Refuse(const Packet& p)
{
    View saved{};
    saved.state.route=76;
    assert(!Decode(p.data,p.size,saved) && saved.state.route==76 && !saved.count);
}
void Fuzz()
{
    View v{};
    assert(Start(v.state,0,0));
    v.count=MaxGhosts;
    for (int i=0;i<v.count;++i)
        v.peers[i]={INT_MAX-i,4-i,40,768,25,-32,-1,255,0,i!=0};
    Verify(v);
    Packet p;
    assert(p.Encode(v) && p.size==Capacity);
    View out;
    assert(!Decode(nullptr,0,out));
    assert(!Decode(nullptr,p.size,out));
    for (int n:{-1,INT_MIN,INT_MAX,Capacity+1}) assert(!Decode(p.data,n,out));
    for (int i=0;i<p.size;++i)
    {
        assert(!Decode(p.data,i,out));
        for (int bit=0;bit<8;++bit)
        {
            auto other=p;
            other.data[i]^=std::uint8_t(1<<bit);
            Refuse(other);
        }
    }
    for (int index:{0,1,3,5,7,8,9,10,16,21,22,23,27,29,31,32,33,35,36})
    {
        auto other=p;
        other.data[index]=255;
        FamilyWire::Detail::Put(other.data+other.size-2,FamilyWire::Detail::Checksum(other.data,other.size-2),2);
        Refuse(other);
    }
    v.peers[1].id=v.peers[0].id;
    assert(!p.Encode(v) && !p.size);
    for (int n:{INT_MIN,-1,MaxGhosts+1,INT_MAX})
    {
        v.count=n;
        assert(!p.Encode(v) && !p.size);
    }
    v.count=0; v.state.route=INT_MAX;
    assert(!p.Encode(v));
}
}
int main()
{
    int frames=0;
    Fuzz();
    for (int route=0;route<Routes;++route)
    {
        for (int hero=0;hero<Heroes;++hero)
        {
            View view;
            assert(Start(view.state,route,hero));
            do
            {
                Verify(view);
                ++frames;
                Step(view.state,Bot(view.state));
                view.count=view.state.tick%(MaxGhosts+1);
                for (int i=0;i<view.count;++i)
                {
                    const auto& r=view.state;
                    view.peers[i]={i+1,(hero+i)%Heroes,r.x,r.y,r.vx,r.vy,r.face,r.active,r.floor,i==1};
                }
            } while (Active(view.state));
            Verify(view);
        }
    }
    std::printf("PASS %d family frames over 50 runs, %d to %d bytes, private state excluded, corruption and bounds rejected.\n",frames,BaseBytes,Capacity);
}
