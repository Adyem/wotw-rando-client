#pragma once
#include <array>
#include <algorithm>
#include <string_view>

namespace genesis {
enum class Weapon { Edge, Spike, Sentry, Hammer, Arc, Burst, Star, Blaze, Torch, Shield, Count };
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
    {{Original,"Spirit Edge","Original sword"},{Ember,"Ember Edge","Foes deal and take 25% more damage."},{Radiant,"Radiant Edge","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Umbral Edge","Foes deal and take 25% less damage."},{Storm,"Storm Edge","-5% base damage. Chain strikes within 1.2s for extra power."},{Wind,"Tempest Fang","Miss to send a gust at a nearby visible foe."},{Frost,"Frost Edge","Hits plant ice that shatters and slows."}},
    {{Original,"Spike","Original thrown spear"},{Ember,"Inferno Spike","Frenzy spreads in a narrow burst."},{Frost,"Glacier Spike","Plants a large exploding frost crystal."},{Storm,"Storm Spike","-5% base damage. Chain throws to shorten recovery."},{Umbral,"Umbral Spike","Foes deal and take 25% less damage."},{Radiant,"Dawn Spike","Seal for 3s. A timed hit breaks it."},{Wind,"Gale Spike","Miss to send a gust at a nearby visible foe."}},
    {{Original,"Sentry","Original sentry"},{Umbral,"Dusk Sentry","Foes deal and take 25% less damage."},{Ember,"Ember Sentry","Two hits in 2s apply Frenzy."},{Frost,"Frost Sentry","Periodically plants slowing ice crystals."},{Storm,"Storm Sentry","-5% base damage. Shots help maintain Storm Tempo."},{Radiant,"Dawn Sentry","Shots seal foes. Early hits restart the timer."},{Wind,"Tempest Sentry","+20% range. Misses send a gust at a visible foe."}},
    {{Original,"Spirit Smash","Original hammer"},{Ember,"Ember Maul","Slams apply Frenzy."},{Frost,"Frost Hammer","Slow wind-up. Ice explodes after 2s."},{Storm,"Thunder Hammer","-5% base damage. Faster slams. High tempo adds shock."},{Radiant,"Radiant Hammer","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Dusk Maul","Foes deal and take 25% less damage."},{Wind,"Gale Maul","Miss to send a gust at a nearby visible foe."}},
    {{Original,"Spirit Arc","Original bow"},{Storm,"Volt Arc","-5% base damage. Chain hits within 1.2s for up to 30% damage."},{Ember,"Ember Arc","The first foe hit gains Frenzy."},{Frost,"Frost Arc","Arrows plant slowing crystals."},{Radiant,"Radiant Arc","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Dusk Arc","Foes deal and take 25% less damage."},{Wind,"Tempest Arc","Miss to send a gust at a nearby visible foe."}},
    {{Original,"Light Burst","Original throwable orb"},{Ember,"Ember Burst","Foes deal and take 25% more damage."},{Frost,"Glacier Burst","Leaves a crystal that bursts and slows."},{Radiant,"Dawn Burst","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Dusk Burst","Foes deal and take 25% less damage."},{Storm,"Volt Burst","-5% base damage. Chain hits within 1.2s for up to 30% damage."},{Wind,"Gale Burst","Miss to send a gust at a nearby visible foe."}},
    {{Original,"Spirit Star","Original returning star"},{Ember,"Ember Star","Foes deal and take 25% more damage."},{Frost,"Ice Star","Hits plant ice that shatters after 2s."},{Storm,"Volt Star","-5% base damage. Each hit within 1.2s adds 7.5% damage, up to 30%."},{Umbral,"Dusk Star","Foes deal and take 25% less damage."},{Wind,"Gale Star","Miss to send a gust at a nearby visible foe."},{Radiant,"Dawn Star","Seal for 3s. Early hits restart the timer."}},
    {{Original,"Blaze","Original flame wave"},{Ember,"Wildfire","Foes deal and take 25% more damage."},{Frost,"Ice Bloom","Plants ice under each foe. It shatters after 2s."},{Radiant,"Sunburst","Seal for 3s. Hammer breaks for 2.5x + burst, others 4x."},{Umbral,"Eclipse","Foes deal and take 25% less damage."},{Storm,"Volt Blaze","-5% base damage. Chain hits within 1.2s for up to 30% damage."},{Wind,"Gale Blaze","Miss to send a gust at a nearby visible foe."}},
    {{Original,"Torch","Original torch"},{Ember,"Ember Torch","Foes deal and take 25% more damage."},{Frost,"Frost Torch","Strikes plant slowing ice crystals."},{Radiant,"Dawn Torch","Seal enemies. Strike after 3s to break."},{Umbral,"Dusk Torch","Foes deal and take 25% less damage."}},
    {{Original,"Shield","Instantly block 10 damage for up to 6s. Costs 2.5 energy."},{Radiant,"Dawn Shield","Air: block 10 instantly. Ground: hold up to 3s for 10-25. Costs 2.5 energy."},{Storm,"Storm Shield","Gain energy on hits while protected."},{Frost,"Frost Shield","Ice bursts after 2s and slows foes by 35%."},{Umbral,"Dusk Shield","Nearby foes deal and take 25% less damage."},{Ember,"Ember Shield","Nearby foes deal and take 25% more damage."},{Wind,"Gale Shield","Damage and push foes away when it ends."}}
};
inline constexpr int weaponTree(Weapon w){return w==Weapon::Star?15:w==Weapon::Blaze?16:w==Weapon::Burst || w==Weapon::Torch || w==Weapon::Shield || w==Weapon::Count?-1:int(w);}
inline constexpr Weapon treeWeapon(int tree){return tree==15?Weapon::Star:tree==16?Weapon::Blaze:tree>=0 && tree<5?Weapon(tree):Weapon::Count;}
inline constexpr int variants(int w){return w==int(Weapon::Edge)?5:4;}
inline constexpr int variantCount=41;
inline constexpr bool debugOnly(int w,int slot){return w!=int(Weapon::Torch) && slot>variants(w) && slot<=debugVariants;}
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
        if(unsigned(w)>=unsigned(Weapon::Count) || index<0 || index>debugVariants || (w==Weapon::Torch && index>4))return;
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
        if(get(w).element!=Storm)return 1.;
        const bool power=w==Weapon::Edge || w==Weapon::Star || w==Weapon::Arc || debugOnly(int(w),slot[int(w)]);
        return .95*(power?1.+tempo*.075:1.);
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
