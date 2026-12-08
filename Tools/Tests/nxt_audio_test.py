"""Compile the actual local audio selection methods against an in-memory sound bank."""
from test_driver import HEADERS, compile_and_run
code=(HEADERS.parent/'Private/DreamHost.cpp').read_text(encoding='utf-8')
src=r"""
#include "NxtSound.h"
#include "NightSim.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
#define TEXT(x) x
#define TCHAR_TO_UTF8(x) x
#define UTF8_TO_TCHAR(x) x
using TCHAR=char;
using int32=int;
struct FString : std::string {
    using std::string::string;
    const char* operator*()const{return c_str();}
    static FString Printf(const char* fmt,int a,int b){char s[64];std::snprintf(s,sizeof(s),fmt,a,b);return s;}
};
struct FMath{template<class T> static T Clamp(T v,T l,T h){return std::clamp(v,l,h);}};
struct UDreamSettings {
    bool bUseBroadcastAudio=false,bClassicMenuMusic=false;
    float MusicVolume=.55f, EffectsVolume=.70f, VoiceVolume=.85f;
};
template<class T> T* GetDefault(){static T data{};return &data;}
struct UDreamInstance {bool bSoundtrack=true,bTitleMotion=true;};
template<class T> T* Cast(UDreamInstance* d){return d;}
struct USoundBase{std::string name;};
struct UAudioComponent{void FadeOut(float,float){} void Stop(){}};
bool IsValid(UAudioComponent* p){return p!=nullptr;}
struct ADreamController{
    std::map<std::string,USoundBase> bank;
    USoundBase* LoadCue(const FString& cue){auto it=bank.find(cue);return it==bank.end()?nullptr:&it->second;}
    void Add(const char* k){bank[k]={k};}
    bool bOnMenu=true,bConnecting=false,bSoundtrack=true,bTitleMotion=true,bShowMidway=false;
    bool bShowNight=false;
    AfterDark::State NightGame{};
    int FamilyRun=0;
    int32 Panel=4,MusicLevel=-100;
    struct{int aux=0,hp=6;}Self;
    UDreamInstance gi;
    UDreamInstance* GetGameInstance(){return &gi;}
    UAudioComponent* Music=nullptr;
    void PlayCue(const FString&);
    void MenuSound(bool);
    void TogglePresentation(bool);
    void UpdateMusic(int32);
};
std::string note,track;
float gain=0, musicGain=0;
int spawned=0;
struct UGameplayStatics {
    static void PlaySound2D(ADreamController*,USoundBase* s,float volume){note=s->name;gain=volume;}
    static UAudioComponent* SpawnSound2D(ADreamController*,USoundBase* s,float volume){static UAudioComponent c;track=s->name;musicGain=volume;++spawned;return &c;}
};
"""
src+=code[code.index('void ADreamController::MenuSound('):]
src+=r"""
int main(){
    auto& settings=*GetDefault<UDreamSettings>();
    ADreamController pc;
    for(auto* file:{"Music_B04_01","Music_B00_00","Music_B03_00","NXT_Menu","NXT_Confirm","NXT_Switch","NXT_Welcome","Sfx_B03_07"})pc.Add(file);
    pc.UpdateMusic(-1);assert(track=="NXT_Menu");
    pc.MenuSound(true);assert(note=="NXT_Confirm");
    pc.TogglePresentation(true);assert(!pc.Music&&!pc.gi.bSoundtrack&&note=="NXT_Switch");
    pc.TogglePresentation(false);assert(!pc.gi.bTitleMotion);
    pc.TogglePresentation(true);assert(pc.Music&&pc.gi.bSoundtrack);
    pc.bConnecting=true;pc.TogglePresentation(true);assert(pc.bSoundtrack);pc.bConnecting=false;
    pc.PlayCue("NXT_News");assert(note=="NXT_Welcome");
    note.clear();pc.PlayCue("NXT_Adventure");assert(note.empty());
    settings.bUseBroadcastAudio=true;
    pc.UpdateMusic(-1);assert(track=="NXT_Menu");
    pc.PlayCue("Sfx_B03_07");assert(note=="Sfx_B03_07");
    for(auto& e:NxtSound::Events){
        pc.Add(e.recording);pc.PlayCue(e.cue);
        assert(note==e.recording&&gain==(e.speech?settings.VoiceVolume:settings.EffectsVolume));
        assert(!NxtSound::Loop(e.recording));
    }
    for(auto* key:NxtSound::Themes){assert(NxtSound::Loop(key));pc.Add(key);}
    pc.MusicLevel=-100;pc.UpdateMusic(-1);assert(track=="TV_MainTitle");
    settings.bClassicMenuMusic=true;pc.UpdateMusic(-1);assert(track=="Music_B04_01");
    pc.Panel=5;pc.UpdateMusic(0);assert(track=="TV_Springfield");
    pc.bShowMidway=true;pc.UpdateMusic(0);assert(track=="TV_Midway");
    pc.bShowMidway=false;pc.FamilyRun=45;pc.UpdateMusic(7);assert(track=="TV_Cartoon");
    pc.FamilyRun=0;pc.UpdateMusic(0);assert(track=="TV_Springfield");
    pc.Panel=0;pc.UpdateMusic(7);assert(track=="TV_Cartoon");
    pc.UpdateMusic(0);assert(track=="Music_B03_00");
    settings.VoiceVolume=0;note.clear();pc.PlayCue("NXT_Adventure");assert(note.empty());
    pc.bShowMidway=pc.bShowNight=true;
    pc.UpdateMusic(0);assert(track=="TV_Midway"); // Missing lobby wave.
    for(auto* key:{"Night_Theme","Night_Jazz"}){assert(NxtSound::Loop(key));pc.Add(key);}
    for(auto* key:{"Night_Miss","Night_Win","Night_Note0","Night_Note1","Night_Note2","Night_Note3"}){
        assert(!NxtSound::Loop(key));pc.Add(key);
        note.clear();pc.PlayCue(key);assert(note==key && gain==settings.EffectsVolume);
    }
    pc.MusicLevel=-100;
    pc.UpdateMusic(0);assert(track=="Night_Theme" && musicGain==settings.MusicVolume);
    for(int game=0;game<AfterDark::Games;++game){
        pc.NightGame.game=game;pc.NightGame.tick=0;
        int before=spawned;
        pc.UpdateMusic(0);assert(track=="Night_Jazz" && spawned==before+1);
        pc.NightGame.tick=AfterDark::Duration(game)-1;
        pc.UpdateMusic(0);assert(spawned==before+1); // No restart on ordinary updates.
        ++pc.NightGame.tick;
        pc.UpdateMusic(0);assert(track=="Night_Theme" && spawned==before+2);
    }
    pc.bShowNight=false;pc.UpdateMusic(0);assert(track=="TV_Midway");
    pc.bShowMidway=false;pc.UpdateMusic(0);assert(track=="Music_B03_00");
    pc.bSoundtrack=false;pc.bShowNight=true;
    int before=spawned;
    pc.UpdateMusic(0);assert(spawned==before);
    note.clear();pc.PlayCue("Night_Note1");assert(note=="Night_Note1");
    settings.EffectsVolume=0;note.clear();pc.PlayCue("Night_Win");assert(note.empty());
    pc.bSoundtrack=true;settings.bUseBroadcastAudio=false;
    pc.bank.erase("Night_Jazz");pc.NightGame.game=1;pc.NightGame.tick=0;
    pc.UpdateMusic(0);assert(track=="Music_B03_00"); // Missing performance wave.
    std::puts("PASS NXT music and motion toggles, 12 optional broadcast cues, After Dark loops, seven games, six one-shots, fallback and mutes.");
}
"""
compile_and_run('nxt_audio',src)
