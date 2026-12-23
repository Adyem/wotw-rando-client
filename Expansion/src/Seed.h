#pragma once
#include "Campaign.h"
#include "Regen.h"
#include "TalentPoints.h"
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
inline constexpr std::array<int,mapPointCount> mapShards={18,27,13,44,8,39,14,9,47,4,33,23,35,32,25,34,46,36,43,41,28,38};
// Custom integer states 30..99 are unused by the installed header set.
// Version 1 worlds used booleans 100..146, which overlap several headers.
inline constexpr int rewardBase=50;
// Keep existing seed IDs, including the five former slot rewards at indices 22–26.
inline constexpr int weaponStart=combatPointCount;
inline constexpr int torchReward=weaponStart+variantCount;
inline constexpr int shieldReward=torchReward+1;
inline constexpr int recoveryStart=shieldReward+1;
inline constexpr int rewardCount=recoveryStart+int(Regen::Base);
// Keep all integer reward IDs stable. These five unused custom booleans
// are read only in version 8+ worlds, never in legacy boolean seeds.
inline constexpr int recoveryState=135;
// Preserve existing ids 50..97, including the fifth Edge slot at 97.
inline constexpr int rewardState(int index){return index>=recoveryStart?recoveryState+index-recoveryStart:index==torchReward?37:index==shieldReward?99:index==67?98:index>=64?30+index-64:index<48?rewardBase+index:index<52?46+index-48:index<60?38+index-52:33+index-60;}
inline constexpr int rewardIndex(int state){
    if(state>=recoveryState && state<recoveryState+int(Regen::Base))return recoveryStart+state-recoveryState;
    if(state<30 || state>99)return -1;
    if(state==37)return torchReward;
    if(state==99)return shieldReward;
    if(state==98)return 67;
    if(state<33)return 64+state-30;
    return state<38?state+27:state<46?state+14:state<50?state+2:state-rewardBase;
}
inline std::string rewardAction(int index){
    return std::format("8|9|{}|{}",rewardState(index),index>=recoveryStart?"bool|true":"int|1");
}
inline std::string rewardName(int index){
    if(index>=recoveryStart)return std::string(Regen::nameOf(Regen::Element(index-recoveryStart)))+" Regenerate";
    if(index==shieldReward)return "Shield";
    if(index==torchReward)return "Torch";
    if(index<weaponStart)return "Talent Point";
    int item=index-weaponStart;
    return weapons[rewardWeapon(item)][rewardVariant(item)].name;
}
inline std::string shopRewardDescription(int index){
    if(index>=recoveryStart)return rewardName(index)+". "+Regen::description(Regen::Element(index-recoveryStart))+" Requires Regenerate.";
    if(index==shieldReward)return "Unlock the Shield for the ability wheel.";
    if(index==torchReward)return "Unlock the Torch for the ability wheel.";
    if(index<weaponStart)return "Gain one talent point to spend on Offense, Utility or Movement.";
    const int item=index-weaponStart,w=rewardWeapon(item);
    const auto& variant=weapons[w][rewardVariant(item)];
    std::string effect=variant.detail;
    if(w==int(Weapon::Shield))return std::format("{}. {} Requires Shield.",variant.name,effect);
    if(variant.element==Affinity::Ember){
        if(w==int(Weapon::Sentry))effect="Hit a foe twice within 2s.";
        else if(w==int(Weapon::Spike) || w==int(Weapon::Hammer))effect="Affects enemies near the impact.";
        else if(w==int(Weapon::Arc))effect="Affects the first enemy hit.";
        else effect.clear();
        if(!effect.empty())effect+=" ";
        effect+="Foes deal and take 25% more damage.";
    }else if(variant.element==Affinity::Radiant){
        effect="Seal for 3s. Hammer breaks for 2.5x damage and a burst. Other weapons deal 4x.";
        effect+=" Early hits restart the timer.";
    }
    return std::format("{} for {}. {} Requires the base ability to equip.",variant.name,weapons[w][0].name,effect);
}
inline std::string currentShopTitle(const std::string& text){
    if(text=="Talent Build Slot")return rewardName(0);
    if(text=="Tempest Fang")return rewardName(weaponStart+20);
    if(text=="Tempest Arc")return rewardName(weaponStart+16);
    if(text=="Tempest Sentry")return rewardName(weaponStart+8);
    if(text=="Gale Star")return rewardName(weaponStart+25);
    return text;
}
inline std::string currentShopDescription(const std::string& text){
    if(text=="Unlock one more talent build. All builds share the same point budget.")return shopRewardDescription(0);
    if(text.starts_with("Tempest Fang for Spirit Edge. ") && text.ends_with(" Requires the base ability to equip."))return shopRewardDescription(weaponStart+20);
    if(text=="Tempest Arc for Spirit Arc. Hits send a gust past the target. Requires the base ability to equip.")return shopRewardDescription(weaponStart+16);
    if(text=="Tempest Sentry for Sentry. Wind shots reach 20% farther. Requires the base ability to equip.")return shopRewardDescription(weaponStart+8);
    if(text=="Gale Star for Spirit Star. Hits send a cutting gust past the target. Requires the base ability to equip.")return shopRewardDescription(weaponStart+25);
    if(text.find(". Seal a foe. After 3s the next hit deals ")==std::string::npos)return text;
    for(int i=0;i<variantCount;++i){
        int w=rewardWeapon(i);
        const auto& variant=weapons[w][rewardVariant(i)];
        if(variant.element!=Affinity::Radiant)continue;
        auto legacy=std::format("{} for {}. Seal a foe. After 3s the next hit deals {} Early hits restart the timer. Requires the base ability to equip.",
            variant.name,weapons[w][0].name,w==int(Weapon::Hammer)?"2.5x damage and bursts.":"4x damage.");
        if(text==legacy)return shopRewardDescription(weaponStart+i);
    }
    return text;
}
// Existing worlds already contain these descriptions. Match the complete
// text so unrelated offers and seed-defined artwork are left untouched.
inline std::string_view shopRewardIcon(std::string_view description,std::string_view current){
    if(current!="shard:0" || description.empty())return {};
    static const auto descriptions=[]{
        std::array<std::string,rewardCount> result;
        for(int i=0;i<rewardCount;++i)result[i]=shopRewardDescription(i);
        return result;
    }();
    const auto found=std::find(descriptions.begin(),descriptions.end(),description);
    if(found==descriptions.end())return {};
    const auto index=int(found-descriptions.begin());
    if(index<weaponStart)return "file:assets/icons/game/save.png";
    // EquipmentType ids in weapon order. Use the same artwork as the wheel.
    constexpr std::string_view icons[]={"spell:1002","spell:2012","spell:2017","spell:1000","spell:1001","spell:2010","spell:2015","spell:2016","spell:1003","spell:2006"};
    static_assert(std::size(icons)==int(Weapon::Count));
    if(index>=recoveryStart)return "spell:2013";
    return icons[index==shieldReward?int(Weapon::Shield):index==torchReward?int(Weapon::Torch):rewardWeapon(index-weaponStart)];
}
inline bool rewardEnabled(const Campaign& c,int index){
    if(index>=recoveryStart && c.skulls.has(Skulls::Hollow))return false;
    return index<weaponStart?c.talents:c.elements && (!c.legacyRoute || index<52);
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
    if(!version.is_number_integer() || version<1 || version>8)return 0;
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
inline std::string optionValue(const Campaign& c,size_t i){
    auto kind=parameters[i].kind;
    if(kind==Kind::Switch)return c.values[i]?"true":"false";
    if(kind==Kind::Chance)return std::format("{:.2f}",c.values[i]/100.);
    return std::to_string(c.values[i]);
}
// Goal headers are stored separately from the World tab's goal list.
inline nlohmann::json effectiveGoals(const nlohmann::json& world){
    using J=nlohmann::json;
    auto goals=world.value("goals",J::array());
    for(const auto& header:world.value("headers",J::array())){
        if(header=="relics"){
            if(std::any_of(goals.begin(),goals.end(),[](const auto& g){return g.contains("Relics") || g.contains("RelicChance");}))continue;
            int count=0;
            double chance=.6;
            for(const auto& option:world.value("headerConfig",J::array())){
                if(option.at("headerName")!="relics")continue;
                auto value=option.at("configValue").get<std::string>();
                if(option.at("configName")=="relic_count")count=std::stoi(value);
                if(option.at("configName")=="relic_chance")chance=std::stod(value);
            }
            goals.push_back(count>0?J{{"Relics",std::min(count,11)}}:J{{"RelicChance",chance}});
        }else{
            const char* goal=header=="wisps"?"Wisps":header=="trees"?"Trees":header=="quests"?"Quests":nullptr;
            if(goal && std::find(goals.begin(),goals.end(),goal)==goals.end())goals.push_back(goal);
        }
    }
    return goals;
}
inline std::vector<std::string> goalLines(const nlohmann::json& goals){
    std::vector<std::string> lines;
    for(const auto& goal:goals){
        std::string name="Unknown";
        if(goal.is_string())name=goal.get<std::string>();
        else if(goal.contains("Relics") && goal["Relics"].is_number_integer()){
            int count=goal["Relics"].get<int>();
            name=std::format("{} relic{}",count,count==1?"":"s");
        }else if(goal.contains("RelicChance") && goal["RelicChance"].is_number())
            name=std::format("Relics: {:.0f}% per area",100*goal["RelicChance"].get<double>());
        if(lines.empty() || lines.back().size()+2+name.size()>22)lines.push_back(name);
        else lines.back()+=", "+name;
    }
    if(lines.empty())lines.emplace_back("None");
    return lines;
}
// Compare the generator's actual settings with the requested world. The
// generator serializes sets in arbitrary order, including tricks and goals.
inline constexpr int utilityHeader=46;
static_assert(std::string_view(headers[utilityHeader])=="util_twillen");
inline bool talentShop(const Campaign& c){return c.talents && c.header[utilityHeader];}
inline std::string utilityRules(){
    // Reserve the same six offers before the generator solves progression.
    // Fixed placements consume the corresponding items from the pool.
    constexpr int slots[]={22,40,26,1,5},prices[]={100,200,300,300,400};
    std::string rules="Flags: Utility Twillen\n";
    for(int i=0;i<5;++i){
        rules+=std::format("2|{}|8|9|{}|int|1\n2|{}|6|Talent Point\n3|1|8|2|{}|int|{}\n",
            slots[i],rewardState(i),slots[i],100+slots[i],prices[i]);
    }
    return rules+"2|19|2|23\n3|1|8|2|119|int|375\n3|1|17|0|2|19|shard:23\n";
}
inline bool inlineUtility(const nlohmann::json& world){
    if(!world.contains("inlineHeaders"))return false;
    for(const auto& item:world.at("inlineHeaders"))
        if(item.at("content").get_ref<const std::string&>().ends_with(utilityRules()))return true;
    return false;
}
inline void verifyGeneratedWorld(const Campaign& c,const nlohmann::json& config){
    using J=nlohmann::json;
    const auto& worlds=config.at("worldSettings");
    if(!worlds.is_array() || worlds.size()!=1 || config.at("online")!=false ||
       config.at("seed")!=c.seedValue() || config.at("disableLogicFilter")!=c.disableFilter)
        throw std::runtime_error("Generated seed or session options differ from selection");
    const auto& world=worlds.at(0);
    if(world.at("spawn")!=c.spawnName() || world.at("difficulty")!=logicNames[c.logic] ||
       world.at("randomizeDoors")!=c.doors || world.at("hard")!=(c.difficulty==2))
        throw std::runtime_error("Generated spawn, difficulty or doors differ from selection");
    auto check=[&](const char* key,const J& expected){
        const auto& actual=world.at(key);
        if(!actual.is_array() || !std::is_permutation(actual.begin(),actual.end(),expected.begin(),expected.end()))
            throw std::runtime_error(std::format("Generated {} differ from selection",key));
    };
    J goals=J::array(),moves=J::array(),enabled=J::array(),options=J::array();
    if(c.trees)goals.push_back("Trees");
    if(c.wisps)goals.push_back("Wisps");
    if(c.quests)goals.push_back("Quests");
    if(c.relics)goals.push_back(J{{"Relics",c.relics}});
    if(c.relicChance)goals.push_back(J{{"RelicChance",c.relicChance/100.}});
    for(size_t i=0;i<c.trick.size();++i)if(c.trick[i])moves.push_back(tricks[i]);
    if(inlineUtility(world)!=talentShop(c))throw std::runtime_error("Utility Twillen settings differ from selection");
    for(size_t i=0;i<c.header.size();++i)if(c.header[i] && !(i==utilityHeader && c.talents))enabled.push_back(headers[i]);
    for(size_t i=0;i<c.values.size();++i){
        auto p=parameters[i];
        if(c.header[p.header] && c.values[i]!=p.initial)
            options.push_back(J{{"headerName",headers[p.header]},{"configName",p.key},{"configValue",optionValue(c,i)}});
    }
    check("goals",goals);check("tricks",moves);check("headers",enabled);check("headerConfig",options);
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
        pair("--config",std::format("{}.{}={}",headers[p.header],p.key,optionValue(c,i)));
    }
    if(c.wisps)pair("--goals","wisps");
    if(c.trees)pair("--goals","trees");
    if(c.quests)pair("--goals","quests");
    if(c.relics)pair("--goals",std::format("relics:{}",c.relics));
    for(size_t i=0;i<c.trick.size();i++)if(c.trick[i])pair("--tricks",tricks[i]);
    for(size_t i=0;i<c.header.size();i++)if(c.header[i] && !(i==utilityHeader && c.talents))pair("--headers",headers[i]);
    // Remove shard capabilities before reachability is calculated. Let the
    // generator place each named reward, including shops and map icons.
    std::string rules;
    auto rule=[&](const std::string& line){rules+=line+"\n";};
    // Seedgen automatically spends Regenerate on damage checks even without
    // an explicit skill gate. Hollow disables the skill for this entire seed.
    if(c.skulls.has(Skulls::Hollow))rule("!!remove 2|77");
    if(c.talents){
        for(int id:mapShards)rule(std::format("!!remove 3|{}",id));
        for(int id:{1,2,3,5,19,22,26,40,30})rule(std::format("!!remove 3|{}",id));
        rule("!!remove 5x 1|4");
    }
    for(int i=0;i<rewardCount;i++)if(rewardEnabled(c,i)){
        auto item=rewardAction(i);
        rule("!!add "+item);
        rule("!!name "+item+" "+rewardName(i));
        rule("!!mapicon "+item+" BonusItem");
    }
    if(talentShop(c))rules+=utilityRules();
    if(!rules.empty())pair("--inline",rules);
    return args;
}
struct SeedResult{
    std::string text;
    nlohmann::json rewards=nlohmann::json::array();
};
// Seedgen omits Spawn for Marsh and removes the starting well from the pool.
// Use the resolved anchor, never the requested Random/FullyRandom setting.
// Grant through the native teleporter action once on new game (3|0).
inline std::string startingWellGrant(std::string_view raw){
    constexpr std::string_view wells[]={
        "MidnightBurrows.Teleporter","HowlsDen.Teleporter","EastPools.Teleporter",
        "InnerWellspring.Teleporter","LowerReach.Teleporter","EastHollow.Teleporter",
        "UpperDepths.Teleporter","WoodsEntry.Teleporter","WoodsMain.Teleporter",
        "LowerWastes.WestTP","LowerWastes.EastTP","UpperWastes.NorthTP",
        "WillowsEnd.InnerTP","WestPools.Teleporter","WindtornRuins.RuinsTP",
        "","MarshSpawn.Main","GladesTown.Teleporter"
    };
    if(raw.find("\n3|1|4|22|0|")!=raw.npos)return {}; // Already has a custom spawn warp.
    std::string_view anchor="MarshSpawn.Main";
    if(auto pos=raw.find("\nSpawn:");pos!=raw.npos){
        auto line=raw.substr(pos+1);
        line=line.substr(0,line.find_first_of("\r\n"));
        auto marker=line.find("// ");
        if(marker==line.npos)return {};
        anchor=line.substr(marker+3);
    }
    for(size_t id=0;id<std::size(wells);++id)
        if(!anchor.empty() && anchor==wells[id])return std::format("3|0|5|{}\n",id);
    return {};
}
inline SeedResult adaptSeed(const Campaign& c,const std::string& raw){
    if(!raw.starts_with("Flags:") || raw.find("// Config: ")==std::string::npos)
        throw std::runtime_error("Unrecognized seed format");
    const auto begin=raw.rfind("// Config: ")+11;
    verifyGeneratedWorld(c,nlohmann::json::parse(raw.substr(begin,raw.find('\n',begin)-begin)));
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
        if(action!=rewardAction(i) || !seen.insert(id).second || !locations.insert(trigger).second)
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
    size_t expected=0;
    for(int i=0;i<rewardCount;++i)if(rewardEnabled(c,i))++expected;
    if(seen.size()!=expected)
        throw std::runtime_error("Incomplete expansion reward pool");
    auto grant=startingWellGrant(raw);
    if(!grant.empty() && raw.find("\n"+grant)==raw.npos)descriptions+=grant;
    if(!descriptions.empty()){
        auto footer=raw.rfind("\n// This World:");
        if(footer==std::string::npos)footer=raw.rfind("\n// Config: ");
        if(footer==std::string::npos)throw std::runtime_error("Missing seed footer");
        result.text.insert(footer+1,descriptions);
    }
    return result;
}
}
