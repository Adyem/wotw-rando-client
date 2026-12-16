#pragma once
#include "Arsenal.h"
#include <algorithm>
#include <array>
#include <unordered_map>
#include <set>
#include <string>
#include <nlohmann/json.hpp>

namespace genesis {
inline float sealPulse(float age){
    // 80 ms attack, then 200 ms decay. Age freezes with the combat clock.
    return std::clamp(std::min((age-3.f)/.08f,(3.28f-age)/.20f),0.f,1.f);
}
using Json = nlohmann::json;
using Slots = std::array<std::string, 4>;
struct Build {
    Slots slots;
    std::string affinity;
    bool recovery = false;
    bool operator==(const Build&) const = default;
    bool equipped(const std::string& id) const {
        return std::find(slots.begin(), slots.end(), id) != slots.end();
    }
    double recoverySeconds(double base) const {
        return recovery && equipped("edge") ? base * .9 : base;
    }
};

enum class Place { field, well, glades };
struct Access {
    Place place;
    bool combat;
    std::set<std::string> unlocked;
};

// A failed commit leaves both active slots and passive bonuses intact.
inline std::string apply(Build& active, const Build& draft, const Access& now, const Json& catalog) {
    if (now.combat) return "Leave combat before swapping.";
    if (now.place == Place::field) return "Return to a Spirit Well or the Glades.";
    std::set<std::string> seen;
    const char* types[] = {"weapon", "utility", "movement"};
    for (size_t i = 0; i < draft.slots.size(); ++i) {
        const auto& id = draft.slots[i];
        if (!catalog.contains(id) || !now.unlocked.contains(id)) return "Skill locked.";
        const auto& kind = catalog.at(id).at("type");
        if (i == 3 && kind != "weapon" && kind != "utility") return "Wildcard accepts a weapon or utility only.";
        if (i < 3 && kind != types[i]) return "Wrong slot type.";
        if (!seen.insert(id).second) return "Already equipped.";
    }
    if (draft.affinity != "radiant" && draft.affinity != "ember" && draft.affinity != "umbral")
        return "Unknown affinity.";
    if (!now.unlocked.contains(draft.affinity)) return "Affinity locked.";
    if (draft.recovery && !now.unlocked.contains("edge.recovery")) return "Talent locked.";
    active = draft;
    return {};
}

// One record per enemy, including enemies with multiple damage receivers.
template<class Enemy>
class Effects {
    struct Mark { std::string kind; double time; double payoff=0; double duration=4; double headStart=0; };
    std::unordered_map<Enemy, Mark> marks;
    std::unordered_map<Enemy,double> sentry;
    double clock = 0;
public:
    void advance(double dt, bool paused) {
        if (paused || dt<=0) return;
        clock += dt;
        std::erase_if(sentry,[this](const auto& entry){return clock-entry.second>=2;});
        std::erase_if(marks,[this](const auto& entry) {
            return entry.second.kind!="radiant" && clock-entry.second.time+0.000001>=entry.second.duration;
        });
    }
    bool marked(Enemy id)const{return marks.contains(id);}
    double remaining(Enemy id)const{
        auto i=marks.find(id);
        return i==marks.end()?0.:std::max(0.,i->second.duration-(clock-i->second.time));
    }
    bool empty() const { return marks.empty(); }
    template<class Visitor> void visit(Visitor visitor) const {
        for(const auto& [id,mark]:marks)
            visitor(id,mark.kind,clock-mark.time,ready(id));
    }
    void clear() { marks.clear();sentry.clear(); }
    void forget(Enemy id) { marks.erase(id);sentry.erase(id); }
    bool ready(Enemy id)const{
        auto i=marks.find(id);
        return i!=marks.end() && i->second.kind=="radiant" && clock-i->second.time+1e-6>=3.;
    }
    double multiplier(Enemy id, bool outgoing = false) const {
        auto it = marks.find(id);
        if (it == marks.end()) return 1;
        // Accommodate roundoff from Unity's single-precision fixed step.
        const double age = clock - it->second.time + 0.000001;
        if (it->second.kind == "radiant") return !outgoing && ready(id)?it->second.payoff:1;
        if (age >= it->second.duration) return 1;
        return it->second.kind == "ember" ? 1.25 : .75;
    }
    bool hammerBurst(Enemy id)const{return ready(id) && multiplier(id)==2.5;}
    // Called only for accepted damage. Area hits can consume a seal without
    // applying a second copy of their source weapon's on-hit effect.
    bool resolveSeal(Enemy id){
        auto current=marks.find(id);
        if(current==marks.end() || current->second.kind!="radiant")return false;
        if(ready(id)){forget(id);return true;}
        current->second.time=clock-current->second.headStart;
        return false;
    }
    void hit(Enemy id,Weapon w,Affinity element,bool linger=false){
        if(resolveSeal(id))return;
        if(w==Weapon::Sentry && element==Ember && !sentry.erase(id)){sentry[id]=clock;return;}
        switch(element){
            case Ember: marks[id]={"ember",clock};break;
            case Radiant: marks[id]={"radiant",clock,w==Weapon::Hammer?2.5:4.};break;
            case Umbral: marks[id]={"umbral",clock};break;
            default: return;
        }
        if(linger){
            if(element==Radiant){marks[id].headStart=.35;marks[id].time-=.35;}
            else marks[id].duration=5;
        }
    }
    // Call only after a successful hit. A miss cannot consume the seal.
    void landed(Enemy id, const Build& build, bool sword) {
        Affinity a=Original;
        if(sword && build.equipped("edge"))
            a=build.affinity=="ember"?Ember:build.affinity=="radiant"?Radiant:build.affinity=="umbral"?Umbral:build.affinity=="wind"?Wind:Storm;
        hit(id,Weapon::Edge,a);
    }
};
}
