#pragma once
#include <array>
#include <algorithm>
namespace genesis {
// Map, Shards/Talents and Inventory use the game's native transitions.
// Genesis fills the gap between Inventory and Map in both directions.
enum class BookTab { Map, Talents, Inventory, Wheel, Affinities, Debug };
constexpr BookTab adjacentTab(BookTab page,bool right,bool affinities){
    int step=right?1:5;
    auto next=BookTab((int(page)+step)%6);
    if(!affinities && next==BookTab::Affinities)next=right?BookTab::Debug:BookTab::Wheel;
    return next;
}
struct Wheel {
    // IDs 0..11 match the game's native EquipmentRadialSelection indices.
    static constexpr int count=12, launch=11, torch=12, shield=13, skills=14;
    std::array<int,count> slots{0,1,2,3,4,5,6,7,8,9,10,11};
    int position(int skill)const{
        auto it=std::find(slots.begin(),slots.end(),skill);
        return it==slots.end()?-1:int(it-slots.begin());
    }
    bool valid()const{
        unsigned seen=0;
        for(int id:slots){
            if(id<0 || id>shield || (seen&(1u<<id)))return false;
            seen|=1u<<id;
        }
        return position(launch)>=0;
    }
    // Reserve Launch's position before unlock too, so acquisition can never evict a skill.
    bool place(int at,int skill){
        if(at<0 || at>=count || skill<0 || skill>shield)return false;
        int other=position(skill);
        if(other>=0)std::swap(slots[at],slots[other]);
        else if(slots[at]!=launch)slots[at]=skill;
        else return false;
        return true;
    }
};
}
