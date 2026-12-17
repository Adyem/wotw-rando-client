#pragma once
#include <array>
#include <algorithm>
#include <string_view>

namespace genesis {
enum class Weapon { Edge, Spike, Sentry, Hammer, Arc, Burst, Star, Blaze, Count };
enum class Affinity { Original, Ember, Radiant, Umbral, Storm, Frost, Wind };
struct Variant {
    Affinity element;
    const char* name;
    const char* detail;
};
using enum Affinity;
// Append experimental entries after the public slots. Save and reward IDs never include them.
inline constexpr int debugVariants=6;
inline constexpr Variant weapons[][debugVariants+1]{
    {{Original,"Spirit Edge","Original sword"},{Ember,"Ember Edge","Foes deal and take 25% more damage."},{Radiant,"Radiant Edge","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Umbral Edge","Foes deal and take 25% less damage."},{Storm,"Storm Edge","Chain strikes within 1.2s for extra power."},{Wind,"Tempest Fang","Each swing sends out a slicing gust."},{Frost,"Frost Edge","Hits plant ice that shatters and slows."}},
    {{Original,"Spike","Original thrown spear"},{Ember,"Inferno Spike","Frenzy spreads in a narrow burst."},{Frost,"Glacier Spike","Plants a large exploding frost crystal."},{Storm,"Storm Spike","Chain throws to shorten recovery."},{Umbral,"Umbral Spike","Foes deal and take 25% less damage."},{Radiant,"Dawn Spike","Seal for 3s. A timed hit breaks it."},{Wind,"Gale Spike","Hits send a gust past the target."}},
    {{Original,"Sentry","Original sentry"},{Wind,"Tempest Sentry","Wind shots reach 20% farther."},{Ember,"Ember Sentry","Two hits in 2s apply Frenzy."},{Frost,"Frost Sentry","Periodically plants slowing ice crystals."},{Storm,"Storm Sentry","Shots help maintain Storm Tempo."},{Radiant,"Dawn Sentry","Shots seal foes. Early hits restart the timer."},{Umbral,"Dusk Sentry","Foes deal and take 25% less damage."}},
    {{Original,"Spirit Smash","Original hammer"},{Ember,"Ember Maul","Slams apply Frenzy."},{Frost,"Frost Hammer","Slow wind-up. Ice explodes after 2s."},{Storm,"Thunder Hammer","Faster slams. High tempo adds shock."},{Radiant,"Radiant Hammer","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Dusk Maul","Foes deal and take 25% less damage."},{Wind,"Gale Maul","Slams send gusts past struck foes."}},
    {{Original,"Spirit Arc","Original bow"},{Wind,"Tempest Arc","Hits send a gust past the target."},{Ember,"Ember Arc","The first foe hit gains Frenzy."},{Frost,"Frost Arc","Arrows plant slowing crystals."},{Radiant,"Radiant Arc","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Dusk Arc","Foes deal and take 25% less damage."},{Storm,"Volt Arc","Chain hits within 1.2s for up to 30% damage."}},
    {{Original,"Light Burst","Original throwable orb"},{Ember,"Ember Burst","Foes deal and take 25% more damage."},{Frost,"Glacier Burst","Leaves a crystal that bursts and slows."},{Radiant,"Dawn Burst","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Dusk Burst","Foes deal and take 25% less damage."},{Storm,"Volt Burst","Chain hits within 1.2s for up to 30% damage."},{Wind,"Gale Burst","Blast hits send gusts past foes."}},
    {{Original,"Spirit Star","Original returning star"},{Wind,"Gale Star","Hits send a cutting gust past the target."},{Frost,"Ice Star","Hits plant ice that shatters after 2s."},{Storm,"Volt Star","Each hit within 1.2s adds 7.5% damage, up to 30%."},{Umbral,"Dusk Star","Foes deal and take 25% less damage."},{Ember,"Ember Star","Foes deal and take 25% more damage."},{Radiant,"Dawn Star","Seal for 3s. Early hits restart the timer."}},
    {{Original,"Blaze","Original flame wave"},{Ember,"Wildfire","Foes deal and take 25% more damage."},{Frost,"Ice Bloom","Plants ice under each foe. It shatters after 2s."},{Radiant,"Sunburst","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Eclipse","Foes deal and take 25% less damage."},{Storm,"Volt Blaze","Chain hits within 1.2s for up to 30% damage."},{Wind,"Gale Blaze","Wave hits send gusts past foes."}}
};
inline constexpr int weaponTree(Weapon w){return w==Weapon::Star?15:w==Weapon::Blaze?16:w==Weapon::Burst || w==Weapon::Count?-1:int(w);}
inline constexpr Weapon treeWeapon(int tree){return tree==15?Weapon::Star:tree==16?Weapon::Blaze:tree>=0 && tree<5?Weapon(tree):Weapon::Count;}
inline constexpr int variants(int w){return w==int(Weapon::Edge)?5:4;}
inline constexpr int variantCount=33;
inline constexpr bool debugOnly(int w,int slot){return slot>variants(w) && slot<=debugVariants;}
inline constexpr int rewardWeapon(int i){return i==20?0:i>20?(i-1)/4:i/4;}
inline constexpr int rewardVariant(int i){return i==20?5:i>20?(i-21)%4+1:i%4+1;}
static_assert(std::size(weapons)==int(Weapon::Count));
struct Arsenal {
    static constexpr float windRange(bool linger){return linger?1.35f:1.2f;}
    static constexpr float windStun(bool linger){return linger?.2f:0.f;}
    std::array<int,int(Weapon::Count)> slot{};
    float tempo=0;
    bool spikeLanded=false;
    double remaining=0,firing=0;
    const Variant& get(Weapon w) const {return weapons[int(w)][slot[int(w)]];}
    void select(Weapon w,int index){
        if(index<=variants(int(w)))selectDebug(w,index);
    }
    void selectDebug(Weapon w,int index){
        if(unsigned(w)>=unsigned(Weapon::Count) || index<0 || index>debugVariants)return;
        slot[int(w)]=index;
        tempo=0;remaining=firing=0;spikeLanded=false;
    }
    void shot(bool linger=false){if(get(Weapon::Sentry).element==Storm)firing=linger?.82:.42;}
    void advance(double dt){
        if(dt<=0)return;
        double supported=std::min(dt,firing);
        firing-=supported;
        remaining=std::max(0.,remaining-dt+.55*supported);
        if(remaining==0)tempo=0;
    }
    double damage(Weapon w) const {
        return (w==Weapon::Edge || w==Weapon::Star || debugOnly(int(w),slot[int(w)])) && get(w).element==Storm?1.+tempo*.075:1.;
    }
    float rate(Weapon w)const{
        if(get(w).element!=Storm)return 1.f;
        return 1.f+tempo*(w==Weapon::Spike?.135f:w==Weapon::Hammer?.075f:0.f);
    }
    void landed(Weapon w,bool linger=false){
        if(get(w).element!=Storm || w==Weapon::Sentry)return;
        if(w==Weapon::Spike){
            if(spikeLanded)return;
            spikeLanded=true;
        }
        tempo=std::min(4.f,tempo+(w==Weapon::Spike?2.f/3.f:1.f));
        remaining=(w==Weapon::Spike?2.4:w==Weapon::Hammer?1.8:1.2)+(linger?.4:0.);
    }
};
}
