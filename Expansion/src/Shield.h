#pragma once
#include "Arsenal.h"

namespace genesis {
struct Barrier {
    static constexpr float cost=2.5f, duration=6.f, radius=4.f;
    Affinity kind=Original;
    float age=0,held=0,capacity=0,left=0,gap=1,flash=0,fade=0,nextSound=0;
    bool charging=false,ending=false;
    bool active()const{return left>0;}
    bool visible()const{return charging || active() || fade>0;}
    float charge()const{return std::clamp(held/3.f,0.f,1.f);}
    void activate(){
        charging=false;
        capacity=left=10+15*charge();
        flash=.22f;
    }
    bool start(Affinity element,float energy,bool grounded){
        if(visible() || ending || energy<cost)return false;
        *this={};kind=element;
        charging=kind==Radiant && grounded;
        if(!charging)activate();
        return true;
    }
    void end(){left=0;ending=true;fade=.38f;}
    float absorb(float amount){
        if(!active() || amount<=0)return amount;
        auto used=std::min(amount,left);
        left-=used;flash=.16f;
        if(left<=0)end();
        return amount-used;
    }
    float energy(bool hit){
        if(!active() || kind!=Storm || gap<(hit?.12f:.35f))return 0;
        gap=0;
        return hit?.2f:.08f;
    }
    bool tick(float dt,bool down,bool grounded){
        if(dt<=0)return false;
        gap+=dt;flash=std::max(0.f,flash-dt);fade=std::max(0.f,fade-dt);
        if(charging){
            if(!grounded){*this={};return false;}
            if(down)held=std::min(3.f,held+dt);
            if(!down || held>=3)activate();
        }else if(active()){
            age=std::min(duration,age+dt);
            if(age>=duration-.0001f)end();
        }
        bool trigger=ending;ending=false;
        return trigger;
    }
};
}
