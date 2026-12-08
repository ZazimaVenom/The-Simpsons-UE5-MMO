#pragma once
#include <cstring>

// All optional recordings are local cooked sounds. No runtime downloads,
// credentials, remote paths or packet changes. Names are case-sensitive.
namespace NxtSound
{
struct Event { const char* cue; const char* recording; const char* fallback; bool speech; };
inline constexpr Event Events[] = {
    {"NXT_Switch",  "TV_Switch",  "NXT_Switch",false},
    {"NXT_Confirm", "TV_Confirm", "NXT_Confirm",false},
    {"NXT_Welcome", "TV_Welcome", "NXT_Welcome",true},
    {"NXT_News",    "TV_Channel6","NXT_Welcome",true},
    {"NXT_Park",    "TV_Krusty",  "NXT_Switch",true},
    {"NXT_Adventure","TV_Bart",   "",true},
    {"Music_B01_06","TV_Victory", "Music_B01_06",true},
    {"Sfx_B03_07",  "TV_Defeat",  "Sfx_B03_07",true}
};
inline const Event* Resolve(const char* key)
{
    for(const auto& e:Events) if(std::strcmp(key,e.cue)==0) return &e;
    return nullptr;
}
inline constexpr const char* Themes[]={"TV_MainTitle","TV_Springfield","TV_Midway","TV_Cartoon"};
inline int Theme(int level,bool home,bool midway)
{
    return level==-1?0:midway?2:home?1:(level==7 || level==8)?3:-1;
}
inline bool Loop(const char* key)
{
    // Only the two full After Dark arrangements repeat. Notes and stings
    // share the same prefix, so naming all looping cues explicitly matters.
    if(std::strcmp(key,"NXT_Menu")==0 || std::strcmp(key,"Night_Theme")==0 ||
       std::strcmp(key,"Night_Jazz")==0) return true;
    for(const auto* name:Themes) if(std::strcmp(key,name)==0) return true;
    return false;
}
}
