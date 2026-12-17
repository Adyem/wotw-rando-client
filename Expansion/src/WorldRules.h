#pragma once
#include <Modloader/macros.h>

namespace genesis {
    IL2CPP_MODLOADER_DLLEXPORT bool randomizerRules();
    IL2CPP_MODLOADER_DLLEXPORT void setRandomizerRules(bool active);
    enum class OverflowSource {Shard,Unspent,Learned};
    IL2CPP_MODLOADER_DLLEXPORT void setOverflowSource(OverflowSource source);
    IL2CPP_MODLOADER_DLLEXPORT bool refillBoth(bool header,bool shard);
}
