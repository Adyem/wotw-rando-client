#pragma once
#include "Arsenal.h"
#include <cmath>
#include <vector>
#include <cstdint>

namespace genesis {
template<class Color> Color chillColor(Color c){
    c.r*=.78f;c.g=c.g*.94f+.055f;c.b=c.b*1.08f+.16f;
    return c;
}
inline float maxChillStep(float dt){return std::min(.55f,dt*40.f);}
struct Field {
    Weapon source;
    Affinity kind;
    float x,y,z;
    float dx=0,dy=0;
    float age=0, delay=0, radius=0, power=0;
    bool spent=false,lingering=false;
    float chillDuration()const{return lingering?2.5f:2.f;}
    const void* exclude=nullptr;
    bool floating=false;
    float surfaceOffset=0;
    int windTarget=0;
    static Field make(Weapon w,Affinity a,float x,float y,float z,float vx=1,float vy=0,bool linger=false){
        Field f{w,a,x,y,z};
        switch(a){
            case Wind:{
                float n=std::hypot(vx,vy);
                if(n<.001f){vx=1;vy=0;n=1;}
                f.dx=vx/n*23;f.dy=vy/n*23;
                f.delay=w==Weapon::Arc?.32f:.4f;
                f.radius=w==Weapon::Arc?.45f:.65f;f.power=w==Weapon::Arc?5.f:3.f;
                break;
            }
            case Frost:
                f.delay=(w==Weapon::Hammer || w==Weapon::Star || w==Weapon::Blaze || w==Weapon::Shield)?2.f:w==Weapon::Sentry?1.2f:1.55f;
                f.radius=w==Weapon::Spike?4.6f:w==Weapon::Hammer?3.7f:w==Weapon::Arc?2.8f:1.9f;
                f.power=w==Weapon::Spike?12.f:w==Weapon::Hammer?9.f:w==Weapon::Arc?5.f:2.f;
                break;
            case Ember:f.radius=w==Weapon::Hammer?2.65f:1.65f;break;
            case Radiant:f.radius=3.1f;f.power=4;break;
            case Storm:f.radius=2.8f;f.power=5;break;
            default:break;
        }
        f.lingering=linger;
        if(linger && a==Wind)f.delay*=1.25f;
        return f;
    }
    bool advance(float dt){
        if(dt<=0)return false;
        float move=std::clamp(delay-age,0.f,dt);
        x+=dx*move;y+=dy*move;age+=dt;
        if(!spent && age+.00001f>=delay){spent=true;return true;}
        return false;
    }
    bool touches(float cx,float cy,float rx,float ry)const{
        return std::hypot(std::max(0.f,std::abs(cx-x)-rx),std::max(0.f,std::abs(cy-y)-ry))<=radius;
    }
    bool expired()const{return spent && age>=delay+(kind==Wind?.12f:kind==Frost?.54f:.42f);}
};
struct ArrowRule{
    bool hit=false;
    Affinity available(Affinity a)const{return hit && a!=Radiant?Original:a;}
    Affinity contact(Affinity a){
        auto result=available(a);
        hit=true;return result;
    }
};
}
