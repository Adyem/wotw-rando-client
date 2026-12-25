#pragma once
#include <algorithm>
#include <unordered_map>

namespace genesis {
// One window per enemy, shared by every Genesis damage source. Only a
// successful hit can open it. Further hits never move its deadline.
struct StunLimit {
    static constexpr float window=2.f,recovery=10.f;
    std::unordered_map<const void*,float> starts;
    struct Offer {
        const void* key;
        float now,limit;
        float duration(float native,float requested)const{
            return (std::max)(native,(std::min)(requested,limit));
        }
    };
    Offer offer(const void* key,float now,bool boss)const{
        if(!key || boss)return {nullptr,now,0};
        auto it=starts.find(key);
        if(it!=starts.end()){
            float elapsed=now-it->second;
            if(elapsed>=0 && elapsed<window+recovery)
                return {key,now,(std::max)(0.f,window-elapsed)};
        }
        return {key,now,window};
    }
    void landed(Offer hit){
        if(!hit.key || hit.limit<=0)return;
        auto [it,first]=starts.try_emplace(hit.key,hit.now);
        if(!first && (hit.now<it->second || hit.now-it->second>=window+recovery))
            it->second=hit.now;
    }
};
}
