#pragma once
#include "Forge.h"
#include "Seed.h"
#include "Talents.h"
#include <filesystem>
#include <fstream>

namespace genesis {
// The game reads native reward flags. Headless checks supply the same flags
// from generated item placements. Repeated reads must never duplicate a grant.
template<class HasFlag>
bool collectWorldRewards(Talents& talents,Forge& forge,bool fang,bool burst,HasFlag hasFlag,bool extended=true,bool torchRewards=true,bool shieldRewards=true){
    bool changed=false;
    if(talents.enabled){
        for(int i=0;i<pointCount;i++)
            if(!talents.pickups.contains(mapShards[i]) && hasFlag(i))
                changed|=talents.pickups.insert(mapShards[i]).second;
        for(int i=0;i<buildCount;i++)
            if(hasFlag(pointCount+i))changed|=talents.shrines.insert("seed-"+std::to_string(i)).second;
    }
    if(forge.enabled && shieldRewards && !forge.shield && hasFlag(shieldReward))forge.shield=changed=true;
    if(forge.enabled && torchRewards && !forge.torch && hasFlag(torchReward))forge.torch=changed=true;
    if(forge.enabled)for(int i=0;i<variantCount;i++){
        if(i>=37 && !shieldRewards)continue;
        if(i>=33 && !torchRewards)continue;
        if((i==20 && !fang) || (i>20 && !burst) || (i>=25 && !extended))continue;
        const int weapon=rewardWeapon(i),variant=rewardVariant(i);
        if(!forge.unlocked(weapon,variant) && hasFlag(weaponStart+i)){
            forge.grant(weapon,variant);
            changed=true;
        }
    }
    return changed;
}

inline nlohmann::json encodeProgress(const Talents& talents,const Forge& forge,const SeedValue& savedCampaign){
    return {{"schema",11},{"glades",{{"memories",forge.glades.memories},{"accepted",forge.glades.accepted},
        {"cleared",forge.glades.cleared},{"crafted",forge.glades.crafted}}},{"shield",forge.shield},{"shieldButton",forge.shieldButton},{"wheel",forge.wheel.slots},{"torch",forge.torch},{"torchButton",forge.torchButton},{"combatLock",talents.combatLock},{"profile",talents.profile},{"builds",talents.builds},{"seed",genesis::savedSeed(savedCampaign)},{"elements",forge.enabled},{"randomized",forge.randomized},
        {"regenerate",int(forge.recovery)},
        {"variants",forge.owned},{"equipped",forge.equipped},{"shrines",talents.shrines},{"discoveries",talents.discoveries},{"enabled",talents.enabled},{"trees",talents.selected},
        {"pickups",talents.pickups},{"upgrades",talents.upgrades},{"skulls",talents.skulls.mask},
        {"titanBonus",talents.skulls.titanBonus},{"wrathBonus",talents.skulls.wrathBonus},
        {"colossusBonus",talents.skulls.colossusBonus},{"furyBonus",talents.skulls.furyBonus},
        {"lastWell",talents.skulls.wellSaved?nlohmann::json::array({talents.skulls.x,talents.skulls.y,talents.skulls.z}):nlohmann::json(nullptr)}};
}

// Write and verify a sibling file before replacing this slot's progress.
// Only irreversible collection events schedule retries. Purchases and
// allocations can still roll back immediately on a failed write.
struct ProgressWriter {
    bool pending=false;
    bool save(const std::filesystem::path& path,const Talents& talents,const Forge& forge,
              const SeedValue& seed,bool collected=false){
        pending|=collected;
        if(path.empty() || !talents.valid() || !forge.valid())return false;
        try{
            auto data=encodeProgress(talents,forge,seed);
            auto temp=path;temp+=".tmp";
            {std::ofstream stream(temp);stream<<data.dump(2);stream.close();if(!stream)return false;}
            if(nlohmann::json::parse(std::ifstream(temp))!=data)return false;
            if(std::filesystem::exists(path)){
                auto backup=path;backup+=".bak";
                std::filesystem::copy_file(path,backup,std::filesystem::copy_options::overwrite_existing);
            }
            std::filesystem::rename(temp,path);
            pending=false;
            return true;
        }catch(const std::exception&){return false;}
    }
};

// Old files keep stable branch IDs. Saved builds omit Seeker, which is shared
// by every build. Never use the presentation order when reading these arrays.
inline bool decodeProgress(const nlohmann::json& data,Talents& talents,Forge& forge,SeedValue& savedCampaign){
    try{
        int version=data.at("schema");
        if(version<1 || version>11)return false;
        if(!data.at("trees").is_array() || data.at("trees").size()!=(version==1?6:version<6?8:version<8?15:17))return false;
        genesis::Talents pending;
        pending.combatLock=data.value("combatLock",true);
        if(!pending.skulls.read(data))return false;
        if(data.contains("lastWell") && !data["lastWell"].is_null()){
            const auto& well=data.at("lastWell");
            if(!well.is_array() || well.size()!=3)return false;
            for(const auto& v:well)if(!v.is_number() || !(std::abs(v.get<double>())<100000))return false;
            pending.skulls.wellSaved=true;
            well[0].get_to(pending.skulls.x);well[1].get_to(pending.skulls.y);well[2].get_to(pending.skulls.z);
        }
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
                if(!row.is_array() || row.size()!=(version==5?7:version<8?14:genesis::Talents::trees))return false;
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
        if(version>=11){
            const auto& g=data.at("glades");
            const auto& mask=g.at("memories");
            if(!mask.is_number_integer() || mask<0 || mask>=64)return false;
            mask.get_to(stored.glades.memories);
            g.at("accepted").get_to(stored.glades.accepted);
            g.at("cleared").get_to(stored.glades.cleared);
            g.at("crafted").get_to(stored.glades.crafted);
        }
        if(version>=3){
            data.at("elements").get_to(stored.enabled);
            data.at("randomized").get_to(stored.randomized);
            data.at("variants").get_to(stored.owned);
            if(data.contains("regenerate")){
                const auto& mode=data.at("regenerate");
                if(!mode.is_number_integer() || mode<0 || mode>=int(Regen::Count))return false;
                stored.recovery=Regen::Element(mode.get<int>());
            }
            const auto& equipped=data.at("equipped");
            if(!equipped.is_array() || equipped.size()!=(version<7?5:version<8?6:version<9?8:version<10?9:Forge::weaponCount))return false;
            if(version>=9){
                if(version>=10){
                    data.at("shield").get_to(stored.shield);
                    const auto& binding=data.at("shieldButton");
                    if(!binding.is_number_integer() || binding< -1 || binding>2)return false;
                    stored.shieldButton=binding.get<int>();
                }else if(stored.owned>>37)return false;
                data.at("torch").get_to(stored.torch);
                if(data.contains("torchButton")){
                    const auto& binding=data.at("torchButton");
                    if(!binding.is_number_integer() || binding< -1 || binding>2)return false;
                    stored.torchButton=binding.get<int>();
                }
                auto& slots=data.at("wheel");
                if(!slots.is_array() || slots.size()!=Wheel::count)return false;
                for(int i=0;i<Wheel::count;++i){
                    if(!slots[i].is_number_integer() || slots[i]<0 || slots[i]>(version>=10?Wheel::shield:Wheel::torch))return false;
                    stored.wheel.slots[i]=slots[i].get<int>();
                }
            }
            else if(stored.owned>>33)return false;
            if(version<8 && (stored.owned>>(version<7?21:25)))return false;
            for(size_t i=0;i<equipped.size();i++)equipped.at(i).get_to(stored.equipped[i]);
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

// The generator chose the reward pool before play began. A debugger setting
// in an older progress file cannot change what the seed actually contains.
inline bool restoreRandomizedProgress(const nlohmann::json& meta,int slot,const nlohmann::json& progress,
                                      Talents& talents,Forge& forge,SeedValue& seed){
    if(!worldRewardVersion(meta,slot) || !meta.contains("seed") ||
       !meta.contains("talents") || !meta["talents"].is_boolean() ||
       !meta.contains("elements") || !meta["elements"].is_boolean())return false;
    SeedValue world;
    try{loadSeed(world,meta.at("seed"));}
    catch(const std::exception&){return false;}
    Talents pending;
    Forge gear;
    SeedValue saved;
    if(!progress.is_null()){
        if(!decodeProgress(progress,pending,gear,saved))return false;
        if(progress.at("schema")>=4 && saved.seedValue()!=world.seedValue())return false;
    }
    if(!progress.contains("skulls") && !pending.skulls.read(meta))return false;
    if(meta.contains("combatLock") && !meta["combatLock"].is_boolean())return false;
    pending.combatLock=meta.value("combatLock",true);
    pending.enabled=meta.at("talents").get<bool>();
    gear.enabled=meta.at("elements").get<bool>();
    gear.randomized=true;
    talents=std::move(pending);
    forge=gear;
    seed=std::move(world);
    return true;
}
}
