#pragma once

namespace genesis {
struct LightAccount {
    int balance;
    int totalSpent;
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
