#pragma once
#include "Arsenal.h"
#include <cstdint>
#include <unordered_map>

namespace genesis {
// Keep numeric identities only. Unity owns the underlying projectiles.
struct ProjectileVariants {
    using ID=std::uintptr_t;
    struct Shot {int variant;float until;};
    std::array<std::unordered_map<ID,Shot>,int(Weapon::Count)> shots;
    void launch(const Arsenal& gear,Weapon w,ID id,float now,bool existing=false){
        auto& table=shots[int(w)];
        if(existing && table.contains(id))return;
        table[id]={gear.slot[int(w)],now+10.f};
    }
    void expire(float now){
        for(auto& table:shots)std::erase_if(table,[now](const auto& pair){return pair.second.until<=now;});
    }
    void clear(){for(auto& table:shots)table.clear();}
    // The damage callback can run inside the collision callback. Restore each
    // level's previous selection without calling select(), which resets Tempo.
    struct Impact {
        int* current=nullptr;
        int previous=0;
        Impact()=default;
        Impact(int& slot,int variant):current(&slot),previous(slot){slot=variant;}
        Impact(const Impact&)=delete;
        ~Impact(){if(current)*current=previous;}
    };
    [[nodiscard]] Impact resolve(Arsenal& gear,Weapon w,ID id,bool known=true)const{
        if(w==Weapon::Count)return Impact{};
        auto& slot=gear.slot[int(w)];
        const auto& table=shots[int(w)];
        auto it=table.find(id);
        return Impact(slot,known && it!=table.end()?it->second.variant:slot);
    }
};
}
