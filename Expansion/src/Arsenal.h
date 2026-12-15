#pragma once
#include <array>
#include <algorithm>
#include <string_view>

namespace genesis {
enum class Weapon { Edge, Spike, Sentry, Hammer, Arc, Count };
enum class Affinity { Original, Ember, Radiant, Umbral, Storm, Frost, Wind };
struct Variant {
    Affinity element;
    const char* name;
    const char* detail;
};
using enum Affinity;
inline constexpr Variant weapons[][5]{
    {{Original,"Spirit Edge","Original sword"},{Ember,"Ember Edge","Frenzy increases damage both ways."},{Radiant,"Radiant Edge","Wait 3s for a fourfold follow-up."},{Umbral,"Umbral Edge","Veil reduces damage both ways."},{Storm,"Storm Edge","Chain strikes within 1.2s for extra power."}},
    {{Original,"Spike","Original thrown spear"},{Ember,"Inferno Spike","Frenzy increases damage both ways."},{Frost,"Glacier Spike","Wait 2s, then hit to shatter for +80%."},{Storm,"Storm Spike","Chain throws within 2.4s for extra power."},{Umbral,"Umbral Spike","Veil reduces damage both ways."}},
    {{Original,"Sentry","Original sentry"},{Wind,"Tempest Sentry","Shots push enemies away."},{Ember,"Ember Sentry","Two hits in 2s apply Frenzy."},{Frost,"Frost Sentry","Build a crystal. Hit after 2s to shatter."},{Storm,"Storm Sentry","Shots sustain existing Storm Tempo."}},
    {{Original,"Spirit Smash","Original hammer"},{Ember,"Ember Maul","Slams apply Frenzy."},{Frost,"Frost Hammer","Wait 2s, then hit to shatter for +60%."},{Storm,"Thunder Hammer","Chain slams within 1.8s for extra power."},{Radiant,"Radiant Hammer","Wait 3s for a fourfold follow-up."}},
    {{Original,"Spirit Arc","Original bow"},{Wind,"Tempest Arc","Arrows push enemies away."},{Ember,"Ember Arc","Arrows apply Frenzy."},{Frost,"Frost Arc","Wait 2s, then hit to shatter for +40%."},{Radiant,"Radiant Arc","Wait 3s for a fourfold follow-up."}}
};
static_assert(std::size(weapons)==int(Weapon::Count));
struct Arsenal {
    std::array<int,int(Weapon::Count)> slot{};
    int tempo=0;
    double remaining=0;
    const Variant& get(Weapon w) const {return weapons[int(w)][slot[int(w)]];}
    void select(Weapon w,int index){
        if(w==Weapon::Count || index<0 || index>4) return;
        slot[int(w)]=index;
        tempo=0;remaining=0;
    }
    void advance(double dt){
        if(dt>0 && (remaining-=dt)<=0){tempo=0;remaining=0;}
    }
    double damage(Weapon w) const {
        if(get(w).element!=Storm) return 1.;
        return 1.+tempo*(w==Weapon::Spike?.12:w==Weapon::Hammer?.1:w==Weapon::Sentry?.04:.075);
    }
    void landed(Weapon w){
        if(get(w).element!=Storm) return;
        if(w==Weapon::Sentry){
            if(tempo) remaining=std::max(remaining,.85);
            return;
        }
        tempo=std::min(4,tempo+1);
        remaining=w==Weapon::Spike?2.4:w==Weapon::Hammer?1.8:1.2;
    }
};
}
