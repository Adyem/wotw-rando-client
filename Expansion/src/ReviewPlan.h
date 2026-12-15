#pragma once
#include <array>
namespace genesis::review {
    struct Take {
        int affinity;
        bool air;
        int strikes;
        int recovery; // -2 sword, -1 unmodified Regenerate, 0..5 elemental modes
        bool enemy=false;
    };
    constexpr auto plan(){
        std::array<Take,35> result{};
        int n=0;
        for(bool air:{false,true})
            for(int count:{1,3,5})
                for(int element=0;element<4;element++)
                    result[n++]={element,air,count,-2};
        for(int mode=-1;mode<6;mode++) result[n++]={0,false,0,mode};
        for(int element=0;element<4;element++) result[n++]={element,false,1,-2,true};
        return result;
    }
    constexpr auto takes=plan();
    constexpr double lead(Take t){return t.enemy?.12:t.air?(t.strikes==5?.68:.32):.27;}
    constexpr double duration(Take t){
        if(t.enemy) return 5.2;
        if(t.recovery!=-2) return t.recovery==-1?3.5:6.95;
        return lead(t)+1.42+.282*(t.strikes-1);
    }
    constexpr bool press(Take t,int i,double time){
        return i<t.strikes && time>=lead(t)+i*(t.air?.252:.282);
    }
}
