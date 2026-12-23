#pragma once
#include "Skulls.h"
#include "TalentPoints.h"
#include <array>
#include <algorithm>
#include <bit>
#include <cmath>
#include <set>
#include <string>
#include <cstdint>
namespace genesis {
struct Talent { const char* name; const char* tip; };
inline constexpr const char* treeNames[]={"Spirit Edge","Spike","Sentry","Spirit Smash","Spirit Arc","Regenerate","Launch","Seeker","Double Jump","Bash","Dash","Grapple","Offense","General Utility","General Movement","Spirit Star","Blaze"};
// Each weapon has its own four triggers. The response is defined alongside
// the description so the controller UI and combat use the same thresholds.
struct Contact {float gap=100,range=0; bool air=false,charged=false,marked=false,elemental=false,baseOnly=false;};
struct Response {float power=1,force=1,stun=0,life=0,energy=0;};
inline constexpr bool weaponBranch(int tree){return (tree>=0 && tree<5)||tree==15||tree==16;}
inline constexpr int firstNode(int tree){return weaponBranch(tree)?4:0;}
struct StrikeMemory{
    std::uintptr_t target=0;
    float range=0;
    bool air=false,charged=false;
};
inline constexpr Talent techniques[][4]={
    {{"First Cut","After 1s without hitting, deal 18% more damage."},
     {"Riposte","Hit the same foe within 0.45s to add\n0.12s stun and halve knockback."},
     {"Vault Cut","Go from ground to air within 1s of a hit.\nYour next airborne cut deals 30% more damage."},
     {"Sweeping Arc","Cut a different foe within 0.6s to\nrestore 0.25 energy and 0.5 life."}},
    {{"Javelin","Hits beyond 6m gain 30% knockback."},
     {"Run Through","Hit a different enemy within 0.35s\nfor 35% more damage."},
     {"Brace","A charged hit within 3m adds 0.35s stun\nand doubles knockback."},
     {"Retreat","Hit the same foe from 2m farther away\nwithin 3s to recover 0.7 energy."}},
    {{"Outer Ring","Shots beyond 5m add 0.1s of stun."},
     {"Cover Fire","Shots within 2m of Ori push enemies\naway with triple knockback."},
     {"Target Lock","Shots hitting the same foe within 0.7s\ngain 15% damage and lose half their push."},
     {"Handoff","Switch targets within 0.7s to stun the\nnew target for an extra 0.25s."}},
    {{"Anvil","Grounded strikes gain 25% knockback."},
     {"Touchdown","Follow an airborne smash with a ground\nhit within 1.5s for 40% more damage."},
     {"Crater","A charged ground hit adds 0.5s stun\nand removes knockback."},
     {"Rebound","After a charged hit, land an uncharged\nhit within 2s to regain 0.5 energy."}},
    {{"Still Aim","After 1.5s between shots that hit,\ngain 20% damage."},
     {"Rangefinder","Hit the same foe within 2s from within\n1m of your last range for 20% more damage."},
     {"Snap Draw","Follow a charged hit with a quick shot\nwithin 1s for 35% more damage."},
     {"Scattershot","Hit a new foe within 0.5s to recover\n0.2 energy and add 0.15s stun."}},
    {{"Outer Rim","Hits beyond 5m deal 15% more damage."},
     {"Return Path","Hit the same foe within 1.3s for\n0.25s extra stun and zero knockback."},
     {"Slingshot","Hit beyond 4m, then within 3m in 1.5s\nto gain 0.35 energy."},
     {"Weave","Switch targets within 0.8s to gain\n25% damage and 0.25 life."}},
    {{"Flare","Hits within 2m add 0.2s of stun."},
     {"Chain Reaction","Directly hit a different foe within 0.4s\nfor 30% more damage and 0.2s extra stun."},
     {"Firebreak","After 2s without a Blaze hit, hits within\n3m triple knockback and restore 1 life."},
     {"Bellows","Hit the same foe within 0.5s at a greater\nrange for 25% more damage and 0.2 energy."}}
};
inline constexpr Talent identity[][4]={
    {{"Follow Through","Hit again within 0.55s to deal 15% more damage."},{"Rising Cut","Hits while Ori is airborne add 0.2s of stun."},{"Inside Guard","Hits within 2m restore 0.5 life."},{"Crosscut","Hits within 0.55s of the last hit\nrestore 0.12 energy."}},
    {{"Impale","Hold until Spike leaves Ori's hand\nto deal 25% more damage."},{"Pinning Point","Hits beyond 4m add 0.25s of stun."},{"Risky Throw","Hits within 4m restore 0.3 energy."},{"Sky Lance","Hits while Ori is airborne add 40% knockback."}},
    {{"Crossfire","Sentry shots deal 20% more damage to\nenemies within 5m of Ori."},{"Suppress","Hits within 0.65s of the last hit\nadd 0.08s of stun."},{"Watchtower","Hits beyond 5m restore 0.08 energy."},{"Relay","Hits while Ori is airborne restore 0.25 life."}},
    {{"Fracture","Each hammer hit adds 0.2s of stun."},{"Aftershock","Wait at least 1s between hammer hits\nto deal 20% more damage."},{"Earthbound","Ground hits restore 0.5 life."},{"Launchpad","Air hits gain 60% knockback."}},
    {{"Quickshot","Hit again within 0.6s to restore 0.1 energy."},{"Draw Weight","Charged shots gain 25% damage."},{"Long Sight","Hits beyond 7m gain 15% damage."},{"Wingclip","Hits while Ori is airborne add 0.15s of stun."}}
};
inline constexpr Talent patterns[][3]={
    {{"Open Guard","Hits add 0.2s of stun but deal 15% less damage."},{"Measured Cuts","Hits spaced 0.22 to 0.38s apart deal 45% more\ndamage. All other hits deal 10% less damage."},{"Sky Dance","Air hits restore 1 life.\nGround hits deal 15% less damage."}},
    {{"Safe Distance","Hits add 0.4s of stun but deal 15% less damage."},{"Point Blank","Hits within 3m deal 55% more damage.\nHits beyond 3m deal 15% less damage."},{"Skewer","Charged hits restore 0.6 energy.\nUncharged hits deal 20% less damage."}},
    {{"Perimeter","Shots double knockback but deal 20% less damage."},{"Side by Side","Shots deal 45% more damage within 4m of Ori\nand 20% less damage beyond 4m."},{"Battery","Each hit restores 0.2 energy\nbut deals 25% less damage."}},
    {{"Soft Landing","Each hit restores 1.5 life\nbut deals 20% less damage."},{"Full Commitment","Charged slams deal 60% more damage.\nUncharged slams deal 15% less damage."},{"Fault Line","Wait at least 1.2s between hits to double\nknockback. Faster hits deal 15% less damage."}},
    {{"Rapid Volley","Arrow hits restore 0.2 energy\nbut deal 18% less damage."},{"Needle Eye","Charged shots beyond 6m deal 55% more damage.\nAll other shots deal 10% less damage."},{"Skirmisher","Air shots deal 35% more damage.\nGround shots deal 15% less damage."}}
};
inline constexpr Talent recovery[]={
    {"Warmth","Restore one life on release."},{"Shelter","Take 4% less damage while this skill\nis on your hotbar."},
    {"Reservoir","Restore 0.15 energy on release."},{"Mending","Regenerate restores 10% more life."},
    {"Last Light","While below 30% of maximum life,\nRegenerate restores 40% more life."},{"Protective Aura","Take 15% less damage while\na Regenerate aura is active."},
    {"Lifepact","Trade 0.25 energy for 3 extra life on release.\nDoes not apply to Wind."},{"Overflow","At full life, release grants 0.5 energy."},
    {"Kindling","Fire restores 20% more life."},{"Permafrost","Frost reduces damage taken by 25%\ninstead of 20% for 20s."},
    {"Conductor","Hits that trigger the Lightning aura restore\n0.3 energy instead of 0.2."},{"Sunbeam","Charge Radiant for 4s to restore an extra\n5% of maximum life."},
    {"Second Wind","Gain 1 energy on release.\nRegenerate restores half as much life."},{"Sanctuary","Regenerate restores 25% more life\nbut grants half as much energy."},
    {"Afterglow","When a Regenerate aura ends naturally,\nrestore 5% of maximum life."}
};
inline constexpr const char* groups[]={"Offense","Utility","Movement","Seeker"};
inline constexpr int group(int tree){return tree<5||tree>=15||tree==12?0:tree==13?1:tree>=8?2:tree-4;}
inline constexpr Talent launch[]={
    {"Quick Start","Reduce Launch cooldown by 10%."},{"Soft Landing","Take 15% less damage for 1s after Launch."},
    {"Updraft","Gain 0.1 energy when launching up."},{"Breeze","Recover 0.3 life per launch."},
    {"Dive","Launch downward to deal 20% more damage\non your first hit within 2s."},{"High Ground","Launch upward to deal 20% more damage\non your first hit within 2s."},
    {"Slipstream","Your first hit within 2s of Launch\nrestores 0.2 energy."},{"Tailwind","Launch extends active Storm Tempo by 0.6s."},
    {"Charged Wake","If your first hit within 2s of Launch is elemental,\nit deals 12% more damage."},{"Momentum","If your first hit within 2s of Launch is elemental,\nit adds 0.15s of stun."},
    {"Flow","If your first hit within 2s of Launch is elemental,\nit restores 0.15 energy."},{"Air Current","If your first hit within 2s of Launch is elemental,\nit adds 50% knockback."},
    {"Escape","Take 35% less damage for 2s after Launch.\nYour first hit in those 2s deals 20% less damage."},{"Re-entry","Your first hit after Launch deals 50% more damage\nwithin 0.7s or 15% less damage after 0.7s up to 2s."},
    {"Gale","Your first hit within 2s of Launch deals 15%\nless damage and doubles knockback."}
};
inline constexpr Talent seeker[]={
    {"Secret","Reveal hidden passages with the original\nSecret shard effect."},
    {"Magnet","Double pickup attraction range outside combat."},
    {"Prospector","Highlight uncollected ore within 12m.\nIn shuffled worlds, mark ore locations."},
    {"Treasure Chain","Find two ores within 90s outside combat.\nGain 50 Spirit Light on the second find."},
    {"Archivist","View remaining field pickups by region.\nOn the map, press LS or F7."},
    {"Keen Eye","Highlight breakable walls within 12m\nwhile outside combat."},
    {"Merchant's Memory","Read shop offers without buying.\nOn the map, press LS or F7."},
    {"Echoes","Stand still for 1s outside combat to sense\nthe direction of the nearest field pickup."}
};
// Seeker stays at index 7 in existing saves and in the merchant inventory.
inline constexpr int branchOrder[]={12,0,4,3,1,2,15,16,13,5,14,8,10,9,11,6,7};
inline constexpr int adjacentBranch(int tree,int dir){
    constexpr int count=int(std::size(branchOrder));
    for(int i=0;i<count;i++)if(branchOrder[i]==tree)return branchOrder[(i+count+dir)%count];
    return 0;
}
struct TreeSelector {
    std::array<int,4> last{12,13,14,7};
    bool top=false;
    int move(int tree,int dir){
        const int section=group(tree);
        last[section]=tree;
        if(top)return last[(section+4+dir)%4];
        int next=tree;
        do{next=adjacentBranch(next,dir);}while(group(next)!=section);
        return last[section]=next;
    }
};
inline constexpr Talent motionBase[]={
    {"Shelter","Take 10% less damage for 1s after this move."},
    {"Breathing Room","Extend this move's first-hit window\nfrom 2s to 3s."},
    {"Gather Light","Your first weapon hit after this move\nrestores 0.15 energy."},
    {"Renewal","Your first weapon hit after this move\nrestores 0.5 life."}
};
inline constexpr Talent motionSkill[][4]={
    {{"Lighter Step","Increase Double Jump strength by 10%."},{"High Cut","An airborne first hit deals 20% more damage."},{"Featherfall","A grounded first hit restores 1 life."},{"Lift","An airborne first hit adds 0.2s of stun."}},
    {{"Rebound","Increase Ori's speed out of Bash by 10%."},{"Backlash","Your first hit adds 60% knockback."},{"Reversal","A first hit within 3m deals 25% more damage."},{"Counter","A first hit within 0.7s adds 0.3s of stun."}},
    {{"Long Stride","Increase Dash travel distance by 10%."},{"Ambush","A first hit within 0.6s deals 25% more damage."},{"Skid","A grounded first hit adds 0.2s of stun."},{"Break Away","A first hit beyond 4m restores 0.3 energy."}},
    {{"Slingshot","Increase maximum Grapple fling speed by 10%."},{"Far Reach","A first hit beyond 5m deals 25% more damage."},{"Tension","A first hit within 5m adds 0.25s of stun."},{"Harvest","An airborne first hit restores 0.25 energy."}}
};
inline constexpr Talent motionFinish[]={
    {"Spark","If your first hit is elemental, it deals\n12% more damage."},
    {"Ripple","If your first hit is elemental, it adds\n0.15s of stun."},
    {"Surge","If your first hit is elemental, it adds\n40% knockback."},
    {"Current","If your first hit is elemental, it restores\n0.2 energy."},
    {"Quick Return","Your first hit deals 40% more damage within\n0.8s or 15% less damage afterward."},
    {"Safe Passage","Take 25% less damage for 1s after this move.\nYour first hit deals 15% less damage."},
    {"Lifeline","Your first hit restores 2 life\nbut deals 20% less damage."}
};
inline constexpr Talent general[][15]={
    {
        {"Focus","Weapon hits deal 5% more damage."},{"Impact","Weapon hits add 10% knockback."},
        {"Disrupt","Weapon hits add 0.04s of stun."},{"Reach","Hits beyond 5m deal 8% more damage."},
        {"Duelist","Hits within 3m deal 12% more damage."},{"Volley","Hit again with the same weapon within 0.5s\nto deal 10% more damage."},
        {"Heavy Draw","Charged hits deal 12% more damage."},{"Hunter","Hits on marked enemies deal 12% more damage."},
        {"Wild Spark","Elemental hits deal 8% more damage."},{"Pure Force","Non-elemental hits deal 10% more damage."},
        {"Full Power","At full energy, hits deal 10% more damage."},{"Pressure","Charged hits add 0.2s of stun."},
        {"Glass Edge","Deal 25% more weapon damage\nbut take 15% more damage."},
        {"Precision","Charged hits deal 35% more damage.\nUncharged hits deal 10% less damage."},
        {"Brute Force","Double weapon knockback\nbut deal 10% less weapon damage."}
    },{
        {"Gather","Increase pickup attraction distance by 25%."},{"Reserve","Each weapon hit restores 0.03 energy."},
        {"Mend","Each weapon hit restores 0.1 life."},{"Resilience","Take 15% less damage from all sources."},
        {"Overflow","At full energy, hits restore 0.3 life."},{"Quiet Mind","Non-elemental hits restore 0.08 energy."},
        {"Patience","Wait at least 1s between hits with the same\nweapon to restore 0.15 energy on hit."},{"Close Care","Hits within 3m restore 0.25 life."},
        {"Conversion","Elemental hits restore 0.06 energy."},{"Respite","Charged hits restore 0.5 life."},
        {"Reclaim","Hits on marked enemies restore 0.1 energy."},{"Distant Light","Hits beyond 6m restore 0.3 life."},
        {"Deep Well","Each hit restores 0.2 energy\nbut deals 12% less damage."},
        {"Sustain","Each hit restores 0.8 life\nbut deals 15% less damage."},
        {"Haven","Take 15% less damage\nbut deal 10% less weapon damage."}
    },{
        {"Airstep","Airborne hits deal 6% more damage."},{"Sure Footing","Grounded hits add 0.08s of stun."},
        {"Drift","Airborne hits add 20% knockback."},{"Rooted","Grounded hits restore 0.04 energy."},
        {"Lift","Airborne hits restore 0.2 life."},{"Stride","Grounded hits deal 8% more damage."},
        {"Pursuit","Airborne hits within 3m deal 12% more damage."},{"Kite","Airborne hits beyond 5m restore 0.1 energy."},
        {"Updraft","Airborne elemental hits add 0.16s of stun."},{"Conduit","Grounded elemental hits restore 0.1 energy."},
        {"Dive","Airborne charged hits deal 15% more damage."},{"Anchor","Grounded charged hits add 50% knockback."},
        {"Skybound","Airborne hits deal 25% more damage.\nGrounded hits deal 15% less damage."},
        {"Steadfast","Grounded hits deal 25% more damage.\nAirborne hits deal 15% less damage."},
        {"Wind Rider","Airborne hits restore 0.3 energy\nbut deal 10% less damage."}
    }
};
// Preserve the same node IDs and tier costs in worlds without affinities.
inline Talent node(int tree,int i,bool elements=true){
    if(!elements){
        if(tree==6 && i==7)return {"Tailwind","Gain 0.1 energy when launching sideways\nor downward."};
        if(i>=8 && i<12){
            static constexpr Talent afterLaunch[]={
                {"Wake","Your first hit within 2s of Launch\ndeals 12% more damage."},
                {"Momentum","Your first hit within 2s of Launch\nadds 0.15s of stun."},
                {"Flow","Your first hit within 2s of Launch\nrestores 0.15 energy."},
                {"Air Current","Your first hit within 2s of Launch\nadds 50% knockback."}
            };
            static constexpr Talent afterMove[]={
                {"Spark","Your first hit deals 12% more damage."},
                {"Ripple","Your first hit adds 0.15s of stun."},
                {"Surge","Your first hit adds 40% knockback."},
                {"Current","Your first hit restores 0.2 energy."}
            };

            if(tree==6)return afterLaunch[i-8];
            if(tree>=8 && tree<=11)return afterMove[i-8];
        }
        if(tree==12 && i==7)return {"Hunter","Hit again with the same weapon in under 1s\nto deal 12% more damage."};
        if(tree==12 && i==8)return {"Wild Spark","The first hit with each weapon deals 8% more\ndamage. Wait 1s between hits to repeat."};
        if(tree==13 && i==8)return {"Conversion","Airborne hits restore 0.06 energy."};
        if(tree==13 && i==10)return {"Reclaim","Hit again with the same weapon in under 1s\nto restore 0.1 energy."};
        if(tree==14 && i==8)return {"Updraft","Airborne hits add 0.16s of stun."};
        if(tree==14 && i==9)return {"Conduit","Grounded hits restore 0.1 energy."};
    }
    if(weaponBranch(tree)){
        if(i<4)return {"Retired","Point returned to the shared pool."};
        if(i==8 && elements)return {"Lingering Element","Strengthen this weapon's elemental effect."};
        if(i>=8 && i<12)return techniques[tree<5?tree:tree-10][i-8];
    }
    if(tree==15 || tree==16){
        static constexpr Talent special[][7]={
            {{"Orbit","Hit again within 1.3s for 20% more damage."},{"Far Arc","Hits beyond 4m from Ori add 0.2s of stun."},
             {"Catch","Hits within 3m of Ori restore 0.12 energy."},{"Sky Loop","Airborne hits restore 0.35 life."},
             {"Twin Pass","Repeat hits within 1.3s deal 40% more damage.\nOther hits deal 15% less damage."},
             {"Wide Orbit","Deal 35% more damage beyond 4m from Ori\nand 15% less at closer range."},
             {"Returning Light","Each hit restores 0.25 energy\nbut deals 20% less damage."}},
            {{"Flashpoint","Direct hits within 3m of Ori deal 20% more damage."},{"Heat Wave","Direct hits beyond 3m add 0.25s of stun."},
             {"Backdraft","Hit again within 0.4s to restore 0.15 energy."},{"Warmth","Grounded direct hits restore 0.4 life."},
             {"Firestorm","Direct hits within 0.4s of another Blaze hit deal\n45% more damage. Other hits deal 15% less."},
             {"Core Heat","Deal 40% more direct damage within 3m of Ori\nand 20% less beyond 3m."},
             {"Cinders","Each direct hit restores 1 life\nbut deals 20% less damage."}}
        };
        return special[tree-15][i<8?i-4:i-8];
    }
    if(tree>=12)return general[tree-12][i];
    if(tree>=8)return i<4?motionBase[i]:i<8?motionSkill[tree-8][i-4]:motionFinish[i-8];
    if(tree==7)return seeker[i];
    if(tree==6)return launch[i];
    if(tree==5)return recovery[i];
    if(i<8)return identity[tree][i-4];
    return patterns[tree][i-12];
}
inline constexpr Talent lessons[]={
    {"Follow Through","Hit again within 0.55s to gain 0.1 energy."},
    {"Impale","Charged spikes gain 50% knockback."},
    {"Crossfire","Each hit on a foe within 5m of Ori heals 0.2 life."},
    {"Fracture","Hammer impacts return 0.12 energy."},
    {"Quickshot","Hit again within 0.6s to add 0.08s of stun."},
    {"Last Light","Release below 30% life to gain 0.5 energy."},
    {"Dive","First hit within 2s of a dive restores 1 life."},
    {"Prospector","Extend ore highlights from 12m to 20m."}
};
struct Talents {
    static constexpr int refundCost=50;
    bool combatLock=true;
    Skulls skulls; // Independent of the talent system toggle.
    static constexpr int trees=16, choices=15, limit=5;
    bool enabled=false;
    std::array<unsigned,trees+1> selected{};
    std::set<std::string> shrines,discoveries;
    std::set<int> pickups;
    unsigned upgrades=0;
    int lessonNode(int index)const{return index==7?2:4;}
    bool trained(int n)const{return (upgrades&(1u<<n))!=0;}
    int spent(int tree) const {return std::popcount(selected[tree]);}
    int budget()const{return int(pickups.size()+shrines.size());}
    static constexpr int branchCount(int section){
        int count=0;
        for(int tree=0;tree<=trees;tree++)if(group(tree)==section)++count;
        return count;
    }
    int allocated(int section)const{
        int total=0;
        for(int tree=0;tree<=trees;tree++)if(group(tree)==section)total+=spent(tree);
        return total;
    }
    int unspent()const{return budget()-allocated(0)-allocated(1)-allocated(2);}
    // Older randomized saves used coordinates. Keep their credit as a floor.
    // The total collected is monotonic across purchases, unlike the wallet balance.
    int syncOre(int total){
        const int before=int(discoveries.size());
        if(total<=before || total>10000)return 0;
        for(int i=before+1;i<=total;i++)discoveries.insert("seed-ore-"+std::to_string(i));
        return int(discoveries.size())-before;
    }
    int seekerFree()const{return std::min(4,int(discoveries.size())/3)-spent(7);}
    bool has(int tree,int i)const{return enabled && (selected[tree] & (1u<<i));}
    float pickupRange(float base,bool safe=true)const{return base*(safe && has(7,1)?2.f:1.f)*(has(13,0)?1.25f:1.f);}
    float oreRange()const{return has(7,2)?(trained(7)?20.f:12.f):0.f;}
    int chainReward(float elapsed)const{return has(7,3) && elapsed>=0 && elapsed<=90?50:0;}
    float motionScale(int tree)const{return tree>=8 && tree<=11 && has(tree,4)?1.1f:1.f;}
    float launchCooldown(float base)const{return has(6,0)?base*.9f:base;}
    struct LaunchReward {float energy,life,tempo;};
    LaunchReward launchReward(float vertical,bool activeTempo,bool baseOnly=false)const{
        const bool energy=vertical>0?has(6,2):baseOnly && has(6,7);
        return {energy?.1f:0.f,has(6,3)?.3f:0.f,!baseOnly && activeTempo && has(6,7)?.6f:0.f};
    }
    static bool valid_tree(unsigned v,int tree=-1){
        if(v>0x7fff || std::popcount(v)>limit || std::popcount(v>>12)>1)return false;
        if(weaponBranch(tree) && (v&15u))return false;
        for(int i=weaponBranch(tree)?2:1;i<4;i++) if((v>>(4*i)) && !(v&(15u<<(4*(i-1)))))return false;
        return true;
    }
    bool valid()const{
        if(upgrades>255 || pickups.size()>mapPointCount || shrines.size()>shrinePointCount ||
           selected[7]>=(1u<<std::size(seeker)) || seekerFree()<0 || unspent()<0)return false;
        for(int i=0;i<=trees;i++)if(i!=7 && !valid_tree(selected[i],i))return false;
        return true;
    }
    enum class Choice { Buy, Refund, Disabled, Prerequisite, Dependent, Capstone, Full, Shared, Exploration };
    Choice choice(int tree,int i)const{
        using enum Choice;
        if(!enabled || tree<0 || tree>trees || i<firstNode(tree) || i>=(tree==7?int(std::size(seeker)):choices))return Disabled;
        unsigned mask=selected[tree],bit=1u<<i;
        if(mask&bit)return tree==7 || valid_tree(mask^bit,tree)?Refund:Dependent;
        if(tree==7)return seekerFree()>0?Buy:Exploration;
        if(i>=12 && (mask>>12))return Capstone;
        if(spent(tree)>=limit)return Full;
        if(!valid_tree(mask|bit,tree))return Prerequisite;
        return unspent()>0?Buy:Shared;
    }
    const char* hint(int tree,int i)const{
        using enum Choice;
        switch(choice(tree,i)){
            case Buy:return tree==7?"A   Spend 1 Seeker point":"A   Spend 1 shared point";
            case Refund:return "A   Refund 1 point for 50 Spirit Light";
            case Dependent:return "Refund later tiers first.";
            case Capstone:return "Refund your current capstone first.";
            case Full:return "Branch full. Refund one of its 5 points.";
            case Prerequisite:return "Choose a talent in the previous tier first.";
            case Shared:return budget()==combatPointCount?"All 27 points spent. Refund one to switch.":"Find a talent point or refund a choice.";
            case Exploration:return discoveries.size()>=12?"All 4 Seeker points spent.":"Find 3 unique ores per Seeker point.";
            default:return "Talents unavailable.";
        }
    }
    bool toggle(int tree,int i){
        auto action=choice(tree,i);
        if(action!=Choice::Buy && action!=Choice::Refund)return false;
        auto& v=selected[tree];
        v^=1u<<i;
        if(valid())return true;
        v^=1u<<i;return false;
    }
    enum class Edit { Denied, Insufficient, Failed, Learned, Refunded };
    template<class Commit>
    Edit editChoice(int tree,int i,int light,Commit commit){
        const auto action=choice(tree,i);
        if(action!=Choice::Buy && action!=Choice::Refund)return Edit::Denied;
        const int price=action==Choice::Refund?refundCost:0;
        if(price && light<price)return Edit::Insufficient;
        const auto prior=selected[tree];
        if(!toggle(tree,i))return Edit::Denied;
        if(commit(price))return price?Edit::Refunded:Edit::Learned;
        selected[tree]=prior;
        return Edit::Failed;
    }
    float regenGuard(bool aura)const{
        return (has(5,1)?.04f:0.f)+(aura && has(5,5)?.15f:0.f);
    }
    float launchGuard(float elapsed)const{
        if(elapsed<0 || elapsed>2)return 0;
        return (elapsed<=1 && has(6,1)?.15f:0.f)+(has(6,12)?.35f:0.f);
    }
    Response launchHit(float elapsed,float vertical,bool elemental,bool baseOnly=false)const{
        Response r;
        if(elapsed<0 || elapsed>2)return r;
        auto on=[&](int n){return has(6,n);};
        if((vertical<0 && on(4)) || (vertical>0 && on(5)))r.power*=1.2f;
        if(vertical<0 && on(4) && trained(6))r.life+=1;
        if(on(6))r.energy+=.2f;
        if(elemental || baseOnly){
            if(on(8))r.power*=1.12f;
            if(on(9))r.stun+=.15f;
            if(on(10))r.energy+=.15f;
            if(on(11))r.force+=.5f;
        }
        if(on(12))r.power*=.8f;
        if(on(13))r.power*=elapsed<=.7f?1.5f:.85f;
        if(on(14)){r.force*=2;r.power*=.85f;}
        return r;
    }
    float motionWindow(int tree)const{return has(tree,1)?3.f:2.f;}
    float motionGuard(int tree,float elapsed)const{
        if(tree<8 || tree>11 || elapsed<0 || elapsed>1)return 0;
        return (has(tree,0)?.1f:0.f)+(has(tree,13)?.25f:0.f);
    }
    Response motionHit(int tree,float elapsed,Contact c)const{
        Response r;
        if(tree<8 || tree>11 || elapsed<0 || elapsed>motionWindow(tree))return r;
        auto on=[&](int i){return has(tree,i);};
        if(on(2))r.energy+=.15f;
        if(on(3))r.life+=.5f;
        if(tree==8){
            if(on(5)&&c.air)r.power+=.2f;
            if(on(6)&&!c.air)r.life+=1;
            if(on(7)&&c.air)r.stun+=.2f;
        }else if(tree==9){
            if(on(5))r.force+=.6f;
            if(on(6)&&c.range<=3)r.power+=.25f;
            if(on(7)&&elapsed<=.7f)r.stun+=.3f;
        }else if(tree==10){
            if(on(5)&&elapsed<=.6f)r.power+=.25f;
            if(on(6)&&!c.air)r.stun+=.2f;
            if(on(7)&&c.range>4)r.energy+=.3f;
        }else{
            if(on(5)&&c.range>5)r.power+=.25f;
            if(on(6)&&c.range<=5)r.stun+=.25f;
            if(on(7)&&c.air)r.energy+=.25f;
        }
        if(c.elemental || c.baseOnly){
            if(on(8))r.power+=.12f;
            if(on(9))r.stun+=.15f;
            if(on(10))r.force+=.4f;
            if(on(11))r.energy+=.2f;
        }
        if(on(12))r.power+=elapsed<=.8f?.4f:-.15f;
        if(on(13))r.power-=.15f;
        if(on(14)){r.life+=2;r.power-=.2f;}
        return r;
    }
    float incoming()const{
        return 1.f+(has(12,12)?.15f:0.f)-(has(13,3)?.15f:0.f)-(has(13,14)?.15f:0.f);
    }
    void generalHit(Response& r,Contact c,bool full)const{
        auto o=[&](int i){return has(12,i);};
        auto u=[&](int i){return has(13,i);};
        auto m=[&](int i){return has(14,i);};
        if(o(0))r.power+=.05f;
        if(o(1))r.force+=.1f;
        if(o(2))r.stun+=.04f;
        if(o(3)&&c.range>5)r.power+=.08f;
        if(o(4)&&c.range<=3)r.power+=.12f;
        if(o(5)&&c.gap<=.5f)r.power+=.1f;
        if(o(6)&&c.charged)r.power+=.12f;
        if(o(7)&&(c.baseOnly?c.gap<1:c.marked))r.power+=.12f;
        if(o(8)&&(c.baseOnly?c.gap>=1:c.elemental))r.power+=.08f;
        if(o(9)&&!c.elemental)r.power+=.1f;
        if(o(10)&&full)r.power+=.1f;
        if(o(11)&&c.charged)r.stun+=.2f;
        if(o(12))r.power+=.25f;
        if(o(13))r.power+=c.charged?.35f:-.1f;
        if(o(14)){r.force*=2;r.power-=.1f;}
        if(u(1))r.energy+=.03f;
        if(u(2))r.life+=.1f;
        if(u(4)&&full)r.life+=.3f;
        if(u(5)&&!c.elemental)r.energy+=.08f;
        if(u(6)&&c.gap>=1)r.energy+=.15f;
        if(u(7)&&c.range<=3)r.life+=.25f;
        if(u(8)&&(c.baseOnly?c.air:c.elemental))r.energy+=.06f;
        if(u(9)&&c.charged)r.life+=.5f;
        if(u(10)&&(c.baseOnly?c.gap<1:c.marked))r.energy+=.1f;
        if(u(11)&&c.range>6)r.life+=.3f;
        if(u(12)){r.energy+=.2f;r.power-=.12f;}
        if(u(13)){r.life+=.8f;r.power-=.15f;}
        if(u(14))r.power-=.1f;
        if(c.air){
            if(m(0))r.power+=.06f;
            if(m(2))r.force+=.2f;
            if(m(4))r.life+=.2f;
            if(m(6)&&c.range<=3)r.power+=.12f;
            if(m(7)&&c.range>5)r.energy+=.1f;
            if(m(8)&&(c.elemental || c.baseOnly))r.stun+=.16f;
            if(m(10)&&c.charged)r.power+=.15f;
            if(m(14)){r.energy+=.3f;r.power-=.1f;}
        }else{
            if(m(1))r.stun+=.08f;
            if(m(3))r.energy+=.04f;
            if(m(5))r.power+=.08f;
            if(m(9)&&(c.elemental || c.baseOnly))r.energy+=.1f;
            if(m(11)&&c.charged)r.force+=.5f;
        }
        if(m(12))r.power+=c.air?.25f:-.15f;
        if(m(13))r.power+=c.air?-.15f:.25f;
    }
    Response weaponHit(int tree,Contact c,bool full,bool bound,StrikeMemory prior={},std::uintptr_t target=0)const{
        Response result=bound?contact(tree,c,full,prior,target):Response{};
        generalHit(result,c,full);
        return result;
    }
    Response contact(int tree,Contact c,bool full,StrikeMemory prior={},std::uintptr_t target=0)const{
        Response r;
        if(!enabled || tree<0 || (tree>=5 && tree!=15 && tree!=16))return r;
        auto on=[&](int i){return has(tree,i);};
        if(on(4) && trained(tree)){
            if(tree==0 && c.gap<=.55f)r.energy+=.1f;
            if(tree==1 && c.charged)r.force+=.5f;
            if(tree==2 && c.range<=5)r.life+=.2f;
            if(tree==3)r.energy+=.12f;
            if(tree==4 && c.gap<=.6f)r.stun+=.08f;
        }
        const bool same=target && prior.target==target;
        const bool swap=target && prior.target && !same;
        const bool plain=c.baseOnly && on(8);
        switch(tree){
            case 0:
                if(plain && c.gap>=1)r.power+=.18f;
                if(on(9)&&same&&c.gap<=.45f){r.stun+=.12f;r.force*=.5f;}
                if(on(10)&&prior.target&&!prior.air&&c.air&&c.gap<=1)r.power+=.3f;
                if(on(11)&&swap&&c.gap<=.6f){r.energy+=.25f;r.life+=.5f;}
                break;
            case 1:
                if(plain && c.range>6)r.force+=.3f;
                if(on(9)&&swap&&c.gap<=.35f)r.power+=.35f;
                if(on(10)&&c.charged&&c.range<=3){r.stun+=.35f;r.force*=2;}
                if(on(11)&&same&&c.range>=prior.range+2&&c.gap<=3)r.energy+=.7f;
                break;
            case 2:
                if(plain && c.range>5)r.stun+=.1f;
                if(on(9)&&c.range<=2)r.force*=3;
                if(on(10)&&same&&c.gap<=.7f){r.power+=.15f;r.force*=.5f;}
                if(on(11)&&swap&&c.gap<=.7f)r.stun+=.25f;
                break;
            case 3:
                if(plain && !c.air)r.force+=.25f;
                if(on(9)&&prior.air&&!c.air&&c.gap<=1.5f)r.power+=.4f;
                if(on(10)&&c.charged&&!c.air){r.stun+=.5f;r.force=0;}
                if(on(11)&&prior.charged&&!c.charged&&c.gap<=2)r.energy+=.5f;
                break;
            case 4:
                if(plain && c.gap>=1.5f)r.power+=.2f;
                if(on(9)&&same&&c.gap<=2&&std::abs(c.range-prior.range)<=1)r.power+=.2f;
                if(on(10)&&prior.charged&&!c.charged&&c.gap<=1)r.power+=.35f;
                if(on(11)&&swap&&c.gap<=.5f){r.energy+=.2f;r.stun+=.15f;}
                break;
            case 15:
                if(plain && c.range>5)r.power+=.15f;
                if(on(9)&&same&&c.gap<=1.3f){r.stun+=.25f;r.force=0;}
                if(on(10)&&prior.range>4&&c.range<=3&&c.gap<=1.5f)r.energy+=.35f;
                if(on(11)&&swap&&c.gap<=.8f){r.power+=.25f;r.life+=.25f;}
                break;
            case 16:
                if(plain && c.range<=2)r.stun+=.2f;
                if(on(9)&&swap&&c.gap<=.4f){r.power+=.3f;r.stun+=.2f;}
                if(on(10)&&c.gap>=2&&c.range<=3){r.force*=3;r.life+=1;}
                if(on(11)&&same&&c.gap<=.5f&&c.range>prior.range){r.power+=.25f;r.energy+=.2f;}
                break;
        }
        switch(tree){
            case 0:
                if(on(4)&&c.gap<=.55f)r.power+=.15f;
                if(on(5)&&c.air)r.stun+=.2f;
                if(on(6)&&c.range<=2)r.life+=.5f;
                if(on(7)&&c.gap<=.55f)r.energy+=.12f;
                if(on(12)){r.stun+=.2f;r.power-=.15f;}
                if(on(13))r.power+=c.gap>=.22f&&c.gap<=.38f?.45f:-.1f;
                if(on(14)){if(c.air)r.life+=1;else r.power-=.15f;}
                break;
            case 1:
                if(on(4)&&c.charged)r.power+=.25f;
                if(on(5)&&c.range>4)r.stun+=.25f;
                if(on(6)&&c.range<=4)r.energy+=.3f;
                if(on(7)&&c.air)r.force+=.4f;
                if(on(12)){r.stun+=.4f;r.power-=.15f;}
                if(on(13))r.power+=c.range<=3?.55f:-.15f;
                if(on(14)){if(c.charged)r.energy+=.6f;else r.power-=.2f;}
                break;
            case 2:
                if(on(4)&&c.range<=5)r.power+=.2f;
                if(on(5)&&c.gap<=.65f)r.stun+=.08f;
                if(on(6)&&c.range>5)r.energy+=.08f;
                if(on(7)&&c.air)r.life+=.25f;
                if(on(12)){r.force*=2;r.power-=.2f;}
                if(on(13))r.power+=c.range<=4?.45f:-.2f;
                if(on(14)){r.energy+=.2f;r.power-=.25f;}
                break;
            case 3:
                if(on(4))r.stun+=.2f;
                if(on(5)&&c.gap>=1)r.power+=.2f;
                if(on(6)&&!c.air)r.life+=.5f;
                if(on(7)&&c.air)r.force+=.6f;
                if(on(12)){r.life+=1.5f;r.power-=.2f;}
                if(on(13))r.power+=c.charged?.6f:-.15f;
                if(on(14)){if(c.gap>=1.2f)r.force*=2;else r.power-=.15f;}
                break;
            case 15:
                if(on(4)&&c.gap<=1.3f)r.power+=.2f;
                if(on(5)&&c.range>4)r.stun+=.2f;
                if(on(6)&&c.range<=3)r.energy+=.12f;
                if(on(7)&&c.air)r.life+=.35f;
                if(on(12))r.power+=c.gap<=1.3f?.4f:-.15f;
                if(on(13))r.power+=c.range>4?.35f:-.15f;
                if(on(14)){r.energy+=.25f;r.power-=.2f;}
                break;
            case 16:
                if(on(4)&&c.range<=3)r.power+=.2f;
                if(on(5)&&c.range>3)r.stun+=.25f;
                if(on(6)&&c.gap<=.4f)r.energy+=.15f;
                if(on(7)&&!c.air)r.life+=.4f;
                if(on(12))r.power+=c.gap<=.4f?.45f:-.15f;
                if(on(13))r.power+=c.range<=3?.4f:-.2f;
                if(on(14)){r.life+=1;r.power-=.2f;}
                break;
            case 4:
                if(on(4)&&c.gap<=.6f)r.energy+=.1f;
                if(on(5)&&c.charged)r.power+=.25f;
                if(on(6)&&c.range>7)r.power+=.15f;
                if(on(7)&&c.air)r.stun+=.15f;
                if(on(12)){r.energy+=.2f;r.power-=.18f;}
                if(on(13))r.power+=c.charged&&c.range>6?.55f:-.1f;
                if(on(14))r.power+=c.air?.35f:-.15f;
                break;
        }
        return r;
    }
};
static_assert(std::size(branchOrder)==Talents::trees+1);
static_assert([]{
    unsigned seen=0;
    for(int tree:branchOrder)seen|=1u<<tree;
    return std::popcount(seen)==Talents::trees+1;
}());
static_assert(Talents::choices==Talents::limit*3 && Talents::trees*Talents::limit>=combatPointCount);
}
