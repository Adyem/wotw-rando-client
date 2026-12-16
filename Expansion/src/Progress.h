#pragma once
#include "Forge.h"
#include "Seed.h"
#include "Talents.h"

namespace genesis {
inline nlohmann::json encodeProgress(const Talents& talents,const Forge& forge,const SeedValue& savedCampaign){
    return {{"schema",6},{"profile",talents.profile},{"builds",talents.builds},{"seed",genesis::savedSeed(savedCampaign)},{"elements",forge.enabled},{"randomized",forge.randomized},
        {"variants",forge.owned},{"equipped",forge.equipped},{"shrines",talents.shrines},{"discoveries",talents.discoveries},{"enabled",talents.enabled},{"trees",talents.selected},
        {"pickups",talents.pickups},{"upgrades",talents.upgrades}};
}

// Old files keep stable branch IDs. Saved builds omit Seeker, which is shared
// by every build. Never use the presentation order when reading these arrays.
inline bool decodeProgress(const nlohmann::json& data,Talents& talents,Forge& forge,SeedValue& savedCampaign){
    try{
        int version=data.at("schema");
        if(version<1 || version>6)return false;
        if(!data.at("trees").is_array() || data.at("trees").size()!=(version==1?6:version<6?8:15))return false;
        genesis::Talents pending;
        data.at("enabled").get_to(pending.enabled);
        for(size_t i=0;i<data.at("trees").size();i++)pending.selected[i]=data.at("trees").at(i).get<unsigned>();
        if(version>=2){
            data.at("shrines").get_to(pending.shrines);
            data.at("discoveries").get_to(pending.discoveries);
        }
        data.at("pickups").get_to(pending.pickups);
        if(version>=5){
            data.at("upgrades").get_to(pending.upgrades);
            data.at("profile").get_to(pending.profile);
            const auto& builds=data.at("builds");
            if(!builds.is_array() || builds.size()!=pending.builds.size())return false;
            for(size_t n=0;n<builds.size();n++){
                const auto& row=builds.at(n);
                if(!row.is_array() || row.size()!=(version==5?7:genesis::Talents::trees))return false;
                for(size_t i=0;i<row.size();i++)pending.builds[n][i]=row.at(i).get<unsigned>();
            }
        }else{
            int count=data.at("shop").get<int>();
            if(count<0 || count>8)return false;
            pending.upgrades=(1u<<count)-1;
            // Reallocate old builds that used retired merchant or shrine points.
            if(pending.unspent()<0)for(int i=0;i<7;i++)pending.selected[i]=0;
        }
        if(!pending.valid())return false;
        Forge stored;
        if(version>=3){
            data.at("elements").get_to(stored.enabled);
            data.at("randomized").get_to(stored.randomized);
            data.at("variants").get_to(stored.owned);
            if(data.at("equipped").size()!=5)return false;
            data.at("equipped").get_to(stored.equipped);
            if(!stored.valid())return false;
        }
        SeedValue seed;
        if(version>=4){
            loadSeed(seed,data.at("seed"));
        }
        talents=std::move(pending);
        forge=stored;
        savedCampaign=std::move(seed);
        return true;
    }catch(const nlohmann::json::exception&){return false;}
    catch(const std::runtime_error&){return false;}
}
}
