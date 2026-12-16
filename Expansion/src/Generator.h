#pragma once
#include "Campaign.h"
#include <filesystem>
#include <string>
namespace genesis {
bool applyWorldSettings(const std::filesystem::path& session,const std::filesystem::path& world);
struct Generator {
    void* process=nullptr;
    Campaign settings;
    std::filesystem::path directory;
    bool start(const Campaign& c,const std::filesystem::path& out);
    std::string poll();
};
}
