#pragma once
#include <limits>

namespace genesis {
struct LightGrant {
    static constexpr int amounts[]={1000,10000,100000,0};
    static constexpr const char* labels[]={"+1K","+10K","+100K","Custom"};
    static constexpr int choices=sizeof(amounts)/sizeof(amounts[0]);
    static constexpr int places[]={100000,10000,1000,100,10,1};
    int choice=0,custom=1000,digit=5;
    bool editing=false;
    bool isCustom()const{return choice==choices-1;}
    int amount()const{return isCustom()?custom:amounts[choice];}
    void move(int direction){
        if(editing)digit=(digit+direction+6)%6;
        else choice=(choice+direction+choices)%choices;
    }
    void change(int direction){
        if(!editing)return;
        int place=places[digit],old=custom/place%10;
        custom+=((old+direction+10)%10-old)*place;
    }
    bool canAdd(int balance)const{
        return balance>=0 && amount()>0 && balance<=(std::numeric_limits<int>::max)()-amount();
    }
};
}
