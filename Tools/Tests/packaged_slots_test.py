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
namespace DreamPackageCheck{bool Active();}
namespace DreamProof{using Bytes=std::array<uint8,32>;}
namespace DreamAuth{
struct FCng{static bool Digest(const uint8*,int,std::nullptr_t,DreamProof::Bytes&){return true;}};
bool CanHost(AActor* h){return h&&h->mode!=3;}
bool FirstTown(int&){return true;}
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
 bool IsSane()const{return Format==2 && Revision>0;}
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
