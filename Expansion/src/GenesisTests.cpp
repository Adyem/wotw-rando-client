#include "Genesis.h"
#include <fstream>
#include <iostream>
using namespace genesis;
#define CHECK(test) do { if (!(test)) { std::cerr << "Failed at " << __LINE__ << ": " #test << '\n'; return 1; } } while (false)

int main(int argc, char** argv) {
    auto catalog = Json::parse(std::ifstream("skills.json"));
    Access a{Place::well, false, {"edge","arc","launch","blink","shield","regen","smash","radiant","ember","umbral","edge.recovery"}};
    if (argc == 2) {
        auto profile = Json::parse(std::ifstream(argv[1]));
        CHECK(profile.at("schema") == 1 && profile.at("slots").size() == 4);
        Build exported{profile.at("slots").get<Slots>(),profile.at("affinity").get<std::string>(),
                       profile.at("recovery").get<bool>()}, applied{};
        CHECK(apply(applied,exported,a,catalog).empty() && applied == exported);
        std::cout << "Imported " << applied.affinity << '\n';
    }
    Build first{{"edge","shield","launch","arc"},"radiant",true}, active{};
    CHECK(apply(active,first,a,catalog).empty());
    CHECK(active.recoverySeconds(1) == .9);
    auto draft = first;
    for (auto id : {"blink","edge","shield","unknown"}) {
        draft.slots[3] = id;
        CHECK(!apply(active,draft,a,catalog).empty() && active == first);
    }
    draft.slots[3] = "regen";
    draft.slots[0] = "smash";
    a.combat = true;
    CHECK(!apply(active,draft,a,catalog).empty() && active == first);
    a.combat = false;
    a.place = Place::field;
    CHECK(!apply(active,draft,a,catalog).empty() && active == first);
    a.place = Place::glades;
    a.unlocked.erase("regen");
    CHECK(!apply(active,draft,a,catalog).empty() && active == first);
    a.unlocked.insert("regen");
    CHECK(apply(active,draft,a,catalog).empty() && active.recoverySeconds(1) == 1);

    Effects<int> e;
    e.landed(1,first,true);
    e.landed(2,first,true);
    e.advance(2.9,false);
    CHECK(e.multiplier(1)==1);
    e.landed(1, first, false);
    e.advance(10,true);
    CHECK(e.multiplier(2)==1);
    e.advance(.11,false);
    CHECK(e.multiplier(2)*10==40 && e.multiplier(1)==1);
    e.landed(2,first,true);
    CHECK(e.multiplier(2)==1);
    e.advance(3,false);
    CHECK(e.multiplier(2)==1 && e.multiplier(1)==4);
    e.forget(1);
    CHECK(e.multiplier(1)==1);
    e.landed(1,active,true);
    e.advance(3,false);
    CHECK(e.multiplier(1)==1);
    e.clear();
    Effects<int> exact;
    exact.landed(3,first,true);
    exact.advance(3,false);
    CHECK(exact.multiplier(3)==4 && exact.multiplier(3,true)==1);
    int visible=0;
    exact.visit([&](int id,const std::string& kind,double age,bool ready){
        if(id==3 && kind=="radiant" && ready && age==3) ++visible;
    });
    CHECK(visible==1);
    exact.landed(3,first,true);
    CHECK(exact.empty());
    exact.clear();
    CHECK(exact.multiplier(3)==1);
    for (auto kind : {"ember","umbral"}) {
        first.affinity=kind;
        e.landed(1,first,true);
        const double factor = first.affinity=="ember" ? 1.25 : .75;
        CHECK(e.multiplier(1)==factor && e.multiplier(1,true)==factor);
        e.advance(3.9,false);
        e.advance(8,true);
        CHECK(!e.empty());
        e.landed(1,first,true);
        e.advance(.11,false);
        CHECK(!e.empty());
        e.advance(3.89,false);
        CHECK(e.empty());
        CHECK(e.multiplier(1)==1);
    }
    std::cout << "Genesis loadout and effect tests passed\n";
}
