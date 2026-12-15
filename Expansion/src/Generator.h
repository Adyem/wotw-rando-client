#pragma once
#include "Campaign.h"
#include <filesystem>
#include <string>
namespace genesis {
struct Generator {
    void* process=nullptr;
    Campaign settings;
    std::filesystem::path directory;
    bool start(const Campaign& c,const std::filesystem::path& out);
    std::string poll();
};
}
