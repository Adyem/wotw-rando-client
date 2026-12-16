#pragma once
#include "Campaign.h"
#include "Arsenal.h"
#include <nlohmann/json.hpp>
#include <format>
#include <sstream>
#include <set>
#include <vector>
#include <cctype>
#include <stdexcept>
namespace genesis {
// Shard ids from loc_data.csv (Resource and Quest rows excluded), in map order.
inline constexpr std::array<int,22> mapShards={18,27,13,44,8,39,14,9,47,4,33,23,35,32,25,34,46,36,43,41,28,38};
// Custom integer states 46..97 are unused by the installed header set.
// Version 1 worlds used booleans 100..146, which overlap several headers.
inline constexpr int rewardBase=50;
inline constexpr int pointCount=22, buildCount=5, weaponStart=pointCount+buildCount;
inline constexpr int rewardCount=weaponStart+variantCount;
// Preserve existing ids 50..97, including Tempest Fang at 97.
inline constexpr int rewardState(int index){return index<48?rewardBase+index:46+index-48;}
inline constexpr int rewardIndex(int state){
    if(state<46 || state>97)return -1;
    return state<50?state+2:state-rewardBase;
}
inline std::string rewardName(int index){
    if(index<pointCount)return "Talent Point";
    if(index<weaponStart)return "Talent Build Slot";
    int item=index-weaponStart;
    return weapons[rewardWeapon(item)][rewardVariant(item)].name;
}
inline std::string shopRewardDescription(int index){
    if(index<pointCount)return "Gain one talent point to spend on Offense, Utility or Movement.";
    if(index<weaponStart)return "Unlock one more talent build. All builds share the same point budget.";
    const int item=index-weaponStart,w=rewardWeapon(item);
    const auto& variant=weapons[w][rewardVariant(item)];
    std::string effect=variant.detail;
    if(variant.element==Affinity::Ember){
        if(w==int(Weapon::Sentry))effect="Hit a foe twice within 2s.";
        else if(w==int(Weapon::Spike) || w==int(Weapon::Hammer))effect="Affects enemies near the impact.";
        else if(w==int(Weapon::Arc))effect="Affects the first enemy hit.";
        else effect.clear();
        if(!effect.empty())effect+=" ";
        effect+="Foes deal and take 25% more damage.";
    }else if(variant.element==Affinity::Radiant){
        effect=w==int(Weapon::Hammer)?"Seal a foe. After 3s the next hit deals 2.5x damage and bursts.":
            "Seal a foe. After 3s the next hit deals 4x damage.";
        effect+=" Early hits restart the timer.";
    }
    return std::format("{} for {}. {} Requires the base ability to equip.",variant.name,weapons[w][0].name,effect);
}
inline bool rewardEnabled(const Campaign& c,int index){
    return index<weaponStart?c.talents:c.elements;
}
inline nlohmann::json savedSeed(const SeedValue& c){
    return c.textSeed.empty()?nlohmann::json(c.seed):nlohmann::json(c.textSeed);
}
inline void loadSeed(SeedValue& c,const nlohmann::json& value){
    if(value.is_string()){
        auto text=value.get<std::string>();
        if(!SeedEditor::valid(text))throw std::runtime_error("Invalid text seed");
        c.textSeed=text;c.seed=0;
    }else{
        if(!value.is_number_integer() || value.get<uint64_t>()>=1000000000)throw std::runtime_error("Invalid numeric seed");
        c.seed=value.get<unsigned>();c.textSeed.clear();
    }
}
// Validate the selected save before replacing the current session's preferences.
inline int worldRewardVersion(const nlohmann::json& metadata,int slot){
    if(slot<0 || slot>=10 || !metadata.contains("slot") || !metadata["slot"].is_number_integer() ||
       metadata["slot"]!=slot)return 0;
    if(!metadata.contains("rewardVersion"))return 1;
    auto& version=metadata["rewardVersion"];
    if(!version.is_number_integer() || version<1 || version>4)return 0;
    return version.get<int>();
}
inline nlohmann::json clientPreferences(const Campaign& c){
    nlohmann::json settings;
    auto append=[&](const auto& options,const auto& values){
        for(size_t i=0;i<values.size();i++){
            const auto& opt=options[i];
            if(opt.max==1)settings["Flags"][opt.key]=bool(values[i])!=opt.inverted;
            else settings["Values"][opt.key]=values[i]/100.;
        }
    };
    append(mapOptions,c.mapValues);
    append(playOptions,c.playValues);
    if(c.disableFilter)settings["Flags"]["SelectInLogicFilterByDefault"]=false;
    return settings;
}
inline std::vector<std::string> arguments(const Campaign& c){
    std::vector<std::string> args={"seed","--json","--tostdout","--seed="+c.seedValue(),
        "--difficulty",logicNames[c.logic],"--hard",c.difficulty==2?"true":"false",
        "--randomize-doors",c.doors?"true":"false","--spawn",c.spawnName()};
    auto pair=[&](std::string key,std::string val){args.push_back(key);args.push_back(val);};
    if(c.disableFilter)args.push_back("--disable-logic-filter");
    if(c.relicChance)pair("--goals",std::format("relics:{}%",c.relicChance));
    for(int i=0;i<int(c.values.size());i++){
        auto p=parameters[i];
        if(!c.header[p.header] || c.values[i]==p.initial)continue;
        std::string value=p.kind==Kind::Switch?(c.values[i]?"true":"false"):p.kind==Kind::Chance?
            std::format("{:.2f}",c.values[i]/100.):std::to_string(c.values[i]);
        pair("--config",std::format("{}.{}={}",headers[p.header],p.key,value));
    }
    if(c.wisps)pair("--goals","wisps");
    if(c.trees)pair("--goals","trees");
    if(c.quests)pair("--goals","quests");
    if(c.relics)pair("--goals",std::format("relics:{}",c.relics));
    for(size_t i=0;i<c.trick.size();i++)if(c.trick[i])pair("--tricks",tricks[i]);
    for(size_t i=0;i<c.header.size();i++)if(c.header[i])pair("--headers",headers[i]);
    // Remove shard capabilities before reachability is calculated. Let the
    // generator place each named reward, including shops and map icons.
    std::string rules;
    auto rule=[&](const std::string& line){rules+=line+"\n";};
    if(c.talents){
        for(int id:mapShards)rule(std::format("!!remove 3|{}",id));
        for(int id:{1,2,3,5,19,22,26,40,30})rule(std::format("!!remove 3|{}",id));
        rule("!!remove 5x 1|4");
    }
    for(int i=0;i<rewardCount;i++)if(rewardEnabled(c,i)){
        auto item=std::format("8|9|{}|int|1",rewardState(i));
        rule("!!add "+item);
        rule("!!name "+item+" "+rewardName(i));
        rule("!!mapicon "+item+" BonusItem");
    }
    if(!rules.empty())pair("--inline",rules);
    return args;
}
struct SeedResult{
    std::string text;
    nlohmann::json rewards=nlohmann::json::array();
};
inline SeedResult adaptSeed(const Campaign& c,const std::string& raw){
    if(!raw.starts_with("Flags:") || raw.find("// Config: ")==std::string::npos)
        throw std::runtime_error("Unrecognized seed format");
    SeedResult result;
    result.text=raw;
    std::istringstream input(raw);
    std::set<int> seen;
    std::set<std::string> locations;
    std::string descriptions;
    for(std::string line;std::getline(input,line);){
        if(line.ends_with('\r'))line.pop_back();
        if(line.empty() || !std::isdigit((unsigned char)line[0]))continue;
        auto split=line.find('|');
        auto end=line.find('|',split+1);
        if(split==std::string::npos || end==std::string::npos)continue;
        auto trigger=line.substr(0,end),action=line.substr(end+1);
        if(c.talents && (action.starts_with("3|") || action=="1|4"))
            throw std::runtime_error("Shard reward remains in talent world");
        if(!action.starts_with("8|9|"))continue;
        int id=std::stoi(action.substr(4)),i=rewardIndex(id);
        if(i<0 || i>=rewardCount || !rewardEnabled(c,i))continue;
        if(action!=std::format("8|9|{}|int|1",id) || !seen.insert(id).second || !locations.insert(trigger).second)
            throw std::runtime_error("Conflicting expansion reward");
        result.rewards.push_back({{"trigger",trigger},{"state",id},{"name",rewardName(i)}});
        // Shop command 2 sets only the normal description. The randomizer
        // retains control of visibility, locked text, titles, costs and grants.
        if(trigger.starts_with("1|") || trigger.starts_with("2|") || trigger.starts_with("15|")){
            const auto prefix="3|1|17|2|"+trigger+"|";
            if(raw.find("\n"+prefix)==std::string::npos)
                descriptions+=prefix+shopRewardDescription(i)+"\n";
        }
    }
    if(seen.size()!=size_t((c.talents?weaponStart:0)+(c.elements?variantCount:0)))
        throw std::runtime_error("Incomplete expansion reward pool");
    if(!descriptions.empty()){
        auto footer=raw.rfind("\n// This World:");
        if(footer==std::string::npos)footer=raw.rfind("\n// Config: ");
        if(footer==std::string::npos)throw std::runtime_error("Missing seed footer");
        result.text.insert(footer+1,descriptions);
    }
    return result;
}
}
