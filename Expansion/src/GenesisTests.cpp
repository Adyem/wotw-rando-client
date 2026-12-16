#include "Generator.h"
#include "Elemental.h"
#include "Seed.h"
#include <thread>
#include "Campaign.h"
#include "Forge.h"
#include "LightGrant.h"
#include "WorldSlot.h"
#include "Progress.h"
#include "Genesis.h"
#include "ReviewPlan.h"
#include "Regen.h"
#include <cmath>
#include <fstream>
#include <iostream>
using namespace genesis;
#define CHECK(test) do { if (!(test)) { std::cerr << "Failed at " << __LINE__ << ": " #test << '\n'; return 1; } } while (false)

int main(int argc, char** argv) {
    if(argc==3 && std::string(argv[1])=="--list-worlds"){
        for(int i=0;i<10;i++)std::cout<<i+1<<"  "<<worldLabel(inspectSlot(argv[2],i))<<"\n";
        return 0;
    }
    {
        namespace fs=std::filesystem;
        auto root=fs::temp_directory_path()/std::format("Genesis-slots-{}",std::chrono::steady_clock::now().time_since_epoch().count());
        CHECK(fs::create_directory(root));
        auto standard=root/"SandboxSaves";
        auto random=root/"Worlds"/"4";
        fs::create_directories(standard);
        fs::create_directories(random/"SandboxSaves");
        auto file="saveFile4.uberstate";
        CHECK(inspectSlot(root,4)==WorldKind::Empty);
        std::ofstream(standard/file,std::ios::binary).write("\x0c\0\0\0\x2d\0\0\0",8);
        CHECK(inspectSlot(root,4)==WorldKind::Standard);
        std::ofstream(random/"SandboxSaves"/file,std::ios::binary).write("\1\0\0\0\1\0\0\0",8);
        CHECK(inspectSlot(root,4)==WorldKind::Conflict);
        fs::remove(standard/file);
        CHECK(inspectSlot(root,4)==WorldKind::Invalid);
        std::ofstream(random/"campaign.json")<<"{\"slot\":4}";
        CHECK(inspectSlot(root,4)==WorldKind::Randomized);
        std::ofstream(random/"SandboxSaves"/file)<<"bad";
        CHECK(inspectSlot(root,4)==WorldKind::Invalid);
        fs::remove_all(root);
    }
    if(argc==3 && std::string(argv[1])=="--check-save"){
        auto data=Json::parse(std::ifstream(argv[2]));
        Talents t;Forge f;SeedValue seed;
        CHECK(decodeProgress(data,t,f,seed));
        auto snapshot=encodeProgress(t,f,seed);
        if(t.shrines.empty())t.shrines.insert("test-only");
        for(size_t n=0;n<=t.shrines.size();n++)CHECK(t.nextBuild() && t.valid());
        t.shrines.erase("test-only");
        CHECK(snapshot==encodeProgress(t,f,seed));
        Talents restored;Forge gear;SeedValue copy;
        CHECK(decodeProgress(Json::parse(snapshot.dump()),restored,gear,copy));
        CHECK(snapshot==encodeProgress(restored,gear,copy));
        std::cout<<"Read-only progress check passed, schema "<<data.at("schema")<<" to 6\n";
        return 0;
    }
    if(argc==2 && std::string(argv[1])=="--seed-test"){
        Campaign c;c.shuffle=true;c.seed=12345;
        std::set<std::string> valid;
        const auto& groups=spawnRegions();
        for(size_t i=1;i<groups.size();i++)for(const auto& name:groups[i].locations)CHECK(valid.insert(name).second);
        std::cout<<valid.size()<<" spawn locations in "<<groups.size()-1<<" regions"<<std::endl;
        CHECK(valid.size()==302 && !valid.contains("DenShrine") && !valid.contains("TwillenShop"));
        for(auto name:spawns)CHECK(valid.contains(name) || std::string(name)=="Random" || std::string(name)=="FullyRandom");
        for(int i=0;i<20;i++){
            if(i>=3){
                c=Campaign{};c.shuffle=true;c.seed=12345;
                c.talents=i!=3 && i!=4;
                c.elements=i!=3 && i!=5;
                if(i==6){c.logic=2;c.header[12]=true;c.header[14]=true;}
                if(i==7){c.logic=3;c.header[10]=true;CHECK(c.applyPreset(0));CHECK(c.values[8]==4 && c.values[9]==2);}
            }
            if(i>=8 && i<14){CHECK(c.applyPreset(i-8));}
            if(i==14){CHECK(c.applyPreset(2));c.selectSpawn("MarshSpawn.OpherBarrier");}
            if(i==15 || i==16){
                CHECK(c.applyPreset(6) && c.spawnSupport());
                c.logic=i==15?0:1;
                c.selectSpawn(i==15?"HowlsDen.Teleporter":"WestHollow.RockPuzzle");
            }
            if(i==2){c.difficulty=2;c.seed=56789;c.logic=1;c.wisps=true;c.trees=true;c.trick[0]=true;c.trick[1]=true;c.doors=true;c.header[1]=true;c.values[0]=0;c.disableFilter=true;}
            if(i>=17)c.textSeed=i==19?"-00 Nibel":"00 Nibel";
            if(i==1){
                c.page=6;c.option=0;c.configure(1);
                c.turnPage(1);c.configure(-1);
            }
            Generator job;
            CHECK(job.start(c,std::format("seed-check-{}",i)));
            std::string status;
            do{std::this_thread::sleep_for(std::chrono::milliseconds(100));status=job.poll();}while(status.empty());
            std::cout<<status<<std::endl;CHECK(status=="ready");
            auto preferences=Json::parse(std::ifstream(job.directory/"settings.json"));
            CHECK(preferences==clientPreferences(c));
            if(i==1)CHECK(preferences["Flags"]["EnableMinimap"]==true && preferences["Values"]["CameraShakeIntensity"]==.95);
            auto raw=Json::parse(std::ifstream(job.directory/"generator.json")).at("seedFiles").at(0).get<std::string>();
            auto config=Json::parse(raw.substr(raw.rfind("// Config: ")+11));
            CHECK(config.at("seed")==c.seedValue());
            auto world=config.at("worldSettings").at(0);
            CHECK(world.at("spawn")==c.spawnName() && world.at("difficulty")==logicNames[c.logic]);
            if(i==9)CHECK(world.at("tricks").size()==31);
            if(i==10 || i==14)CHECK(c.logic==1 && c.header[1] && c.header[14]);
            if(i==11)CHECK(c.logic==0 && c.header[39] && c.header[22]);
            if(i==12)CHECK(c.header[1] && c.header[19]);
            if(i==13)CHECK(c.spawn==1 && c.header[0]);
            auto result=adaptSeed(c,raw);
            CHECK(result.text==raw);
            CHECK(result.rewards.size()==size_t((c.talents?27:0)+(c.elements?variantCount:0)));
            if(c.talents){
                CHECK(raw.find("!!remove 3|2")!=std::string::npos);
                bool rejected=false;
                try{adaptSeed(c,raw+"\n21786|1|3|2\n");}catch(const std::runtime_error&){rejected=true;}
                CHECK(rejected);
            }
        }
        CHECK(Json::parse(std::ifstream("seed-check-0/rewards.json"))==Json::parse(std::ifstream("seed-check-1/rewards.json")));
        CHECK(Json::parse(std::ifstream("seed-check-0/rewards.json"))!=Json::parse(std::ifstream("seed-check-2/rewards.json")));
        CHECK(Json::parse(std::ifstream("seed-check-17/rewards.json"))==Json::parse(std::ifstream("seed-check-18/rewards.json")));
        CHECK(Json::parse(std::ifstream("seed-check-17/rewards.json"))!=Json::parse(std::ifstream("seed-check-19/rewards.json")));
        return 0;
    }
    SeedEditor editor;
    editor.begin("12345");editor.type('0');editor.move(0,1);editor.type(editor.keys[editor.pos]);
    CHECK(editor.draft=="0A");editor.erase();CHECK(editor.draft=="0");
    CHECK(!editor.valid(" ") && !editor.valid("Test ") && !editor.valid("a\nb") && !editor.valid(std::string(33,'a')));
    SeedValue originalSeed,loadedSeed;
    originalSeed.textSeed="00 Nibel";loadSeed(loadedSeed,savedSeed(originalSeed));CHECK(loadedSeed.seedValue()=="00 Nibel");
    loadSeed(loadedSeed,12345);CHECK(loadedSeed.seedValue()=="12345" && savedSeed(loadedSeed).is_number_integer());
    for(int i=0;i<35;i++){
        auto take=review::takes[i];
        if(i<24){
            CHECK(take.affinity==i%4 && take.air==(i>=12) && take.strikes==1+2*((i/4)%3));
            CHECK(!review::press(take,take.strikes,5));
            CHECK(review::press(take,take.strikes-1,review::duration(take)-1));
        }else if(i<31) CHECK(take.recovery==i-25);
        else CHECK(take.enemy && take.affinity==i-31);
    }
    // Every occupancy pattern, including wraparound and the last free slot.
    for(int current=0;current<10;current++)for(unsigned mask=0;mask<1024;mask++){
        auto busy=[&](int slot){return mask&(1u<<slot);};
        int found=nextFreeSlot(current,busy);
        if(found<0){CHECK((mask|(1u<<current))==1023);continue;}
        CHECK(found<10 && found!=current && !busy(found));
        for(int i=(current+1)%10;i!=found;i=(i+1)%10)CHECK(busy(i));
    }
    for(int slot=0;slot<10;slot++)CHECK(parseReturnSlot(std::to_string(slot))==slot);
    for(auto invalid:{"","-1","/","10","0 ","01","1\n","return:0"})CHECK(parseReturnSlot(invalid)==-1);
    Campaign prefs;
    auto defaults=clientPreferences(prefs);
    CHECK(defaults.at("Flags").size()==19 && defaults.at("Values").size()==3);
    CHECK(defaults["Flags"]["DisableAutoaim"]==false && defaults["Flags"]["DisableShowSecrets"]==false);
    auto originalArgs=arguments(prefs);
    prefs.page=1;prefs.turnPage(-1);
    CHECK(prefs.page==7 && prefs.count()==10);
    for(int page:{7,6}){
        prefs.page=page;
        for(int i=0;i<prefs.count();i++){
            prefs.option=i;
            const auto& item=page==7?playOptions[i]:mapOptions[i];
            int d=item.initial==item.max?-1:1;
            prefs.configure(d);
            auto settings=clientPreferences(prefs);
            auto section=item.max==1?"Flags":"Values";
            CHECK(settings.at(section).at(item.key)!=defaults.at(section).at(item.key));
            CHECK(arguments(prefs)==originalArgs);
            prefs.configure(-d);CHECK(clientPreferences(prefs)==defaults);
        }
    }
    prefs.option=2;prefs.disableFilter=true;prefs.configure(1);
    CHECK(clientPreferences(prefs)["Flags"]["SelectInLogicFilterByDefault"]==false && prefs.mapValues[2]==1);
    prefs.turnPage(1);prefs.turnPage(1);CHECK(prefs.page==1 && prefs.option==0);
    {
        Campaign warning;
        warning.header[22]=true;warning.quests=true;
        CHECK(!*warning.setupWarning());
        warning.shuffle=true;CHECK(*warning.setupWarning());
        warning.quests=false;CHECK(!*warning.setupWarning());
        warning.header[30]=true;CHECK(*warning.setupWarning());
        warning.header[30]=false;warning.header[15]=true;
        CHECK(!*warning.setupWarning());
        warning.values[warning.parameterIndex(0)]=2;
        CHECK(*warning.setupWarning());
        warning.values[warning.parameterIndex(0)]=3;
        CHECK(!*warning.setupWarning());
        warning.header[16]=true;CHECK(*warning.setupWarning());
    }
    {
        LightGrant grant;
        CHECK(grant.amount()==1000);
        for(int expected:{10000,100000,1000,1000}){
            grant.move(1);CHECK(grant.amount()==expected);
        }
        grant.move(-1);
        CHECK(grant.isCustom());
        grant.editing=true;
        grant.move(1);CHECK(grant.digit==0);
        grant.change(-1);CHECK(grant.amount()==901000);
        grant.change(1);grant.move(1);grant.move(1);grant.change(-1);
        CHECK(!grant.canAdd(0));
        grant.move(1);grant.move(1);grant.move(1);grant.change(1);
        CHECK(grant.amount()==1 && grant.canAdd(0));
        CHECK(!grant.canAdd((std::numeric_limits<int>::max)()));
        CHECK(grant.canAdd((std::numeric_limits<int>::max)()-1));
    }
    {
        Json metadata={{"slot",7}};
        CHECK(worldRewardVersion(metadata,7)==1);
        CHECK(!worldRewardVersion(metadata,0));
        for(int version=1;version<=3;version++){
            metadata["rewardVersion"]=version;
            CHECK(worldRewardVersion(metadata,7)==version);
        }
        for(auto invalid:Json::array({0,-1,4,2.5,"3",false,nullptr})){
            metadata["rewardVersion"]=invalid;
            CHECK(!worldRewardVersion(metadata,7));
        }
        CHECK(!worldRewardVersion(Json{{"slot",10}},10));
        CHECK(!worldRewardVersion(Json{{"slot",-1}},-1));
        CHECK(!worldRewardVersion(Json{{"slot","7"}},7));
        CHECK(!worldRewardVersion(Json::object(),0));
    }
    Campaign setup;
    setup.row=3;setup.move(1);CHECK(setup.row==7);
    setup.row=1;setup.adjust(1);CHECK(setup.shuffle);
    setup.row=0;setup.adjust(-1);CHECK(setup.difficulty==0);
    for(int page=1;page<=4;page++){
        setup.page=page;
        for(int i=0;i<setup.count();i++){setup.option=i;setup.configure(1);}
    }
    CHECK(setup.logic==1 && setup.doors && setup.trick.back() && setup.header.back() && setup.count()==8);
    setup.page=5;CHECK(setup.count()==71);
    for(int i=0;i<setup.count();i++){
        setup.option=i;CHECK(setup.parameterIndex(i)==i);
        setup.configure(1);CHECK(setup.values[i]!=parameters[i].initial);
    }
    CHECK(parameters[0].header==1 && parameters[0].initial==1);
    setup.editing=true;setup.seed=0;setup.adjust(-1);CHECK(setup.seed==900000000);
    setup.digit=8;setup.adjust(1);CHECK(setup.seed==900000001);
    Forge forge;
    CHECK(forge.valid() && Forge::lesson(8)==0 && Forge::lesson(7)==450);
    for(int w=0;w<5;w++){
        CHECK(forge.quote(w,0,false,0,0,false)==Forge::Equip);
        for(int i=1;i<=variants(w);i++){
            int ore=Forge::discoveries(i),cost=Forge::price(i);
            CHECK(!forge.unlocked(w,i));
            CHECK(forge.quote(w,i,false,ore,cost,true)==Forge::NeedsWeapon);
            CHECK(forge.quote(w,i,true,ore,cost,false)==Forge::Locked);
            CHECK(forge.quote(w,i,true,ore,cost-1,true)==Forge::TooPoor);
            if(ore) CHECK(forge.quote(w,i,true,ore-1,cost,true)==Forge::NeedsOre);
            forge.randomized=true;
            CHECK(forge.quote(w,i,true,ore,cost,true)==Forge::Locked);
            forge.randomized=false;
            CHECK(forge.quote(w,i,true,ore,cost,true)==Forge::Purchase);
            forge.grant(w,i);forge.equipped[w]=i;
            CHECK(forge.valid() && forge.quote(w,i,true,0,0,false)==Forge::Equip);
        }
    }
    CHECK(forge.owned==0x1fffff);
    forge.equipped[0]=6;CHECK(!forge.valid());
    CHECK(Forge::bit(0,5)==(1u<<20) && !Forge::bit(1,5));
    CHECK(rewardName(47)=="Tempest Fang" && rewardName(30)=="Storm Edge");
    using Choice=Talents::Choice;
    Talents preview;
    preview.enabled=true;
    CHECK(preview.choice(0,0)==Choice::Shared && preview.choice(7,0)==Choice::Exploration);
    CHECK(preview.choice(0,4)==Choice::Prerequisite);
    for(int id=0;id<22;++id)preview.pickups.insert(id);
    for(unsigned mask=0;mask<=0x7fff;mask++){
        if(!Talents::valid_tree(mask))continue;
        preview.selected[0]=mask;
        for(int i=0;i<15;i++){
            auto action=preview.choice(0,i);
            bool allowed=Talents::valid_tree(mask^(1u<<i));
            CHECK((action==Choice::Buy || action==Choice::Refund)==allowed);
            CHECK(preview.hint(0,i)[0]);
            CHECK(preview.toggle(0,i)==allowed);
            CHECK(preview.selected[0]==(allowed?(mask^(1u<<i)):mask));
            preview.selected[0]=mask;
        }
    }
    preview.selected[0]=0x1111;
    CHECK(preview.choice(0,13)==Choice::Capstone && preview.choice(0,4)==Choice::Dependent);
    preview.selected[0]|=2;
    CHECK(preview.choice(0,2)==Choice::Full);
    Talents points;
    points.enabled=true;
    CHECK(!points.toggle(0,0));
    for(int id=0;id<22;++id)points.pickups.insert(id);
    points.upgrades=255;
    CHECK(!points.nextBuild());
    CHECK(points.unspent()==22 && !points.toggle(0,4));
    for(int i=0;i<5;i++){
        for(int node:{0,4,8,12})CHECK(points.toggle(i,node));
        CHECK(!points.toggle(i,13) && !points.toggle(i,4));
        if(i<2)CHECK(points.toggle(i,1) && !points.toggle(i,2));
    }
    CHECK(points.unspent()==0 && points.valid());
    CHECK(!points.toggle(7,0));
    points.discoveries={"a","b","c"};
    CHECK(points.toggle(7,0) && !points.toggle(7,1) && points.unspent()==0);
    CHECK(points.pickupRange(3)==3 && points.toggle(7,0) && points.toggle(7,1));
    CHECK(points.pickupRange(3)==6 && points.unspent()==0);
    points.enabled=false;
    CHECK(points.pickupRange(3)==3);
    points.enabled=true;
    CHECK(points.toggle(7,1) && points.pickupRange(3)==3 && points.toggle(7,0));
    points.shrines={"one","two","three","four","five"};
    CHECK(points.unspent()==0 && points.seekerFree()==0 && points.budget()==22);
    CHECK(!points.toggle(6,0));
    auto initial=points.selected;
    for(int i=1;i<=5;i++){
        CHECK(points.nextBuild() && points.profile==i && points.unspent()==22);
        CHECK(points.toggle(6,0) && points.unspent()==21 && points.has(7,0) && points.valid());
    }
    CHECK(points.nextBuild() && points.profile==0 && points.selected==initial && points.valid());
    CHECK(points.contact(0,{.3f},false).energy>=.1f);
    points.upgrades=0;
    CHECK(points.contact(0,{.3f},false).stun>.25f);
    CHECK(points.contact(1,{},false).stun>.4f);
    CHECK(points.contact(2,{},false).force==2);
    CHECK(points.contact(3,{},false).life==1.5f);
    CHECK(points.contact(4,{},false).energy==.2f);
    for(int i=0;i<=Talents::trees;i++)for(int n=0;n<(i==7?4:Talents::choices);n++){
        const auto talent=node(i,n);
        CHECK(*talent.name && *talent.tip);
        std::string tip=talent.tip;
        CHECK(std::count(tip.begin(),tip.end(),'\n')<=1);
        if(i==6 && n>=12)CHECK(tip.find("damage")!=std::string::npos && tip.find("2s")!=std::string::npos);
    }
    {
        Talents old;Forge gear;SeedValue seed;
        old.enabled=true;old.shrines={"arena"};old.discoveries={"1","2","3"};
        old.pickups={8,18}; old.selected[7]=2; old.selected[6]=17;
        old.builds[1][4]=17;
        auto legacy=encodeProgress(old,gear,seed);
        legacy["schema"]=5;
        legacy["trees"].get_ref<Json::array_t&>().resize(8);
        for(auto& row:legacy["builds"])row.get_ref<Json::array_t&>().resize(7);
        Talents migrated;
        CHECK(decodeProgress(legacy,migrated,gear,seed));
        CHECK(migrated.selected==old.selected && migrated.builds==old.builds);
        CHECK(migrated.nextBuild() && migrated.has(4,4) && migrated.has(7,1) && migrated.unspent()==0);
        auto before=encodeProgress(migrated,gear,seed);
        legacy["builds"][1].erase(0);
        CHECK(!decodeProgress(legacy,migrated,gear,seed) && before==encodeProgress(migrated,gear,seed));
    }
    {
        Talents seekerProgress;seekerProgress.enabled=true;
        seekerProgress.discoveries={"-501/-4340"};
        CHECK(seekerProgress.syncOre(0)==0 && seekerProgress.syncOre(1)==0);
        CHECK(seekerProgress.syncOre(3)==2 && seekerProgress.seekerFree()==1);
        CHECK(seekerProgress.toggle(7,1) && seekerProgress.seekerFree()==0);
        CHECK(seekerProgress.syncOre(1)==0 && seekerProgress.syncOre(3)==0);
        CHECK(seekerProgress.syncOre(12)==9 && seekerProgress.seekerFree()==3);
        CHECK(seekerProgress.syncOre(13)==1 && seekerProgress.seekerFree()==3);
        CHECK(seekerProgress.syncOre(-1)==0 && seekerProgress.syncOre(2147483647)==0);
        CHECK(seekerProgress.valid() && seekerProgress.unspent()==0);
    }
    TreeSelector selector;
    CHECK(selector.move(0,-1)==12 && selector.move(12,1)==0);
    selector.top=true;
    CHECK(selector.move(0,1)==13 && selector.move(13,1)==14);
    selector.top=false;
    CHECK(selector.move(14,1)==8 && selector.move(8,1)==10);
    selector.top=true;
    CHECK(selector.move(10,1)==7 && selector.move(7,-1)==10);
    Talents branches;
    branches.enabled=true;
    branches.pickups=points.pickups;
    branches.shrines={"arena"};
    CHECK(branches.toggle(13,3) && std::abs(branches.incoming()-.85f)<.001f);
    CHECK(branches.toggle(13,3) && branches.incoming()==1);
    int current=12;
    for(int branch:branchOrder){
        CHECK(branch==current && adjacentBranch(adjacentBranch(branch,1),-1)==branch);
        current=adjacentBranch(current,1);
        if(branch!=7)CHECK(branches.toggle(branch,0));
    }
    CHECK(current==12 && branches.unspent()==8);
    CHECK(Talents::trees*Talents::choices==210);
    CHECK(branches.allocated(0)==6 && branches.allocated(1)==2 && branches.allocated(2)==6);
    CHECK(branches.allocated(3)==0 && branches.branchCount(3)==1);
    branches.discoveries={"one","two","three"};
    CHECK(branches.toggle(7,0) && branches.allocated(3)==1 && branches.unspent()==8);
    auto activeTrees=branches.selected;
    CHECK(branches.nextBuild() && branches.unspent()==22 && branches.allocated(3)==1);
    CHECK(branches.nextBuild() && branches.selected==activeTrees);
    for(int branch=8;branch<=11;branch++){
        CHECK(branches.toggle(branch,5));
        CHECK(branches.motionGuard(branch,.5f)==.1f && branches.motionGuard(branch,1.1f)==0);
        auto hit=branches.motionHit(branch,.4f,{0,6,true});
        CHECK(hit.power>1 || hit.force>1);
        CHECK(branches.motionHit(branch,2.1f,{}).power==1);
    }
    Response broad;
    branches.generalHit(broad,{0,1,true},false);
    CHECK(broad.power>1.1f && branches.pickupRange(4)==5);
    CHECK(branches.contact(0,{},false).force==1 && branches.toggle(0,1));
    CHECK(branches.contact(0,{},false).force>1.14f && branches.incoming()==1);
    for(auto lesson:lessons)CHECK(std::string(lesson.tip).find('\n')==std::string::npos);
    Regen castCheck;
    CHECK(castCheck.start());
    int grants=0;
    for(int i=0;i<350;i++){
        auto prev=castCheck.phase;
        castCheck.advance(.02,false,20);
        if(castCheck.releasedFrom(prev))++grants;
    }
    CHECK(grants==1);
    castCheck.kind=Regen::Radiant;
    CHECK(castCheck.start() && !castCheck.fullRadiant(3.9) && castCheck.fullRadiant(4));
    castCheck.advance(.2,false,20);
    CHECK(!castCheck.releasedFrom(Regen::Casting));
    Effects<int> linger;
    linger.hit(7,Weapon::Edge,Ember,true);
    linger.advance(4.5,false);CHECK(linger.multiplier(7)>1);
    linger.advance(.51,false);CHECK(linger.empty());
    points.enabled=false;
    CHECK(points.contact(0,{},true).power==1);
    ArrowRule plain{},charged{true};
    CHECK(plain.contact(Ember)==Original && charged.contact(Ember)==Ember && charged.contact(Ember)==Original);
    for(auto w:{Weapon::Arc,Weapon::Hammer,Weapon::Sentry,Weapon::Spike}){
        auto crystal=Field::make(w,Frost,5,7,0);
        CHECK(!crystal.advance(0) && !crystal.advance(crystal.delay-.1f));
        CHECK(crystal.advance(.1f) && !crystal.advance(.01f));
        CHECK(crystal.touches(5+crystal.radius+.2f,7,.25f,.2f) && !crystal.touches(5,15,0,0));
    }
    CHECK(Field::make(Weapon::Spike,Frost,0,0,0).radius>Field::make(Weapon::Arc,Frost,0,0,0).radius);
    auto gust=Field::make(Weapon::Edge,Wind,0,0,0,-1,0);
    CHECK(!gust.advance(.2f) && gust.x<-4 && gust.advance(.2f) && gust.x<-9);
    for(auto caster:{Weapon::Hammer,Weapon::Edge,Weapon::Arc}){
        for(int w=0;w<int(Weapon::Count);++w)for(int slot=0;slot<=variants(w);++slot){
            Effects<int> mixed;
            mixed.hit(1,caster,Radiant);
            mixed.hit(2,caster,Radiant);
            auto element=weapons[w][slot].element;
            mixed.advance(2.99,false);
            mixed.hit(1,Weapon(w),element);
            mixed.advance(.02,false);
            CHECK(!mixed.ready(1) && mixed.ready(2));
            mixed.advance(2.97,false);
            CHECK(!mixed.ready(1));
            mixed.advance(.01,false);
            CHECK(mixed.ready(1) && mixed.hammerBurst(1)==(caster==Weapon::Hammer));
            CHECK(mixed.sealFactor(1)==(caster==Weapon::Hammer?2.5:4.));
            mixed.hit(1,Weapon::Edge,Original);
            CHECK(!mixed.sealed(1) && mixed.ready(2));
        }
    }
    Effects<int> coexist;
    coexist.hit(1,Weapon::Hammer,Radiant);
    coexist.advance(1,false);
    coexist.hit(1,Weapon::Edge,Ember);
    coexist.advance(3,false);
    CHECK(coexist.hammerBurst(1) && coexist.multiplier(1)==3.125 && coexist.multiplier(1,true)==1.25);
    coexist.hit(1,Weapon::Spike,Umbral);
    CHECK(!coexist.sealed(1) && coexist.multiplier(1)==.75);
    coexist.hit(1,Weapon::Edge,Radiant);
    coexist.advance(2.9,false);
    coexist.debuff(1,Ember);
    coexist.advance(.1,false);
    CHECK(coexist.ready(1));
    coexist.forget(1);CHECK(coexist.empty());
    Effects<int> hammer;
    hammer.hit(1,Weapon::Hammer,Radiant);hammer.advance(2,false);hammer.hit(1,Weapon::Edge,Original);
    hammer.advance(2,false);CHECK(!hammer.ready(1));hammer.advance(1,false);CHECK(hammer.multiplier(1)==2.5);
    hammer.hit(1,Weapon::Edge,Original);CHECK(hammer.empty());
    for(auto weapon:{Weapon::Hammer,Weapon::Edge,Weapon::Arc}){
        Effects<int> marks;
        marks.hit(7,weapon,Radiant,true);
        marks.advance(2.6,false);
        CHECK(!marks.resolveSeal(7));
        marks.advance(2.6,false);
        CHECK(!marks.ready(7) && !marks.hammerBurst(7));
        marks.advance(.05,false);
        CHECK(marks.ready(7) && marks.hammerBurst(7)==(weapon==Weapon::Hammer));
        CHECK(marks.resolveSeal(7) && !marks.resolveSeal(7) && marks.empty());
        marks.hit(7,weapon,Ember,true);
        marks.advance(4.5,false);
        CHECK(!marks.resolveSeal(7) && marks.remaining(7)>.49 && marks.multiplier(7)==1.25);
        marks.advance(.5,false);
        CHECK(marks.remaining(7)==0 && marks.empty());
    }
    auto ice=Field::make(Weapon::Arc,Frost,0,0,0,1,0,true);
    CHECK(ice.chillDuration()==2.5f && ice.delay==Field::make(Weapon::Arc,Frost,0,0,0).delay);
    auto breeze=Field::make(Weapon::Edge,Wind,0,0,0,1,0,true);
    CHECK(breeze.delay==.5f && breeze.dx==23.f);
    Arsenal support;
    support.select(Weapon::Sentry,4);support.select(Weapon::Spike,3);
    support.landed(Weapon::Spike,true);
    CHECK(std::abs(support.remaining-2.8)<.00001);
    support.landed(Weapon::Spike,true);
    CHECK(std::abs(support.remaining-2.8)<.00001);
    for(int i=0;i<80;i++){
        support.shot(true);support.landed(Weapon::Sentry,true);support.advance(.1);
    }
    CHECK(!support.tempo && !support.remaining);
    Arsenal gear;
    gear.select(Weapon::Sentry,4);gear.select(Weapon::Spike,3);
    gear.shot();gear.advance(.1);CHECK(!gear.tempo);
    gear.landed(Weapon::Spike);gear.shot();gear.advance(.4);CHECK(gear.remaining>2.2 && gear.tempo>0 && gear.tempo<1);
    auto firstThrow=gear.tempo;
    gear.landed(Weapon::Spike);CHECK(gear.tempo==firstThrow);
    for(int i=1;i<6;++i){gear.spikeLanded=false;gear.landed(Weapon::Spike);}
    CHECK(gear.rate(Weapon::Spike)>1.53f);
    gear.advance(3);CHECK(!gear.tempo);
    for(int w=0;w<int(Weapon::Count);++w){
        auto weapon=Weapon(w);
        std::set<Affinity> seen;
        for(int i=1;i<=variants(w);i++){
            gear.select(weapon,i);
            const auto a=gear.get(weapon).element;
            CHECK(a!=Original && seen.insert(a).second);
            Effects<int> target;
            target.hit(4,weapon,a);
            if(a==Ember && weapon==Weapon::Sentry){
                CHECK(target.empty());target.hit(4,weapon,a);
            }
            if(a==Ember) CHECK(target.multiplier(4,true)==1.25);
            if(a==Umbral) CHECK(target.multiplier(4)==.75);
            if(a==Frost)CHECK(target.empty());
            if(a==Radiant){target.advance(3,false);CHECK(target.multiplier(4)==(weapon==Weapon::Hammer?2.5:4.));}
            if(a==Storm){
                gear.landed(weapon);
                CHECK((gear.damage(weapon)>1)==(weapon==Weapon::Edge));
                CHECK((gear.rate(weapon)>1)==(weapon==Weapon::Spike || weapon==Weapon::Hammer));
                gear.advance(3);CHECK(gear.damage(weapon)==1 && gear.rate(weapon)==1);
            }
        }
        CHECK(seen.size()==size_t(variants(w)));
    }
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

    CHECK(sealPulse(2.99f)==0 && sealPulse(3.f)==0);
    CHECK(sealPulse(3.08f)>.99f && sealPulse(3.18f)>.49f);
    CHECK(sealPulse(3.28f)==0 && sealPulse(9.f)==0);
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
    CHECK(Regen::presetLife(90)==22.5f && Regen::presetEnergy(9)==9);
    CHECK(Regen::presetLife(1)==1 && Regen::presetEnergy(3)==3);
    for(int i=0;i<Regen::Count;i++){
        Regen queued;
        queued.kind=Regen::Element(i);
        queued.start(true);
        queued.advance(1.1,false,100);
        CHECK(queued.kind==i);
        if(i==Regen::Radiant){
            CHECK(queued.phase==Regen::Casting && !queued.heal);
            queued.advance(2.91,false,100);
            CHECK(queued.heal==25 && queued.phase==Regen::Release);
        } else CHECK(queued.phase==Regen::Aura);
        // A second press restarts every variant while its previous benefit is active.
        CHECK(queued.start() && queued.phase==Regen::Casting && !queued.autoCharge);
        CHECK(!queued.heal && !queued.gain && !queued.shield && queued.age==0);
        queued.advance(.25,true,100);
        CHECK(!queued.start() && queued.age==.25);
        queued.reset();
        CHECK(!queued.autoCharge && queued.kind==i);
    }
    Regen channel;channel.kind=Regen::Radiant;channel.start();channel.advance(1,true,100);
    double faint=channel.intensity();channel.advance(2,true,100);CHECK(channel.intensity()>faint);
    channel.interrupt();CHECK(!channel.heal);
    Regen chargedAction;chargedAction.kind=Regen::Lightning;chargedAction.start();chargedAction.advance(1.1,false,100);
    chargedAction.action();chargedAction.action();CHECK(chargedAction.gain==.08);
    chargedAction.advance(1.5,false,100);chargedAction.action();CHECK(chargedAction.gain==.08);
    Regen r;
    r.start();
    for(int i=0;i<360;i++) r.advance(1./60,false,100);
    CHECK(std::abs(r.heal-40)<.001 && std::abs(r.gain-1)<.001);
    r.reset(); r.cycle(); r.start();
    r.advance(.9,false,100); CHECK(!r.heal && r.phase==Regen::Idle);
    r.start(); r.advance(1,false,100); CHECK(r.heal==10);
    r.reset(); r.start(); r.advance(2.5,false,100); CHECK(r.heal==17.5);
    r.reset(); r.start(); r.advance(3,true,100); r.interrupt(); CHECK(!r.heal && r.phase==Regen::Idle);
    r.start(); r.advance(4,true,100); CHECK(r.heal==25);
    r.reset(); r.cycle(); r.start(); r.advance(1,false,100);
    CHECK(r.absorb(6)==0 && r.absorb(8)==4 && r.absorb(2)==2);
    r.reset(); r.cycle(); r.start(); r.advance(1.4,false,100);
    CHECK(!r.gain); r.hit(); r.hit(); CHECK(r.gain==.2);
    r.advance(1.4,false,100); r.hit(); CHECK(r.gain==.4);
    r.advance(1.5,false,100); r.hit(); CHECK(r.gain==.4 && r.phase==Regen::Release);
    r.reset(); r.cycle(); r.start(); r.advance(.7,false,100);
    CHECK(r.phase==Regen::Aura);
    r.reset(); r.cycle(); r.start(); r.advance(.7,false,100);
    CHECK(r.phase==Regen::Casting);
    r.advance(6,false,100); CHECK(std::abs(r.gain-1)<.001 && !r.heal);
    std::cout << "Genesis loadout and effect tests passed\n";
}
