#pragma once
#include <array>
#include <charconv>
#include <cmath>
#include <filesystem>
#include <istream>
#include <map>
#include <string>
#include <vector>

namespace genesis {
struct FieldPickup {
    std::string zone;
    int group=0,id=0,threshold=1;
    float x=0,y=0;
    bool ore=false;
};
// Read only physical pickup triggers. Shops, quests and scripted rewards
// aren't field pickups. Never inspect a hidden seed placement.
inline std::vector<FieldPickup> parseFieldPickups(std::istream& input){
    std::vector<FieldPickup> result;
    std::string line;
    while(std::getline(input,line)){
        std::string_view rest=line;
        std::array<std::string_view,11> f{};
        for(auto& col:f){
            auto pos=rest.find(',');
            col=rest.substr(0,pos);
            while(!col.empty() && col.front()==' ')col.remove_prefix(1);
            if(pos==rest.npos)break;
            rest.remove_prefix(pos+1);
        }
        if(f[2]!="SpiritLight" && f[2]!="Resource" && f[2]!="Shard")continue;
        FieldPickup p;
        auto number=[](std::string_view s,auto& out){
            if(s.empty())return false;
            auto [end,error]=std::from_chars(s.data(),s.data()+s.size(),out);
            return error==std::errc{} && end==s.data()+s.size();
        };
        if(f[1].empty() || !number(f[5],p.group) || !number(f[7],p.id) ||
            (!f[8].empty() && !number(f[8],p.threshold)) ||
            !number(f[9],p.x) || !number(f[10],p.y) || !std::isfinite(p.x) || !std::isfinite(p.y) ||
            (!p.x && !p.y) || p.group<=0 || p.id<=0 || p.threshold<1)continue;
        p.zone=f[1];p.ore=f[3]=="Ore";
        result.push_back(p);
    }
    return result;
}
std::vector<FieldPickup> readFieldPickups(const std::filesystem::path&);
void readShopOffers(void (*)(const char*,const char*,int));
struct FieldSurvey {
    std::map<std::string,int> remaining;
    std::vector<FieldPickup> ore;
    float dx=0,dy=0,nearest=1e20f;
    template<class Read> void scan(const std::vector<FieldPickup>& list,float x,float y,float range,Read read){
        *this={};
        for(auto& p:list){
            int value=read(p.group,p.id);
            if(value<0)continue;
            auto& count=remaining[p.zone];
            if(value>=p.threshold)continue;
            ++count;
            float a=p.x-x,b=p.y-y,d=a*a+b*b;
            if(p.ore && range>0 && d<=range*range)ore.push_back(p);
            if(d>.25f && d<nearest){nearest=d;dx=a;dy=b;}
        }
    }
};
}
