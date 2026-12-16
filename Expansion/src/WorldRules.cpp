#include "WorldRules.h"
#include "ControllerMode.h"
#include <atomic>

namespace genesis {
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
    void setRandomizerRules(bool active){randomized.store(active,std::memory_order_relaxed);}
}
