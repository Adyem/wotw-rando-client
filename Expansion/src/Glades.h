#pragma once
#include <array>
#include <bit>
#include <cmath>

namespace genesis {
// Serialized bit order. Keep the six landmarks stable when adding new quests.
struct Glades {
    struct Well {const char* name;float x,y;};
    static constexpr Well wells[]={
        {"Wellspring Glades",-307,-4153},{"Inkwater Marsh",-799,-4310},
        {"Kwolok's Hollow",-150,-4237},{"The Wellspring",-1308,-3674},
        {"Silent Woods",611,-4162},{"Baur's Reach",-259,-3962}
    };
    unsigned memories=0;
    bool accepted=false,cleared=false,crafted=false;
    int count()const{return std::popcount(memories);}
    bool forgeOpen()const{return accepted && (memories&1) && count()>=2;}
    bool rush()const{return cleared && count()*2>=int(std::size(wells));}
    bool valid()const{
        return memories<(1u<<std::size(wells)) && (!cleared || forgeOpen()) && (!crafted || cleared);
    }
    int visit(float x,float y){
        for(int i=0;i<int(std::size(wells));++i){
            auto& w=wells[i];
            if(!(memories&(1u<<i)) && std::hypot(w.x-x,w.y-y)<=8){
                memories|=1u<<i;
                return i;
            }
        }
        return -1;
    }
};

// Only the quest record survives a checkpoint. Hazards and health belong to one attempt.
struct FrostTrial {
    enum class State { Idle, Fighting, Lost, Won };
    State state=State::Idle;
    static constexpr float maxHealth=120;
    float health=maxHealth,elapsed=0,next=1.5f;
    struct Ice {float x=0,delay=0;};
    std::array<Ice,3> ice{};
    bool active()const{return state==State::Fighting;}
    bool secondPhase()const{return health<=maxHealth*.5f;}
    bool start(const Glades& quest){
        if(active() || !quest.forgeOpen() || (quest.cleared && !quest.rush()))return false;
        *this={};state=State::Fighting;return true;
    }
    void lose(){if(active()){state=State::Lost;ice={};}}
    bool strike(float damage){
        if(!active() || !std::isfinite(damage) || damage<=0)return false;
        health=damage>=health?0:health-damage;
        if(health>0)return false;
        state=State::Won;ice={};return true;
    }
    // Telegraph the player's position first. Later volleys trap both sides too.
    bool tick(float dt,float playerX,float playerY){
        if(!active() || !std::isfinite(dt) || dt<=0)return false;
        elapsed+=dt;
        bool hit=false;
        for(auto& crystal:ice)if(crystal.delay>0){
            crystal.delay-=dt;
            if(crystal.delay<=0 && std::abs(crystal.x-playerX)<1.15f && std::abs(playerY)<2.f)hit=true;
        }
        if(elapsed>=next){
            ice[0]={playerX,1.3f};
            if(secondPhase()){
                ice[1]={playerX-3,1.7f};
                ice[2]={playerX+3,1.7f};
            }
            next=elapsed+(secondPhase()?2.45f:3.4f);
        }
        return hit;
    }
};
}
