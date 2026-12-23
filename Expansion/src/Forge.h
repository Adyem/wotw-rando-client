#pragma once
#include "Arsenal.h"
#include <cstdint>
#include "Regen.h"
#include "Wheel.h"
#include "Glades.h"
#include <array>
namespace genesis {
struct Forge {
    bool enabled=true;
    bool randomized=false;
    Glades glades;
    bool craftHammer(){
        if(!enabled || randomized || !glades.cleared || glades.crafted || !glades.valid())return false;
        grant(int(Weapon::Hammer),2);
        glades.crafted=true;
        return true;
    }
    Wheel wheel;
    bool torch=false,shield=false;
    int torchButton=-1,shieldButton=-1;
    bool placeAbility(int slot,int id,bool launchUnlocked){
        if(!launchUnlocked && (id==Wheel::launch || wheel.position(Wheel::launch)==slot))return false;
        if(id==Wheel::shield && !shield)return false;
        if(id==Wheel::torch && !torch)return false;
        if(!wheel.place(slot,id))return false;
        if(wheel.position(Wheel::shield)<0)shieldButton=-1;
        if(wheel.position(Wheel::torch)<0)torchButton=-1;
        return true;
    }
    static constexpr int torchPrice=100;
    std::uint64_t owned=0;
    std::array<int,int(Weapon::Count)> equipped{};
    Regen::Element recovery=Regen::Base;
    unsigned recoveryOwned=0;
    static constexpr unsigned recoveryMask=(1u<<Regen::Base)-1;
    bool ownsRecovery(Regen::Element mode)const{
        return mode==Regen::Base || (enabled && mode>=Regen::Fire && mode<Regen::Base && (recoveryOwned&(1u<<mode)));
    }
    void grantRecovery(Regen::Element mode){
        if(enabled && mode>=Regen::Fire && mode<Regen::Base)recoveryOwned|=1u<<mode;
    }
    static constexpr int weaponCount=int(Weapon::Count);
    static_assert(weaponCount==10);
    static constexpr std::uint64_t bit(int w,int variant){
        if(w>=int(Weapon::Burst) && w<weaponCount && variant>0 && variant<=4)return 1ull<<(4*w+variant);
        if(w==0 && variant==5)return 1u<<20;
        return w>=0 && w<weaponCount && variant>0 && variant<=4?1u<<(w*4+variant-1):0u;
    }
    bool unlocked(int w,int variant) const{
        return w>=0 && w<weaponCount && (!variant || (owned & bit(w,variant)));
    }
    bool valid()const{
        if(!glades.valid() || (glades.crafted && !unlocked(int(Weapon::Hammer),2)) ||
           ((randomized || !enabled) && (glades.memories || glades.accepted)))return false;
        const bool equippedShield=wheel.position(Wheel::shield)>=0;
        if((equippedShield && !shield) || shieldButton< -1 || shieldButton>2 ||
            (shieldButton>=0 && (!equippedShield || shieldButton==torchButton)))return false;
        const bool equippedTorch=wheel.position(Wheel::torch)>=0;
        if((equippedTorch && !torch) || torchButton< -1 || torchButton>2 || (torchButton>=0 && !equippedTorch))return false;
        if(!wheel.valid() || owned>>variantCount || (recoveryOwned&~recoveryMask) || !ownsRecovery(recovery))return false;
        for(int w=0;w<weaponCount;++w)if(!unlocked(w,equipped[w]))return false;
        return true;
    }
    static constexpr int discoveries(int variant){
        return variant<=1?0:(variant-1)*2;
    }
    static constexpr int price(int variant){return variant==0?0:150+100*(variant-1);}
    static constexpr int lesson(int learned){return learned>=0 && learned<8?100+50*learned:0;}
    enum Result { Invalid, Locked, NeedsWeapon, NeedsOre, TooPoor, Equip, Purchase };
    Result quoteRecovery(int column,bool base,int ore,int light,bool merchant)const{
        if(column<0 || column>=Regen::Count)return Invalid;
        if(!base)return NeedsWeapon;
        if(ownsRecovery(Regen::fromColumn(column)))return Equip;
        if(!enabled)return Invalid;
        if(!merchant || randomized)return Locked;
        if(ore<discoveries(column))return NeedsOre;
        return light<price(column)?TooPoor:Purchase;
    }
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
