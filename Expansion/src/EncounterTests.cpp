#include "Generator.h"
#include "EncounterLogic.h"
#include <iostream>
#include <fstream>
#include <thread>


using namespace genesis;
using namespace genesis::encounter;
namespace fs=std::filesystem;
#define VERIFY(x) do{if(!(x))throw std::runtime_error(std::string(#x)+" line "+std::to_string(__LINE__));}while(false)
static std::string readFile(fs::path p){
    std::ifstream in(p);
    if(!in)throw std::runtime_error(p.string());
    return {std::istreambuf_iterator<char>(in),{}};
}
static void verifyCalculations(){
    bool rejected=false;
    try{for_seed("areas",std::string(marker)+"{}");}catch(const std::exception&){rejected=true;}
    VERIFY(rejected);
    Rules r{{},0,false};
    VERIFY(compile("moki: Combat=Slug",r)=="moki: Combat=Slug");
    Planner planner{r,{}};
    Plan p;
    VERIFY(!planner.solve(Fight("Bat"),bit(Sword),p));
    VERIFY(!planner.solve(Fight("Hornbug"),bit(Bow),p));
    VERIFY(planner.solve(Fight("Hornbug"),bit(Grenade),p));
    VERIFY(p.waves[0].uses[Grenade]==4); // opener burns 9, then ceil(31/13)
    VERIFY(planner.solve(Fight("Hornbug"),bit(Grenade)|bit(Bow),p));
    VERIFY(p.waves[0].cost==12);
    VERIFY(planner.solve(Fight("2xSlug"),bit(Bow),p));
    VERIFY(p.waves[0].cost==8); // round up on each enemy
    VERIFY(planner.solve(Fight("Tentacle"),bit(Bow),p));
    VERIFY(p.waves[0].cost==10);
    VERIFY(planner.solve(Fight("Bat+Lizard"),bit(Sword)|bit(Bow),p));
    VERIFY(p.waves[0].cost==8);
    VERIFY(!planner.solve(Fight("Balloon"),bit(Shuriken),p));
    Planner gorlek{{{},1,false},{}};
    VERIFY(gorlek.solve(Fight("Balloon"),bit(Shuriken),p));
    Planner unsafe{{{},3,false},{}};
    VERIFY(unsafe.solve(Fight("Tentacle"),bit(Bow),p));
    VERIFY(p.waves[0].cost==5);
    VERIFY(unsafe.solve(Fight("Bat"),bit(Sword),p));
    for(auto id:{Skulls::Wrath,Skulls::Fury,Skulls::Colossus,Skulls::Hollow,Skulls::Famine})r.mods.toggle(id);
    r.mods.furyBonus=100;
    r.mods.colossusBonus=400;
    const std::string source="moki: Boss=165, Regenerate, Damage=45\nmoki: Regenerate, Damage=20, Combat=Slug\n"
        "moki: Damage=10\n  refill Energy=3\n  refill Full\n  moki: WaveDash\n";
    auto out=compile(source,r);
    VERIFY(out.find("Boss=825, Free, Damage=90")!=std::string::npos);
    VERIFY(out.find("Free, Damage=30, Combat=Slug")!=std::string::npos);
    VERIFY(out.find("moki: Damage=10")!=std::string::npos);
    VERIFY(out.find("Energy=1.5")!=std::string::npos && out.find("refill Full")!=std::string::npos);
    VERIFY(out.find("WaveDash")==std::string::npos);
    r.mods.toggle(Skulls::BloodPact);
    Planner pact{r,{}};
    VERIFY(pact.solve(Fight("Lizard"),bit(Bow),p));
    VERIFY(p.waves[0].cost==4);
    VERIFY(compile(source,r).find("Boss=825, Free, Damage=180")!=std::string::npos);
}
int main()try{
    verifyCalculations();
    auto root=_wgetenv(L"GENESIS_SEED_ROOT");
    auto base=readFile((root?fs::path(root):fs::path(_wgetenv(L"LOCALAPPDATA"))/"Programs"/"Ori and the Will of the Wisps Randomizer"/"randomizer")/"areas.wotw");
    for(int i=0;i<4;i++){
        Campaign c;c.shuffle=true;c.logic=i;c.seed=80001+i;
        c.skulls.toggle(Skulls::Titan);
        c.skulls.titanBonus=i==0?100:i==1?400:10;
        c.skulls.toggle(Skulls::Colossus);
        if(i==1 || i==3)c.skulls.toggle(Skulls::Famine);
        if(i==2){
            c.skulls.toggle(Skulls::Hollow);
            c.skulls.toggle(Skulls::Wrath);
            c.skulls.toggle(Skulls::Fury);
            c.skulls.wrathBonus=c.skulls.furyBonus=10;
        }
        if(i==3)c.skulls.toggle(Skulls::BloodPact);
        Generator job;
        auto folder=fs::path("encounter-"+std::to_string(i));
        VERIFY(job.start(c,folder));
        std::string status;
        do{std::this_thread::sleep_for(std::chrono::milliseconds(50));status=job.poll();}while(status.empty());
        if(status!="ready")throw std::runtime_error(status+" "+readFile(folder/"generator.log").substr(0,600));
        auto seed=readFile(folder/"world.wotwr");
        if(i==2)VERIFY(seed.find("|2|77\n")==std::string::npos);
        VERIFY(for_seed(base,seed)==readFile(folder/"genesis-areas.wotw"));
        VERIFY(for_seed(base,"Flags: test")==base);
        std::cout<<"World "<<i<<" passed\n";
    }
    return 0;
}catch(std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
