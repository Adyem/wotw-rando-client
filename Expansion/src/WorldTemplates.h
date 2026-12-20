#pragma once
#include "Campaign.h"
#include <filesystem>
#include <fstream>
#include <optional>
#include <map>

namespace genesis {
namespace templates {
using Json=nlohmann::json;
inline constexpr const char* names[]={"First Journey","New Horizons","Advanced Routes","Fragment Hunt"};
inline constexpr int fragments=15;
static_assert(std::string_view(headers[fragments])=="launch_fragments");

inline Campaign starter(int index){
    Campaign c;
    c.shuffle=c.wisps=true;
    if(index<0 || index>=int(std::size(names)) || !c.applyPreset(index==2?2:3) ||
       (index==1 && !c.applyPreset(5)))throw std::runtime_error("Missing or incompatible randomizer presets.");
    c.header[fragments]=index==3;
    return c;
}

// Use the same keys for storage, validation and the change preview. Transient
// cursor positions, seed text and the selected save slot are deliberately absent.
template<class Visit>
void settings(Campaign& c,Visit visit){
    visit("difficulty","Game difficulty",c.difficulty,0,2);
    visit("logic","Logic",c.logic,0,3);
    visit("skulls","Skulls",c.skulls.mask,0,(1<<Skulls::Count)-1);
    visit("titanBonus","Titan health",c.skulls.titanBonus,Skulls::minimum,Skulls::maximum);
    visit("wrathBonus","Wrath damage",c.skulls.wrathBonus,Skulls::minimum,Skulls::maximum);
    visit("colossusBonus","Colossus health",c.skulls.colossusBonus,Skulls::minimum,Skulls::maximum);
    visit("furyBonus","Fury damage",c.skulls.furyBonus,Skulls::minimum,Skulls::maximum);
    visit("relics","Relic count",c.relics,0,11);
    visit("relicChance","Relic chance",c.relicChance,0,100);
    visit("shuffle","Randomizer",c.shuffle,0,1);
    visit("talents","Talent trees",c.talents,0,1);
    visit("elements","Elemental weapons",c.elements,0,1);
    visit("combatLock","Combat lock",c.combatLock,0,1);
    visit("doors","Randomize doors",c.doors,0,1);
    visit("wisps","All wisps",c.wisps,0,1);
    visit("trees","All trees",c.trees,0,1);
    visit("quests","All quests",c.quests,0,1);
    visit("disableFilter","Disable logic filter",c.disableFilter,0,1);
    for(size_t i=0;i<c.trick.size();++i)visit(std::string("trick.")+tricks[i],tricks[i],c.trick[i],0,1);
    for(size_t i=0;i<c.header.size();++i)visit(std::string("feature.")+headers[i],headerInfo[i].label,c.header[i],0,1);
    for(size_t i=0;i<c.values.size();++i){
        auto& p=parameters[i];
        visit(std::string("option.")+headers[p.header]+"."+p.key,p.label,c.values[i],p.header==fragments?1:0,
              p.kind==Kind::Switch?1:p.kind==Kind::Chance?100:std::string_view(p.key)=="relic_count"?11:999);
    }
    auto prefs=[&](auto& list,auto& values){
        for(size_t i=0;i<values.size();++i)visit(std::string("client.")+list[i].key,list[i].name,values[i],list[i].min,list[i].max);
    };
    prefs(mapOptions,c.mapValues);
    prefs(playOptions,c.playValues);
}
inline Json encode(Campaign c){
    Json data={{"spawn",c.spawnName()}};
    settings(c,[&](std::string key,const char*,auto value,int,int){data[key]=int(value);});
    return data;
}
inline Campaign decode(const Json& data){
    Campaign c;
    auto spawn=data.at("spawn").get<std::string>();
    bool found=false;
    for(auto& region:spawnRegions())if(std::find(region.locations.begin(),region.locations.end(),spawn)!=region.locations.end())found=true;
    if(!found)throw std::runtime_error("Starting location unavailable.");
    c.selectSpawn(spawn);
    size_t fields=1;
    settings(c,[&](std::string key,const char*,auto& out,int lo,int hi){
        if(!data.contains(key) && key.ends_with("Bonus"))return;
        if(!data.contains(key))throw std::runtime_error("Missing setting: "+key);
        auto& value=data.at(key);
        if(!value.is_number_integer() || value<lo || value>hi)throw std::runtime_error("Invalid setting: "+key);
        out=value.get<int>();++fields;
    });
    if(data.size()!=fields)throw std::runtime_error("Unrecognized settings. Update Genesis first.");
    if(!Skulls::validBonus(c.skulls.titanBonus) || !Skulls::validBonus(c.skulls.wrathBonus) ||
       !Skulls::validBonus(c.skulls.colossusBonus) || !Skulls::validBonus(c.skulls.furyBonus))
        throw std::runtime_error("Invalid skull percentage.");
    if(*c.setupWarning())throw std::runtime_error(c.setupWarning());
    return c;
}
inline void apply(Campaign& current,const Campaign& next){
    auto seed=static_cast<const SeedValue&>(current);
    int row=current.row;
    current=next;
    static_cast<SeedValue&>(current)=seed;
    current.row=row;
}
struct Library {
    std::filesystem::path path;
    std::map<std::string,Json> entries;
    bool writable=false;
    static bool validName(const std::string& key){
        return SeedEditor::valid(key) && key!="Save current settings" && key!="Undo last template" &&
            std::find(std::begin(names),std::end(names),key)==std::end(names);
    }
    void load(const std::filesystem::path& folder){
        path=folder/"GenesisTemplates.json";
        writable=false;entries.clear();
        if(std::filesystem::exists(path)){
            if(std::filesystem::file_size(path)>4*1024*1024)throw std::runtime_error("Template file too large.");
            auto j=Json::parse(std::ifstream(path));
            if(j.at("schema")!=1)throw std::runtime_error("Incompatible template version. Original file preserved.");
            auto loaded=j.at("templates").get<decltype(entries)>();
            std::string problem;
            for(auto& [key,value]:loaded){
                try{
                    if(!validName(key))throw std::runtime_error("Reserved or invalid name.");
                    decode(value);
                    entries.emplace(key,value);
                }catch(const Json::exception&){
                    if(problem.empty())problem="Invalid template data.";
                }catch(const std::runtime_error& e){
                    if(problem.empty())problem=e.what();
                }
            }
            if(!problem.empty())throw std::runtime_error("Templates read-only. "+problem);
        }
        writable=true;
    }
    void change(const std::string& oldName,const std::string& newName,const Json& value={}){
        if(!writable)throw std::runtime_error("Templates are read-only. Check the template file.");
        auto updated=entries;
        if(!oldName.empty() && !updated.erase(oldName))throw std::runtime_error("Template not found.");
        if(!newName.empty()){
            if(!validName(newName))throw std::runtime_error("Reserved or invalid name. Choose another.");
            if(updated.contains(newName))
                throw std::runtime_error("Name already used. Choose another name.");
            decode(value);
            updated.emplace(newName,value);
        }
        std::string text=Json{{"schema",1},{"templates",updated}}.dump(2);
        if(text.size()>4*1024*1024)throw std::runtime_error("Template library full.");
        auto temp=path;temp+=".tmp";
        std::ofstream out(temp,std::ios::binary|std::ios::trunc);
        out<<text;out.close();
        if(!out)throw std::runtime_error("Could not save templates.");
        std::filesystem::rename(temp,path);
        entries.swap(updated);
    }
};
}
}
