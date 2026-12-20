#include "WorldRules.h"
#include "SeekerRules.h"
#include "ControllerMode.h"
#include <atomic>

namespace genesis {
    static std::atomic_bool seekerMode{false};
    void setSeekerMode(bool enabled){seekerMode.store(enabled);}
    bool useSecretSetting(){return randomizerRules() && !seekerMode.load();}
    static std::atomic_bool randomized{true};
    // The input thread may start after the first slot has published its settings.
    static std::atomic_int controllerMode{-1};
    void initializeControllerMode(bool enabled){
        int unset=-1;
        controllerMode.compare_exchange_strong(unset,enabled ? 1 : 0);
    }
    void setControllerMode(bool enabled){controllerMode.store(enabled ? 1 : 0);}
    bool useNativeController(){return randomizerRules() && controllerMode.load()==1;}
    bool randomizerRules(){return randomized.load(std::memory_order_relaxed);}
    static std::atomic<OverflowSource> overflow{OverflowSource::Shard};
    void setOverflowSource(OverflowSource source){overflow.store(source);}
    bool refillBoth(bool header,bool shard){
        if(!header || !randomizerRules())return false;
        const auto mode=overflow.load();
        return mode==OverflowSource::Shard?shard:mode==OverflowSource::Learned;
    }
    void setRandomizerRules(bool active){
        setSeekerMode(false);
        setOverflowSource(OverflowSource::Shard);
        randomized.store(active,std::memory_order_relaxed);
    }
}
