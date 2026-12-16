#include "WorldRules.h"
#include <atomic>

namespace genesis {
    static std::atomic_bool randomized{true};
    bool randomizerRules(){return randomized.load(std::memory_order_relaxed);}
    void setRandomizerRules(bool active){randomized.store(active,std::memory_order_relaxed);}
}
