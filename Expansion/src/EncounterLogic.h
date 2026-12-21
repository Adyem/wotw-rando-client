#pragma once
#include "Skulls.h"
#include <map>
#include <sstream>
#include <stdexcept>
#include <vector>

// The seedgen revision pinned in Generator.cpp defines enemy stats in util/mod.rs,
// weapon costs in item/skill.rs and movement gates in requirement/is_met.rs.
namespace genesis::encounter {
struct Rules {
    Skulls mods;
    int logic;
    bool hard;
    bool enabled() const {
        for(auto id:{Skulls::Titan,Skulls::Colossus,Skulls::Famine,Skulls::Hollow,
                     Skulls::BloodPact,Skulls::Wrath,Skulls::Fury})
            if(mods.has(id))return true;
        return false;
    }
    int percent(Skulls::Id id) const {return 100+(mods.has(id)?mods.bonus(id):0);}
};
enum Trait { Air=1, Dangerous=2, Ranged=4, Shield=8, Armor=16, NeedsBash=32, Worm=64 };
struct Enemy { int hp,traits=0; };
inline const std::map<std::string,Enemy> enemies={
    {"BombSlug",{1,Ranged}},{"CorruptSlug",{1,Ranged}},{"Balloon",{1,Ranged}},
    {"SmallSkeeto",{8,Air}},{"WeakSlug",{12}},{"Spiderling",{12}},{"Slug",{13}},
    {"Skeeto",{20,Air}},{"Sandworm",{20,Worm}},{"Tentacle",{20,Armor|Air}},
    {"ShieldSlug",{24,Shield}},{"Lizard",{24}},{"Bee",{24,Air}},{"Nest",{25,Air}},
    {"Mantis",{32}},{"SneezeSlug",{32,Dangerous}},{"Bat",{32,Air|Ranged|NeedsBash}},
    {"Crab",{32,Dangerous}},{"SpinCrab",{32,Dangerous}},{"Hornbug",{40,Dangerous|Shield}},
    {"Miner",{40,Dangerous}},{"ShieldCrystalMiner",{50,Dangerous|Shield}},
    {"MaceMiner",{60,Dangerous}},{"ShieldMiner",{60,Dangerous|Shield}},{"CrystalMiner",{80,Dangerous}}
};
struct Group {Enemy enemy; int count;};
struct Wave {std::vector<Group> groups; int refill=0;};
struct Fight {
    std::vector<Wave> waves{1};
    int traits=0;
    explicit Fight(const std::string& list) {
        std::istringstream input(list);
        for(std::string part;std::getline(input,part,'+');){
            int count=1;
            if(part.find_first_not_of("0123456789")!=0){
                size_t n;
                count=std::stoi(part,&n);
                if(count<1 || count>255 || part.at(n)!='x')throw std::runtime_error("Invalid enemy count");
                part.erase(0,n+1);
            }
            if(part=="EnergyRefill"){
                waves.back().refill=count;
                waves.emplace_back();
            }else{
                auto e=enemies.at(part);
                traits|=e.traits;
                waves.back().groups.push_back({e,count});
            }
        }
    }
};
enum Skill { Sword,Hammer,Bow,Shuriken,Grenade,Blaze,Flash,Spear,Sentry,Launch,Burrow,Count };
inline constexpr const char* names[]={"Sword","Hammer","Bow","Shuriken","Grenade","Blaze","Flash","Spear","Sentry","Launch","Burrow"};
inline constexpr int bit(Skill s){return 1<<s;}
// Quarter-energy units before the engine's difficulty multiplier. Damage in
// tenths includes the full native burn, never a talent or elemental proc.
inline constexpr int price[]={0,0,1,2,4,4,4,8,4,0,0};
inline constexpr int damage[]={40,120,40,70,130,138,120,200,88};
struct Spend {
    int cost=0,used=0;
    std::array<int,Count> uses{};
    void add(Skill s){used|=bit(s);++uses[s];cost+=price[s];}
    void repeat(const Spend& hit,int count){
        used|=hit.used;
        cost+=hit.cost*count;
        for(int i=0;i<Count;++i)uses[i]+=hit.uses[i]*count;
    }
};
struct Plan {
    int used=0;
    std::vector<Spend> waves;
    bool covers(const Plan& other)const{
        if((used&other.used)!=used)return false;
        for(size_t i=0;i<waves.size();++i)if(waves[i].cost>other.waves[i].cost)return false;
        return true;
    }
};
struct Planner {
    Rules rules;
    // Each row solves minimum energy for every remaining HP value for one
    // set of usable weapons. Reuse across enemies, counts and locations.
    std::map<int,std::vector<Spend>> cache;
    Spend attacks(int mask,int hp){
        auto& row=cache[mask];
        if(row.empty())row.emplace_back();
        while(int(row.size())<=hp){
            int left=int(row.size());
            Spend best;
            best.cost=1000000;
            for(int i=Sword;i<=Sentry;++i){
                if(!(mask&(1<<i)))continue;
                int hit=i==Grenade && rules.logic==3?170:damage[i];
                // Blood Pact applies to direct hits. Do not rely on bonus DoT.
                if(rules.mods.has(Skulls::BloodPact))hit+=(hit-(i==Grenade?90:i==Blaze?108:0))/2;
                auto& prior=row[(std::max)(0,left-hit)];
                if(prior.cost+price[i]<best.cost){
                    best=prior;
                    best.add(Skill(i));
                }
            }
            row.push_back(best);
        }
        return row[hp];
    }
    bool solve(const Fight& fight,int held,Plan& plan){
        plan={};
        for(auto& wave:fight.waves){
            auto& spend=plan.waves.emplace_back();
            for(auto [e,count]:wave.groups){
                if(e.traits&Worm){
                    if(held&bit(Burrow)){spend.add(Burrow);continue;}
                    if(rules.logic<3)return false;
                }
                int usable=held&((1<<(rules.logic==3?Launch:Sentry))-1);
                if((e.traits&Ranged) && rules.logic<3)
                    usable&=bit(Bow)|bit(Spear)|(rules.logic?bit(Grenade)|bit(Shuriken):0);
                if(!usable)return false;
                int hp=e.hp*rules.percent(Skulls::Titan)/10;
                if((e.traits&Armor) && rules.logic<3)hp*=2;
                Spend best;
                if(e.traits&Shield){
                    best.cost=1000000;
                    for(auto s:{Hammer,Launch,Grenade,Spear})if(held&bit(s)){
                        auto candidate=attacks(usable,hp-(s==Grenade?90:0));
                        candidate.add(s);
                        if(candidate.cost<best.cost)best=candidate;
                    }
                    if(!best.used)return false;
                }else best=attacks(usable,hp);
                spend.repeat(best,count);
            }
            plan.used|=spend.used;
        }
        return true;
    }
    std::vector<Plan> choices(const Fight& f){
        std::vector<Plan> result;
        int available=(1<<(rules.logic==3?Launch:Sentry))-1;
        if(f.traits&Shield)available|=bit(Launch);
        if(f.traits&Worm)available|=bit(Burrow);
        for(int mask=1;mask<=available;++mask){
            if(mask&~available)continue;
            Plan p;
            if(!solve(f,mask,p) || p.used!=mask)continue;
            if(std::none_of(result.begin(),result.end(),[&](auto& old){return old.covers(p);}))
                result.push_back(std::move(p));
        }
        return result;
    }
    std::string requirement(const Fight& f){
        std::string gates;
        if(rules.logic<3){
            if(f.traits&NeedsBash)gates+="Bash, ";
            if(f.traits&Air)gates+="GenesisAir, ";
            else if(f.traits&Dangerous)gates+="GenesisEvade, ";
        }
        std::string out;
        for(auto& p:choices(f)){
            out+="  moki: "+gates;
            for(int i=0;i<Count;++i)if(!price[i] && (p.used&(1<<i)))out+=std::string(names[i])+", ";
            for(size_t w=0;w<p.waves.size();++w){
                auto& spend=p.waves[w];
                for(int i=0;i<Count;++i)if(price[i] && spend.uses[i])
                    out+=std::string(names[i])+"="+std::to_string(spend.uses[i])+", ";
                // Combat refills are integral in the pinned grammar. Round
                // fractional Famine drops down, and never borrow from later waves.
                int refill=f.waves[w].refill/(rules.mods.has(Skulls::Famine)?2:1);
                if(refill)out+="Combat="+std::to_string(refill)+"xEnergyRefill, ";
            }
            out.resize(out.size()-2);
            out+='\n';
        }
        if(out.empty())throw std::runtime_error("No combat strategy");
        return out;
    }
};

inline std::string compile(const std::string& base,Rules rules){
    if(!rules.enabled())return base;
    if(base.empty() || rules.logic<0 || rules.logic>3)throw std::runtime_error("Invalid combat rules");
    Planner planner{rules,{}};
    std::map<std::string,std::string> ids;
    std::string definitions,body;
    std::istringstream input(base);
    size_t arena=std::string::npos;
    for(std::string line;std::getline(input,line);){
        auto end=line.find('#');
        std::string code=line.substr(0,end);
        auto indent=code.find_first_not_of(" \t\r");
        if(indent!=std::string::npos && indent<=arena)arena=std::string::npos;
        bool boss=code.find("Boss=")!=std::string::npos;
        bool combat=code.find("Combat=")!=std::string::npos;
        bool healing=code.find("Regenerate")!=std::string::npos;
        if(combat && code.find("EnergyRefill")!=std::string::npos)arena=indent;
        // Only scale identifiable fight damage. Traversal lines can combine
        // spike boosts and an enemy, with no attribution for individual hits.
        bool fight=boss || arena!=std::string::npos || (combat && healing);
        std::string changed;
        for(size_t p=0;p<code.size();){
            auto next=code.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.=+",p);
            if(next==p){changed+=code[p++];continue;}
            std::string t=code.substr(p,next-p);
            p+=t.size();
            if(t.starts_with("Combat=") && (rules.mods.has(Skulls::Titan) || rules.mods.has(Skulls::BloodPact)
                    || (rules.mods.has(Skulls::Famine) && t.find("EnergyRefill")!=std::string::npos))){
                auto [it,added]=ids.try_emplace(t,"GenesisFight"+std::to_string(ids.size()));
                if(added)definitions+="requirement "+it->second+":\n"+planner.requirement(Fight(t.substr(7)))+"\n";
                t=it->second;
            }else if(t.starts_with("Boss=")){
                // Native Boss handles Hard's 1.8 multiplier, apply it only once.
                int hp=std::stoi(t.substr(5))*rules.percent(Skulls::Colossus);
                t="Boss="+std::to_string((hp+99)/100);
            }else if(t.starts_with("Damage=") || t.starts_with("Danger=")){
                int pct=fight?rules.percent(boss?Skulls::Fury:Skulls::Wrath):100;
                if(rules.mods.has(Skulls::BloodPact))pct*=2;
                t=t.substr(0,7)+std::to_string((std::stoi(t.substr(7))*pct+99)/100);
            }else if(rules.mods.has(Skulls::Hollow) && (t=="WaveDash" || t=="Regenerate")){
                t=t=="Regenerate" && (fight || code.find("Damage=")!=std::string::npos || code.find("Danger=")!=std::string::npos)?"Free":"Impossible";
            }else if(rules.mods.has(Skulls::Famine) && code.find("refill ")==indent &&
                     (t.starts_with("Health=") || t.starts_with("Energy="))){
                t=t.substr(0,7)+std::to_string(std::stof(t.substr(7))/2);
            }
            changed+=t;
        }
        body+=changed;
        if(end!=std::string::npos)body+=line.substr(end);
        body+='\n';
    }
    if(!definitions.empty()){
        definitions="requirement GenesisAir:\n  moki: DoubleJump OR Launch"+std::string(rules.logic?" OR Bash":"")+
            "\n\nrequirement GenesisEvade:\n  moki: DoubleJump OR Dash OR Bash OR Launch\n\n"+definitions;
    }
    return definitions+body;
}
inline constexpr std::string_view marker="\n// GenesisCombat1: ";
inline std::string tag(const Rules& r){
    const auto& m=r.mods;
    return std::string(marker)+nlohmann::json{{"skulls",m.mask},{"titanBonus",m.titanBonus},
        {"wrathBonus",m.wrathBonus},{"colossusBonus",m.colossusBonus},{"furyBonus",m.furyBonus},
        {"logic",r.logic},{"hard",r.hard}}.dump();
}
inline std::string for_seed(const std::string& base,const std::string& seed){
    auto start=seed.rfind(marker);
    if(start==std::string::npos)return base;
    start+=marker.size();
    auto data=nlohmann::json::parse(seed.substr(start,seed.find('\n',start)-start));
    Rules r{{},data.at("logic").get<int>(),data.at("hard").get<bool>()};
    if(!r.mods.read(data))throw std::runtime_error("Invalid combat skull settings");
    return compile(base,r);
}
}
