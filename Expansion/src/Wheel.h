#pragma once
#include <array>
#include <cmath>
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
    struct Direction {float x,y;};
    static Direction direction(int slot){
        const float angle=slot*(6.28318530718f/count);
        return {std::sin(angle),std::cos(angle)};
    }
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
        if(slots[at]==launch && skill!=launch)return false;
        int other=position(skill);
        if(other>=0)std::swap(slots[at],slots[other]);
        else slots[at]=skill;
        return true;
    }
};
struct WheelPicker {
    int skill=0, slot=0;
    bool placing=false, waitForCenter=false;
    void browse(int step){skill=(skill+step+Wheel::skills)%Wheel::skills;}
    bool allowed(const Wheel& wheel,int at)const{
        return skill==Wheel::launch || wheel.slots[at]!=Wheel::launch;
    }
    void rotate(const Wheel& wheel,int step){
        do slot=(slot+step+Wheel::count)%Wheel::count;
        while(!allowed(wheel,slot));
    }
    template<class Owned> bool begin(const Wheel& wheel,Owned owned,bool locked){
        if(locked || !owned(skill))return false;
        int current=wheel.position(skill);
        if(current>=0)slot=current;
        else{
            if(!allowed(wheel,slot))rotate(wheel,1);
            for(int i=0;i<Wheel::count;i++)
                if(allowed(wheel,i) && !owned(wheel.slots[i])){slot=i;break;}
        }
        placing=true;
        return true;
    }
    // Noon is zero. Keep a small margin around each sector to avoid flicker.
    bool aim(const Wheel& wheel,float x,float y){
        float radius=x*x+y*y;
        if(radius<.09f)waitForCenter=false;
        if(!placing || waitForCenter || radius<.25f)return false;
        const float sector=std::atan2(x,y)*(Wheel::count/6.28318530718f);
        int target=(int(std::round(sector))+Wheel::count)%Wheel::count;
        if(!allowed(wheel,target) || std::abs(std::remainder(sector-slot,float(Wheel::count)))<.58f)return false;
        slot=target;
        return true;
    }
    void back(){placing=false;waitForCenter=true;}
};
}
