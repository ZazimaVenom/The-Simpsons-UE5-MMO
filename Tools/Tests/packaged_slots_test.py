"""Test the package verifier's isolation and account-slot selection.

The storage, crypto, UE objects and challenge operations are test doubles.
The slot selection, open/flush, reload, cleanup and report code are the plugin's.
A constant test GUID deliberately reproduces collisions across successive runs.
"""
from pathlib import Path
from test_driver import HEADERS, compile_and_run
private = HEADERS.parent / 'Private' 
a=(private/"DreamAccounts.cpp").read_text(encoding="utf-8")
c=(private/"DreamPackageCheck.cpp").read_text(encoding="utf-8")
def sub(x,y):return a[a.index(x):a.index(y,a.index(x))]
q=Path(__file__).with_name("packaged_login_test.py").read_text(encoding="utf-8").split('src = r"""')[1].split('using FName=')[0]
q+="""
#include <cstdint>
#include <map>
#include <vector>
#include <array>
#include <cstring>
#include <climits>
#include <cstdlib>
#define PLATFORM_WINDOWS 1
#define WITH_EDITOR 0
#define MAX_int64 LLONG_MAX
#define MAX_int32 INT_MAX
#define UE_LOG(...)
using uint8=unsigned char;
struct FMemory{static int Memcmp(auto a,auto b,int n){return memcmp(a,b,n);}};
enum class EGuidFormats{Digits};
struct FGuid{
 int n=0; bool operator==(const FGuid& b)const{return n==b.n;}
 bool IsValid()const{return n!=0;}
 static FGuid NewGuid(){return {42};}
 static bool ParseExact(const FString& s,EGuidFormats,FGuid& out){out.n=s.size()==32;return out.n;}
 FString ToString(EGuidFormats)const{return "00000000000000000000000000000042";}
};
struct FPlatformMisc{
 inline static bool exited=false;
 static FString GetEnvironmentVariable(const FString& key){return key=="TEMP"?"/tmp":"123456789012345678901234567890ab";}
 static void RequestExit(bool,const char*){exited=true;}
};
struct FPaths{static FString Combine(const FString&a,const FString&b){return a+"/"+b;}};
struct FFileHelper{
 enum class EEncodingOptions{ForceUTF8WithoutBOM};
 inline static FString report;
 static bool SaveStringToFile(const FString& msg,const TCHAR*,EEncodingOptions){report=msg;return true;}
};
struct AActor{int mode=0;int GetNetMode()const{return mode;}};
constexpr int NM_Standalone=0;
struct ADreamWorldMode:AActor{ADreamWorldMode* GetWorld(){return this;}FString GetMapName(){return "DreamWorld";}};
struct UDreamInstance{bool bOpeningHost=true,bRegister=true;FString LoginName="buildcheck",Secret="password01";void ClearSecret(){Secret.clear();}};
template<class T>struct TArray:std::vector<T>{
 int Num()const{return this->size();}
 void Append(T* p,int n){this->insert(this->end(),p,p+n);}void SetNum(int n){this->resize(n);}T* GetData(){return this->data();}
};
namespace DreamTown{struct Town{};}
struct UTexture2D {};
int missingArt=0;
template<class T> T* LoadObject(void*,const char* path){
 static T image;
 const int id=std::string(path)=="/Game/Simpsons/Art/Crew_Cast.Crew_Cast"?1:
              std::string(path)=="/Game/Simpsons/Art/Crew_Green.Crew_Green"?2:0;
 assert(id);
 return id==missingArt?nullptr:&image;
}
namespace DreamPackageCheck{bool Active();}
namespace DreamProof{using Bytes=std::array<uint8,32>;}
namespace DreamAuth{
struct FCng{static bool Digest(const uint8*,int,std::nullptr_t,DreamProof::Bytes&){return true;}};
bool CanHost(AActor* h){return h&&h->mode!=3;}
// Probe routing only. The native and portable town tests cover actual data conversion.
int ShouldFail=0, Migrated[9]={};
bool MigrateTown(int& value,int32 format){
 assert(format==1 || format==2 || format==3 || format==4 || format==5 || format==6 || format==7 || format==8);
 ++Migrated[format];
 value=format;
 return ShouldFail!=format;
}
"""
q+=sub('constexpr int32 CurrentFormat','static bool CanHost')
q+='''}
struct FDreamChallenge{FString Name,Salt,Nonce;bool create;};
struct Pair{int Value;};
struct UDreamAccounts{
 int LastSlot=-1,Format=0;
 long long Revision=0;
 AActor* Authority=nullptr;
 FGuid SlotGroup{};
 std::vector<Pair> Records;
 static UDreamAccounts* Open(AActor*);
 static UDreamAccounts* OpenSlots(AActor*,const FGuid&);
 static bool VerifyPackagedLogin(AActor*,const FString&,const FString&,FString&);
 bool Flush();
 bool CanWrite()const{return Authority;}
 bool IsSane()const{return Format==9 && Revision>0;}
 int* Find(const FString&){return Records.empty()?nullptr:&Records[0].Value;}
 bool Begin(const FString& n,bool b,FDreamChallenge& p,FString&){p.Name=n;p.create=b;return true;}
 static bool MakeProof(const FString&,const FString& password,bool,const FString&,const FString&,FString&,FString&){return !password.empty();}
 bool Finish(FDreamChallenge& p,const FString&,const FString&,FString&){if(p.create){Records.push_back({100});return Flush();}return !Records.empty();}
 static void Wipe(FString& f){f.Reset();}
 bool LoadTown(const FString&,DreamTown::Town&){return !Records.empty();}
};
template<class T>T* NewObject(){return new T();}
template<class T>T* Cast(T* p){return p;}
struct UGameplayStatics{
 inline static std::map<FString,TArray<uint8>> files;
 inline static bool fail=false;
 static bool DoesSaveGameExist(const FString& s,int){return files.count(s);}
 static bool LoadDataFromSlot(TArray<uint8>& out,const FString& file,int){if(!files.count(file))return false;out=files.at(file);return true;}
 static UDreamAccounts* LoadGameFromMemory(TArray<uint8>& data){auto* o=NewObject<UDreamAccounts>();o->Format=data[0];o->Revision=data[1];o->Records.resize(data[2]);return o;}
 static bool DeleteGameInSlot(const FString& s,int){assert(s.starts_with("SimpsonsBuildCheck_"));return files.erase(s);}
 static bool SaveGameToMemory(UDreamAccounts* o,TArray<uint8>& out){out.push_back(o->Format);out.push_back(o->Revision);out.push_back(o->Records.size());return true;}
 static bool SaveDataToSlot(TArray<uint8>& data,const FString& file,int){files[file]=data;return !fail;}
};
'''
q+=sub('UDreamAccounts* UDreamAccounts::Open(AActor* Host)','#if WITH_DEV_AUTOMATION_TESTS && PLATFORM_WINDOWS')
q+=c[c.index("namespace DreamPackageCheck"):]
q+='''
int main(){
 ADreamWorldMode host; UDreamInstance gi;
 auto& files=UGameplayStatics::files;
 auto* real=UDreamAccounts::Open(&host);assert(real->Flush()&&real->Flush());
 auto initial=files;assert(initial.count("SimpsonAccounts_A")&&initial.count("SimpsonAccounts_B"));
 // Upgrade in memory. The first checkpoint must leave the last legacy slot untouched.
 for(int legacy:{1,2,3,4,5,6,7,8}){
  files=initial;
  auto& old=files.at("SimpsonAccounts_B");
  old[0]=legacy; old[2]=2;
  auto before=files;
  auto* migrated=UDreamAccounts::Open(&host);
  assert(migrated && migrated->Format==9 && migrated->Revision==2 && migrated->LastSlot==1);
  assert(DreamAuth::Migrated[legacy]>=2 && migrated->Records.size()==2);
  for(const auto& row:migrated->Records)assert(row.Value==legacy);
  assert(files==before && migrated->Flush());
  assert(old==before.at("SimpsonAccounts_B") && files.at("SimpsonAccounts_A")[0]==9);
  auto* checkpoint=UDreamAccounts::Open(&host);
  assert(checkpoint && checkpoint->LastSlot==0 && checkpoint->Revision==3 && checkpoint->Records.size()==2);
  DreamAuth::ShouldFail=legacy;
  files=before;
  auto* fallback=UDreamAccounts::Open(&host);
  assert(fallback && fallback->LastSlot==0 && fallback->Revision==1 && files==before);
  files.erase("SimpsonAccounts_A");
  assert(!UDreamAccounts::Open(&host) && files.size()==1 && files.at("SimpsonAccounts_B")==before.at("SimpsonAccounts_B"));
  DreamAuth::ShouldFail=0;
 }
 files=initial;
 files.at("SimpsonAccounts_A")[0]=10;
 auto future=files;
 assert(!UDreamAccounts::Open(&host) && files==future);
 files=initial;
 puts("PASS legacy slot migration dispatch, alternate checkpoint, damaged fallback and newer-format refusal");
 for(missingArt=1;missingArt<=2;missingArt++)assert(!DreamPackageCheck::HasBlockPartyArt());
 missingArt=0;
 assert(DreamPackageCheck::HasBlockPartyArt());
 puts("PASS packaging guard detects either missing Block Party texture under simulated object loading.");
 DreamPackageCheck::CheckWorld(&host,&gi);assert(FPlatformMisc::exited && FFileHelper::report.starts_with("PASS ")&&gi.Secret.IsEmpty());
 assert(files==initial);
 auto* test=UDreamAccounts::OpenSlots(&host,FGuid::NewGuid());assert(test->Flush()&&test->Flush()&&files.size()==4);
 auto* reload=UDreamAccounts::OpenSlots(&host,FGuid::NewGuid());assert(reload->Revision==2&&reload->LastSlot==1&&reload->SlotGroup.IsValid());
 FString detail;
 assert(!UDreamAccounts::VerifyPackagedLogin(&host,"buildcheck","password",detail)&&files.size()==4);
 files=initial;UGameplayStatics::fail=true;
 assert(!UDreamAccounts::VerifyPackagedLogin(&host,"buildcheck","password",detail)&&files==initial);
 host.mode=3;assert(!UDreamAccounts::VerifyPackagedLogin(&host,"buildcheck","password",detail)&&files==initial);
 puts("PASS original slots, GUID group, collision refusal, check flow, reload, rotation, cleanup, forced save failure, client denial");
}
'''
q=q.replace('int Len() const', 'bool EndsWith(const FString& s)const{return ends_with(s);} int Len() const')
compile_and_run('packaged_slots',q,optimise=False)

# Exercise the production field readers, writers and both schema dispatchers.
# Only the Unreal containers and JSON numeric value wrapper are simulated.
bot=(private/'DreamSaves.cpp').read_text(encoding='utf-8')
records=r"""
#include "DreamTown.h"
#include <cassert>
#include <cstdio>
#include <cstdint>
#include <utility>
#include <vector>
using int32=int;
#define TEXT(x) x
#define MoveTemp(x) std::move(x)
template<class T> struct TArray : std::vector<T>
{
    void Reserve(int n){this->reserve(n);}
    void Reset(int n){this->clear();Reserve(n);}
    void Add(T n){this->push_back(n);}
    bool IsEmpty() const{return this->empty();}
    int Num() const{return int(this->size());}
};
struct FCrc { static unsigned StrCrc32(char){return 155;} };
struct FDreamAccountRecord
{
    struct { const char* Name="springfield"; } Profile;
    TArray<int> TownData;
};
enum class EJson { Number, String };
struct FJsonValue
{
    double N;
    EJson Type=EJson::Number;
    bool TryGetNumber(double& out)const{out=N;return true;}
};
using FJsonValueNumber=FJsonValue;
template<class T>struct TSharedPtr
{
    T Value;
    bool Present=true;
    bool IsValid()const{return Present;}
    const T* operator->()const{return &Value;}
};
template<class T>TSharedPtr<T> MakeShared(double n){return {{n}};}
struct FJsonObject
{
    TArray<TSharedPtr<FJsonValue>> Fields;
    bool HasField(const char*)const{return !Fields.IsEmpty();}
    void SetArrayField(const char*,TArray<TSharedPtr<FJsonValue>> data){Fields=std::move(data);}
    bool TryGetArrayField(const char* key,const TArray<TSharedPtr<FJsonValue>>*& data)const
    {
        data=&Fields;
        return HasField(key);
    }
};
"""
records+=sub('constexpr int32 CurrentFormat','constexpr int32 NonceDigits')
records+=sub('static bool WriteTown','static int32 Nibble')
records+=bot[bot.index('constexpr int32 BotSaveFormat'):bot.index('bool Restore(const FString& File')]
records+=r"""
int main()
{
    static_assert(CurrentFormat==9 && BotSaveFormat==9);
    FDreamAccountRecord account;
    FJsonObject bot;
    DreamTown::Town owner{},npc{};
    assert(MigrateTown(account,1) && ReadTown(account.TownData,owner) && !MigrateTown(account,1));
    assert(GetBotTown(bot,1,156,npc) && DreamTown::Valid(npc));
    DreamTown::TodayOpen(owner,20514,true);
    owner.tickets=DreamTown::MaxTickets;
    DreamTown::TodayAdvance(owner,1,800);
    assert(DreamTown::FamilyFinish(owner,0,3,2080,1350)==30);
    owner.questStep=7; owner.questProgress=49;
    owner.shopOwned=0xfff; owner.shopDisplay=0x621;
    owner.reelBest[0]=820; owner.reelBest[5]=2920; owner.reelBest[8]=7890; owner.reelPending=5;
    assert(DreamTown::NightFinish(owner,4,AfterDark::Target(4,3))==24 && DreamTown::NightFinish(owner,6,0)==0);
    owner.expansion=3;
    owner.kind[63]=6; owner.level[63]=1;
    owner.crew[5]=2; owner.training[9]=11;
    assert(WriteTown(owner,account.TownData) && PutBotTown(bot,owner));
    DreamTown::Town loaded{};
    assert(ReadTown(account.TownData,loaded) && loaded.questStep==7 && loaded.questProgress==49);
    assert(loaded.shopOwned==0xfff && loaded.shopDisplay==0x621);
    assert(loaded.reelPending==5 && loaded.reelBest[0]==820 && loaded.reelBest[5]==2920 && loaded.reelBest[8]==7890);
    assert(!GetBotTown(bot,1,156,npc));
    assert(GetBotTown(bot,BotSaveFormat,156,npc) && npc.familyPending==30 && npc.todayPending==12 && npc.questStep==7 && npc.questProgress==49);
    assert(npc.shopOwned==0xfff && npc.shopDisplay==0x621);
    assert(npc.reelPending==5 && npc.reelBest[0]==820 && npc.reelBest[5]==2920 && npc.reelBest[8]==7890);
    for (const auto* saved:{&loaded,&npc})
        assert(saved->nightPending==24 && saved->nightBest[4]==AfterDark::Target(4,3) &&
               saved->nightPlays[4]==1 && saved->nightPlays[6]==1 && !saved->nightBest[6] &&
               saved->expansion==3 && saved->kind[63]==6 && saved->level[63]==1 &&
               saved->crew[5]==2 && saved->training[9]==11);
    assert(DreamTown::FamilyFinish(npc,0,3,2090,1490)==0 && npc.familyTicks[0]==1350);
    const auto full=account.TownData;
    const auto json=bot.Fields;
    assert(full.size()==243 && json.size()==full.size());
    for (int i=0;i<243;++i) assert(full[i]==json[i].Value.N);
    for (int v:{2,3,4,5,6,7,8})
    {
        int n=v==2 ? 68 : v==3 ? 82 : v==4 ? 88 : v==5 ? 119 : v==6 ? 125 : v==7 ? 135 : 150;
        account.TownData=full; bot.Fields=json;
        account.TownData.resize(n); bot.Fields.resize(n);
        assert(MigrateTown(account,v) && ReadTown(account.TownData,owner));
        assert(GetBotTown(bot,v,156,npc) && WriteTown(npc,account.TownData));
        assert(owner.questStep==(v>=6?7:0) && npc.questStep==owner.questStep && owner.questProgress==(v>=6?49:0));
        assert(owner.shopOwned==(v>=6?0xfff:0) && owner.shopDisplay==(v>=6?0x621:0) &&
               npc.shopOwned==owner.shopOwned && npc.shopDisplay==owner.shopDisplay);
        for (const auto* saved:{&owner,&npc})
        {
            assert(saved->reelBest[5]==(v>=7?2920:0) && saved->reelPending==(v>=7?5:0));
            assert(DreamTown::NightTotal(*saved)==(v>=8?3:0) && saved->nightPending==(v>=8?24:0) &&
                   saved->nightPlays[6]==(v>=8?1:0));
            assert(!saved->expansion && !saved->kind[63] && !saved->level[63] && !saved->crew[5] && !saved->training[9]);
        }
        assert(DreamTown::FamilyTotal(owner)==(v>=5?3:0) && DreamTown::FamilyTotal(owner)==DreamTown::FamilyTotal(npc));
        assert(owner.familyPending==(v>=5?30:0) && owner.familyPending==npc.familyPending);
        assert(owner.todayPending==(v>=4?12:0) && owner.todayPending==npc.todayPending);
        for (int i=0;i<n;++i) assert(account.TownData[i]==full[i]);
        account.TownData.resize(n-1);bot.Fields.resize(n-1);
        assert(!MigrateTown(account,v) && !GetBotTown(bot,v,156,npc));
    }
    for(int i=0;i<243;++i)
    {
        bot.Fields=json;
        bot.Fields[i].Value.N+=.5;
        assert(!GetBotTown(bot,BotSaveFormat,156,npc));
        bot.Fields[i].Value.Type=EJson::String;
        assert(!GetBotTown(bot,BotSaveFormat,156,npc));
        bot.Fields[i].Present=false;
        assert(!GetBotTown(bot,BotSaveFormat,156,npc));
    }
    loaded.questStep=26; loaded.questProgress=0;
    loaded.cash=DreamTown::MaxCash; loaded.questCash=500; loaded.questTickets=50;
    assert(PutBotTown(bot,loaded) && WriteTown(loaded,account.TownData));
    assert(GetBotTown(bot,BotSaveFormat,156,npc) && ReadTown(account.TownData,owner));
    for(const auto* restored:{&npc,&owner})
        assert(restored->questStep==26 && restored->questCash==500 && restored->questTickets==50 &&
               restored->todayPending==12 && restored->familyPending==30 &&
               restored->shopOwned==0xfff && restored->shopDisplay==0x621 && restored->reelBest[8]==7890 && restored->reelPending==5);
    puts("PASS crew, training, 64 lots, After Dark, Dream Reels, quest and shop records, partial progress and deferred balances in account and bot data.");
    puts("PASS real account and bot field readers/writers, migrations 1-8, retained rewards and invalid JSON entries.");
}
"""
compile_and_run('packaged_records',records,optimise=False)
