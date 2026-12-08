"""Compile the real host and client methods together with minimal UE stand-ins.

Keep RPC signatures, UCLASS fields, simulated settings and game rules sourced
from the plugin. Tests invoke both ends of each RPC synchronously in memory.
"""
from pathlib import Path
import re

module = Path(__file__).resolve().parents[2] / 'Plugins/SimpsonsGame/Source/SimpsonsGame'
def read(name):
    return (module/name).read_text(encoding='utf-8')
def region(data, first, stop=None):
    start = data.index(first)
    return data[start:data.index(stop,start) if stop else None] + '\n'

src = r"""
#include "DreamSim.h"
#include "DreamWire.h"
#include "DreamTown.h"
#include "TownWire.h"
#include "DreamRaid.h"
#include "RaidWire.h"
#include "DreamPlanet.h"
#include "DreamMidway.h"
#include "MidwayWire.h"
#include "NightWire.h"
#include "FamilyWire.h"
#include <algorithm>
#include <set>
#include <limits>
#include <array>
#include <cassert>
#include <climits>
#include <cctype>
#include <cstring>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>
using int32=int;
using uint32=std::uint32_t;
#define MoveTemp(X) std::move(X)
using int64=long long;
using uint8=std::uint8_t;
using TCHAR=char;
#define TEXT(X) X
#define UTF8_TO_TCHAR(X) X
#define UCLASS(...)
#define USTRUCT(...)
#define UFUNCTION(...)
#define UPROPERTY(...)
#define GENERATED_BODY(...)
#define SIMPSONSGAME_API
#define UE_LOG(...) assert(false)
enum class ESearchCase {IgnoreCase, CaseSensitive};
struct FString:std::string {
    using std::string::string;
    using std::string::operator=;
    FString()=default;
    FString(const std::string& s):std::string(s){}
    const char* operator*()const{return c_str();}
    bool IsEmpty()const{return empty();}
    void Reset(){clear();}
    int32 Len()const{return static_cast<int32>(size());}
    FString ToLower()const{
        FString copy=*this;
        for(char& c:copy)c=char(std::tolower(static_cast<unsigned char>(c)));
        return copy;
    }
    FString TrimStartAndEnd()const{
        auto start=find_first_not_of(" \t\r\n");
        if(start==npos) return {};
        return substr(start,find_last_not_of(" \t\r\n")-start+1);
    }
    bool Equals(const FString& s, ESearchCase mode=ESearchCase::CaseSensitive)const{
        return mode==ESearchCase::CaseSensitive ? *this==s : ToLower()==s.ToLower();
    }
    bool StartsWith(const FString& s, ESearchCase mode=ESearchCase::IgnoreCase)const{
        return mode==ESearchCase::CaseSensitive ? starts_with(s) : ToLower().starts_with(s.ToLower());
    }
    bool Contains(const FString& s, ESearchCase mode=ESearchCase::IgnoreCase)const{
        return mode==ESearchCase::CaseSensitive ? find(s)!=npos : ToLower().find(s.ToLower())!=npos;
    }
    static FString FromInt(int n){return std::to_string(n);}
#if defined(__GNUC__) || defined(__clang__)
    static FString Printf(const char* fmt,...) __attribute__((format(printf,1,2)));
#else
    static FString Printf(const char* fmt,...);
#endif
};
FString operator/(const FString& a,const FString& b){return a+"/"+b;}
FString FString::Printf(const char* fmt,...) {
    char result[2000];
    std::va_list args; va_start(args,fmt);
    const int n=std::vsnprintf(result,sizeof(result),fmt,args);
    va_end(args); assert(n>=0 && n<int(sizeof(result))); return result;
}
template<class T> struct TArray:std::vector<T> {
    int32 Add(const T& item){this->push_back(item);return this->Num()-1;}
    bool Contains(const T& item)const{return std::find(this->begin(),this->end(),item)!=this->end();}
    void AddUnique(const T& item){if(!Contains(item))this->Add(item);}
    int32 Remove(const T& item){return int32(std::erase(*this,item));}
    void SetNum(int32 size){assert(size>=0);this->resize(size);}
    T& Last(){return this->back();}
    const T& Last()const{return this->back();}
    template<class Fn> T* FindByPredicate(Fn fn){
        auto it=std::find_if(this->begin(),this->end(),fn);
        return it==this->end()?nullptr:&*it;
    }
    template<class Fn> const T* FindByPredicate(Fn fn)const{
        auto it=std::find_if(this->begin(),this->end(),fn);
        return it==this->end()?nullptr:&*it;
    }
    T& AddDefaulted_GetRef(){return this->emplace_back();}
    int Num()const{return int(this->size());}
    bool IsEmpty()const{return this->empty();}
    void Reserve(int n){this->reserve(n);}
    void Reset(int n=0){this->clear();Reserve(n);}
    void Init(const T& v,int n){this->assign(n,v);}
    void Append(const T* p,int n){this->insert(this->end(),p,p+n);}
    bool IsValidIndex(int i)const{return i>=0 && i<Num();}
    const T* GetData()const{return this->data();}
    template<class Fn> void Sort(Fn fn){std::sort(this->begin(),this->end(),fn);}
};
template<class T> using TObjectPtr=T*;
template<class T> using TSharedPtr=T*;
template<class T> struct TWeakObjectPtr {
    T* ptr=nullptr;
    T* Get()const{return ptr;}
    T* operator->()const{return ptr;}
    bool IsValid()const{return ptr!=nullptr;}
    void operator=(T* p){ptr=p;}
};
template<class K,class V> struct Entry{K Key;V Value;};
template<class K,class V> struct TMap:std::vector<Entry<K,V>>{
    int Num()const{return int(this->size());}
    V* Find(const K& key){for(auto& row:*this)if(row.Key==key)return &row.Value;return nullptr;}
    const V* Find(const K& key)const{for(const auto& row:*this) if(row.Key==key) return &row.Value;return nullptr;}
    bool Contains(const K& key)const{return Find(key)!=nullptr;}
    V FindRef(const K& key)const{auto p=Find(key);return p?*p:V{};}
    V& FindOrAdd(const K& key){auto p=Find(key);return p?*p:Add(key);}
    void Reset(){this->clear();}
    void Reserve(int n){this->reserve(n);}
    bool IsEmpty()const{return this->empty();}
    const V& FindChecked(const K& key)const{auto* v=Find(key);assert(v);return *v;}
    V& FindChecked(const K& key){auto* v=Find(key);assert(v);return *v;}
    V& Add(const K& key,const V& value=V{}){
        if(auto* present=Find(key)){*present=value;return *present;}
        return this->emplace_back(Entry<K,V>{key,value}).Value;
    }
    struct Iter{
        TMap* owner;int i;
        explicit operator bool()const{return i<owner->Num();}
        Iter& operator++(){++i;return *this;}
        K& Key(){return owner->at(i).Key;}
        V& Value(){return owner->at(i).Value;}
        void RemoveCurrent(){owner->erase(owner->begin()+i);--i;}
    };
    Iter CreateIterator(){return {this,0};}
    void Remove(const K& key){
        auto it=std::find_if(this->begin(),this->end(),[key](const auto& e){return e.Key==key;});
        if(it!=this->end())this->erase(it);
    }
};
struct FMath{
    template<class T> static T Clamp(T a,T b,T c){return std::clamp(a,b,c);}
    template<class T> static T Max(T a,T b){return std::max(a,b);}
    template<class T> static T Min(T a,T b){return std::min(a,b);}
    template<class T> static T Abs(T a){return std::abs(a);}
    static int CeilToInt(double n){return int(std::ceil(n));}
    static int Rand(){
        static uint32 x=97121;
        x=x*1664525u+1013904223u;
        return int(x>>1);
    }
    static int RandRange(int lo,int hi){assert(hi>=lo);return lo+Rand()%(hi-lo+1);}
    static int RoundToInt(double n){return int(std::round(n));}
    static int FloorToInt(double n){return int(std::floor(n));}
    static int DivideAndRoundUp(int x,int n){return (x+n-1)/n;}
};
namespace SpringfieldClock { inline int issue=20520; inline int Day(){return issue;} }
struct FPlatformTime{
    inline static double now=300;
    static double Seconds(){return now;}
};
template<class T> T* GetDefault(){static T instance;return &instance;}
struct UDreamSettings{
"""
src += '\n'.join(line for line in read('Public/DreamSettings.h').splitlines()
                 if line.strip().startswith(('bool ', 'int32 ', 'float ')))
src += '\n};\n'
src += region(read('Public/DreamAccounts.h'),'struct SIMPSONSGAME_API FDreamProfile','USTRUCT()')
src += r"""
struct UDreamAccounts {
    std::map<FString,FDreamProfile> accounts;
    std::map<FString,DreamTown::Town> towns;
    int saves=0;
    void Create(const FString& name,int unlocks,int pages){
        auto& p=accounts[name]; p.Name=name; p.UnlockMask=unlocks;p.Pages=pages;
        p.RP=1170;p.Wins=14;p.Losses=3;p.BestScore=570;
        DreamTown::Start(towns[name],int(towns.size()));
    }
    FDreamProfile* Find(const FString& n){return accounts.count(n)?&accounts[n]:nullptr;}
    bool LoadTown(const FString& name,DreamTown::Town& t){t=towns.at(name);return true;}
    bool StoreTown(const FString& name,const DreamTown::Town& t){towns.at(name)=t;return DreamTown::Valid(t);}
    bool Flush(){++saves;return true;}
    TArray<FDreamProfile> Profiles(){
        TArray<FDreamProfile> list;
        for(auto& p:accounts)list.Add(p.second);
        return list;
    }
};
struct FDreamChallenge{};
struct FUniqueNetIdRepl{};
struct SWidget{};
struct UAudioComponent{};
struct USoundBase{};
struct ADreamStage{template<class... A> void Present(A&&...){}};
struct ADreamWorldMode;
template<class T> bool IsValid(T* p){return p!=nullptr;}
enum class EMouseLockMode{DoNotLock};
struct FInputModeGameAndUI {
    FInputModeGameAndUI& SetLockMouseToViewportBehavior(EMouseLockMode){return *this;}
    FInputModeGameAndUI& SetHideCursorDuringCapture(bool){return *this;}
};
struct FPlayerState{void SetPlayerName(const FString&){}};
struct EKeys{enum Key{None,N,K,Y,F,P,B,Home,End,PageUp,PageDown,A,D,W,S,Left,Right,Up,Down,SpaceBar,J,Escape,Tab,T,L,R,Enter,M,One,Two,Three,Four,Five,Six,Seven,Eight,Nine,Zero,C,Q,E,V};};
struct AController{};
struct UDreamInstance:AController{void ClearSecret(){}};
class ADreamController;
struct APlayerController:AController{
    using Super=APlayerController;
    ADreamWorldMode* host=nullptr;
    bool bShowMouseCursor=false;
    FPlayerState* PlayerState=nullptr;
    EKeys::Key key=EKeys::None;
    bool IsLocalController(){return true;}
    bool IsInputKeyDown(EKeys::Key k){return k==key;}
    bool WasInputKeyJustPressed(EKeys::Key k){return k==key;}
    void SetInputMode(const FInputModeGameAndUI&){}
    void PlayerTick(float){}
    AController* GetGameInstance(){return nullptr;}
    APlayerController* GetWorld(){return this;}
    template<class T> T* GetAuthGameMode(){return host;}
};
struct AGameModeBase {
    using Super=AGameModeBase;
    void Logout(AController*){}
    bool HasAuthority()const{return true;}
};
template<class T> T* Cast(AController* pc){return static_cast<T*>(pc);}
"""
# Use the actual fields and declarations, including the signatures of all RPCs.
decls = region(read('Public/DreamHost.h'),'struct FTownTarget\n')
decls = re.sub(r'^\s*virtual .*?(?:;|\})\s*$', '', decls, flags=re.M)
decls = decls.replace('ADreamController();', 'ADreamController()=default; void PlayerTick(float);')
decls = decls.replace('ADreamWorldMode();','ADreamWorldMode()=default; void Logout(AController*);')
src += decls.replace('private:', 'public:')
src += r"""
// This harness exercises ownership across online/offline transitions.
// UE ledger file I/O is covered by TheSimpsonsUE5.Planet.Ledger separately.
bool ADreamWorldMode::LoadPlanet(){return true;}
bool ADreamWorldMode::SavePlanet(){bPlanetDirty=false;return true;}
void ADreamController::Reject(const FString&){assert(false);}
void ADreamController::PlayCue(const FString&){}
void ADreamController::UpdateMusic(int32){}
FString DreamLevelName(int32 id){return Dream::Name(id);}
"""
client = read('Private/DreamHost.cpp')
server = read('Private/DreamServer.cpp')
town = read('Private/TownNetwork.cpp')
atlas=read('Private/WorldMapUI.cpp')
src += 'namespace WorldAtlas {\n'
src += region(atlas,'constexpr int32 TabCount','static const TCHAR* TabName(')
src += region(atlas,'static bool Collected(', 'static FString UnlockHint(')
src += '}\n'
src += region(atlas,'void HandleWorldMapInput(ADreamController* PC)', '\n}') + '}\n'
src += region(client,'void ADreamController::TogglePanel(', 'void ADreamController::ClientChallenge_Implementation(')
src += region(server,'bool ADreamWorldMode::Full()', 'void ADreamWorldMode::EndPlay(')
src += region(server,'void ADreamController::ServerMoveDream_Implementation(', 'void ADreamWorldMode::Tick(')
src += region(town,'namespace\n{')
# Include the complete controller, host and snapshot code. Only strip UE includes.
for translation_unit in ('RaidNetwork.cpp','MidwayNetwork.cpp','FamilyNetwork.cpp','PlanetNetwork.cpp','PlanetBattle.cpp'):
    src += re.sub(r'^#include[^\n]*$', '', read('Private/'+translation_unit), flags=re.M) + '\n'
src += region(read('Private/DreamFrames.cpp'),'void ADreamWorldMode::SendFrames()')
src = src.replace('_Implementation(', '(')
