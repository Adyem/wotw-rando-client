#pragma once
#include <limits>

namespace genesis {
struct LightAccount {
    int balance;
    int totalSpent;
    bool payRefund(int fee,bool trackSpent){
        if(fee<=0 || balance<fee || (trackSpent && totalSpent>(std::numeric_limits<int>::max)()-fee))return false;
        balance-=fee;
        if(trackSpent)totalSpent+=fee;
        return true;
    }
    bool operator==(const LightAccount&)const=default;
};

// Native Spend updates the wallet and the randomizer spending statistic.
// A free equipment change never touches either one.
template<class Read,class Spend,class Restore,class Save>
bool checkout(int price,Read read,Spend spend,Restore restore,Save save){
    if(price<0)return false;
    if(price==0)return save();
    const auto before=read();
    if(before.balance<price)return false;
    if(spend(price) && read().balance==before.balance-price && save())return true;
    if(read()!=before)restore(before);
    return false;
}
}
