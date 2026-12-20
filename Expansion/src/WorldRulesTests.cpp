#include "WorldRules.h"
#include "SeekerRules.h"
#include "ControllerMode.h"
#include "WorldSlot.h"
#include <Common/event_bus.h>
#include <iostream>

int main(){
    using Source=genesis::OverflowSource;
    for(auto mode:{Source::Learned,Source::Unspent,Source::Shard}){
        genesis::setRandomizerRules(true);
        genesis::setOverflowSource(mode);
        for(bool header:{false,true})for(bool shard:{false,true}){
            const bool expected=header && (mode==Source::Learned || (mode==Source::Shard && shard));
            if(genesis::refillBoth(header,shard)!=expected)return 8;
        }
        genesis::setRandomizerRules(false);
        if(genesis::refillBoth(true,true))return 9;
        genesis::setRandomizerRules(true);
        if(genesis::refillBoth(true,false) || !genesis::refillBoth(true,true))return 10;
    }
    genesis::setRandomizerRules(true);
    genesis::setSeekerMode(true);
    if(genesis::useSecretSetting())return 20;
    genesis::setRandomizerRules(false);
    if(genesis::useSecretSetting())return 21;
    genesis::setRandomizerRules(true);
    if(!genesis::useSecretSetting())return 22;
    genesis::initializeControllerMode(false);
    if(genesis::useNativeController())return 4;
    for(bool enabled : {true,false,true,false,true}){
        genesis::setControllerMode(enabled);
        genesis::initializeControllerMode(!enabled);
        if(genesis::useNativeController()!=enabled)return 5;
        genesis::setRandomizerRules(false);
        if(genesis::useNativeController())return 6;
        genesis::setRandomizerRules(true);
        if(genesis::useNativeController()!=enabled)return 7;
    }
    // Exercise the exact registration code compiled into the local Randomizer.
    common::EventBus<int> rewards;
    int points=0;
    auto first=rewards.register_handler([&](int n){points+=n;});
    for(int round=0;round<10;round++){
        genesis::setRandomizerRules(false);
        auto standard=rewards.register_handler([&](int n){points+=n*2;});
        rewards.trigger_event(50);
        if(points!=round*3)return 1;
        genesis::setRandomizerRules(true);
        rewards.trigger_event(1);
        if(points!=(round+1)*3)return 2;
    }
    genesis::setRandomizerRules(false);
    first.reset();
    genesis::setRandomizerRules(true);
    rewards.trigger_event(1);
    if(points!=30)return 3;
    std::cout<<"Ten in-process standard/randomizer event switches passed.\n";
}
