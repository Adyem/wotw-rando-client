#pragma once
#include <bit>
#include <array>
#include <nlohmann/json.hpp>

namespace genesis {
// Append only. The bit positions are part of saved world data.
struct Skulls {
    enum Id { Titan, Wrath, Famine, Hollow, Eclipse, Resistance, BloodPact, Frenzy, Volatile, Iron, Count };
    struct Entry { const char* name; const char* rule; const char* detail; };
    static constexpr Entry entries[]={
        {"Titan","Enemies spawn with 50% more health.","Boss health stays the same."},
        {"Wrath","Enemies deal 50% more damage.","Stacks with Blood Pact."},
        {"Famine","Health and energy pickups restore half.","Maximum upgrades are unchanged."},
        {"Hollow","Disables Regenerate in every form.","Other sources of healing still work."},
        {"Eclipse","Hides enemy health bars.","Ori's health display stays visible."},
        {"Resistance","Repeated elemental hits deal 25% less.","Switch elements or wait 3 seconds."},
        {"Blood Pact","Deal 50% more damage to enemies.","Take twice as much damage."},
        {"Frenzy","Crabs, mantises and lizard groups","recover 25% faster between attacks."},
        {"Volatile","Slain foes explode after 1 second.","Move out of the ring to avoid damage."},
        {"Iron","Death returns you to your last saved well.","Until then, checkpoints work normally."}
    };
    static_assert(std::size(entries)==Count);
    unsigned mask=0;
    bool wellSaved=false;
    float x=0,y=0,z=0;
    float cooldown(float base)const{return has(Frenzy)?base/1.25f:base;}
    bool has(Id id)const{return (mask & (1u<<id))!=0;}
    void toggle(int i){if(i>=0 && i<Count)mask^=1u<<i;}
    int count()const{return std::popcount(mask);}
    float incoming(bool enemy)const{return (enemy && has(Wrath)?1.5f:1.f)*(has(BloodPact)?2.f:1.f);}
    float outgoing(bool repeated)const{return (has(BloodPact)?1.5f:1.f)*(repeated && has(Resistance)?.75f:1.f);}
    float health(float base,bool boss)const{return has(Titan) && !boss?base*1.5f:base;}
    bool read(const nlohmann::json& data){
        if(!data.contains("skulls")){mask=0;return true;}
        const auto& value=data.at("skulls");
        if(!value.is_number_integer() || value<0 || value>=(1u<<Count))return false;
        mask=value.get<unsigned>();return true;
    }
};
}
