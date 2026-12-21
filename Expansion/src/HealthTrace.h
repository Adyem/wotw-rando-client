#pragma once

namespace genesis {
// Observation only. Never use a diagnostic snapshot to decide how much HP
// an enemy should have. The game may legitimately change max HP mid-fight.
struct HealthTrace {
    enum class Stage { Spawn, Update };
    enum class Source { World, Campaign, Progress };
    unsigned id=0;
    bool spawned=false,updated=false,received=false,seen=false;
    float maximum=0,factor=0;
    Source source=Source::World;
    unsigned changes=0;

    // Log the first sample on each path even if it matches the last one.
    // Normal damage, healing and repeated updates must not spam the log.
    bool sample(Stage stage,float hpMax,float multiplier,Source from){
        bool& flag=stage==Stage::Spawn?spawned:updated;
        bool first=!flag;
        flag=true;
        bool changed=seen && (hpMax!=maximum || multiplier!=factor || source!=from);
        seen=true;
        maximum=hpMax;
        factor=multiplier;
        source=from;
        return first || (changed && allowChange());
    }
    bool allowChange(){if(changes>=24)return false;++changes;return true;}
    bool firstDamage(float amount){
        if(received || !(amount>0))return false;
        received=true;
        return true;
    }
    static const char* label(Source s){
        return s==Source::Progress?"progress":s==Source::Campaign?"campaign":"world";
    }
};
}
