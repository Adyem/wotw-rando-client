#pragma once
#include <algorithm>

namespace genesis {
// Countdown uses active game time only. Refresh it for as long as a threat is present.
struct CombatLock {
    static constexpr float cooldown=5.f, radius=18.f;
    float remaining=0;
    bool restrictChanges=true;
    bool danger()const{return remaining>0;}
    bool locked()const{return restrictChanges && danger();}
    void engage(){remaining=cooldown;}
    void damage(float actual){if(actual>0)engage();}
    void enemy(bool alive,bool aggro,float dx,float dy){
        if(alive && aggro && dx*dx+dy*dy<=radius*radius)engage();
    }
    void tick(float dt,bool paused,bool shrine,bool boss){
        if(shrine || boss)engage();
        else if(!paused && dt>0)remaining=std::max(0.f,remaining-dt);
    }
};
}
