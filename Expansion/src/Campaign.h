#pragma once
#include "Skulls.h"
#include <array>
#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace genesis {
template<class Occupied>
constexpr int nextFreeSlot(int current,Occupied occupied){
    if(current<0 || current>=10)return -1;
    for(int offset=1;offset<10;offset++){
        int slot=(current+offset)%10;
        if(!occupied(slot))return slot;
    }
    return -1;
}
inline constexpr int parseReturnSlot(std::string_view value){
    return value.size()==1 && value[0]>='0' && value[0]<='9'?value[0]-'0':-1;
}
inline constexpr const char* difficulties[]={"Easy","Normal","Hard"};
inline constexpr const char* logicNames[]={"Moki","Gorlek","Kii","Unsafe"};
inline constexpr const char* spawns[]={"MarshSpawn.Main","Random","FullyRandom","HowlsDen.Teleporter","GladesTown.Teleporter","InnerWellspring.Teleporter","MidnightBurrows.Teleporter","EastHollow.Teleporter","WoodsEntry.Teleporter","WoodsMain.Teleporter","LowerReach.Teleporter","UpperDepths.Teleporter","EastPools.Teleporter","LowerWastes.WestTP","LowerWastes.EastTP"};
inline constexpr const char* tricks[]={
    "SwordSentryJump",
    "HammerSentryJump",
    "ShurikenBreak",
    "SentryBreak",
    "HammerBreak",
    "SpearBreak",
    "SentryBurn",
    "RemoveKillPlane",
    "LaunchSwap",
    "SentrySwap",
    "FlashSwap",
    "BlazeSwap",
    "WaveDash",
    "GrenadeJump",
    "SwordJump",
    "GrenadeRedirect",
    "SentryRedirect",
    "PauseFloat",
    "GlideJump",
    "AerialHammerJump",
    "GlideHammerJump",
    "CoyoteHammerJump",
    "WallHammerJump",
    "GroundedHammerJump",
    "HammerExtension",
    "SpearJump",
    "GlideBashChain",
    "DoubleJumpBashChain",
    "DashBashChain",
    "LaunchBashChain",
    "Unpopular"
};
inline constexpr const char* headers[]={
    "better_random_spawn",
    "better_stomp",
    "better_wellspring",
    "bingo",
    "black_market",
    "bonus_core",
    "bonus_items",
    "bonus_opher_upgrades",
    "bonus+",
    "fragment_overflow",
    "glades_done",
    "header_core",
    "jumpgrades",
    "key_hints",
    "knowledge_hints",
    "launch_fragments",
    "launch_from_bingo",
    "launch_on_seir",
    "no_combat",
    "no_cutscenes",
    "no_ks_doors",
    "no_launch",
    "no_quests",
    "no_rain",
    "no_tp_locks",
    "no_trials",
    "no_willow_hearts",
    "open_mode",
    "progress_helper",
    "quest_autoadvance",
    "quests",
    "rapid_hammer_core",
    "rapid_spear_core",
    "rapid_sword_core",
    "relics",
    "shriek_escape_healthbar",
    "shrine_hints",
    "skill_velocity",
    "spawn_tuley",
    "spawn_with_sword",
    "teleporters",
    "tp_refill",
    "tree_hints",
    "trees",
    "trial_hints",
    "update_loop",
    "util_twillen",
    "vanilla_opher_upgrades",
    "wisps",
    "zone_hints"
};
inline constexpr const char* presets[]={"full_bonus","glitches","gorlek","moki","qol","rspawn"};
enum class Kind {Switch,Number,Chance};
struct Parameter {int header;const char* key;Kind kind;int initial;};
// Installed d94ecfc9 header parameters. Percent values use hundredths.
inline constexpr Parameter parameters[]={
    {1,"stomp_through_portals",Kind::Switch,1},
    {1,"stomp_into_water",Kind::Switch,1},
    {3,"lines",Kind::Number,3},
    {4,"keystones",Kind::Switch,1},
    {4,"ores",Kind::Switch,1},
    {4,"cheap",Kind::Switch,0},
    {6,"healthRegen",Kind::Number,3},
    {6,"energyRegen",Kind::Number,3},
    {6,"extraJumps",Kind::Number,1},
    {6,"extraDashes",Kind::Number,1},
    {6,"blazeEfficiency",Kind::Number,1},
    {6,"spikeEfficiency",Kind::Number,1},
    {6,"shurikenEfficiency",Kind::Number,1},
    {6,"sentryEfficiency",Kind::Number,1},
    {6,"bowEfficiency",Kind::Number,0},
    {6,"regenEfficiency",Kind::Number,0},
    {6,"flashEfficiency",Kind::Number,0},
    {6,"grenadeEfficiency",Kind::Number,1},
    {8,"rapidHammers",Kind::Number,3},
    {8,"rapidSwords",Kind::Number,0},
    {8,"rapidSpears",Kind::Number,2},
    {8,"rapidGrenade",Kind::Number,2},
    {8,"quickshotUpgrade",Kind::Number,2},
    {8,"rapidRegenerate",Kind::Number,1},
    {8,"meltingBlaze",Kind::Number,1},
    {8,"meltingSword",Kind::Number,1},
    {8,"meltingShuriken",Kind::Number,1},
    {8,"unchargedBashnades",Kind::Number,1},
    {8,"extraGrenade",Kind::Number,1},
    {8,"splinterGrenade",Kind::Number,1},
    {8,"unlimitedSentries",Kind::Number,1},
    {8,"sentryBurstUpgrades",Kind::Number,1},
    {8,"sentryFireRateUpgrades",Kind::Number,1},
    {8,"extraShurikens",Kind::Number,1},
    {8,"splinterShurikens",Kind::Number,2},
    {8,"bashableShurikens",Kind::Number,1},
    {8,"ultraFlap",Kind::Number,5},
    {12,"count",Kind::Number,3},
    {15,"count",Kind::Number,5},
    {15,"required",Kind::Number,3},
    {16,"line",Kind::Number,2},
    {18,"skipShrines",Kind::Switch,1},
    {18,"skipArenas",Kind::Switch,1},
    {18,"skipDemiBosses",Kind::Switch,1},
    {18,"skipBosses",Kind::Switch,1},
    {29,"noBranch",Kind::Switch,1},
    {29,"autoplants",Kind::Switch,1},
    {29,"instantPayRespect",Kind::Switch,1},
    {34,"relic_chance",Kind::Chance,60},
    {34,"relic_count",Kind::Number,0},
    {37,"count",Kind::Number,3},
    {40,"burrows",Kind::Switch,1},
    {40,"howlsDen",Kind::Switch,1},
    {40,"eastLuma",Kind::Switch,1},
    {40,"wellspring",Kind::Switch,1},
    {40,"reach",Kind::Switch,1},
    {40,"hollow",Kind::Switch,1},
    {40,"depths",Kind::Switch,1},
    {40,"westWoods",Kind::Switch,1},
    {40,"eastWoods",Kind::Switch,1},
    {40,"westWastes",Kind::Switch,1},
    {40,"eastWastes",Kind::Switch,1},
    {40,"outerRuins",Kind::Switch,1},
    {40,"willow",Kind::Switch,1},
    {40,"marsh",Kind::Switch,1},
    {40,"glades",Kind::Switch,1},
    {40,"westLuma",Kind::Switch,0},
    {40,"innerRuins",Kind::Switch,0},
    {40,"shriek",Kind::Switch,0},
    {49,"skill_hints",Kind::Switch,1},
    {49,"teleporter_hints",Kind::Switch,1}
};
struct SpawnRegion {
    std::string name;
    std::vector<std::string> locations;
};
const std::vector<SpawnRegion>& spawnRegions();
struct SeedEditor {
    static constexpr char keys[]="0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz-_.+:=! ";
    static_assert(sizeof(keys)==71);
    static constexpr size_t limit=32;
    std::string draft;
    int pos=0;
    bool open=false,replace=false;
    static bool valid(const std::string& value){
        return !value.empty() && value.size()<=limit && value.front()!=' ' && value.back()!=' ' &&
            value.find_first_not_of(keys)==std::string::npos;
    }
    void begin(const std::string& current){
        draft=current;pos=0;open=replace=true;
    }
    void move(int x,int y){pos=((pos/10+y+7)%7)*10+(pos%10+x+10)%10;}
    void erase(){
        if(replace)draft.clear();
        else if(!draft.empty())draft.pop_back();
        replace=false;
    }
    void type(char ch){
        if(!ch || std::string_view(keys).find(ch)==std::string_view::npos)return;
        if(replace)erase();
        if(draft.size()<limit)draft+=ch;
    }
};
struct SeedValue {
    unsigned seed=1;
    std::string textSeed;
    std::string seedValue()const{return textSeed.empty()?std::to_string(seed):textSeed;}
};
// Gameplay preferences consumed by the randomizer client in this save directory.
struct Preference {const char* key;const char* name;int initial;int min=0,max=1,step=1;bool inverted=false;};
inline constexpr Preference mapOptions[]={
    {"EnableMinimap","Minimap",0},
    {"WorldMapEnabled","World map",1},
    {"SelectInLogicFilterByDefault","Start on In Logic filter",1},
    {"AlwaysShowWarps","Always show warps",0},
    {"AlwaysShowKeystones","Always show keystones",0},
    {"AlwaysShowKeystoneDoors","Always show keystone doors",0},
    {"MapIconTransparency","Icon transparency",0,0,100,5},
    {"MapPanSpeed","Map pan speed",100,25,200,5},
    {"HideQuestFilter","Hide quest filter",0},
    {"HideWarpFilter","Hide warp filter",0},
    {"HideCollectableFilter","Hide collectible filter",0},
    {"DisableShowSecrets","Show secrets",1,0,1,1,true}
};
inline constexpr Preference playOptions[]={
    {"CameraShakeIntensity","Camera shake",100,0,100,5},
    {"DisableAutoaim","Auto aim",1,0,1,1,true},
    {"InvertSwim","Invert swimming",0},
    {"GrappleMouseControl","Aim Grapple with mouse",0},
    {"BurrowMouseControl","Aim Burrow with mouse",0},
    {"WaterDashMouseControl","Aim Water Dash with mouse",0},
    {"HybridMouseControl","Hybrid mouse control",0},
    {"CursorLock","Lock cursor",0},
    {"NativeControllerSupportEnabled","Native controller support",1},
    {"BoringMoney","Original currency name",0}
};
template<size_t N> constexpr auto defaultsFor(const Preference (&items)[N]){
    std::array<int,N> values{};
    for(size_t i=0;i<N;i++)values[i]=items[i].initial;
    return values;
}
struct Campaign : SeedValue {
    Skulls skulls;
    int skullCursor=-1;
    static constexpr int pageCount=7;
    decltype(defaultsFor(mapOptions)) mapValues=defaultsFor(mapOptions);
    decltype(defaultsFor(playOptions)) playValues=defaultsFor(playOptions);
    void turnPage(int d){
        page=1+(page-1+pageCount+d)%pageCount;
        option=0;
    }
    bool disableFilter=false;
    int relicChance=0;
    std::array<int,std::size(parameters)> values=[](){
        std::array<int,std::size(parameters)> result{};
        for(int i=0;i<int(result.size());i++)result[i]=parameters[i].initial;
        return result;
    }();
    int parameterIndex(int rowIndex)const{
        for(int i=0;i<int(values.size());i++)if(header[parameters[i].header] && rowIndex--==0)return i;
        return -1;
    }
    bool talents=true,elements=true,shuffle=false;
    int row=0,digit=0;
    bool editing=false,doors=false,wisps=false,trees=false,quests=false;
    unsigned seedBeforeEdit=0;
    std::string typedDigits;
    void beginDigits(){
        seedBeforeEdit=seed;typedDigits.clear();digit=0;editing=true;
    }
    void typeDigit(int value){
        if(!editing || value<0 || value>9 || typedDigits.size()>=SeedEditor::limit)return;
        typedDigits.push_back(char('0'+value));
    }
    void finishDigits(bool accept){
        if(!accept)seed=seedBeforeEdit;
        else if(!typedDigits.empty()){
            // A seed with leading zeroes is a different generator input.
            if(typedDigits.size()>9 || (typedDigits.size()>1 && typedDigits.front()=='0')){
                textSeed=typedDigits;seed=0;
            }else{
                textSeed.clear();seed=0;
                for(char ch:typedDigits)seed=seed*10+unsigned(ch-'0');
            }
        }
        typedDigits.clear();editing=false;
    }
    int difficulty=1,page=0,option=0,logic=0,spawn=0,relics=0;
    std::array<bool,std::size(tricks)> trick{};
    std::array<bool,std::size(headers)> header{};
    std::string customSpawn;
    const char* spawnName()const{return customSpawn.empty()?spawns[spawn]:customSpawn.c_str();}
    void selectSpawn(const std::string& name){
        customSpawn.clear();
        for(int i=0;i<int(std::size(spawns));i++)if(name==spawns[i]){spawn=i;return;}
        spawn=0;customSpawn=name;
    }
    bool applyPreset(int index);
    const char* setupWarning()const{
        if(!shuffle)return "";
        auto enabled=[&](std::string_view name){
            auto it=std::find(std::begin(headers),std::end(headers),name);
            return it!=std::end(headers) && header[it-std::begin(headers)];
        };
        if(enabled("no_quests") && (quests || enabled("quests")))
            return "Turn off All quests or the no_quests header.";
        if(enabled("launch_fragments")){
            int count=0,required=0;
            for(size_t i=0;i<values.size();i++){
                auto& p=parameters[i];
                if(std::string_view(headers[p.header])!="launch_fragments")continue;
                if(std::string_view(p.key)=="count")count=values[i];
                if(std::string_view(p.key)=="required")required=values[i];
            }
            if(required>count)return "Too few Launch fragments. Raise count.";
        }
        if(enabled("bingo") || enabled("launch_from_bingo"))
            return "Bingo needs an online session.";
        return "";
    }
    bool spawnSupport()const{return header[0] && header[40] && header[41];}
    int count()const{
        if(page==6)return int(mapValues.size());
        if(page==7)return int(playValues.size());
        if(page==5){
            int n=0;for(auto& p:parameters)if(header[p.header])n++;
            return std::max(1,n);
        }
        return int(page==1?9:page==2?trick.size():page==3?header.size():std::size(presets)+2);
    }
    void configure(int d){
        if(page==6 || page==7){
            if(page==6 && option==2 && disableFilter)return;
            const auto& opt=page==6?mapOptions[option]:playOptions[option];
            auto& current=page==6?mapValues[option]:playValues[option];
            current=opt.max==1?!current:std::clamp(current+opt.step*d,opt.min,opt.max);
            return;
        }
        if(page==5){
            int i=parameterIndex(option);
            if(i<0)return;
            int range=parameters[i].kind==Kind::Switch?2:parameters[i].kind==Kind::Chance?101:1000;
            values[i]=(values[i]+range+d)%range;return;
        }
        if(page==2)trick[option]=!trick[option];
        if(page==3)header[option]=!header[option];
        if(page!=1)return;
        switch(option){
            case 0:logic=(logic+d+4)%4;break;
            case 1:customSpawn.clear();spawn=(spawn+d+int(std::size(spawns)))%int(std::size(spawns));break;
            case 2:doors=!doors;break;
            case 3:wisps=!wisps;break;
            case 4:trees=!trees;break;
            case 5:quests=!quests;break;
            case 6:relics=(relics+d+12)%12;relicChance=0;break;
            case 7:relicChance=(relicChance+d+101)%101;relics=0;break;
            case 8:disableFilter=!disableFilter;break;
        }
    }
    void adjust(int direction){
        if(editing){
            unsigned unit=1;
            for(int i=digit;i<8;i++)unit*=10;
            unsigned old=(seed/unit)%10;
            seed=seed-old*unit+((old+10+direction)%10)*unit;
        }else if(row==0)difficulty=(difficulty+direction+3)%3;
        else if(row==1)shuffle=!shuffle;
        else if(row==2)talents=!talents;
        else if(row==3)elements=!elements;
    }
    void move(int direction){
        do {row=(row+direction+9)%9;}while(row>=4 && row<=6 && !shuffle);
    }
};
}
