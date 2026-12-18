#pragma once
#include "Arsenal.h"
#include "Regen.h"
namespace genesis {
inline Affinity icon_element(int weapon,const Arsenal& arsenal,Regen::Element recovery,bool elements){
    if(weapon==int(Weapon::Count)){
        constexpr Affinity colors[]={Ember,Radiant,Frost,Storm,Wind,Original};
        static_assert(std::size(colors)==Regen::Count);
        return unsigned(recovery)<std::size(colors)?colors[recovery]:Original;
    }
    return elements && unsigned(weapon)<unsigned(Weapon::Count)?arsenal.get(Weapon(weapon)).element:Original;
}
}
