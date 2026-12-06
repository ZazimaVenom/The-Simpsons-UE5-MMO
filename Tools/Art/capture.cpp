// Offline data extractor for THE SIMPSONS (US LoROM), not a general-purpose emulator.
// Emulate the cartridge's 65816 graphics loading routines, recording VRAM, CGRAM and OAM.
// APU acknowledgments and VBlank timing are synthesized. No supplied code executes natively.
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <utility>
#include <sstream>
#include <set>
using u8 = uint8_t;
using u16 = uint16_t;
using u32 = uint32_t;
static u8 rom[1048576], ram[131072], reg[65536], vram[65536], cgram[512], oam[544], scroll[16];
static int va, ca, oa, wa, vtoggle, cycles, frame, joy, irqDepth;
static int a,x,y,s=0x1ff,p=0x34,d,db,pc=0x8000; 
static int route=-1, serialPosition=0;
static bool serial=false;
static int mx,ix, logtrace=0;
static int mem16(const u8 *q) {return q[0]|(q[1]<<8);}
static u8 rd(int t) {
    t &= 0xffffff;
    if((t>>17)==63) return ram[t&131071];
    if(t&0x8000 || (t&0x400000)) return rom[(((t>>16)&31)<<15)|(t&32767)];
    t &= 65535;
    if(t<0x2000)return ram[t];
    switch(t){
    case 0x2137: vtoggle=0;return 0;
    case 0x213d:return (vtoggle++&1)?0:((serial&&irqDepth)?228:6);
    case 0x4016: if(serial){int b=serialPosition--;return b>=0 ? (joy>>b)&1 : 1;}break;
    case 0x4210: return 0x82;
    case 0x4212: return (cycles%11000<1350)?0x80:0;
    case 0x4218: return joy;
    case 0x4219: return joy>>8;
    case 0x2140: if(a==0xbbaa && !(p&32))return 0xaa;break;
    case 0x2141: if(a==0xbbaa && !(p&32))return 0xbb;break;
    case 0x2180:return ram[wa++ &131071];
    }
    return reg[t];
}
static int word(int t){int l=rd(t);return l|(rd(t+1)<<8);}
static int addr24(int t){int l=word(t);return l|(rd(t+2)<<16);}
static int rw(int t,int mask){return mask==255?rd(t):word(t);}
static void wr(int t,u8 v);
static void dma(int ch){
    u8* r=reg+0x4300+16*ch;
    int src=mem16(r+2),count=mem16(r+5);if(!count)count=65536;
    static const int pat[8][4]={{0,0,0,0},{0,1,0,1},{0,0,0,0},{0,0,1,1},{0,1,2,3},{0,1,0,1},{0,0,0,0},{0,0,1,1}};
    int delta=(r[0]&8)?0:((r[0]&16)?-1:1);
    if(logtrace>1)fprintf(stderr,"D %02x%04x -> %02x %04x %x\n",r[4],src,r[1],va,count);
    for(int n=0;n<count;n++){
        int t=(r[4]<<16)|src, u=0x2100+((r[1]+pat[r[0]&7][n&3])&255);
        if(r[0]&128)wr(t,rd(u));else wr(u,rd(t));
        src=(src+delta)&65535;
    }
    r[2]=src;r[3]=src>>8;r[5]=r[6]=0;
}
static void wr(int t,u8 v){
    t &= 0xffffff;
    if((t>>17)==63){ram[t&131071]=v;return;}
    if(t&0x8000 || (t&0x400000))return;
    t &= 65535;
    if(t<0x2000){ram[t]=v;return;}
    reg[t]=v;
    if(t>=0x210d && t<=0x2114){
        int i=(t-0x210d)*2;scroll[i]=scroll[i+1];scroll[i+1]=v;
    }
    switch(t){
    case 0x2102:case 0x2103:oa=(mem16(reg+0x2102)&511)*2;break;
    case 0x2104: oam[oa<512?oa:512+(oa&31)]=v;oa=(oa+1)&1023;break;
    case 0x2116:case 0x2117:va=mem16(reg+0x2116);break;
    case 0x2118:case 0x2119:{
        vram[(va*2+(t&1))&65535]=v;
        static const int step[4]={1,32,128,128};
        if((t&1)==(reg[0x2115]>>7))va=(va+step[reg[0x2115]&3])&65535;
        break;}
    case 0x2121:ca=v*2;break;
    case 0x2122:cgram[ca++ &511]=v;break;
    case 0x2180:ram[wa++ &131071]=v;break;
    case 0x2181:case 0x2182:case 0x2183:wa=mem16(reg+0x2181)+((reg[0x2183]&1)<<16);break;
    case 0x4016:serialPosition=15;break;
    case 0x4203:{int q=reg[0x4202]*v;reg[0x4216]=q;reg[0x4217]=q>>8;break;}
    case 0x4206:{int n=mem16(reg+0x4204);int q=v?n/v:65535,r=v?n%v:n;
        reg[0x4214]=q;reg[0x4215]=q>>8;reg[0x4216]=r;reg[0x4217]=r>>8;break;}
    case 0x420b:for(int ch=0;ch<8;ch++)if(v&(1<<ch))dma(ch);break;
    }
}
static void put(int t,int v,int mask){wr(t,v);if(mask!=255)wr(t+1,v>>8);}
static void push(int v){wr(s,v);s=(s-1)&65535;}
static void pushw(int v){push(v>>8);push(v);}
static int pop(){s=(s+1)&65535;return rd(s);}
static int popw(){int l=pop();return l|(pop()<<8);}
static int fetch(){return rd(pc++);}
static int fw(){int l=fetch();return l|(fetch()<<8);}
static int fl(){int l=fw();return l|(fetch()<<16);}
static int next(int m){return m==255?fetch():fw();}
static int nz(int n,int m){n&=m;p=(p&~130)|(n?0:2)|((n&((m+1)>>1))?128:0);return n;}
static void setA(int v){a=(a&~mx)|nz(v,mx);}
static void cmp(int g,int v,int mask){nz((g&mask)-v,mask);p=(p&~1)|((g&mask)>=v);}
static void branch(bool yes){int b=(int8_t)fetch();if(yes)pc+=b;}
static void status(int z){p=z;if(p&16){x&=255;y&=255;}}
static void jump(int t){pc=(pc&0xff0000)|(t&65535);}
static int indexed(int r){return (db<<16)+fw()+r;}
static int dp(int n=0){return (d+fetch()+n)&65535;}
static void step(){
    if(logtrace==1)fprintf(stderr,"%06x %02x A%04x X%04x Y%04x D%04x DB%02x S%04x P%02x\n",pc,rd(pc),a,x,y,d,db,s,p);
    if(pc==0x1587f1 && route>=0 && ram[0x140]==0){ram[0x140]=route;if(getenv("ART_SECOND"))ram[route==3?0x150:0x107]=1;route=-1;}
    int op=fetch(), k=op&31, f=op>>5, t=0, v=0;
    mx=(p&32)?255:65535;ix=(p&16)?255:65535;
    if((((op&1)&&(op&15)!=11)||k==0x12)&&!(k==9 && f==4)){
        switch(k){
        case 1:t=(db<<16)+word(dp(x));break;
        case 3:t=s+fetch();break;
        case 5:t=dp();break;
        case 7:t=addr24(dp());break;
        case 9:t=pc;pc+=(mx==255?1:2);break;
        case 13:t=indexed(0);break;
        case 15:t=fl();break;
        case 17:t=(db<<16)+word(dp())+y;break;
        case 18:t=(db<<16)+word(dp());break;
        case 19:t=(db<<16)+word(s+fetch())+y;break;
        case 21:t=dp(x);break;
        case 23:t=addr24(dp())+y;break;
        case 25:t=indexed(y);break;
        case 29:t=indexed(x);break;
        case 31:t=fl()+x;break;
        }
        if(f==4){put(t,a,mx);return;}
        v=rw(t,mx);
        switch(f){
        case 0:setA(a|v);break;
        case 1:setA(a&v);break;
        case 2:setA(a^v);break;
        case 3:case 7:{
            if(f==7)v^=mx;
            int r=(a&mx)+v+(p&1);
            p=(p&~65)|(r>mx)|(((~(a^v)&(a^r))&((mx+1)>>1))?64:0);
            setA(r);break;}
        case 5:setA(v);break;
        case 6:cmp(a,v,mx);break;
        }
        return;
    }
    if((k==6||k==14||k==22||k==30||(k==10&&f<4))&&f!=4&&f!=5){
        if(k==10)v=a&mx;
        else{t=(k&8)?indexed(k&16?x:0):dp(k&16?x:0);v=rw(t,mx);}
        int c=p&1;
        switch(f){
        case 0:case 1:v=v*2+(f==1?c:0);p=(p&~1)|(v>mx);break;
        case 2:case 3:p=(p&~1)|(v&1);v=(v>>1)|((f==3&&c)?(mx+1)>>1:0);break;
        case 6:v--;break;case 7:v++;break;
        }
        if(k==10)setA(v);else put(t,nz(v,mx),mx);
        return;
    }
    if(k==16){static const int bits[]={128,64,1,2};branch(bool(p&bits[f>>1])==bool(f&1));return;}
    switch(op){
    case 0x04:case 0x0c:case 0x14:case 0x1c:
        t=(k&8)?indexed(0):dp();v=rw(t,mx);p=(p&~2)|((a&v)?0:2);put(t,(k&16)?(v&~a):(v|a),mx);break;
    case 0x08:push(p);break;case 0x0b:pushw(d);break;
    case 0x18:p&=~1;break;case 0x1a:setA(a+1);break;case 0x1b:s=a;break;
    case 0x20:t=fw();pushw(pc-1);jump(t);break;
    case 0x22:t=fl();push(pc>>16);pushw(pc-1);pc=t;break;
    case 0x24:case 0x2c:case 0x34:case 0x3c:case 0x89:
        if(op==0x89)v=next(mx);
        else{t=(k&8)?indexed(k&16?x:0):dp(k&16?x:0);v=rw(t,mx);p=(p&~192)|((v>>(mx==255?0:8))&192);}
        p=(p&~2)|((a&v)?0:2);break;
    case 0x28:status(pop());break;case 0x2b:d=nz(popw(),65535);break;
    case 0x38:p|=1;break;case 0x3a:setA(a-1);break;case 0x3b:a=nz(s,65535);break;
    case 0x40:status(pop());pc=popw();pc|=pop()<<16;irqDepth--;break;
    case 0x44:case 0x54:{
        db=fetch();t=fetch();int delta=op==0x54?1:-1;
        do{wr((db<<16)+y,rd((t<<16)+x));x=(x+delta)&ix;y=(y+delta)&ix;a=(a-1)&65535;}while(a!=65535);break;}
    case 0x48:if(mx==255)push(a);else pushw(a);break;
    case 0x4b:push(pc>>16);break;case 0x4c:t=fw();jump(t);break;
    case 0x58:p&=~4;break;case 0x5a:if(ix==255)push(y);else pushw(y);break;
    case 0x5b:d=nz(a,65535);break;case 0x5c:pc=fl();break;
    case 0x60:jump(popw()+1);break;case 0x62:t=(int16_t)fw();pushw(pc+t);break;
    case 0x64:case 0x74:case 0x9c:case 0x9e:t=(op&8)?indexed(op==0x9e?x:0):dp(op==0x74?x:0);put(t,0,mx);break;
    case 0x68:setA(mx==255?pop():popw());break;
    case 0x6b:pc=(popw()+1)&65535;pc|=pop()<<16;break;
    case 0x6c:jump(word(fw()));break;
    case 0x78:p|=4;break;case 0x7a:y=nz(ix==255?pop():popw(),ix);break;
    case 0x7b:a=nz(d,65535);break;
    case 0x7c:case 0xfc:t=fw();t=word((pc&0xff0000)+((t+x)&65535));if(op==0xfc)pushw(pc-1);jump(t);break;
    case 0x80:branch(true);break;case 0x82:t=(int16_t)fw();pc+=t;break;
    case 0x84:case 0x8c:case 0x94:case 0x86:case 0x8e:case 0x96:
        t=(k&8)?indexed(0):dp((k&16)?((k&2)?y:x):0);put(t,k&2?x:y,ix);break;
    case 0x88:y=nz(y-1,ix);break;case 0x8a:setA(x);break;case 0x8b:push(db);break;
    case 0x98:setA(y);break;case 0x9a:s=x;break;case 0x9b:y=nz(x,ix);break;
    case 0xa0:y=nz(next(ix),ix);break;case 0xa2:x=nz(next(ix),ix);break;
    case 0xa4:case 0xac:case 0xb4:case 0xbc:case 0xa6:case 0xae:case 0xb6:case 0xbe:{
        int r=(k&16)?((k&2)?y:x):0;
        t=(k&8)?indexed(r):dp(r);v=nz(rw(t,ix),ix);if(k&2)x=v;else y=v;break;}
    case 0xa8:y=nz(a,ix);break;case 0xaa:x=nz(a,ix);break;case 0xab:db=nz(pop(),255);break;
    case 0xb8:p&=~64;break;case 0xba:x=nz(s,ix);break;case 0xbb:x=nz(y,ix);break;
    case 0xc0:case 0xe0:case 0xc4:case 0xe4:case 0xcc:case 0xec:
        v=k==0?next(ix):rw(k==4?dp():indexed(0),ix);cmp(op&32?x:y,v,ix);break;
    case 0xc2:status(p&~fetch());break;case 0xc8:y=nz(y+1,ix);break;
    case 0xca:x=nz(x-1,ix);break;case 0xcb:cycles=10999;break;
    case 0xd4:pushw(word(dp()));break;case 0xd8:p&=~8;break;
    case 0xda:if(ix==255)push(x);else pushw(x);break;
    case 0xdc:pc=addr24(fw());break;
    case 0xe2:status(p|fetch());break;case 0xe8:x=nz(x+1,ix);break;
    case 0xea:break;case 0xeb:a=((a&255)<<8)|(a>>8);nz(a,255);break;
    case 0xf4:pushw(fw());break;case 0xf8:p|=8;break;
    case 0xfa:x=nz(ix==255?pop():popw(),ix);break;case 0xfb:p|=1;break;
    default:fprintf(stderr,"Unsupported op %02x at %06x, frame %d\n",op,pc-1,frame);exit(3);
    }
}
static void snapshot(){
    char name[64];snprintf(name,sizeof(name),"frame%04d.bin",frame);
    FILE*f=fopen(name,"wb");if(!f)exit(4);
    for(auto r: {std::pair<u8*,size_t>{vram,sizeof vram},{cgram,sizeof cgram},{oam,sizeof oam},{reg+0x2100,64},{scroll,16},{ram,sizeof ram}})fwrite(r.first,1,r.second,f);
    fclose(f);
}
int main(int argc,char**argv){
    if(argc<3)return 1;
    serial=getenv("ART_SERIAL")!=nullptr;
    if(getenv("ART_ROUTE"))route=atoi(getenv("ART_ROUTE"));
    FILE*f=fopen(argv[1],"rb");if(!f || fread(rom,1,sizeof rom,f)!=sizeof rom)return 2;fclose(f);
    int end=atoi(argv[2]),interval=argc>3?atoi(argv[3]):10;
    std::set<int> wanted;
    if(const char *list=std::getenv("ART_FRAMES")){
        std::istringstream in(list);
        int value;while(in>>value)wanted.insert(value);
    }
    if(interval<1 || end<0 || end>20000)return 5;
    for(frame=0;frame<=end;frame++){
        joy=0;
        for(int j=4;j+2<argc;j+=3)if(frame>=atoi(argv[j])&&frame<=atoi(argv[j+1]))joy|=strtol(argv[j+2],nullptr,16);
        if(reg[0x4200]&128 && !irqDepth && db==0){push(pc>>16);pushw(pc);push(p);p=(p&~8)|4;pc=word(0xffea);irqDepth++;}
        for(cycles=0;cycles<11000;cycles++)step();
        if(wanted.empty()?(frame%interval==0||frame==end):wanted.count(frame)>0){
            fprintf(stderr,"%04d PC=%06x A=%04x X=%04x Y=%04x S=%04x P=%02x DB=%02x NMI=%02x irq=%d Mode=%02x Bright=%02x Game=%02x CG=%04x\n",frame,pc,a,x,y,s,p,db,reg[0x4200],irqDepth,reg[0x2105],reg[0x2100],ram[0x140],mem16(cgram));
            snapshot();
        }
    }
}
