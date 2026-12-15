#pragma once
#include <array>
#include <algorithm>
#include <cstdint>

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
struct Campaign {
    bool talents=true,elements=true,shuffle=false;
    unsigned seed=1;
    int row=0,digit=0;
    bool editing=false,doors=false,wisps=false,trees=false,quests=false;
    int difficulty=1,page=0,option=0,logic=0,spawn=0,relics=0;
    std::array<bool,std::size(tricks)> trick{};
    std::array<bool,std::size(headers)> header{};
    std::array<bool,std::size(presets)> preset{};
    int count()const{
        return int(page==1?7:page==2?trick.size():page==3?header.size():preset.size());
    }
    void configure(int d){
        if(page==2)trick[option]=!trick[option];
        if(page==3)header[option]=!header[option];
        if(page==4)preset[option]=!preset[option];
        if(page!=1)return;
        switch(option){
            case 0:logic=(logic+d+4)%4;break;
            case 1:spawn=(spawn+d+int(std::size(spawns)))%int(std::size(spawns));break;
            case 2:doors=!doors;break;
            case 3:wisps=!wisps;break;
            case 4:trees=!trees;break;
            case 5:quests=!quests;break;
            case 6:relics=(relics+d+12)%12;break;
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
// Physical pickup positions, wotw-seedgen d94ecfc9 loc_data.csv, Resource/Ore.
// The order is part of the save format. A given seed always maps to the same locations.
struct OreSite {float x,y;};
inline constexpr OreSite sites[]={
    {-810.91595f,-4334.57000f}, // MarshSpawn.ResilienceOre
    {-858.04000f,-4422.17000f}, // MarshSpawn.CaveOre
    {-935.05000f,-4356.80000f}, // MarshSpawn.BurrowOre
    {-432.58002f,-4503.26000f}, // HowlsDen.BoneOre
    {-501.49002f,-4340.02930f}, // MarshPastOpher.TrialOre
    {-97.55000f,-4190.10000f}, // EastHollow.GladesApproachOre
    {243.44835f,-4223.51700f}, // EastHollow.KwolokSwimOre
    {-418.39633f,-4103.53660f}, // GladesTown.UpperOre
    {-415.66016f,-4173.55300f}, // GladesTown.LowerOre
    {-690.07654f,-4097.43000f}, // WestGlades.LeftOre
    {-559.67000f,-4062.74000f}, // WestGlades.RightOre
    {-738.66750f,-4017.65200f}, // OuterWellspring.RightWallOre
    {-677.73170f,-3933.17330f}, // OuterWellspring.TrialOre
    {-760.54700f,-4093.22000f}, // OuterWellspring.SwimOre
    {-1077.27420f,-3936.35180f}, // InnerWellspring.LaserOre
    {-1178.03000f,-3755.02000f}, // InnerWellspring.RotateRoomOre
    {-1203.89980f,-3715.68650f}, // InnerWellspring.SwimOre
    {-1134.48330f,-4115.71700f}, // EastPools.RightOre
    {-1248.66240f,-4139.04250f}, // EastPools.AboveDoorOre
    {-1369.96640f,-4166.21000f}, // EastPools.LupoOre
    {-1535.31100f,-4034.04200f}, // UpperPools.FishPoolOre
    {-1769.85460f,-4124.97660f}, // WestPools.BurrowOre
    {410.37000f,-4173.67040f}, // WoodsEntry.LedgeOre
    {988.50354f,-4172.68400f}, // WoodsMain.BehindWallOre
    {1010.06520f,-4070.99560f}, // WoodsMain.HiddenOre
    {-483.21510f,-3974.41300f}, // LowerReach.IcefallOre
    {-345.74002f,-3946.64000f}, // LowerReach.HiddenOre
    {-202.60999f,-3885.43020f}, // UpperReach.SoupOre
    {-86.39233f,-3902.97070f}, // UpperReach.TreeOre
    {185.49295f,-4379.40600f}, // UpperDepths.EntryOre
    {436.98193f,-4507.07000f}, // LowerDepths.BelowDoorOre
    {1504.34000f,-4006.99020f}, // LowerWastes.WestTPOre
    {1657.88000f,-3972.68950f}, // LowerWastes.SandBridgeOre
    {1930.07500f,-3877.98970f}, // LowerWastes.EastTPOre
    {1951.60550f,-3615.82520f}, // UpperWastes.WallOre
    {1305.48000f,-3732.58000f}, // WeepingRidge.Ore
    {556.97656f,-3876.31500f}, // WillowsEnd.SpikesOre
    {326.07446f,-3810.44680f}, // WillowsEnd.WindSpinOre
};
inline int siteAt(float x,float y){
    int nearest=-1;float limit=16;
    for(int i=0;i<int(std::size(sites));i++){
        float dx=sites[i].x-x,dy=sites[i].y-y,d=dx*dx+dy*dy;
        if(d<limit){nearest=i;limit=d;}
    }
    return nearest;
}
inline auto drops(unsigned seed){
    std::array<int,std::size(sites)> loot{};
    for(int i=0;i<20;i++) loot[i]=i+1;
    uint32_t state=seed;
    for(unsigned n=unsigned(loot.size());n>1;--n){
        uint32_t z=(state+=0x9e3779b9u);
        z=(z^(z>>16))*0x85ebca6bu;
        z=(z^(z>>13))*0xc2b2ae35u;
        z^=z>>16;
        std::swap(loot[n-1],loot[z%n]);
    }
    return loot;
}
}
