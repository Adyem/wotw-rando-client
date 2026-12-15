#pragma once
#include "Campaign.h"
#include "Arsenal.h"
#include <nlohmann/json.hpp>
#include <format>
#include <sstream>
#include <set>
#include <vector>
#include <map>
#include <stdexcept>
namespace genesis {
// Shard ids from loc_data.csv (Resource and Quest rows excluded), in map order.
inline constexpr std::array<int,22> mapShards={18,27,13,44,8,39,14,9,47,4,33,23,35,32,25,34,46,36,43,41,28,38};
inline std::vector<std::string> arguments(const Campaign& c){
    std::vector<std::string> args={"seed","--json","--tostdout","--seed",std::to_string(c.seed),
        "--difficulty",logicNames[c.logic],"--hard",c.difficulty==2?"true":"false",
        "--randomize-doors",c.doors?"true":"false","--spawn",spawns[c.spawn]};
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
    for(size_t i=0;i<c.preset.size();i++)if(c.preset[i])pair("--world-presets",presets[i]);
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
    std::istringstream input(raw);
    std::vector<std::string> lines;
    std::set<std::string> eligible;
    std::set<int> seen;
    int slots=0;
    for(std::string line;std::getline(input,line);){
        if(line.ends_with('\r'))line.pop_back();
        lines.push_back(line);
        if(line.empty() || !std::isdigit((unsigned char)line[0]))continue;
        auto split=line.find('|');
        auto end=line.find('|',split+1);
        if(split==std::string::npos || end==std::string::npos)continue;
        auto trigger=line.substr(0,end),action=line.substr(end+1);
        // Randomized ore is placed in logic. Unreachable filler light must never carry a weapon.
        if(split>=3 && action=="1|2")eligible.insert(trigger);
        if(action.starts_with("8|9|")){
            int id=std::stoi(action.substr(4));
            if((c.talents && id>=100 && id<127)||(c.elements && id>=127 && id<147))
                throw std::runtime_error("Header conflicts with expansion rewards");
        }
    }
    std::map<std::string,int> extra;
    if(c.elements){
        if(eligible.size()<20)throw std::runtime_error("Not enough distinct pickup locations");
        std::vector<std::string> pool(eligible.begin(),eligible.end());
        uint32_t state=c.seed;
        for(int i=0;i<20;i++){
            state=state*1664525u+1013904223u;
            auto at=(uint64_t(state)*pool.size())>>32;
            extra.emplace(pool[at],i);
            std::swap(pool[at],pool.back());pool.pop_back();
        }
    }
    auto award=[&](const std::string& key,int id,const std::string& name){
        if(!seen.insert(id).second)throw std::runtime_error("Duplicate expansion reward");
        result.rewards.push_back({{"trigger",key},{"state",id},{"name",name}});
        result.text+=std::format("{}|8|9|{}|bool|1\n{}|6|{}\n",key,id,key,name);
    };
    for(auto& line:lines){
        auto end=line.find('|',line.find('|')+1);
        if(end==std::string::npos || line.empty() || !std::isdigit((unsigned char)line[0])){
            result.text+=line+"\n";continue;
        }
        auto trigger=line.substr(0,end),action=line.substr(end+1);
        bool replaced=false;
        if(c.talents && action.starts_with("3|")){
            for(int i=0;i<22;i++)if(action==std::format("3|{}",mapShards[i])){
                award(trigger,100+i,"Talent Point");replaced=true;break;
            }
        }
        if(c.talents && action=="1|4"){
            if(slots==5)throw std::runtime_error("Too many shard slots");
            award(trigger,122+slots++,"Talent Build Slot");replaced=true;
        }
        if(!replaced)result.text+=line+"\n";
        if(auto it=extra.find(trigger);it!=extra.end()){
            int i=it->second;
            award(trigger,127+i,weapons[i/4][1+i%4].name);extra.erase(it);
        }
    }
    if(c.talents && (slots!=5 || seen.size()!=size_t(c.elements?47:27)))
        throw std::runtime_error("Seed does not contain 22 points and 5 build slots");
    if(!extra.empty())throw std::runtime_error("Incomplete weapon placement");
    return result;
}
}
