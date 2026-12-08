"""Exercise the real menu travel decision without a loose package filesystem.

The engine's URL parser and travel functions are stand-ins. They record calls,
without installing Unreal, opening a socket or loading a level. The account
name rules, connection code, settings defaults and secret reset come from the
plugin. Intentionally provide no FPackageName or editor APIs.
"""
from test_driver import HEADERS, compile_and_run


def section(text, start, end):
    pos = text.index(start)
    return text[pos:text.index(end, pos)]


private = HEADERS.parent / 'Private'
host = (private / 'DreamHost.cpp').read_text(encoding='utf-8')
auth = (private / 'DreamAccounts.cpp').read_text(encoding='utf-8')
settings = (HEADERS / 'DreamSettings.h').read_text(encoding='utf-8')

src = r"""
#include <cassert>
#include "../Private/NxtMenuDraw.h"
#include <charconv>
#include <cctype>
#include <cstdio>
#include <string>
#define TEXT(S) S
using TCHAR=char;
using int32=int;
enum class ESearchCase { IgnoreCase };
struct FString:std::string {
    using std::string::string;
    using std::string::operator=;
    FString()=default;
    FString(const std::string& v):std::string(v){}
    int Len() const { return int(size()); }
    bool IsEmpty() const { return empty(); }
    void Reset(){ clear(); }
    const char* operator*() const { return c_str(); }
    FString TrimStartAndEnd() const {
        auto left=find_first_not_of(' ');
        return left==npos ? FString() : FString(substr(left,find_last_not_of(' ')-left+1));
    }
    FString ToLower() const {
        FString copy=*this;
        for(char& c:copy)c=char(std::tolower(static_cast<unsigned char>(c)));
        return copy;
    }
    bool StartsWith(const FString& v,ESearchCase) const { return ToLower().starts_with(v.ToLower()); }
    static FString Printf(const char* fmt,const char* ip,int port){
        char result[96];
        const int n=std::snprintf(result,sizeof(result),fmt,ip,port);
        assert(n>0 && n<int(sizeof(result)));
        return result;
    }
};
using FName=FString;
struct FIPv4Address {
    FString address;
    static bool Parse(const FString& value,FIPv4Address& out){
        const char* p=value.data();
        const char* end=p+value.size();
        for(int i=0;i<4;++i){
            unsigned octet=0;
            const auto [q,ec]=std::from_chars(p,end,octet);
            if(ec!=std::errc() || octet>255)return false;
            if(i==3){ if(q!=end)return false; }
            else { if(q==end || *q!='.')return false; p=q+1; }
        }
        out.address=value;
        return true;
    }
    FString ToString() const { return address; }
};
struct FPlatformTime { static double Seconds(){ return 42.5; } };
template<class T>T* GetDefault(){ static T settings; return &settings; }
template<class T>T* Cast(T* value){ return value; }
struct UDreamAccounts {
    static bool ValidName(const FString&);
    static void Wipe(FString& v){ v.clear(); }
};
struct UDreamInstance {
    FString LoginName,Secret,LastError;
    bool bOpeningHost=false,bRegister=false;
    void ClearSecret();
};
enum ETravelType { TRAVEL_Relative, TRAVEL_Absolute };
struct ADreamController {
    UDreamInstance* instance=nullptr;
    bool bOnMenu=true,bConnecting=false,local=true;
    double ConnectingSince=0;
    FString Notice,map,url;
    int opens=0,joins=0;
    UDreamInstance* GetGameInstance() const { return instance; }
    bool IsLocalController() const { return local; }
    void ClientTravel(const FString& address,ETravelType type){
        assert(type==TRAVEL_Absolute);
        ++joins; url=address;
    }
    int sounds=0,options=0;
    void MenuSound(bool){++sounds;}
    void TogglePresentation(bool){++options;}
    void Connect(bool,bool,const FString&,const FString&);
};
struct UGameplayStatics {
    static void OpenLevel(ADreamController* pc,const FName& map,bool absolute){
        assert(absolute);
        ++pc->opens; pc->map=map;
    }
};
struct UDreamSettings {
"""
src += '\n'.join(line for line in settings.splitlines()
                 if line.strip().startswith(('FString ServerAddress ', 'int32 Port ')))
src += '\n};\n'
src += section(host, 'constexpr auto PlayMap', ';') + ';\n'
src += section(auth, 'bool UDreamAccounts::ValidName(', 'void UDreamAccounts::Wipe(')
src += section(host, 'void UDreamInstance::ClearSecret()', 'void UDreamInstance::Shutdown()')
src += section(host, 'void ADreamController::Connect(', 'void ADreamController::Leave()')
src += r"""
namespace NxtMenu {
struct FText{
    FString data;
    FString ToString(){return data;}
    static FText GetEmpty(){return {};}
};
struct Entry {
    FText value;
    FText GetText(){return value;}
    void SetText(const FText& v){value=v;}
};
struct Weak{
    ADreamController* pc;
    ADreamController* Get(){return pc;}
};
enum class EFocusCause{SetDirectly};
struct FSlateApplication{
    static FSlateApplication& Get(){static FSlateApplication ui;return ui;}
    void SetKeyboardFocus(Entry*,EFocusCause){}
};
struct Box{
    Weak Owner;
    Entry name,password;
    Entry* Fields[2]={&name,&password};
    bool bCreate=false;
    explicit Box(ADreamController* pc):Owner{pc}{}
"""
src+=section((private/'NxtMenu.cpp').read_text(), '    void Activate(int32 I)', '\n};')
src+=r"""
};
}
struct Menu:ADreamController {
    UDreamInstance gi;
    Menu(){ instance=&gi; }
    void NoTravel() const {
        assert(!bConnecting && !opens && !joins && !ConnectingSince);
        assert(gi.Secret.empty() && gi.LoginName.empty() && !gi.bRegister && !gi.bOpeningHost);
    }
};
int main(){
    auto& cfg=*GetDefault<UDreamSettings>();
    assert(cfg.ServerAddress=="127.0.0.1" && cfg.Port==7779);
    for(bool host:{true,false})for(bool create:{true,false}){
        using namespace NxtMenu;
        Menu pc;
        Box ui(&pc);
        ui.Activate(Motion);ui.Activate(Music);
        assert(pc.options==2);pc.NoTravel();
        ui.name.value.data="BOT_4";ui.Activate(Host);pc.NoTravel();
        ui.name.value.data="  ElBarto  ";ui.password.value.data="bad";
        ui.Activate(Join);pc.NoTravel();
        ui.password.value.data="Test_only_42";
        ui.Activate(CreateTab);
        if(!create)ui.Activate(LoginTab);
        ui.Activate(host?Host:Join);
        assert(pc.bConnecting && pc.gi.bRegister==create && pc.gi.bOpeningHost==host);
        assert(ui.password.value.data.empty() && pc.gi.LoginName=="elbarto" && pc.gi.Secret=="Test_only_42");
        ui.Activate(Join);ui.Activate(Host);ui.Activate(LoginTab);
        assert(ui.bCreate==create && pc.opens+pc.joins==1);
    }
    std::puts("PASS native NXT action method through Connect, both modes and destinations, tab changes, field clear, presentation switches and busy guard.");
    for(bool host:{true,false})for(bool create:{true,false}){
        Menu pc;
        pc.gi.LastError="old error";
        pc.Connect(host,create,"Admin","Test_only_42");
        assert(pc.bConnecting && pc.ConnectingSince==42.5 && !pc.Notice.empty());
        assert(pc.gi.LoginName=="admin" && pc.gi.Secret=="Test_only_42" && pc.gi.LastError.empty());
        assert(pc.gi.bOpeningHost==host && pc.gi.bRegister==create);
        if(host)assert(pc.opens==1 && !pc.joins && pc.map=="/Game/Simpsons/Maps/DreamWorld");
        else assert(pc.joins==1 && !pc.opens && pc.url=="127.0.0.1:7779");
        pc.Connect(!host,!create,"Other","Changed_42");
        assert(pc.opens+pc.joins==1 && pc.gi.LoginName=="admin" && pc.gi.Secret=="Test_only_42");
        assert(pc.gi.bOpeningHost==host && pc.gi.bRegister==create);
    }
    cfg.ServerAddress="192.0.2.23";cfg.Port=31872;
    Menu client;
    client.Connect(false,false,"A_B","12345678");
    assert(client.url=="192.0.2.23:31872" && client.joins==1 && !client.opens);
    assert(client.gi.LoginName=="a_b" && !client.gi.bRegister && !client.gi.bOpeningHost);
    auto invalid=[](const FString& name,const FString& password){
        Menu pc;pc.Connect(false,true,name,password);pc.NoTravel();assert(!pc.Notice.empty());
    };
    for(const char* name:{"ab","bad name","BOT_4","a-b","abcdefghijklmnopqrstu"})invalid(name,"abcdefgh");
    invalid("Admin","1234567");invalid("Admin",FString(129,'x'));
    for(int port:{0,-1,65536}){ cfg.Port=port;invalid("Admin","12345678"); }
    cfg.Port=7779;cfg.ServerAddress="300.0.0.1";invalid("Admin","12345678");
    cfg=UDreamSettings{};
    Menu missing;missing.instance=nullptr;
    missing.Connect(true,true,"Admin","Test_only_42");missing.NoTravel();
    assert(!missing.Notice.empty() && missing.Notice.find("Run Simpsons Setup")==FString::npos);
    Menu remote;remote.local=false;remote.Connect(true,false,"Admin","Test_only_42");remote.NoTravel();
    Menu away;away.bOnMenu=false;away.Connect(false,true,"Admin","Test_only_42");away.NoTravel();
    std::puts("PASS menu Connect without loose map files: host, join, new and existing accounts, configured endpoint, validation and duplicate-click guards.");
}
"""
compile_and_run('packaged_login', src)
