#pragma once
#include <nlohmann/json.hpp>
#include <cmath>
#include <string>

namespace genesis {
inline std::string preferenceMismatch(const nlohmann::json& expected,const nlohmann::json& actual){
    try{
        const auto& flags=expected.at("Flags");
        const auto& values=expected.at("Values");
        if(flags.size()!=19 || values.size()!=3)return "incomplete settings";
        for(const auto& [key,value]:flags.items())
            if(!value.is_boolean() || actual.at("Flags").at(key)!=value)return key;
        for(const auto& [key,value]:values.items())
            if(std::abs(actual.at("Values").at(key).get<double>()-value.get<double>())>.00001)return key;
        if(actual.at("ControllerMode")!=flags.at("NativeControllerSupportEnabled"))return "controller mode";
        if(actual.at("CursorConfined")!=flags.at("CursorLock"))return "cursor confinement";
        return {};
    }catch(const nlohmann::json::exception& e){return e.what();}
}
}
