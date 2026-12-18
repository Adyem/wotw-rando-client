#pragma once
#include <array>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <string>
#include <cstdint>
#ifdef GENESIS_WORLD_CLIENT
#include <Modloader/modloader.h>
#endif

namespace genesis {
enum class WorldKind {Empty,Standard,Randomized,Conflict,Invalid};
inline const char* worldLabel(WorldKind kind){
    switch(kind){
        case WorldKind::Standard:return "Standard";
        case WorldKind::Randomized:return "Randomizer";
        case WorldKind::Conflict:return "Two saves in this slot";
        case WorldKind::Invalid:return "Unreadable save";
        default:return "New game";
    }
}
inline WorldKind inspectSlot(const std::filesystem::path& root,int slot){
    if(slot<0 || slot>=10)return WorldKind::Invalid;
    try{
        const auto file="saveFile"+std::to_string(slot)+".uberstate";
        auto standard=root/"SandboxSaves"/file;
        auto world=root/"Worlds"/std::to_string(slot);
        auto randomized=world/"SandboxSaves"/file;
        bool a=std::filesystem::exists(standard),b=std::filesystem::exists(randomized);
        if(a && b)return WorldKind::Conflict;
        if(!a && !b)return WorldKind::Empty;
        // Core save_meta v1 prefixes the native game data with two 32-bit words.
        std::array<std::uint32_t,2> words{};
        std::ifstream input(a?standard:randomized,std::ios::binary);
        if(!input.read(reinterpret_cast<char*>(words.data()),sizeof(words)))return WorldKind::Invalid;
        if(a)return words[0]==1?WorldKind::Invalid:WorldKind::Standard;
        if(words[0]!=1 || words[1]!=1 || !std::filesystem::is_regular_file(world/"campaign.json"))
            return WorldKind::Invalid;
        return WorldKind::Randomized;
    }catch(const std::filesystem::filesystem_error&){return WorldKind::Invalid;}
}
inline bool releaseProfile(const std::filesystem::path& path){
    std::string mode;
    const auto folder=path.has_filename()?path:path.parent_path();
    return folder.filename()=="WorldSession" && std::getline(std::ifstream(folder/"genesis.release"),mode) && mode=="Genesis-Steam-1";
}
inline bool steamRelease(){
#ifdef GENESIS_WORLD_CLIENT
    static const bool release=releaseProfile(modloader::base_path());
    return release;
#else
    return false;
#endif
}
inline bool unified(){
#ifdef GENESIS_WORLD_CLIENT
    static const bool active=steamRelease() || std::getenv("GENESIS_UNIFIED")!=nullptr;
    return active;
#else
    return false;
#endif
}
inline int startingStandard=-1;
inline bool useStandardFolder(const std::filesystem::path& root,int slot){
    return unified() && (slot==startingStandard || inspectSlot(root,slot)==WorldKind::Standard);
}
}
