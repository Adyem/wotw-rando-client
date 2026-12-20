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
struct HeaderInfo {const char* key;const char* label;const char* hint;};
inline constexpr HeaderInfo headerInfo[]={
    {"better_random_spawn","Safer random starts","Opens paths in the Wastes, Pools and Howl's Den to help Ori leave the starting area."},
    {"better_stomp","Hammer stomp momentum","Keep momentum when stomping through portals or into water."},
    {"better_wellspring","Wellspring shortcut","Start with the upper Wellspring door open."},
    {"bingo","Bingo","Complete the chosen number of lines to finish. Requires an online session."},
    {"black_market","Black Market","Opher sells keystones and Twillen sells ore. Prices rise with each purchase."},
    {"bonus_core","Bonus item controls","Adds a wheel menu for toggling supported bonus upgrades."},
    {"bonus_items","Bonus items","Shuffle extra jumps, dashes, regeneration and energy upgrades into the world."},
    {"bonus_opher_upgrades","Opher's bonus upgrades","Opher sells five extra weapon upgrades unique to the randomizer."},
    {"bonus+","Bonus+","Add powerful upgrades such as faster attacks and extra projectiles to the item pool."},
    {"fragment_overflow","Fragment Overflow","With Overflow equipped, either type of fragment refills both life and energy."},
    {"glades_done","Rebuilt Glades","Begin with the Glades rebuilt and the gardens planted."},
    {"header_core","Header compatibility","Legacy option. The installed generator already includes this support."},
    {"jumpgrades","Jump upgrades","Add pickups that increase jump height. Toggle the effect on the randomizer wheel."},
    {"key_hints","Skill location hints","Opher, Lupo and Twillen sell hints about which regions contain specific skills."},
    {"knowledge_hints","Gameplay hints","Show tips about less familiar randomizer mechanics during play."},
    {"launch_fragments","Launch fragments","Collect fragments to learn Launch."},
    {"launch_from_bingo","Launch from Bingo","Learn Launch after completing the chosen number of Bingo lines. Requires online play."},
    {"launch_on_seir","Launch from Seir","Always receive Launch from Seir."},
    {"no_combat","Skip combat","Choose which shrines, arenas and boss fights to skip."},
    {"no_cutscenes","Skip cutscenes","Skip several short cutscenes."},
    {"no_ks_doors","Open keystone doors","All keystone doors start open."},
    {"no_launch","Remove Launch","Remove Launch from the shuffled skill pool."},
    {"no_quests","Skip quests","Remove quest rewards and open locations normally locked behind quests."},
    {"no_rain","Sunny Marsh","Start with clear skies in the Marsh and the Howl encounter already complete."},
    {"no_tp_locks","Unlock teleporters","Logic can require warping to a region before you have its usual movement skills."},
    {"no_trials","Skip trial rewards","Spirit Trials no longer give items."},
    {"no_willow_hearts","Open Willow's final door","Reach the final door without destroying Willow Hearts."},
    {"open_mode","Open paths","Open extra routes to make random starts easier, especially without teleporters."},
    {"progress_helper","Progress tracker","Press Alt+P to check progress toward the goals for this seed."},
    {"quest_autoadvance","Quest shortcuts","Skip selected quest steps or plant seeds automatically."},
    {"quests","Require all quests","Finish all quests before fighting Shriek."},
    {"rapid_hammer_core","Rapid Hammer controls","Adds a wheel toggle for the Rapid Hammer upgrade."},
    {"rapid_spear_core","Rapid Spear controls","Adds a wheel toggle for the Rapid Spear upgrade."},
    {"rapid_sword_core","Rapid Sword controls","Adds a wheel toggle for the Rapid Sword upgrade."},
    {"relics","Require relics","Collect the scattered relics before fighting Shriek. A fixed count overrides the chance."},
    {"shriek_escape_healthbar","Shriek escape health bar","Keep Ori's health bar visible during the escape from Shriek."},
    {"shrine_hints","Shrine previews","Reveal the reward when starting a Combat Shrine."},
    {"skill_velocity","Skill speed upgrades","Shuffle in pickups that speed up skills. Toggle the effect on the randomizer wheel."},
    {"spawn_tuley","Tuley in the Glades","Tuley is available in the Glades from the start."},
    {"spawn_with_sword","Start with Spirit Edge","Begin with the sword already unlocked."},
    {"teleporters","Teleporter pickups","Find teleporter activations as items."},
    {"tp_refill","Heal on teleport","Restore all life when warping to a Spirit Well."},
    {"tree_hints","Tree hints","Visit an Ancestral Tree for a hint about the location of its usual skill."},
    {"trees","Require all trees","Visit every Ancestral Tree before fighting Shriek."},
    {"trial_hints","Trial previews","Reveal the reward when activating a Spirit Trial."},
    {"update_loop","Update loop","Runs the shared update trigger every frame for other randomizer options."},
    {"util_twillen","Utility Twillen","Twillen sells five fixed shards and Water Breath."},
    {"vanilla_opher_upgrades","Opher's original upgrades","Keep Opher's five original weapon upgrades in their usual shop slots."},
    {"wisps","Require all wisps","Collect all wisps before fighting Shriek."},
    {"zone_hints","Region hints","Lupo's maps reveal how many skills or teleporters are in a region."},
};
inline constexpr auto headers=[]{
    std::array<const char*,std::size(headerInfo)> keys{};
    for(size_t i=0;i<keys.size();++i)keys[i]=headerInfo[i].key;
    return keys;
}();
inline constexpr const char* presets[]={"full_bonus","glitches","gorlek","moki","qol","rspawn"};
enum class Kind {Switch,Number,Chance};
struct Parameter {int header;const char* key;Kind kind;int initial;const char* label;};
// Installed d94ecfc9 header parameters. Percent values use hundredths.
inline constexpr Parameter parameters[]={
    {1,"stomp_through_portals",Kind::Switch,1,"Keep speed through portals"},
    {1,"stomp_into_water",Kind::Switch,1,"Keep speed entering water"},
    {3,"lines",Kind::Number,3,"Lines to finish"},
    {4,"keystones",Kind::Switch,1,"Opher sells keystones"},
    {4,"ores",Kind::Switch,1,"Twillen sells ore"},
    {4,"cheap",Kind::Switch,0,"Lower prices"},
    {6,"healthRegen",Kind::Number,3,"Life regeneration"},
    {6,"energyRegen",Kind::Number,3,"Energy regeneration"},
    {6,"extraJumps",Kind::Number,1,"Extra jumps"},
    {6,"extraDashes",Kind::Number,1,"Extra dashes"},
    {6,"blazeEfficiency",Kind::Number,1,"Blaze efficiency"},
    {6,"spikeEfficiency",Kind::Number,1,"Spike efficiency"},
    {6,"shurikenEfficiency",Kind::Number,1,"Spirit Star efficiency"},
    {6,"sentryEfficiency",Kind::Number,1,"Sentry efficiency"},
    {6,"bowEfficiency",Kind::Number,0,"Spirit Arc efficiency"},
    {6,"regenEfficiency",Kind::Number,0,"Regenerate efficiency"},
    {6,"flashEfficiency",Kind::Number,0,"Flash efficiency"},
    {6,"grenadeEfficiency",Kind::Number,1,"Light Burst efficiency"},
    {8,"rapidHammers",Kind::Number,3,"Rapid Hammer"},
    {8,"rapidSwords",Kind::Number,0,"Rapid Sword"},
    {8,"rapidSpears",Kind::Number,2,"Rapid Spear"},
    {8,"rapidGrenade",Kind::Number,2,"Rapid Light Burst"},
    {8,"quickshotUpgrade",Kind::Number,2,"Quickshot upgrades"},
    {8,"rapidRegenerate",Kind::Number,1,"Rapid Regenerate"},
    {8,"meltingBlaze",Kind::Number,1,"Melting Blaze"},
    {8,"meltingSword",Kind::Number,1,"Melting Sword"},
    {8,"meltingShuriken",Kind::Number,1,"Melting Spirit Star"},
    {8,"unchargedBashnades",Kind::Number,1,"Bash uncharged Light Bursts"},
    {8,"extraGrenade",Kind::Number,1,"Extra Light Burst"},
    {8,"splinterGrenade",Kind::Number,1,"Splintering Light Burst"},
    {8,"unlimitedSentries",Kind::Number,1,"Unlimited sentries"},
    {8,"sentryBurstUpgrades",Kind::Number,1,"Sentry burst upgrades"},
    {8,"sentryFireRateUpgrades",Kind::Number,1,"Sentry fire rate upgrades"},
    {8,"extraShurikens",Kind::Number,1,"Extra Spirit Stars"},
    {8,"splinterShurikens",Kind::Number,2,"Splintering Spirit Stars"},
    {8,"bashableShurikens",Kind::Number,1,"Bash Spirit Stars"},
    {8,"ultraFlap",Kind::Number,5,"Ultra Flap"},
    {12,"count",Kind::Number,3,"Upgrades in the world"},
    {15,"count",Kind::Number,5,"Fragments in the world"},
    {15,"required",Kind::Number,3,"Fragments needed for Launch"},
    {16,"line",Kind::Number,2,"Lines needed for Launch"},
    {18,"skipShrines",Kind::Switch,1,"Skip shrines"},
    {18,"skipArenas",Kind::Switch,1,"Skip arenas"},
    {18,"skipDemiBosses",Kind::Switch,1,"Skip minibosses"},
    {18,"skipBosses",Kind::Switch,1,"Skip bosses"},
    {29,"noBranch",Kind::Switch,1,"Skip Tree Keeper's branch"},
    {29,"autoplants",Kind::Switch,1,"Plant seeds automatically"},
    {29,"instantPayRespect",Kind::Switch,1,"Instant Pay Respect"},
    {34,"relic_chance",Kind::Chance,60,"Chance per region"},
    {34,"relic_count",Kind::Number,0,"Fixed relic count"},
    {37,"count",Kind::Number,3,"Upgrades in the world"},
    {40,"burrows",Kind::Switch,1,"Midnight Burrows"},
    {40,"howlsDen",Kind::Switch,1,"Howl's Den"},
    {40,"eastLuma",Kind::Switch,1,"East Luma Pools"},
    {40,"wellspring",Kind::Switch,1,"Wellspring"},
    {40,"reach",Kind::Switch,1,"Baur's Reach"},
    {40,"hollow",Kind::Switch,1,"Kwolok's Hollow"},
    {40,"depths",Kind::Switch,1,"Mouldwood Depths"},
    {40,"westWoods",Kind::Switch,1,"West Silent Woods"},
    {40,"eastWoods",Kind::Switch,1,"East Silent Woods"},
    {40,"westWastes",Kind::Switch,1,"West Windswept Wastes"},
    {40,"eastWastes",Kind::Switch,1,"East Windswept Wastes"},
    {40,"outerRuins",Kind::Switch,1,"Outer ruins"},
    {40,"willow",Kind::Switch,1,"Willow's End"},
    {40,"marsh",Kind::Switch,1,"Inkwater Marsh"},
    {40,"glades",Kind::Switch,1,"Wellspring Glades"},
    {40,"westLuma",Kind::Switch,0,"West Luma Pools"},
    {40,"innerRuins",Kind::Switch,0,"Inner ruins"},
    {40,"shriek",Kind::Switch,0,"Shriek"},
    {49,"skill_hints",Kind::Switch,1,"Show skill counts"},
    {49,"teleporter_hints",Kind::Switch,1,"Show teleporter counts"}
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
    {"AlwaysShowWarps","Always show warps",1},
    {"AlwaysShowKeystones","Always show keystones",0},
    {"AlwaysShowKeystoneDoors","Always show keystone doors",0},
    {"MapIconTransparency","Icon transparency",0,0,100,5},
    {"MapPanSpeed","Map pan speed",100,25,200,5},
    {"HideQuestFilter","Hide quest filter",0},
    {"HideWarpFilter","Hide warp filter",1},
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
    // Only grouped settings, map, controls and presets are visible tabs.
    static constexpr int tabs[]={5,6,7,4};
    decltype(defaultsFor(mapOptions)) mapValues=defaultsFor(mapOptions);
    decltype(defaultsFor(playOptions)) playValues=defaultsFor(playOptions);
    void turnPage(int d){
        constexpr int n=int(std::size(tabs));
        int i=int(std::find(std::begin(tabs),std::end(tabs),page)-std::begin(tabs));
        page=tabs[(i+n+d)%n];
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
    bool talents=true,elements=true,shuffle=false,combatLock=true;
    // Recorded routes with pinned pickups must reproduce their original reward pool.
    bool legacyRoute=false;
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
            return "Turn off All quests or Skip quests.";
        if(enabled("relics") && (relics || relicChance))
            return "Choose one relic setting in Goals.";
        if(enabled("util_twillen") && enabled("black_market")){
            for(size_t i=0;i<values.size();++i)
                if(std::string_view(headers[parameters[i].header])=="black_market" &&
                   std::string_view(parameters[i].key)=="ores" && values[i])
                    return "Open Black Market and turn off ore sales.";
        }
        if(enabled("launch_fragments")){
            int count=0,required=0;
            for(size_t i=0;i<values.size();i++){
                auto& p=parameters[i];
                if(std::string_view(headers[p.header])!="launch_fragments")continue;
                if(std::string_view(p.key)=="count")count=values[i];
                if(std::string_view(p.key)=="required")required=values[i];
            }
            if(required<1 || required>count)return "Too few Launch fragments. Raise count.";
        }
        if(enabled("bingo") || enabled("launch_from_bingo"))
            return "Bingo needs an online session.";
        return "";
    }
    bool spawnSupport()const{return header[0] && header[40] && header[41];}
    int count()const{
        if(page==6)return int(mapValues.size());
        if(page==7)return int(playValues.size());
        if(page==5)return 5;
        return int(page==1?9:page==2?trick.size():page==3?header.size():std::size(presets)+2);
    }
    void configure(int d){
        if(page==6 || page==7){
            if(page==6 && ((option==2 && disableFilter) || (talents && option+1==std::size(mapOptions))))return;
            const auto& opt=page==6?mapOptions[option]:playOptions[option];
            auto& current=page==6?mapValues[option]:playValues[option];
            current=opt.max==1?!current:std::clamp(current+opt.step*d,opt.min,opt.max);
            return;
        }
        if(page==5){
            int i=parameterIndex(option);
            if(i<0)return;
            int range=parameters[i].kind==Kind::Switch?2:parameters[i].kind==Kind::Chance?101:1000;
            if(std::string_view(parameters[i].key)=="relic_count")range=12;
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
        else if(row==8)combatLock=!combatLock;
    }
    std::vector<int> mainRows()const{
        if(shuffle)return {0,1,2,3,4,6,7,8,15,9};
        return {0,1,2,3,7,8,15,9};
    }
    void move(int direction){
        auto rows=mainRows();
        int n=int(rows.size()),i=int(std::find(rows.begin(),rows.end(),row)-rows.begin());
        row=rows[(i+n+direction)%n];
    }
};
}
