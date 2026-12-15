#pragma once
#include <array>
#include <algorithm>
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace genesis {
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
struct Campaign : SeedValue {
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
    bool spawnSupport()const{return header[0] && header[40] && header[41];}
    int count()const{
        if(page==5){
            int n=0;for(auto& p:parameters)if(header[p.header])n++;
            return std::max(1,n);
        }
        return int(page==1?9:page==2?trick.size():page==3?header.size():std::size(presets)+2);
    }
    void configure(int d){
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
        do {row=(row+direction+8)%8;}while(row>=4 && row<=6 && !shuffle);
    }
};
}
