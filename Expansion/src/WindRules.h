#pragma once
#include "Arsenal.h"
#include <cstdint>
#include <vector>

namespace genesis {
// Delayed damage callbacks may arrive after an attack's end event. Keep each
// shot separate and allow a short grace period for the native damage queue.
struct WindAttempts {
    using Id=std::uintptr_t;
    struct Attempt {Weapon weapon;Id id;float end,expiry;bool hit=false;};
    std::vector<Attempt> pending;
    void begin(Weapon w,Id id,float now,float duration=-1){
        std::erase_if(pending,[&](auto& a){return a.weapon==w && a.id==id;});
        if(pending.size()<96)pending.push_back({w,id,duration<0?-1.f:now+duration+.10f,now+15.f});
    }
    // Melee becomes live on BeginAttackSegment. Give native collisions one
    // physics step to report contact, independently of the recovery animation.
    void strike(Weapon w,float now,float step){
        for(auto& a:pending)if(a.weapon==w && a.end<0)a.end=now+step;
    }
    void finish(Weapon w,Id id,float now){
        for(auto& a:pending)if(a.weapon==w && a.id==id && a.end<0)a.end=now+.10f;
    }
    void contact(Weapon w,Id id){
        Attempt* only=nullptr;
        int n=0;
        for(auto& a:pending)if(a.weapon==w){
            if(a.id==id){a.hit=true;return;}
            only=&a;++n;
        }
        // Some native AoE callbacks allocate a new damage ID.
        if(n==1)only->hit=true;
    }
    template<class Miss>void update(float now,Miss miss){
        std::erase_if(pending,[&](auto& a){
            if(a.end>=0 && now>=a.end){
                if(!a.hit)miss(a.weapon);
                return true;
            }
            return now>=a.expiry;
        });
    }
};
inline constexpr int windSightLimit=4;
inline constexpr float crystalBase(float radius){return .3f+.18f*radius;}
}
