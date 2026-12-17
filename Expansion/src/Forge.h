#pragma once
#include "Arsenal.h"
#include <cstdint>
#include "Regen.h"
#include <array>
namespace genesis {
struct Forge {
    bool enabled=true;
    bool randomized=false;
    std::uint64_t owned=0;
    std::array<int,int(Weapon::Count)> equipped{};
    Regen::Element recovery=Regen::Fire;
    static constexpr int weaponCount=int(Weapon::Count);
    static_assert(weaponCount==8);
    static constexpr std::uint64_t bit(int w,int variant){
        if(w>=int(Weapon::Burst) && w<weaponCount && variant>0 && variant<=4)return 1ull<<(4*w+variant);
        if(w==0 && variant==5)return 1u<<20;
        return w>=0 && w<weaponCount && variant>0 && variant<=4?1u<<(w*4+variant-1):0u;
    }
    bool unlocked(int w,int variant) const{
        return w>=0 && w<weaponCount && (!variant || (owned & bit(w,variant)));
    }
    bool valid()const{
        if(owned>>variantCount || recovery<Regen::Fire || recovery>=Regen::Count)return false;
        for(int w=0;w<weaponCount;++w)if(!unlocked(w,equipped[w]))return false;
        return true;
    }
    static constexpr int discoveries(int variant){
        return variant<=1?0:(variant-1)*2;
    }
    static constexpr int price(int variant){return variant==0?0:150+100*(variant-1);}
    static constexpr int lesson(int learned){return learned>=0 && learned<8?100+50*learned:0;}
    enum Result { Invalid, Locked, NeedsWeapon, NeedsOre, TooPoor, Equip, Purchase };
    Result quote(int w,int variant,bool base,int ore,int light,bool merchant)const{
        if(!enabled || w<0 || w>=weaponCount || variant<0 || variant>variants(w))return Invalid;
        if(!base)return NeedsWeapon;
        if(unlocked(w,variant))return Equip;
        if(!merchant || randomized)return Locked;
        if(ore<discoveries(variant))return NeedsOre;
        return light<price(variant)?TooPoor:Purchase;
    }
    // A purchase always equips the chosen variant. A switch is free.
    void grant(int w,int variant){
        if(!bit(w,variant))return;
        owned|=bit(w,variant);
    }
};
}
