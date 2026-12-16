#pragma once
#include <Modloader/macros.h>

namespace genesis {
    IL2CPP_MODLOADER_DLLEXPORT void initializeControllerMode(bool enabled);
    IL2CPP_MODLOADER_DLLEXPORT void setControllerMode(bool enabled);
    IL2CPP_MODLOADER_DLLEXPORT bool useNativeController();
}
