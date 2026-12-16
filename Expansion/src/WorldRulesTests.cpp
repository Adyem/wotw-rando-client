#include "WorldRules.h"
#include "WorldSlot.h"
#include <Common/event_bus.h>
#include <iostream>

int main(){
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
