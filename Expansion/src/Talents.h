#pragma once
#include <array>
#include <algorithm>
#include <bit>
#include <set>
#include <string>
#include <cstdint>
namespace genesis {
struct Talent { const char* name; const char* tip; };
inline constexpr const char* treeNames[]={"Spirit Edge","Spike","Sentry","Spirit Smash","Spirit Arc","Regenerate","Launch","Seeker"};
// Each weapon has its own four triggers. The response is defined alongside
// the description so the controller UI and combat use the same thresholds.
struct Contact {float gap=100,range=0; bool air=false,charged=false,marked=false,elemental=false;};
struct Response {float power=1,force=1,stun=0,life=0,energy=0;};
inline constexpr Talent comfort[]={
    {"Steady Hand","Hits hold enemies for 0.06s longer."},{"Resilience","Take 4% less damage while equipped."},
    {"Energy Harvest","Recover 0.04 energy per hit."},{"Life Harvest","Restore 0.2 life per hit."}
};
inline constexpr Talent identity[][4]={
    {{"Follow Through","+15% damage on hits within 0.55s."},{"Rising Cut","Air strikes hold foes 0.2s longer."},{"Inside Guard","Hits within 2m restore 0.5 life."},{"Crosscut","Quick follow-ups refund 0.12 energy."}},
    {{"Impale","Charged spikes gain 25% damage."},{"Pinning Point","Stun distant foes for 0.25s longer."},{"Risky Throw","Hits within 4m restore 0.3 energy."},{"Sky Lance","Air throws gain 40% knockback."}},
    {{"Crossfire","+20% damage if Ori is within 5m."},{"Suppress","Rapid hits add 0.08s of stun."},{"Watchtower","Distant hits return 0.08 energy."},{"Relay","Shots while Ori is airborne heal 0.25."}},
    {{"Fracture","Heavy hits add 0.2s of stagger."},{"Aftershock","After 1s between hits gain 20% damage."},{"Earthbound","Ground hits restore 0.5 life."},{"Launchpad","Air hits gain 60% knockback."}},
    {{"Quickshot","Hits within 0.6s refund 0.1 energy."},{"Draw Weight","Charged shots gain 25% damage."},{"Long Sight","Hits beyond 7m gain 15% damage."},{"Wingclip","Air shots stun for 0.15s longer."}}
};
inline constexpr Talent affinityNodes[]={
    {"Lingering Element","Extends elemental effects while equipped."},{"Catalyst","Elemental hits restore 0.1 energy."},
    {"Resonance","Elemental hits extend stun by 0.12s."},{"Overflow","Elemental hits heal 0.4 at full energy."}
};
inline constexpr Talent patterns[][3]={
    {{"Open Guard","Add 0.2s stun but lose 15% damage."},{"Measured Cuts","Hit at 0.22-0.38s for +45%, else -10%."},{"Sky Dance","Air hits heal 1. Ground hits lose 15%."}},
    {{"Safe Distance","Pin for 0.4s more. Lose 15% damage."},{"Point Blank","+55% within 3m, -15% beyond."},{"Skewer","Charged hits refund 0.6. Others lose 20%."}},
    {{"Perimeter","Double knockback. Lose 20% damage."},{"Side by Side","+45% within 4m, -20% beyond."},{"Battery","Return 0.2 energy. Lose 25% damage."}},
    {{"Soft Landing","Restore 1.5 life but lose 20% damage."},{"Full Commitment","Charged slams gain 60%, others lose 15%."},{"Fault Line","Wait 1.2s to double stagger force, else -15%."}},
    {{"Rapid Volley","Refund 0.2 per arrow. Lose 18% damage."},{"Needle Eye","+55% charged beyond 6m, else -10%."},{"Skirmisher","Air shots gain 35%. Ground shots lose 15%."}}
};
inline constexpr Talent recovery[]={
    {"Warmth","Restore one life on release."},{"Shelter","Take 4% less damage while equipped."},
    {"Reservoir","Restore 0.15 energy on release."},{"Mending","Gain 10% more healing."},
    {"Last Light","Gain 40% healing below 30% health."},{"Resilience","Take 15% less damage during the aura."},
    {"Lifepact","Trade 0.25 energy for 3 extra life on release."},{"Overflow","At full life, release grants 0.5 energy."},
    {"Kindling","Fire restores 20% more life."},{"Permafrost","Frost absorbs another 5% of maximum life."},
    {"Conductor","Lightning hits grant another 0.1 energy."},{"Sunbeam","Fully charged Radiant heals 5% more max life."},
    {"Second Wind","Release restores 1 energy but halves healing."},{"Sanctuary","Trade half of energy gain for 25% more healing."},
    {"Afterglow","A completed aura restores 5% of maximum life."}
};
inline constexpr const char* groups[]={"Weapons","Utility","Movement","Seeker"};
inline constexpr int group(int tree){return tree<5?0:tree-4;}
inline constexpr Talent launch[]={
    {"Quick Start","Reduce Launch cooldown by 10%."},{"Soft Landing","Reduce incoming damage for 1s by 15%."},
    {"Updraft","Gain 0.1 energy when launching up."},{"Breeze","Recover 0.3 life per launch."},
    {"Dive","Downward launch empowers your next hit."},{"High Ground","Upward launch empowers your next hit."},
    {"Slipstream","Next hit within 2s restores 0.2 energy."},{"Tailwind","Launch adds 0.6s to active Storm Tempo."},
    {"Charged Wake","Next elemental hit gains 12% damage."},{"Momentum","Next elemental hit adds 0.15s stun."},
    {"Flow","Next elemental hit grants 0.15 energy."},{"Air Current","Next elemental hit adds 50% knockback."},
    {"Escape","Take 35% less for 2s. Next hit loses 20%."},{"Re-entry","Hit within 0.7s for +50%, then -15%."},
    {"Gale","Next hit doubles knockback but loses 15%."}
};
inline constexpr Talent seeker[]={
    {"Map Sense","Reveal map terrain a little farther away."},{"Hazard Sense","Reduce spikes and lava damage by 15%."},
    {"Prospector","New ore finds restore one energy."},{"Treasure Chain","Find two ores in 90s for 50 Spirit Light."}
};
inline Talent node(int tree,int i){
    if(tree==7)return seeker[i];
    if(tree==6)return launch[i];
    if(tree==5)return recovery[i];
    if(i<4)return comfort[i];
    if(i<8)return identity[tree][i-4];
    if(i<12)return affinityNodes[i-8];
    return patterns[tree][i-12];
}
inline constexpr Talent lessons[]={
    {"Follow Through","Rapid Edge strikes return 0.1 energy."},
    {"Impale","Charged spikes gain 50% knockback."},
    {"Crossfire","Nearby Sentry shots restore 0.2 life."},
    {"Fracture","Hammer impacts return 0.12 energy."},
    {"Quickshot","Rapid arrows stun for 0.08s longer."},
    {"Last Light","Low-life casts also return 0.5 energy."},
    {"Dive","Diving strikes also restore 1 life."},
    {"Prospector","Ore finds also restore 2 life."}
};
struct Talents {
    static constexpr int trees=7, choices=15, limit=5;
    bool enabled=false;
    std::array<unsigned,trees+1> selected{};
    std::set<std::string> shrines,discoveries;
    std::set<int> pickups;
    unsigned upgrades=0;
    int profile=0;
    std::array<std::array<unsigned,trees>,6> builds{};
    int lessonNode(int index)const{return index==7?2:4;}
    bool trained(int n)const{return (upgrades&(1u<<n))!=0;}
    bool nextBuild(){
        if(shrines.empty())return false;
        int target=(profile+1)%int(shrines.size()+1);
        for(int i=0;i<trees;i++){
            builds[profile][i]=selected[i];
            selected[i]=builds[target][i];
            builds[target][i]=0;
        }
        profile=target;return true;
    }
    int spent(int tree) const {return std::popcount(selected[tree]);}
    int budget()const{return std::min(22,int(pickups.size()));}
    int unspent()const{int n=budget();for(int i=0;i<trees;i++)n-=spent(i);return n;}
    int seekerFree()const{return std::min(4,int(discoveries.size())/3)-spent(7);}
    bool has(int tree,int i)const{return enabled && (selected[tree] & (1u<<i));}
    static bool valid_tree(unsigned v){
        if(v>0x7fff || std::popcount(v)>limit || std::popcount(v>>12)>1)return false;
        for(int i=1;i<4;i++) if((v>>(4*i)) && !(v&(15u<<(4*(i-1)))))return false;
        return true;
    }
    bool valid()const{
        if(profile<0 || profile>int(shrines.size()) || profile>=6 || upgrades>255)return false;
        for(int i=0;i<6;i++){
            int n=0;
            for(unsigned v:builds[i]){if(!valid_tree(v))return false;n+=std::popcount(v);}
            if(n>budget() || (n && (i==profile || i>int(shrines.size()))))return false;
        }
        return pickups.size()<=22 && shrines.size()<=5 && selected[7]<16 && seekerFree()>=0 && unspent()>=0 &&
            std::all_of(selected.begin(),selected.end(),valid_tree);
    }
    enum class Choice { Buy, Refund, Disabled, Prerequisite, Dependent, Capstone, Full, Shared, Exploration };
    Choice choice(int tree,int i)const{
        using enum Choice;
        if(!enabled || tree<0 || tree>trees || i<0 || i>=(tree==trees?4:choices))return Disabled;
        unsigned mask=selected[tree],bit=1u<<i;
        if(mask&bit)return valid_tree(mask^bit)?Refund:Dependent;
        if(tree==trees)return seekerFree()>0?Buy:Exploration;
        if(i>=12 && (mask>>12))return Capstone;
        if(spent(tree)>=limit)return Full;
        if(!valid_tree(mask|bit))return Prerequisite;
        return unspent()>0?Buy:Shared;
    }
    const char* hint(int tree,int i)const{
        using enum Choice;
        switch(choice(tree,i)){
            case Buy:return tree==trees?"A   Spend 1 Seeker point":"A   Spend 1 shared point";
            case Refund:return tree==trees?"A   Refund 1 Seeker point":"A   Refund 1 shared point";
            case Dependent:return "Refund later tiers first.";
            case Capstone:return "Refund your current capstone first.";
            case Full:return "Branch full. Refund one of its 5 points.";
            case Prerequisite:return "Choose a talent in the previous tier first.";
            case Shared:return budget()==22?"All 22 points spent. Refund one to switch.":"Find a talent point or refund a choice.";
            case Exploration:return "Find 3 unique ores per Seeker point.";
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
    Response contact(int tree,Contact c,bool full)const{
        Response r;
        if(!enabled || tree<0 || tree>=5)return r;
        auto on=[&](int i){return has(tree,i);};
        if(on(4) && trained(tree)){
            if(tree==0 && c.gap<=.55f)r.energy+=.1f;
            if(tree==1 && c.charged)r.force+=.5f;
            if(tree==2 && c.range<=5)r.life+=.2f;
            if(tree==3)r.energy+=.12f;
            if(tree==4 && c.gap<=.6f)r.stun+=.08f;
        }
        if(on(0))r.stun+=.06f;
        if(on(2))r.energy+=.04f;
        if(on(3))r.life+=.2f;
        if(c.elemental){
            if(on(9))r.energy+=.1f;
            if(on(10))r.stun+=.12f;
            if(on(11)&&full)r.life+=.4f;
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
static_assert(Talents::choices==Talents::limit*3 && Talents::trees*Talents::limit>=22);
}
