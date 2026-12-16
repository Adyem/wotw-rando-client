#pragma once
#include "Seed.h"
#include <filesystem>
#include <fstream>
#include <cmath>

namespace genesis {
struct WorldPreferences {
    nlohmann::json settings;
    int backedUp=0,defaulted=0;
    const char* recovery()const{
        if(defaulted)return backedUp?"Backup and defaults":"Using defaults";
        return backedUp?"Campaign backup":"";
    }
};

// Only the per-world preferences belong in a shared session. A broken or
// partial settings file must never borrow values from the previous slot.
inline WorldPreferences readWorldPreferences(const std::filesystem::path& folder,const nlohmann::json& metadata){
    using Json=nlohmann::json;
    std::ifstream input(folder/"settings.json");
    const auto primary=input?Json::parse(input,nullptr,false):Json{};
    const Json empty;
    const auto& backup=metadata.contains("clientPreferences")?metadata.at("clientPreferences"):empty;
    WorldPreferences result{clientPreferences(Campaign{})};
    auto read=[&](const Preference& option){
        const bool flag=option.max==1;
        const auto section=flag?"Flags":"Values";
        auto copy=[&](const Json& data){
            if(!data.contains(section) || !data.at(section).contains(option.key))return false;
            const auto& value=data.at(section).at(option.key);
            if(flag){
                if(!value.is_boolean())return false;
            }else{
                if(!value.is_number())return false;
                const auto n=value.get<double>();
                if(!std::isfinite(n) || n<option.min/100. || n>option.max/100.)return false;
            }
            result.settings[section][option.key]=value;
            return true;
        };
        if(copy(primary))return;
        if(copy(backup))++result.backedUp;
        else ++result.defaulted;
    };
    for(const auto& option:mapOptions)read(option);
    for(const auto& option:playOptions)read(option);
    return result;
}
}
