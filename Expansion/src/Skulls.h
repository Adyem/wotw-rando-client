#pragma once
#include <bit>
#include <algorithm>
#include <string>
#include <string_view>
#include <array>
#include <unordered_set>
#include <unordered_map>
#include <nlohmann/json.hpp>

namespace genesis {
// A boss bar signals a running fight. Classify once when the game scales
// a spawn, then keep its classification even if a phase hides the bar.
struct SkullEncounter {
    struct Health {
        float maximum,current;
    };
    // Vitals can be seen through both the spawn and live enemy paths.
    // Preserve the fraction remaining and never multiply an adjusted max again.
    std::unordered_map<const void*,float> adjusted;
    bool scale(const void* key,Health& hp,float factor){
        if(!key || !(hp.maximum>0) || !(hp.current>0) || factor<=1)return false;
        auto found=adjusted.find(key);
        if(found!=adjusted.end() && found->second==hp.maximum)return false;
        hp.current=(std::min)(hp.current,hp.maximum)*factor;
        hp.maximum*=factor;
        adjusted[key]=hp.maximum;
        return true;
    }
    std::unordered_set<const void*> nativeBosses;
    void destroy(const void* key){nativeBosses.erase(key);participants.erase(key);classified.erase(key);adjusted.erase(key);}
    std::unordered_set<const void*> classified;
    bool observe(const void* vitals,float now){
        return classified.contains(vitals)?boss(vitals):spawn(vitals,false,now);
    }
    float lastActive=-100;
    std::unordered_set<const void*> participants;
    void signal(float now){lastActive=now;}
    bool active(float now)const{return now>=lastActive && now-lastActive<=.1f;}
    bool spawn(const void* vitals,bool nativeBoss,float now){
        bool boss=nativeBoss || active(now);
        if(vitals){
            if(nativeBoss)nativeBosses.insert(vitals);
            else nativeBosses.erase(vitals);
            classified.insert(vitals);
            if(boss)participants.insert(vitals);
            else participants.erase(vitals);
        }
        return boss;
    }
    bool boss(const void* vitals)const{return participants.contains(vitals);}
};
// Append only. The bit positions are part of saved world data.
struct Skulls {
    enum Id { Titan, Wrath, Famine, Hollow, Eclipse, Resistance, BloodPact, Frenzy, Volatile, Iron, Colossus, Fury, Count };
    struct Entry { const char* name; const char* rule; const char* detail; };
    static constexpr Entry entries[]={
        {"Titan","Increase regular enemy health.","Excludes bosses and their reinforcements."},
        {"Wrath","Increase regular enemy damage to Ori.","Excludes bosses and their reinforcements."},
        {"Famine","Health and energy pickups restore half.","Maximum upgrades are unchanged."},
        {"Hollow","Disables Regenerate in every form.","Other sources of healing still work."},
        {"Eclipse","Hides enemy health bars.","Ori's health display stays visible."},
        {"Resistance","Repeated elemental hits deal 25% less.","Switch elements or wait 3 seconds."},
        {"Blood Pact","Deal 50% more damage to enemies.","Take twice as much damage."},
        {"Frenzy","Crabs, mantises and lizard groups","recover 25% faster between attacks."},
        {"Volatile","Slain foes explode after 1 second.","Move out of the ring to avoid damage."},
        {"Iron","Death returns you to your last saved well.","Until then, checkpoints work normally."},
        {"Colossus","Increase boss health at spawn.","Includes enemies spawned during the fight."},
        {"Fury","Increase boss damage to Ori.","Includes enemies spawned during the fight."}
    };
    static_assert(std::size(entries)==Count);
    unsigned mask=0;
    static constexpr int minimum=10,maximum=400,step=10;
    int titanBonus=50,wrathBonus=50,colossusBonus=50,furyBonus=50;
    static constexpr int rowHeight=36;
    // Keep saved IDs stable while grouping the four controls in the menu.
    static constexpr Id order[]={Titan,Wrath,Colossus,Fury,Famine,Hollow,Eclipse,Resistance,BloodPact,Frenzy,Volatile,Iron};
    static_assert(std::size(order)==Count);
    static int move(int id,int direction){
        auto index=std::find(std::begin(order),std::end(order),id)-std::begin(order);
        return order[(index+Count+direction)%Count];
    }
    static bool validBonus(int v){return v>=minimum && v<=maximum && v%step==0;}
    static bool adjustable(int i){return i==Titan || i==Wrath || i==Colossus || i==Fury;}
    static int pointerRow(float x,float y){
        if(x<65 || x>=460 || y<117 || y>=117+rowHeight*Count)return -1;
        int row=int((y-117)/rowHeight);
        return y<117+rowHeight*row+rowHeight-3?int(order[row]):-1;
    }
    int pointerDirection(int i,float x)const{
        if(!adjustable(i) || !has(Id(i)))return 0;
        return x>=309 && x<351?-1:x>=416 && x<460?1:0;
    }
    static constexpr int Skulls::*bonusField(int i){
        return i==Titan?&Skulls::titanBonus:i==Wrath?&Skulls::wrathBonus:i==Colossus?&Skulls::colossusBonus:&Skulls::furyBonus;
    }
    int bonus(int i)const{return adjustable(i)?this->*bonusField(i):0;}
    bool adjust(int i,int direction){
        if(!adjustable(i) || !has(Id(i)))return false;
        auto& value=this->*bonusField(i);
        int next=std::clamp(value+direction*step,minimum,maximum);
        if(next==value)return false;
        value=next;
        return true;
    }
    bool wellSaved=false;
    float x=0,y=0,z=0;
    float cooldown(float base)const{return has(Frenzy)?base/1.25f:base;}
    bool has(Id id)const{return (mask & (1u<<id))!=0;}
    void toggle(int i){if(i>=0 && i<Count)mask^=1u<<i;}
    int count()const{return std::popcount(mask);}
    float factor(Id id)const{return has(id)?1.f+bonus(id)/100.f:1.f;}
    float incoming(bool enemy,bool boss=false)const{return (enemy?factor(boss?Fury:Wrath):1.f)*(has(BloodPact)?2.f:1.f);}
    float outgoing(bool repeated)const{return (has(BloodPact)?1.5f:1.f)*(repeated && has(Resistance)?.75f:1.f);}
    float health(float base,bool boss)const{return base*factor(boss?Colossus:Titan);}
    // Legacy standard-world handoffs contain 0 or 10 skull bits. New ones
    // carry 12 bits, combat lock, then four zero-padded percentages.
    bool readOptions(std::string_view options,bool& combatLock){
        const auto size=options.size();
        if(size!=3 && size!=13 && size!=14 && size!=20 && size!=28)return false;
        const size_t bits=size==3?0:size==28?12:10;
        const bool lock=size>=14;
        if(options[0]<'0' || options[0]>'2' || options.substr(1,2+bits+lock).find_first_not_of("01")!=std::string_view::npos)return false;
        Skulls parsed;
        for(size_t i=0;i<bits;++i)if(options[i+3]=='1')parsed.toggle(int(i));
        size_t start=3+bits+lock;
        for(int i=0;start<size;start+=3,++i){
            auto digits=options.substr(start,3);
            if(digits.find_first_not_of("0123456789")!=std::string_view::npos)return false;
            int value=(digits[0]-'0')*100+(digits[1]-'0')*10+digits[2]-'0';
            if(!validBonus(value))return false;
            parsed.*bonusField(order[i])=value;
        }
        *this=parsed;
        if(lock)combatLock=options[3+bits]=='1';
        return true;
    }
    bool read(const nlohmann::json& data){
        if(!data.contains("skulls")){mask=0;titanBonus=wrathBonus=colossusBonus=furyBonus=50;return true;}
        const auto& value=data.at("skulls");
        if(!value.is_number_integer() || value<0 || value>=(1u<<Count))return false;
        auto readBonus=[&](const char* key){
            if(!data.contains(key))return 50;
            const auto& v=data.at(key);
            return v.is_number_integer() && v>=minimum && v<=maximum?v.get<int>():0;
        };
        int hp=readBonus("titanBonus"),damage=readBonus("wrathBonus");
        int bossHp=readBonus("colossusBonus"),bossDamage=readBonus("furyBonus");
        if(!validBonus(hp) || !validBonus(damage) || !validBonus(bossHp) || !validBonus(bossDamage))return false;
        colossusBonus=bossHp;furyBonus=bossDamage;
        mask=value.get<unsigned>();titanBonus=hp;wrathBonus=damage;return true;
    }
};
}
