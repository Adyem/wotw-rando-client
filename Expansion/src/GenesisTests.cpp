#include "Generator.h"
#include "Seeker.h"
#include "CombatLock.h"
#include "StunLimit.h"
#include "WindRules.h"
#include "Shield.h"
#include "Elemental.h"
#include "Seed.h"
#include "ReviewPreferences.h"
#include "WorldPreferences.h"
#include "Checkout.h"
#include "ProjectileVariants.h"
#include <thread>
#include <cstdlib>
#include "Campaign.h"
#include "WorldTemplates.h"
#include "IconTint.h"
#include "Forge.h"
#include "LightGrant.h"
#include "WorldSlot.h"
#include "Progress.h"
#include "Genesis.h"
#include "ReviewPlan.h"
#include "Regen.h"
#include "HealthTrace.h"
#include <cmath>
#include <fstream>
#include <iostream>
using namespace genesis;
#define CHECK(test) do { if (!(test)) { std::cerr << "Failed at " << __LINE__ << ": " #test << '\n'; return 1; } } while (false)

namespace controllerTest {
    enum Button:unsigned { Up=1,Down=2,Left=4,Right=8,Accept=16,Back=32,Prev=64,Next=128 };
    Campaign campaign;
    SeedEditor seedEditor;
    struct Browser {std::vector<Campaign> history;void open(){}} browser;
    std::filesystem::path campaignRoot(){
        static auto folder=std::filesystem::temp_directory_path()/("GenesisMenu-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        return folder;
    }
    #include "SetupPanel.inl"
    int run(){
        std::filesystem::create_directory(campaignRoot());
        campaign.shuffle=true;campaign.textSeed="007";campaign.row=12;
        auto& menu=setupPanel;
        auto buttons=[&](std::initializer_list<unsigned> actions){for(auto key:actions)menu.input(key);};
        menu.open(2);buttons({Accept,Down,Right,Right,Down,Right});
        CHECK(menu.summary(campaign,2)=="4 needed / 7 placed");
        buttons({Back});
        CHECK(menu.mode==SetupPanel::Closed && menu.summary(campaign,2)=="4 needed / 7 placed");
        auto saved=templates::encode(campaign);
        menu.open(2);buttons({Down,Left,Left,Left,Left,Back});
        CHECK(*campaign.setupWarning() && menu.summary(campaign,2)=="4 needed / 3 placed");
        menu.open(2);buttons({Down,Right,Right,Right,Right,Back});
        CHECK(!*campaign.setupWarning() && templates::encode(campaign)==saved);
        menu.open(2);buttons({Accept,Down,Right,Back});
        CHECK(!campaign.header[15] && menu.mode==SetupPanel::Closed);
        menu.open(2);buttons({Accept,Back});
        CHECK(templates::encode(campaign)==saved);
        campaign.row=15;menu.open(5);buttons({Accept});CHECK(menu.naming);
        menu.finishName("Favorite");reset_setup_panel();
        menu.open(5);buttons({Down,Down,Right,Back});CHECK(templates::encode(campaign)==saved);
        buttons({Accept});
        CHECK(menu.mode==SetupPanel::Closed && !campaign.header[15] && campaign.seedValue()=="007");
        menu.open(5);buttons({Down,Accept});CHECK(templates::encode(campaign)==saved);
        campaign.shuffle=false;
        menu.open(5);buttons({Up,Accept});CHECK(templates::encode(campaign)==saved);
        menu.open(5);buttons({Up,Right,Down,Accept});CHECK(menu.naming);
        menu.finishName("Renamed");CHECK(menu.library.entries.contains("Renamed"));
        buttons({Right,Down,Down,Down,Accept,Back});CHECK(menu.library.entries.size()==1);
        buttons({Down,Down,Down,Accept,Down,Accept});CHECK(menu.library.entries.empty());
        menu.open(3);buttons({Accept,Accept,Back,Back});CHECK(campaign.header[4]);
        Campaign legacy;
        for(int h:{48,43,30,34})legacy.header[h]=true;
        auto displayed=menu.displayGoals(legacy);
        CHECK(displayed.wisps && displayed.trees && displayed.quests && displayed.relicChance==60);
        CHECK(menu.summary(legacy,1)=="4 enabled" && legacy.header[34]);
        campaign=legacy;menu.open(1);
        buttons({Accept,Down,Accept,Down,Accept,Down,Down,Right,Back});
        CHECK(!campaign.wisps && !campaign.trees && !campaign.quests && campaign.relicChance==61);
        for(int h:{48,43,30,34})CHECK(!campaign.header[h]);
        const bool wispsBefore=campaign.wisps;
        menu.open(1);buttons({Accept,Back});CHECK(campaign.wisps!=wispsBefore);
        std::filesystem::remove(menu.library.path);std::filesystem::remove(campaignRoot());
        return 0;
    }
}
static int healthLifecycleTests(){
    // Replay the observed spawn ordering using the saved run's bonuses.
    // A native spawn already includes difficulty. Never apply Hard twice.
    Skulls mods;
    mods.toggle(Skulls::Titan);mods.titanBonus=100;
    mods.toggle(Skulls::Colossus);mods.colossusBonus=200;
    using Health=SkullEncounter::Health;
    for(float native:{24.f,32.f}){
        for(bool placeholder:{false,true})for(bool earlySettings:{false,true}){
            SkullEncounter encounter;
            Health hp{native,native};
            auto check=[&](bool ready){
                bool boss=encounter.observe(&hp,1.f);
                return encounter.scale(&hp,hp,ready?mods.factor(boss?Skulls::Colossus:Skulls::Titan):1.f);
            };
            if(placeholder){
                CHECK(!encounter.spawn(&hp,false,0));
                CHECK(check(earlySettings)==earlySettings);
            }
            // The first update picks up missing spawns and late settings.
            CHECK(check(true)==(!placeholder || !earlySettings));
            CHECK(hp.maximum==2*native && hp.current==hp.maximum);
            CHECK(!check(true));
            hp.current-=12;
            CHECK(hp.current==(native==24?36.f:52.f));
            for(int i=0;i<120;++i)CHECK(!check(true));
            CHECK(hp.current==2*native-12);
            // A pool or checkpoint reset refills current HP from max HP.
            hp.current=hp.maximum;
            CHECK(!check(true) && hp.current==2*native);
            // A second native ScaleVitals can write both fields again.
            hp={native,native};
            CHECK(check(true) && hp.current==2*native && hp.maximum==2*native);
            // Reuse of the same address after destruction is a fresh spawn.
            encounter.destroy(&hp);
            hp={native*2,native*2};
            CHECK(check(true) && hp.maximum==native*4);
        }
    }
    for(int pct=10;pct<=400;pct+=10){
        mods.titanBonus=pct;
        SkullEncounter encounter;
        Health mob{32,24},boss{450,450},add{24,24};
        CHECK(!encounter.spawn(&mob,false,0));
        CHECK(encounter.spawn(&boss,true,0));
        encounter.signal(2);
        CHECK(encounter.observe(&add,2.01f));
        for(auto* target:{&mob,&boss,&add}){
            const auto before=*target;
            const auto factor=mods.factor(encounter.observe(target,3)?Skulls::Colossus:Skulls::Titan);
            CHECK(encounter.scale(target,*target,factor));
            const float expected=target==&mob?(100+pct)/100.f:3.f;
            CHECK(std::abs(target->maximum-before.maximum*expected)<.001f);
            CHECK(std::abs(target->current-before.current*expected)<.001f);
            CHECK(!encounter.scale(target,*target,factor));
        }
    }
    std::cout<<"Health lifecycle passed for 24/32 HP enemies, late settings, resets, bosses and all 40 Titan values.\n";
    return 0;
}
int main(int argc, char** argv) {
    if(argc==2 && std::string_view(argv[1])=="--health-lifecycle")return healthLifecycleTests();
    if(argc==3 && std::string_view(argv[1])=="--release-profile"){
        std::filesystem::path path(argv[2]);
        CHECK(releaseProfile(path) && releaseProfile(path/"") && !releaseProfile(path.parent_path()));
        CHECK(inspectSlot(path.parent_path(),0)==WorldKind::Empty);
        return 0;
    }
    {
        for(int reserved=0;reserved<Wheel::count;++reserved){
            Forge state;
            CHECK(state.placeAbility(reserved,Wheel::launch,true));
            const auto before=state.wheel.slots;
            for(int i=0;i<Wheel::count;++i){
                CHECK(!state.placeAbility(i,Wheel::launch,false));
                CHECK(!state.placeAbility(reserved,i,false));
                CHECK(!state.placeAbility(i,Wheel::torch,false));
                CHECK(state.wheel.slots==before);
            }
            state.torch=true;
            CHECK(!state.placeAbility(reserved,Wheel::torch,false));
            int next=(reserved+1)%Wheel::count;
            int displaced=state.wheel.slots[next];
            CHECK(state.placeAbility(next,Wheel::torch,false));
            state.torchButton=2;
            CHECK(state.valid() && state.wheel.position(Wheel::launch)==reserved);
            CHECK(state.placeAbility(next,Wheel::launch,true));
            CHECK(state.wheel.position(Wheel::torch)==reserved && state.torchButton==2);
            CHECK(!state.placeAbility(next,displaced,true));
            CHECK(state.placeAbility(reserved,displaced,true) && state.torchButton==-1);
            CHECK(state.valid() && state.torch);
        }
        CHECK(Wheel::direction(0).y==1 && Wheel::direction(3).x>.999f && Wheel::direction(9).x<-.999f);
        CHECK(Wheel::direction(10).x<-.86f && std::abs(Wheel::direction(10).y-.5f)<.001f);
        for(int reserved=0;reserved<Wheel::count;reserved++){
            Wheel wheel;
            CHECK(wheel.place(reserved,Wheel::launch));
            auto original=wheel.slots;
            WheelPicker pick;
            pick.browse(-1);CHECK(pick.skill==Wheel::shield);
            pick.browse(1);CHECK(pick.skill==0);
            auto owned=[](int id){return id!=2;};
            CHECK(!pick.begin(wheel,owned,true));
            pick.skill=2;CHECK(!pick.begin(wheel,owned,false));
            pick.skill=Wheel::torch;CHECK(pick.begin(wheel,owned,false));
            CHECK(pick.slot==wheel.position(2));
            CHECK(!wheel.place(reserved,0));
            for(int i=0;i<Wheel::count;i++){
                auto dir=Wheel::direction(i);
                pick.aim(wheel,dir.x,dir.y);
                CHECK(i==reserved?pick.slot!=reserved:pick.slot==i);
            }
            pick.slot=(reserved+11)%12;pick.rotate(wheel,1);
            CHECK(pick.slot==(reserved+1)%12);
            pick.rotate(wheel,-1);CHECK(pick.slot==(reserved+11)%12);
            pick.back();CHECK(!pick.placing && wheel.slots==original);
            pick.skill=Wheel::launch;CHECK(pick.begin(wheel,owned,false));
            CHECK(!pick.aim(wheel,1,0) && pick.slot==reserved);
            CHECK(!pick.aim(wheel,0,0) && !pick.aim(wheel,.2f,.1f));
            for(int i=0;i<12;i++){
                auto dir=Wheel::direction(i);
                pick.aim(wheel,dir.x,dir.y);
                CHECK(pick.slot==i);
            }
            CHECK(wheel.place(pick.slot,pick.skill) && wheel.valid());
        }
        Wheel wheel;
        CHECK(wheel.valid() && !wheel.place(11,12));
        for(int i=0;i<12;i++){
            CHECK(wheel.place(i,11) && wheel.valid() && wheel.position(11)==i);
            CHECK(!wheel.place(i,12));
        }
        wheel=Wheel{};
        CHECK(wheel.place(2,12) && wheel.position(2)<0 && wheel.valid());
        CHECK(wheel.place(2,11) && wheel.position(12)==11 && !wheel.place(2,3+20));
        CHECK(wheel.place(11,2) && wheel.position(12)<0);
        int experiments=0;
        Forge shop;
        for(int w=0;w<Forge::weaponCount;w++){
            std::set<Affinity> elements;
            CHECK(weapons[int(Weapon::Arc)][1].element==Storm && weapons[int(Weapon::Star)][1].element==Ember && weapons[int(Weapon::Sentry)][1].element==Umbral);
            for(int i=0;i<=(w==int(Weapon::Torch)?4:debugVariants);i++){
                const auto& v=weapons[w][i];
                if(w!=int(Weapon::Shield) && v.element==Wind)CHECK(debugOnly(w,i) && !Forge::bit(w,i));
                if(v.element==Storm && w!=int(Weapon::Shield)){
                    Arsenal lightning;lightning.selectDebug(Weapon(w),i);
                    CHECK(std::abs(4*lightning.damage(Weapon(w))-3.8)<.00001);
                }
                CHECK(v.name && v.detail && elements.insert(v.element).second);
                if(!debugOnly(w,i))continue;
                ++experiments;
                Arsenal a;
                auto weapon=Weapon(w);
                a.select(weapon,i);CHECK(a.slot[w]==0);
                a.selectDebug(weapon,i);CHECK(a.get(weapon).element==v.element);
                shop.grant(w,i);
                CHECK(shop.owned==0 && !shop.unlocked(w,i));
                CHECK(shop.quote(w,i,true,100,100000,true)==Forge::Invalid);
                for(int r=0;r<variantCount;r++)CHECK(rewardWeapon(r)!=w || rewardVariant(r)!=i);
                shop.equipped[w]=i;CHECK(!shop.valid());shop.equipped[w]=0;
                if(w==int(Weapon::Shield))continue;
                Effects<int> marks;
                marks.hit(1,weapon,v.element);
                if(v.element==Storm && w!=int(Weapon::Shield)){
                    for(int j=0;j<5;j++)a.landed(weapon);
                    CHECK(std::abs(a.damage(weapon)-1.235)<.00001);a.advance(2);CHECK(a.damage(weapon)==.95);
                }else if(v.element==Wind || v.element==Frost){
                    auto field=Field::make(weapon,v.element,0,0,0);
                    CHECK(field.power>0 && field.advance(2) && !field.advance(1));
                    CHECK(v.element==Wind?field.x>0:field.x==0);
                }else if(v.element==Radiant){
                    marks.advance(3,false);CHECK(marks.sealFactor(1,Weapon::Hammer)==2.5);
                }else CHECK(marks.markFactor(1)==(v.element==Ember?1.25:.75));
            }
        }
        CHECK(experiments==17);
        constexpr auto ward=int(Weapon::Shield);
        struct TestColor {float r,g,b,a;};
        auto cold=chillColor(TestColor{1,1,1,.62f});
        CHECK(cold.r<cold.g && cold.g<cold.b && cold.a==.62f);
        CHECK(variants(ward)==4 && weapons[ward][1].element==Radiant && weapons[ward][2].element==Storm);
        CHECK(weapons[ward][3].element==Frost && weapons[ward][4].element==Umbral);
        CHECK(weapons[ward][5].element==Ember && weapons[ward][6].element==Wind);
        for(auto kind:{Original,Ember,Radiant,Storm,Frost,Wind,Umbral}){
            Barrier b;
            for(bool grounded:{false,true}){
                CHECK(!b.start(kind,2.49f,grounded) && !b.visible());
                CHECK(b.start(kind,2.5f,grounded) && !b.start(kind,5,grounded));
                if(kind==Radiant && grounded){
                    CHECK(b.charging && b.absorb(4)==4);
                    b.tick(3,true,true);
                }
                CHECK(b.active() && b.left==(kind==Radiant && grounded?25:10));
                CHECK(b.energy(false)==(kind==Storm?.08f:0.f) && b.energy(true)==0);
                b.tick(.13f,true,false);CHECK(b.energy(true)==(kind==Storm?.2f:0.f));
                CHECK(b.absorb(4)==0 && b.absorb(b.left+3)==3 && !b.active());
                CHECK(b.tick(.02f,false,false) && !b.tick(.5f,false,true));
            }
            CHECK(b.start(kind,5,true));
            if(kind==Radiant){
                b.tick(1.5f,true,true);b.tick(.02f,false,true);
                CHECK(b.left==17.5f);
            }
            CHECK(!b.tick(5.9f,false,false) && b.tick(.11f,false,true) && !b.tick(.1f,false,true));
        }
        Barrier dawn;
        CHECK(dawn.start(Radiant,2.5f,true));
        dawn.tick(1,true,true);
        CHECK(!dawn.tick(.02f,true,false) && !dawn.visible());
        CHECK(dawn.start(Radiant,2.5f,false) && dawn.active() && dawn.left==10);
        CHECK(Field::make(Weapon::Shield,Frost,0,0,0).delay==2);
        WindAttempts attempts;
        int misses=0;
        auto miss=[&](Weapon){++misses;};
        for(int w=0;w<Forge::weaponCount;w++){
            auto weapon=Weapon(w);
            attempts.begin(weapon,1,0);attempts.begin(weapon,2,0);
            attempts.finish(weapon,2,1);attempts.finish(weapon,1,1);
            attempts.update(1.05f,miss);CHECK(misses==w);
            attempts.contact(weapon,1);
            attempts.update(2,miss);attempts.update(3,miss);
            CHECK(misses==w+1 && attempts.pending.empty());
        }
        for(auto w:{Weapon::Edge,Weapon::Hammer}){
            int gusts=0;
            auto emit=[&](Weapon source){gusts+=source==w?1:100;};
            attempts.begin(w,0,0);
            attempts.update(.3f,emit);CHECK(!gusts);
            attempts.strike(w,.3f,.02f);
            attempts.update(.31f,emit);CHECK(!gusts);
            attempts.update(.321f,emit);CHECK(gusts==1);
            attempts.begin(w,0,1);attempts.strike(w,1.1f,.02f);
            attempts.contact(w,0);attempts.update(1.13f,emit);CHECK(gusts==1);
            attempts.begin(w,0,2);attempts.update(18,emit);CHECK(gusts==1);
        }
        attempts.begin(Weapon::Star,3,0);
        attempts.update(16,miss);CHECK(misses==Forge::weaponCount);
        attempts.begin(Weapon::Spike,4,0,.4f);
        attempts.update(.3f,miss);attempts.contact(Weapon::Spike,5);
        attempts.update(1,miss);CHECK(misses==Forge::weaponCount);
        {
            StunLimit limit;
            int a,b;
            auto hit=[&](int& enemy,float now,float bonus,bool accepted=true,float native=0.f){
                auto offer=limit.offer(&enemy,now,false);
                float sent=offer.duration(native,native+bonus);
                if(accepted && sent>native)limit.landed(offer);
                return sent;
            };
            CHECK(hit(a,0,.4f,false)==.4f && limit.starts.empty());
            CHECK(hit(a,1,.2f)==.2f);
            CHECK(hit(a,2.75f,.4f)==.25f);
            CHECK(hit(a,3,1)==0 && hit(a,12.99f,.4f)==0);
            CHECK(hit(a,6,.4f,true,.5f)==.5f);
            CHECK(hit(b,6,5)==2);
            CHECK(hit(a,13,3)==2);
            CHECK(limit.offer(&a,14,true).duration(.3f,1)==.3f);
            CHECK(limit.offer(nullptr,20,false).duration(0,1)==0);
            for(int i=0;i<3600;++i){
                float time=i/60.f;
                float phase=(i%720)/60.f;
                auto sent=hit(b,24+time,i%2?.4f:3.f);
                CHECK(phase<2 ? sent>0 && sent<=2-phase+.00001f : sent==0);
            }
            SkullEncounter encounter;
            encounter.signal(1);encounter.spawn(&a,true,1);encounter.spawn(&b,false,1);
            CHECK(encounter.nativeBosses.contains(&a) && !encounter.nativeBosses.contains(&b));
            encounter.destroy(&a);CHECK(!encounter.nativeBosses.contains(&a));
        }
        CombatLock lock;
        lock.damage(0);lock.enemy(false,true,1,1);lock.enemy(true,false,1,1);lock.enemy(true,true,18,1);
        CHECK(!lock.locked());
        lock.enemy(true,true,18,0);CHECK(lock.locked());
        lock.tick(20,true,false,false);CHECK(lock.remaining==5);
        lock.tick(4,false,false,false);lock.damage(.1f);CHECK(lock.remaining==5);
        lock.tick(6,false,true,false);CHECK(lock.locked());
        lock.tick(6,false,false,true);CHECK(lock.locked());
        lock.tick(4.9f,false,false,false);CHECK(lock.locked());
        lock.tick(.11f,false,false,false);CHECK(!lock.locked());
    }
    if(argc==2 && std::string(argv[1])=="--menu-catalog"){
        CHECK(shopRewardIcon("Talent Point","shard:0").empty());
        const std::string oldHammer="Radiant Hammer for Spirit Smash. Seal a foe. After 3s the next hit deals 2.5x damage and bursts. Early hits restart the timer. Requires the base ability to equip.";
        CHECK(currentShopTitle("Tempest Arc")=="Volt Arc" && currentShopTitle("Gale Star")=="Ember Star");
        CHECK(currentShopTitle("Tempest Sentry")=="Dusk Sentry" && currentShopTitle("Custom")=="Custom");
        CHECK(currentShopDescription("Gale Star for Spirit Star. Hits send a cutting gust past the target. Requires the base ability to equip.").starts_with("Ember Star for Spirit Star."));
        CHECK(currentShopDescription(oldHammer)==shopRewardDescription(42));
        CHECK(currentShopDescription(oldHammer+" custom")==oldHammer+" custom");
        for(int i=0;i<rewardCount;++i){
            const auto description=shopRewardDescription(i);
            const auto icon=shopRewardIcon(description,"shard:0");
            CHECK(shopRewardIcon(description,"shard:39").empty());
            CHECK(shopRewardIcon(description+" custom","shard:0").empty());
            if(i>=recoveryStart)CHECK(icon=="spell:2013");
            else if(i<combatPointCount)CHECK(icon=="file:assets/icons/game/save.png");
            else{
                constexpr int equipment[]={1002,2012,2017,1000,1001,2010,2015,2016,1003,2006};
                CHECK(icon==std::format("spell:{}",equipment[i==shieldReward?9:i==torchReward?8:rewardWeapon(i-weaponStart)]));
            }
        }
        Json catalog={{"presets",presets},{"logic",logicNames},{"tricks",tricks},{"headers",headers}};
        std::set<std::string> labels;
        for(const auto& info:headerInfo){
            CHECK(labels.insert(info.label).second && *info.label && *info.hint);
            CHECK(std::string_view(info.label).size()<=32 && std::string_view(info.hint).size()<=96);
        }
        for(int page:{2,3}){
            Campaign menu;
            menu.shuffle=true;menu.page=page;
            for(int option=0;option<menu.count();++option){
                menu.option=option;menu.configure(1);
                const auto args=arguments(menu);
                const auto flag=page==2?"--tricks":"--headers";
                const auto name=page==2?tricks[option]:headers[option];
                auto it=std::find(args.begin(),args.end(),flag);
                if(page==3 && option==utilityHeader){
                    CHECK(it==args.end() && args.back().ends_with(utilityRules()));
                }else CHECK(it!=args.end() && it+1!=args.end() && it[1]==name);
                menu.configure(-1);
                CHECK(arguments(menu)==arguments(Campaign{}));
            }
        }
        Campaign menu;
        menu.shuffle=true;menu.header.fill(true);
        for(int row=0;row<int(std::size(parameters));++row){
            menu.option=row;
            int i=menu.parameterIndex(row);
            CHECK(i>=0);
            const auto& p=parameters[i];
            CHECK(*p.label && std::string_view(p.label).size()<=32);
            std::string key=std::string(headers[p.header])+"."+p.key;
            CHECK(!catalog["parameters"].contains(key));
            controllerTest::campaign=menu;
            auto& panel=controllerTest::setupPanel;
            int group=-1;
            for(int g=0;g<5;++g){
                auto& items=panel.rows(g);
                if(std::find(items.begin(),items.end(),p.header)!=items.end()){CHECK(group<0);group=g;}
            }
            // The legacy relic header still has to serialize for saved templates.
            // New worlds configure the same fields on the unified Goals rows.
            if(p.header==34){CHECK(group<0);panel.openFeature(34);}
            else {CHECK(group>=0);panel.open(group);}
            if(p.header!=34 && group!=2){
                auto& items=panel.rows(group);
                panel.cursor=int(std::find(items.begin(),items.end(),p.header)-items.begin());
                panel.input(controllerTest::Accept);
            }
            CHECK(panel.mode==controllerTest::SetupPanel::Feature && panel.feature==p.header);
            auto fields=panel.fields(p.header);
            auto pos=std::find(fields.begin(),fields.end(),i);
            CHECK(pos!=fields.end());
            panel.cursor=int(pos-fields.begin())+1;
            panel.input(controllerTest::Right);
            menu=controllerTest::campaign;
            auto args=arguments(menu);
            auto it=std::find(args.begin(),args.end(),"--config");
            CHECK(it!=args.end() && it+1!=args.end() && it[1].starts_with(key+"="));
            catalog["parameters"][key]={
                {"kind",p.kind==Kind::Switch?"bool":p.kind==Kind::Chance?"float":"int"},
                {"default",p.initial},{"adjusted",it[1].substr(key.size()+1)}};
            panel.input(controllerTest::Left);menu=controllerTest::campaign;
            CHECK(menu.values[i]==p.initial);
        }
        Campaign preferences;
        // The unrestricted client preference catalog is available with classic shards.
        // The talent-mode override is tested separately in GenesisRules.
        preferences.talents=false;
        catalog["clientDefaults"]=clientPreferences(preferences);
        for(int page:{6,7}){
            preferences.page=page;
            for(int i=0;i<preferences.count();++i){
                preferences.option=i;
                const auto& item=page==6?mapOptions[i]:playOptions[i];
                int direction=item.initial==item.max?-1:1;
                preferences.configure(direction);
                catalog["clientAdjusted"][item.key]=clientPreferences(preferences);
                preferences.configure(-direction);
            }
        }
        std::cout<<catalog.dump()<<'\n';
        return 0;
    }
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
        // Simulate a transient failure without changing any file permissions.
        // A directory in the temporary file's place prevents the first write.
        const auto progress=standard/"test-progress.json";
        const auto blocked=standard/"test-progress.json.tmp";
        ProgressWriter writer;
        Talents t;t.enabled=true;
        Forge f;SeedValue seed;
        const auto initial=encodeProgress(t,f,seed);
        CHECK(writer.save(progress,t,f,seed) && !writer.pending);
        CHECK(fs::create_directory(blocked));
        for(bool randomized:{false,true}){
            const LightAccount start{1000,randomized?712:0};
            LightAccount wallet=start;
            int calls=0,writes=0,refunds=0;
            auto read=[&]{return wallet;};
            auto spend=[&](int price){
                ++calls;wallet.balance-=price;
                if(randomized)wallet.totalSpent+=price;
                return true;
            };
            auto restore=[&](LightAccount before){++refunds;wallet=before;};
            auto save=[&]{++writes;return writer.save(progress,t,f,seed);};
            t.upgrades=1;
            CHECK(!checkout(Forge::lesson(0),read,spend,restore,save));
            CHECK(wallet==start && calls==1 && writes==1 && refunds==1 && !writer.pending);
            t.upgrades=0;
            CHECK(!checkout(1001,read,spend,restore,save) && !checkout(-1,read,spend,restore,save));
            CHECK(!checkout(150,read,[&](int p){spend(p);return false;},restore,save));
            CHECK(!checkout(150,read,[&](int p){return spend(p+1);},restore,save));
            CHECK(wallet==start && calls==3 && writes==1 && refunds==3);
            CHECK(Json::parse(std::ifstream(progress))==initial);
            CHECK(checkout(0,read,spend,restore,[]{return true;}) && calls==3 && wallet==start);
            CHECK(checkout(1000,read,spend,restore,[]{return true;}));
            CHECK(wallet.balance==0 && wallet.totalSpent==(randomized?1712:0) && calls==4 && refunds==3);
        }
        f.grant(0,1);
        CHECK(!writer.save(progress,t,f,seed) && !writer.pending);
        f=Forge{};
        t.pickups.insert(mapShards[0]);
        CHECK(!writer.save(progress,t,f,seed,true) && writer.pending);
        t.shrines.insert("test-shrine");
        t.discoveries.insert("test-ore");
        CHECK(!writer.save(progress,t,f,seed,true) && writer.pending);
        CHECK(Json::parse(std::ifstream(progress))==initial);
        CHECK(fs::remove(blocked));
        CHECK(writer.save(progress,t,f,seed,true) && !writer.pending);
        CHECK(Json::parse(std::ifstream(standard/"test-progress.json.bak"))==initial);
        Talents loaded;Forge gear;SeedValue copy;
        CHECK(decodeProgress(Json::parse(std::ifstream(progress)),loaded,gear,copy));
        CHECK(loaded.budget()==2 && loaded.seekerFree()==0 && loaded.discoveries.size()==1 && !gear.owned);
        std::cout<<"Collection retry and failed purchase isolation passed."<<std::endl;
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
        CHECK(t.valid() && !snapshot.contains("builds") && !snapshot.contains("profile"));
        CHECK(snapshot==encodeProgress(t,f,seed));
        Talents restored;Forge gear;SeedValue copy;
        CHECK(decodeProgress(Json::parse(snapshot.dump()),restored,gear,copy));
        CHECK(snapshot==encodeProgress(restored,gear,copy));
        std::cout<<"Read-only progress check passed, schema "<<data.at("schema")<<" to 12\n";
        return 0;
    }
    if(argc==2 && std::string(argv[1])=="--world-isolation"){
        const auto locations=readFieldPickups(std::filesystem::current_path());
        CHECK(locations.size()>=280 && std::count_if(locations.begin(),locations.end(),[](auto& p){return p.ore;})==38);
        // Same physical pickup and two presets as the recorded switch test.
        // No existing world files are used. Reload into the same live objects.
        Talents talents;
        Forge forge;
        SeedValue seed;
        for(int i=0;i<2;++i){
            Campaign c;
            c.legacyRoute=true;c.shuffle=true;c.elements=true;c.talents=i==0;
            c.seed=i?67897:12345;c.difficulty=i?2:1;
            c.mapValues[0]=i?0:1;c.playValues[0]=i?65:95;
            if(i){
                for(int page:{6,7}){
                    c.page=page;
                    for(int j=1;j<c.count();j++){
                        c.option=j;
                        c.configure(1);
                    }
                }
                c.mapValues[6]=35;c.mapValues[7]=125;
            }
            Generator job;
            CHECK(job.start(c,std::format("world-{}",i)));
            std::string status;
            do{std::this_thread::sleep_for(std::chrono::milliseconds(100));status=job.poll();}while(status.empty());
            CHECK(status=="ready");
            auto rewards=Json::parse(std::ifstream(job.directory/"rewards.json"));
            CHECK(rewards.size()==(i?25:52));
            std::set<int> flags;
            std::set<int> twillen;
            for(const auto& item:rewards){
                auto trigger=item.at("trigger").get<std::string>();
                if(trigger=="2|2"){
                    CHECK(item.at("name")=="Radiant Hammer");
                    twillen.insert(rewardIndex(item.at("state").get<int>()));
                }
                if(trigger=="58674|43033" || (!i && (trigger=="21786|22068" || trigger=="28895|22382" || trigger=="24922|47244")))
                    flags.insert(rewardIndex(item.at("state").get<int>()));
            }
            CHECK(flags==(i?std::set<int>{29}:std::set<int>{1,26,47,51}));
            auto picked=[&](int n){return flags.contains(n);};
            Talents t;t.enabled=c.talents;
            // First world keeps a saved well and two skulls. The second
            // explicitly cleared its original skulls through the debugger.
            if(!i){
                t.skulls.toggle(Skulls::Iron);t.skulls.toggle(Skulls::Wrath);
                t.skulls.wellSaved=true;t.skulls.x=135;t.skulls.y=-77;t.skulls.z=2;
            }
            Forge f;f.randomized=true;
            CHECK(collectWorldRewards(t,f,true,true,picked));
            CHECK(!collectWorldRewards(t,f,true,true,picked));
            // Same Twillen slot, different reward. Simulate its native flag
            // separately so walking past the shop can never count as a purchase.
            CHECK(twillen==(i?std::set<int>{}:std::set<int>{42}));
            CHECK(!f.unlocked(3,4));
            const auto prior=encodeProgress(t,f,c);
            flags.insert(twillen.begin(),twillen.end());
            CHECK(collectWorldRewards(t,f,true,true,picked)==(i==0));
            CHECK(!collectWorldRewards(t,f,true,true,picked));
            CHECK(f.unlocked(3,4)==(i==0));
            auto expected=prior;
            if(!i)expected["variants"]=prior.at("variants").get<decltype(f.owned)>()|Forge::bit(3,4);
            CHECK(encodeProgress(t,f,c)==expected);
            f.equipped[i?0:5]=i?3:4;
            CHECK(f.valid() && t.valid());
            std::ofstream(job.directory/"progress.json")<<encodeProgress(t,f,c);
        }
        for(int i:{0,1,0,1,0,1}){
            const auto directory=std::filesystem::path(std::format("world-{}",i));
            auto data=Json::parse(std::ifstream(directory/"progress.json"));
            const Json meta={{"slot",i},{"rewardVersion",4},{"seed",i?67897:12345},{"talents",!i},{"elements",true},{"skulls",i?7:1}};
            auto stale=data;
            stale["enabled"]=bool(i);
            stale["elements"]=false;
            CHECK(restoreRandomizedProgress(meta,i,stale,talents,forge,seed));
            CHECK(data==encodeProgress(talents,forge,seed));
            auto wrongWorld=meta;
            wrongWorld["seed"]=i?12345:67897;
            CHECK(!restoreRandomizedProgress(wrongWorld,i,data,talents,forge,seed));
            CHECK(!restoreRandomizedProgress(meta,1-i,data,talents,forge,seed));
            CHECK(data==encodeProgress(talents,forge,seed));
            CHECK(restoreRandomizedProgress(meta,i,Json(nullptr),talents,forge,seed));
            CHECK(talents.skulls.mask==(i?7u:1u) && !talents.skulls.wellSaved);
            CHECK(talents.enabled==!i && forge.randomized && forge.enabled && !forge.owned && !talents.budget());
            CHECK(restoreRandomizedProgress(meta,i,data,talents,forge,seed));
            CHECK(talents.skulls.mask==(i?0u:(1u<<Skulls::Iron)|(1u<<Skulls::Wrath)));
            CHECK(talents.skulls.wellSaved==!i && talents.skulls.x==(i?0:135) &&
                  talents.skulls.y==(i?0:-77) && talents.skulls.z==(i?0:2));
            CHECK(seed.seedValue()==(i?"67897":"12345") && forge.randomized && forge.enabled);
            CHECK(talents.enabled==!i && talents.budget()==(i?0:2) && talents.shrines.size()==(i?0:1));
            CHECK(forge.owned==(i?Forge::bit(0,3):Forge::bit(0,5)|Forge::bit(5,4)|Forge::bit(3,4)));
            CHECK(forge.equipped[0]==(i?3:0) && forge.equipped[5]==(i?0:4));
            CHECK(data==encodeProgress(talents,forge,seed));
            auto settings=Json::parse(std::ifstream(directory/"settings.json"));
            const auto checked=readWorldPreferences(directory,meta);
            CHECK(checked.settings==settings && !*checked.recovery());
            const auto damaged=directory/"preference-tests";
            std::filesystem::create_directories(damaged);
            const auto file=damaged/"settings.json";
            auto backup=meta;
            backup["clientPreferences"]=settings;
            const auto missing=readWorldPreferences(damaged/"missing",backup);
            CHECK(missing.settings==settings && missing.backedUp==22 && !missing.defaulted);
            for(const auto* raw:{"{","null","[]","false","{}","{\"Flags\":true,\"Values\":[]}"}){
                std::ofstream(file)<<raw;
                auto recovered=readWorldPreferences(damaged,backup);
                CHECK(recovered.settings==settings && recovered.backedUp==22 && !recovered.defaulted);
                CHECK(std::string(recovered.recovery())=="Campaign backup");
                auto legacy=readWorldPreferences(damaged,meta);
                CHECK(legacy.settings==clientPreferences(Campaign{}) && legacy.defaulted==22);
            }
            auto partial=settings;
            partial["Flags"]["EnableMinimap"]=bool(i);
            partial["Flags"]["NativeControllerSupportEnabled"]="off";
            partial["Flags"].erase("CursorLock");
            partial["Values"]["CameraShakeIntensity"]=2.0;
            partial["Values"]["MapPanSpeed"]=-1;
            partial["Values"]["MapIconTransparency"]="0.5";
            std::ofstream(file)<<partial;
            auto expectedPrefs=settings;
            expectedPrefs["Flags"]["EnableMinimap"]=bool(i);
            auto recovered=readWorldPreferences(damaged,backup);
            CHECK(recovered.settings==expectedPrefs && recovered.backedUp==5 && !recovered.defaulted);
            backup["clientPreferences"]["Flags"]["CursorLock"]=42;
            expectedPrefs["Flags"]["CursorLock"]=false;
            recovered=readWorldPreferences(damaged,backup);
            CHECK(recovered.settings==expectedPrefs && recovered.backedUp==4 && recovered.defaulted==1);
            CHECK(Json::parse(std::ifstream(file))==partial);
            CHECK(settings["Flags"]["EnableMinimap"]==!i);
            CHECK(settings["Values"]["CameraShakeIntensity"]==(i?.65:.95));
            auto snapshot=settings;
            snapshot["ControllerMode"]=!i;
            snapshot["CursorConfined"]=bool(i);
            for(auto& value:snapshot["Values"])value=value.get<float>();
            CHECK(preferenceMismatch(settings,snapshot).empty());
            for(auto section:{"Flags","Values"})for(auto& [key,value]:snapshot[section].items()){
                auto stale=snapshot;
                if(value.is_boolean())stale[section][key]=!value.get<bool>();
                else stale[section][key]=value.get<double>()+.05;
                CHECK(preferenceMismatch(settings,stale)==key);
            }
            for(auto key:{"ControllerMode","CursorConfined"}){
                auto stale=snapshot;stale[key]=!snapshot.at(key).get<bool>();
                CHECK(!preferenceMismatch(settings,stale).empty());
            }
            CHECK(!preferenceMismatch(settings,Json{}).empty());
        }
        for(bool points:{false,true})for(bool gear:{false,true})for(int version:{2,3,4,5,6,7,8}){
            Talents t;t.enabled=points;
            Forge f;f.enabled=gear;
            auto all=[](int){return true;};
            CHECK(collectWorldRewards(t,f,version>=3,version>=4,all,version>=5,version>=6,version>=7,version>=8)==(points||gear));
            CHECK(f.recoveryOwned==(gear && version>=8?Forge::recoveryMask:0u));
            CHECK(t.budget()==(points?27:0) && t.shrines.size()==(points?5:0));
            CHECK(std::popcount(f.owned)==(gear?(version>=7?41:version==6?37:version==5?33:version==4?25:version==3?21:20):0));
            CHECK(!collectWorldRewards(t,f,version>=3,version>=4,all,version>=5,version>=6,version>=7,version>=8));
        }
        std::cout<<"Two generated worlds, six restores and twenty-eight reward configurations passed.\n";
        return 0;
    }
    if(argc==2 && std::string(argv[1])=="--seed-test"){
        for(int preset=0;preset<4;++preset)for(int trial=0;trial<3;++trial){
            auto t=templates::encode(templates::starter(preset));
            if(preset==3 && trial==2){
                t["option.launch_fragments.count"]=7;
                t["option.launch_fragments.required"]=4;
            }
            auto settings=templates::decode(t);
            settings.seed=80001+trial;
            Generator job;
            auto folder=std::format("template-{}-{}",preset,trial);
            CHECK(job.start(settings,folder));
            std::string status;
            do{std::this_thread::sleep_for(std::chrono::milliseconds(50));status=job.poll();}while(status.empty());
            if(status!="ready")std::cerr<<folder<<": "<<status<<"\n";
            CHECK(status=="ready");
        }
        // Recreate both reported starts with the installed generator, independent of player saves.
        for(int run:{0,1}){
            Campaign c;c.shuffle=true;c.logic=1;c.seed=run?142919500:415410200;
            if(run)CHECK(c.applyPreset(2));
            else{
                c.spawn=1;c.trick[0]=true;
                for(auto name:{"better_random_spawn","black_market","bonus_core","bonus_items","bonus+","jumpgrades"}){
                    auto it=std::find(std::begin(headers),std::end(headers),std::string_view(name));
                    CHECK(it!=std::end(headers));c.header[it-std::begin(headers)]=true;
                }
            }
            c.header[15]=true;
            for(size_t p=0;p<std::size(parameters);++p)if(parameters[p].header==15)
                c.values[p]=std::string_view(parameters[p].key)=="count"?(run?20:10):(run?5:3);
            Generator job;
            CHECK(job.start(c,std::format("spawn-regression-{}",run)));
            std::string status;
            do{std::this_thread::sleep_for(std::chrono::milliseconds(50));status=job.poll();}while(status.empty());
            CHECK(status=="ready");
            std::ifstream file(job.directory/"world.wotwr");
            std::string seed((std::istreambuf_iterator<char>(file)),{});
            auto grant=seed.find("\n3|0|5|");
            CHECK(grant!=seed.npos && seed.find("\n3|0|5|",grant+1)==seed.npos);
            CHECK(seed.find(run?"\n3|0|5|16\n":"\n3|0|5|5\n")!=seed.npos);
        }
        Campaign c;c.shuffle=true;c.seed=12345;
        std::set<std::string> valid;
        const auto& groups=spawnRegions();
        for(size_t i=1;i<groups.size();i++)for(const auto& name:groups[i].locations)CHECK(valid.insert(name).second);
        std::cout<<valid.size()<<" spawn locations in "<<groups.size()-1<<" regions"<<std::endl;
        CHECK(valid.size()==302 && !valid.contains("DenShrine") && !valid.contains("TwillenShop"));
        for(auto name:spawns)CHECK(valid.contains(name) || std::string(name)=="Random" || std::string(name)=="FullyRandom");
        // Keep the 20 reference worlds intact. Timed runs additionally
        // exercise all four combinations of expansion features twice.
        char digits[10]{};
        size_t length=0;
        CHECK(getenv_s(&length,digits,sizeof digits,"GENESIS_SOAK_SEED")==0);
        const bool batch=length!=0;
        int reloads=0,twillenOffers=0;
        std::array<Json,8> metadata,snapshots;
        unsigned extraSeed=0;
        if(batch){
            CHECK(length>1 && std::string_view(digits).find_first_not_of("0123456789")==std::string_view::npos);
            extraSeed=std::stoul(digits);
            std::cout<<"Timed seed "<<extraSeed<<std::endl;
        }
        for(int i=0;i<34;i++){
            if(!batch && i>=20 && i<28)continue;
            if(i>=3){
                c=Campaign{};c.shuffle=true;c.seed=12345;
                c.talents=i!=3 && i!=4;
                c.elements=i!=3 && i!=5;
                if(i==6){c.logic=2;c.header[12]=true;c.header[14]=true;}
                if(i==7){c.logic=3;c.header[10]=true;CHECK(c.applyPreset(0));CHECK(c.values[8]==4 && c.values[9]==2);}
            }
            if(i==6 || i==7){
                c.page=1;
                for(int row:{3,4,5}){c.option=row;c.configure(1);}
                c.option=i==6?6:7;
                for(int j=0;j<(i==6?6:75);++j)c.configure(1);
            }
            if(i>=8 && i<14){CHECK(c.applyPreset(i-8));}
            if(i==14){CHECK(c.applyPreset(2));c.selectSpawn("MarshSpawn.OpherBarrier");}
            if(i==15 || i==16){
                CHECK(c.applyPreset(6) && c.spawnSupport());
                c.logic=i==15?0:1;
                c.selectSpawn(i==15?"HowlsDen.Teleporter":"WestHollow.RockPuzzle");
            }
            if(i==2){c.difficulty=2;c.seed=56789;c.logic=1;c.wisps=true;c.trees=true;c.trick[0]=true;c.trick[1]=true;c.doors=true;c.header[1]=true;c.values[0]=0;c.disableFilter=true;}
            if(i>=17 && i<20)c.textSeed=i==19?"-00 Nibel":"00 Nibel";
            if(i==33){
                c.legacyRoute=true;c.header[9]=true;
            }else if(i>=31){
                c.header[30]=c.header[34]=c.header[43]=c.header[48]=true;
                c.page=5;c.option=i==31?1:0;c.configure(-1);
                CHECK(!*c.setupWarning());
            }else if(i>=28){
                c.header[utilityHeader]=true;
                c.talents=i!=30;c.elements=i!=29;
                if(i==29){
                    c.seed=67897;CHECK(c.applyPreset(2));
                    CHECK(*c.setupWarning());
                    c.values[4]=0; // Keep Opher's keystones. Twillen's ore slot holds Water Breath.
                }
                CHECK(!*c.setupWarning());
            }else if(i>=20){
                const int features=(i-20)/2;
                c.seed=extraSeed;c.talents=features&1;c.elements=features&2;
                c.difficulty=int(extraSeed%3);
                c.logic=int(extraSeed%4);
                c.doors=bool(extraSeed&4);
                if(i%2){c.mapValues[0]=1;c.playValues[0]=65;}
            }
            if(i==1){
                c.seed=987654321;c.beginDigits();
                for(int digit:{1,2,3,4,5})c.typeDigit(digit);
                c.finishDigits(true);
                CHECK(c.seedValue()=="12345");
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
            if(i==6 || i==7){
                const auto lines=goalLines(world.at("goals"));
                CHECK(lines.size()>=2);
                std::string text;
                for(auto& line:lines){CHECK(line.size()<=22);text+=line;}
                for(auto name:{"Trees","Wisps","Quests",i==6?"6 relics":"Relics: 75% per area"})
                    CHECK(text.find(name)!=std::string::npos);
            }
            if(i==2){
                auto rejects=[&](Json changed){
                    try{verifyGeneratedWorld(c,changed);}catch(const std::runtime_error&){return true;}
                    return false;
                };
                for(auto key:{"goals","headers","tricks","headerConfig"}){
                    auto altered=config;
                    altered["worldSettings"][0][key]=Json::array();
                    CHECK(rejects(altered));
                }
                for(auto key:{"hard","randomizeDoors","spawn","difficulty"}){
                    auto altered=config;
                    altered["worldSettings"][0][key]=false;
                    CHECK(rejects(altered));
                }
                auto altered=config;altered["seed"]="another world";CHECK(rejects(altered));
                altered=config;altered["disableLogicFilter"]=false;CHECK(rejects(altered));
            }
            if(i==9)CHECK(world.at("tricks").size()==31);
            if(i==10 || i==14)CHECK(c.logic==1 && c.header[1] && c.header[14]);
            if(i==11)CHECK(c.logic==0 && c.header[39] && c.header[22]);
            if(i==12)CHECK(c.header[1] && c.header[19]);
            if(i==13)CHECK(c.spawn==1 && c.header[0]);
            auto result=adaptSeed(c,raw);
            if(i==14 || i==16){
                CHECK(result.text.find("Warp to Spawn")!=raw.npos);
                // Seedgen may already grant a different well for progression.
                CHECK(startingWellGrant(raw).empty());
                auto teleports=[](const std::string& seed){
                    std::vector<std::string> lines;
                    std::istringstream input(seed);
                    for(std::string line;std::getline(input,line);)
                        if(line.starts_with("3|0|5|") || line.starts_with("3|1|4|22|0|"))lines.push_back(line);
                    return lines;
                };
                CHECK(teleports(result.text)==teleports(raw));
            }
            if(i==33){
                for(const auto* placement:{"3|0|8|4|150|bool|true","9593|61304|1|0","21786|64677|8|9|64|int|1",
                    "21786|22068|8|9|51|int|1","21786|25761|1|0","23987|62973|1|1","24922|46311|1|0"})
                    CHECK(result.text.find(std::format("\n{}\n",placement))!=std::string::npos);
                Talents utility;utility.enabled=true;
                utility.pickups={mapShards[14],mapShards[1]};
                CHECK(utility.toggle(13,0) && utility.toggle(13,4) && !utility.unspent());
                utility.shrines.insert("seed-0");
                CHECK(utility.unspent()==1 && utility.has(13,4));
                CHECK(utility.toggle(13,4) && !utility.has(13,4) && utility.unspent()==2);
            }else if(i>=31){
                auto goals=effectiveGoals(world);
                CHECK(goals.size()==4);
                auto rendered=goalLines(goals);
                std::string summary;
                for(const auto& line:rendered){CHECK(line.size()<=22);summary+=line;}
                for(auto name:{"Trees","Wisps","Quests"})CHECK(summary.find(name)!=std::string::npos);
                CHECK(summary.find(i==31?"11 relics":"59% per area")!=std::string::npos);
                auto duplicate=world;
                duplicate["goals"]=Json::array({"Trees","Wisps","Quests"});
                CHECK(effectiveGoals(duplicate).size()==4);
                c.configure(1);
                CHECK(c.values[c.parameterIndex(c.option)]==parameters[c.parameterIndex(c.option)].initial);
                c.configure(-1);
                c.relics=1;CHECK(*c.setupWarning());
                c.relics=0;c.relicChance=1;CHECK(*c.setupWarning());
                c.relicChance=0;
            }else if(i>=28){
                CHECK(inlineUtility(world)==c.talents);
                CHECK(raw.find("\n2|19|2|23\n")!=std::string::npos);
                CHECK(raw.find("\n2|19|8|2|19|bool|false")==std::string::npos);
                CHECK(raw.find("\n2|19|6|Black Market Ore")==std::string::npos);
                CHECK(raw.find("\n3|1|8|2|119|int|375\n")!=std::string::npos);
                CHECK((raw.find("\n2|22|3|39\n")!=std::string::npos)==!c.talents);
                if(c.talents){
                    for(int n=0;n<5;++n){
                        constexpr int slots[]={22,40,26,1,5};
                        const auto grant=std::format("\n2|{}|8|9|{}|int|1\n",slots[n],rewardState(n));
                        CHECK(raw.find(grant)!=std::string::npos);
                    }
                }
            }
            // Removing just the new normal shop descriptions must recover
            // the generator output byte for byte, including hidden slots.
            auto original=result.text;
            for(const auto& reward:result.rewards){
                auto trigger=reward.at("trigger").get<std::string>();
                auto group=trigger.substr(0,trigger.find('|'));
                if(group!="1" && group!="2" && group!="15")continue;
                if(group=="2"){
                    // Price states are the shop slot plus 100. Only check
                    // expansion offers, since presets can reserve other slots.
                    const int slot=std::stoi(trigger.substr(2));
                    CHECK((std::set<int>{1,2,3,5,19,22,26,40}.contains(slot)));
                    const auto price=std::format("\n3|1|8|2|{}|int|",slot+100);
                    auto offset=result.text.find(price);
                    CHECK(offset!=std::string::npos && result.text.find(price,offset+1)==std::string::npos);
                    offset+=price.size();
                    auto cost=result.text.substr(offset,result.text.find_first_of("\r\n",offset)-offset);
                    CHECK(!cost.empty() && cost.find_first_not_of("0123456789")==std::string::npos && std::stoi(cost)>0);
                    const auto grant=std::format("\n{}|{}\n",trigger,rewardAction(rewardIndex(reward.at("state").get<int>())));
                    const auto title="\n"+trigger+"|6|"+reward.at("name").get<std::string>()+"\n";
                    CHECK(result.text.find(grant)!=std::string::npos && result.text.find(title)!=std::string::npos);
                    ++twillenOffers;
                }
                auto prefix="\n3|1|17|2|"+trigger+"|";
                if(raw.find(prefix)!=std::string::npos)continue;
                auto start=original.find(prefix);
                CHECK(start!=std::string::npos);
                auto end=original.find('\n',start+1);
                CHECK(end!=std::string::npos);
                auto description=original.substr(start+prefix.size(),end-start-prefix.size());
                CHECK(!description.empty() && description.find_first_of("|\r")==std::string::npos);
                if(trigger=="2|2" && reward.at("name")=="Radiant Hammer")
                    CHECK(description.starts_with("Radiant Hammer for Spirit Smash.") && description.find("2.5x")!=std::string::npos);
                original.erase(start+1,end-start);
            }
            auto grant=startingWellGrant(raw);
            if(!grant.empty() && raw.find("\n"+grant)==raw.npos){
                auto pos=original.find("\n"+grant);
                CHECK(pos!=original.npos);
                original.erase(pos+1,grant.size());
            }
            CHECK(original==raw);
            CHECK(adaptSeed(c,result.text).text==result.text);
            CHECK(result.rewards.size()==size_t((c.talents?27:0)+(c.elements?(c.legacyRoute?25:variantCount+2+(c.skulls.has(Skulls::Hollow)?0:5)):0)));
            if(i>=20 && i<28){
                // Play through the generated flags in both directions. Reload
                // after every pickup so that partial inventories are covered.
                auto items=Json::parse(std::ifstream(job.directory/"rewards.json"));
                CHECK(items==result.rewards);
                if(i%2)std::reverse(items.begin(),items.end());
                const int slot=i-20;
                const unsigned skulls=(extraSeed+slot*137u)%(1u<<Skulls::Count);
                const Json meta={{"slot",slot},{"rewardVersion",8},{"seed",extraSeed},
                                 {"talents",c.talents},{"elements",c.elements},{"skulls",skulls}};
                Talents t;Forge f;SeedValue saved;
                CHECK(restoreRandomizedProgress(meta,slot,Json(nullptr),t,f,saved));
                CHECK(t.enabled==c.talents && f.enabled==c.elements && f.randomized);
                CHECK(t.skulls.mask==skulls && saved.seedValue()==c.seedValue());
                metadata[slot]=meta;
                snapshots[slot]=encodeProgress(t,f,saved);
                std::set<int> flags;
                auto picked=[&](int n){return flags.contains(n);};
                int points=0,shrinePoints=0;
                std::uint64_t variants=0;
                CHECK(!collectWorldRewards(t,f,true,true,picked));
                for(const auto& item:items){
                    const int n=rewardIndex(item.at("state").get<int>());
                    CHECK(n>=0 && n<rewardCount && flags.insert(n).second);
                    CHECK(item.at("name")==rewardName(n));
                    if(n<mapPointCount)++points;
                    else if(n<weaponStart)++shrinePoints;
                    else if(n<recoveryStart && n!=torchReward && n!=shieldReward)variants|=Forge::bit(rewardWeapon(n-weaponStart),rewardVariant(n-weaponStart));
                    CHECK(collectWorldRewards(t,f,true,true,picked));
                    for(int mode=0;mode<5;mode++)CHECK(f.ownsRecovery(Regen::Element(mode))==flags.contains(recoveryStart+mode));
                    CHECK(t.budget()==points+shrinePoints && t.shrines.size()==size_t(shrinePoints) && f.owned==variants && f.torch==flags.contains(torchReward) && f.shield==flags.contains(shieldReward));
                    const auto data=encodeProgress(t,f,saved);
                    t=Talents{};f=Forge{};saved=SeedValue{};
                    CHECK(restoreRandomizedProgress(meta,slot,Json::parse(data.dump()),t,f,saved));
                    CHECK(!collectWorldRewards(t,f,true,true,picked));
                    CHECK(encodeProgress(t,f,saved)==data);
                    ++reloads;
                    if(flags.size()==(items.size()+1)/2)snapshots[slot]=data;
                }
                CHECK(points==(c.talents?22:0) && shrinePoints==(c.talents?5:0));
                CHECK(std::popcount(variants)==(c.elements?variantCount:0));
            }
            if(c.talents){
                CHECK(raw.find("!!remove 3|2")!=std::string::npos);
                bool rejected=false;
                try{adaptSeed(c,raw+"\n21786|1|3|2\n");}catch(const std::runtime_error&){rejected=true;}
                CHECK(rejected);
            }
        }
        CHECK(twillenOffers>0);
        std::cout<<twillenOffers<<" Twillen expansion prices, titles and reward flags checked."<<std::endl;
        if(batch){
            CHECK(reloads==208);
            // Same numeric seed, different slots and partial pickups. Switch
            // without resetting live objects, including back to empty worlds.
            Talents t;Forge f;SeedValue saved;
            for(int slot:{6,7,0,4,5,3,2,1,7,6,0}){
                CHECK(restoreRandomizedProgress(metadata[slot],slot,snapshots[slot],t,f,saved));
                CHECK(encodeProgress(t,f,saved)==snapshots[slot]);
                CHECK(!restoreRandomizedProgress(metadata[slot],slot^1,snapshots[slot],t,f,saved));
                CHECK(encodeProgress(t,f,saved)==snapshots[slot]);
            }
            std::cout<<reloads<<" pickup reloads and 11 same-seed slot loads passed."<<std::endl;
        }
        CHECK(Json::parse(std::ifstream("seed-check-0/rewards.json"))==Json::parse(std::ifstream("seed-check-1/rewards.json")));
        CHECK(Json::parse(std::ifstream("seed-check-0/rewards.json"))!=Json::parse(std::ifstream("seed-check-2/rewards.json")));
        CHECK(Json::parse(std::ifstream("seed-check-17/rewards.json"))==Json::parse(std::ifstream("seed-check-18/rewards.json")));
        CHECK(Json::parse(std::ifstream("seed-check-17/rewards.json"))!=Json::parse(std::ifstream("seed-check-19/rewards.json")));
        // Door records come in hash order. With shuffled doors each record
        // includes two dependent actions. Validate those against the mapping
        // before comparing records by key. All other actions stay in order.
        auto seedLines=[](int index){
            std::ifstream in(std::format("seed-check-{}/world.wotwr",index));
            std::vector<std::string> lines;
            for(std::string line;std::getline(in,line);)lines.push_back(line);
            return lines;
        };
        auto normalize=[](std::vector<std::string>& lines,bool shuffled=false){
            auto assignment=[](const auto& line){return line.starts_with("3|0|8|27|");};
            auto first=std::find_if(lines.begin(),lines.end(),assignment);
            if(shuffled){
                auto it=first;
                for(int n=0;n<32;++n,it+=3){
                    if(lines.end()-it<3 || !assignment(*it))return false;
                    auto end=it->find("|int|",9);
                    if(end==std::string::npos)return false;
                    auto id=it->substr(9,end-9),dest=it->substr(end+5);
                    if(it[1]!=std::format("3|0|8|28|{}|bool|false",id) ||
                       it[2]!=std::format("28|{}|8|28|{}|bool|true",id,dest))return false;
                }
                for(int n=1;n<32;++n)first[n]=std::move(first[n*3]);
                lines.erase(first+32,it);
            }
            auto last=std::find_if_not(first,lines.end(),assignment);
            if(last-first!=32 || std::any_of(last,lines.end(),assignment))return false;
            std::set<std::string> ids;
            for(auto it=first;it!=last;++it){
                auto end=it->find("|int|",9);
                if(end==std::string::npos || !ids.insert(it->substr(9,end-9)).second)return false;
            }
            std::sort(first,last);
            return true;
        };
        for(int i:{0,17}){
            auto first=seedLines(i),again=seedLines(i+1);
            CHECK(normalize(first) && normalize(again));
            CHECK(first==again);
        }
        if(batch)for(int i=20;i<28;i+=2){
            auto first=seedLines(i),again=seedLines(i+1);
            const bool shuffled=bool(extraSeed&4);
            CHECK(normalize(first,shuffled) && normalize(again,shuffled));
            CHECK(first==again);
        }
        return 0;
    }
    {
        Campaign draft;
        draft.textSeed="00012";draft.seed=17;draft.row=15;
        draft.skulls.mask=23;draft.header[15]=true;draft.shuffle=true;
        draft.skulls.titanBonus=400;draft.skulls.wrathBonus=10;
        draft.skulls.colossusBonus=130;draft.skulls.furyBonus=290;
        auto priorTemplate=templates::encode(draft);
        priorTemplate.erase("colossusBonus");priorTemplate.erase("furyBonus");
        priorTemplate.erase("titanBonus");priorTemplate.erase("wrathBonus");
        auto defaults=templates::decode(priorTemplate);
        CHECK(defaults.skulls.titanBonus==50 && defaults.skulls.wrathBonus==50);
        CHECK(defaults.skulls.colossusBonus==50 && defaults.skulls.furyBonus==50);
        draft.mapValues[0]=1;draft.playValues[0]=75;draft.trick[4]=true;
        auto data=templates::encode(draft);
        CHECK(!data.contains("seed") && !data.contains("slot"));
        data["option.launch_fragments.count"]=7;
        data["option.launch_fragments.required"]=4;
        CHECK(templates::encode(templates::decode(data))==data);
        auto root=std::filesystem::temp_directory_path()/("GenesisTemplates-"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::filesystem::create_directory(root);
        templates::Library lib;lib.load(root);
        lib.change("","Saved",data);lib.load(root);
        CHECK(lib.entries.at("Saved")==data);
        auto rejects=[&](auto action){try{action();}catch(...){return true;}return false;};
        CHECK(rejects([&]{lib.change("","Saved",data);}));
        lib.change("Saved","Renamed",data);lib.load(root);
        CHECK(!lib.entries.contains("Saved") && lib.entries.at("Renamed")==data);
        auto invalid=data;invalid["option.launch_fragments.required"]=8;
        CHECK(rejects([&]{lib.change("Renamed","Renamed",invalid);}));
        invalid=data;invalid.erase("talents");
        CHECK(rejects([&]{templates::decode(invalid);}));
        invalid=data;invalid["logic"]=42;
        CHECK(rejects([&]{templates::decode(invalid);}));
        lib.load(root);CHECK(lib.entries.at("Renamed")==data);
        lib.change("Renamed","");lib.load(root);CHECK(lib.entries.empty());
        for(auto reserved:{"First Journey","Save current settings","Undo last template"})
            CHECK(rejects([&]{lib.change("",reserved,data);}));
        for(auto key:{"Broken","First Journey"}){
            auto mixed=templates::Json{{"schema",1},{"templates",{{"Usable",data},{key,key==std::string("Broken")?invalid:data}}}}.dump();
            std::ofstream(lib.path)<<mixed;
            CHECK(rejects([&]{lib.load(root);}));
            CHECK(!lib.writable && lib.entries.size()==1 && lib.entries.at("Usable")==data);
            CHECK(rejects([&]{lib.change("Usable","");}));
            std::string preserved;
            std::getline(std::ifstream(lib.path),preserved);
            CHECK(preserved==mixed);
        }
        for(auto text:{"{","{\"schema\":0,\"templates\":{}}"}){
            std::ofstream(lib.path)<<text;
            CHECK(rejects([&]{lib.load(root);}));
            CHECK(rejects([&]{lib.change("","New",data);}));
            CHECK(std::filesystem::file_size(lib.path)==std::string_view(text).size());
        }
        std::filesystem::remove(lib.path);std::filesystem::remove(root);
        for(int i:{3,0,1,2}){
            auto next=templates::starter(i);
            templates::apply(draft,templates::decode(templates::encode(next)));
            CHECK(draft.seedValue()=="00012" && draft.row==15 && !draft.skulls.mask && draft.wisps);
            auto flags=clientPreferences(draft).at("Flags");
            for(auto name:{"AlwaysShowWarps","SelectInLogicFilterByDefault","HideWarpFilter"})CHECK(flags.at(name)==true);
            CHECK(draft.header[40] && draft.header[41] && !*draft.setupWarning());
            CHECK(draft.header[15]==(i==3) && draft.logic==(i==2) && draft.spawn==(i==1));
        }
    }
    CHECK(controllerTest::run()==0);
    {
        using enum BookTab;
        auto tab=Map;
        for(auto page:{Talents,Inventory,Wheel,Affinities,Debug,Map}){
            auto next=adjacentTab(tab,true,true);
            CHECK(next==page && adjacentTab(next,false,true)==tab);
            tab=next;
        }
        CHECK(adjacentTab(Wheel,true,false)==Debug && adjacentTab(Debug,false,false)==Wheel);
    }
    {
        Arsenal gear;
        for(int w=0;w<int(Weapon::Count);++w){
            for(int i=variants(w);i>=0;--i){
                gear.select(Weapon(w),i);
                CHECK(icon_element(w,gear,Regen::Base,true)==weapons[w][i].element);
                CHECK(icon_element(w,gear,Regen::Base,false)==Original);
                CHECK(icon_element(-1,gear,Regen::Base,true)==Original);
            }
        }
        constexpr Affinity expected[]={Ember,Radiant,Frost,Storm,Wind,Original};
        for(int i=0;i<Regen::Count;++i)
            CHECK(icon_element(Forge::weaponCount,gear,Regen::Element(i),true)==expected[i]);
    }
    SeedEditor editor;
    editor.begin("12345");editor.type('0');editor.move(0,1);editor.type(editor.keys[editor.pos]);
    CHECK(editor.draft=="0A");editor.erase();CHECK(editor.draft=="0");
    CHECK(!editor.valid(" ") && !editor.valid("Test ") && !editor.valid("a\nb") && !editor.valid(std::string(33,'a')));
    SeedValue originalSeed,loadedSeed;
    for(std::string value:{"0","1","12345","999999999","00012345","00","1234567890","12345678901234567890123456789012"}){
        Campaign input;input.seed=987654321;input.beginDigits();
        for(char ch:value)input.typeDigit(ch-'0');
        CHECK(input.typedDigits==value);
        input.finishDigits(true);
        CHECK(input.seedValue()==value && !input.editing && input.typedDigits.empty());
        CHECK(arguments(input).at(3)=="--seed="+value);
        loadSeed(loadedSeed,savedSeed(input));
        CHECK(loadedSeed.seedValue()==value);
    }
    {
        Campaign input;input.seed=12345;input.beginDigits();input.adjust(1);input.typeDigit(9);
        input.finishDigits(false);
        CHECK(input.seedValue()=="12345" && input.typedDigits.empty() && !input.editing);
        input.beginDigits();input.digit=8;input.adjust(1);input.finishDigits(true);
        CHECK(input.seedValue()=="12346");
    }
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
    CHECK(defaults["Flags"]["AlwaysShowWarps"]==true);
    CHECK(startingWellGrant("Flags: Gorlek\n")=="3|0|5|16\n");
    CHECK(startingWellGrant("Flags: Random Spawn\nSpawn: -150, -4237  // EastHollow.Teleporter\r\n")=="3|0|5|5\n");
    CHECK(startingWellGrant("Flags: Random Spawn\nSpawn: -681, -4309  // MarshSpawn.OpherBarrier\n").empty());
    CHECK(startingWellGrant("Flags: Random Spawn\n3|1|4|22|0|1|2|Warp to Spawn\n").empty());
    CHECK(defaults.at("Flags").size()==19 && defaults.at("Values").size()==3);
    CHECK(defaults["Flags"]["DisableAutoaim"]==false && defaults["Flags"]["DisableShowSecrets"]==false);
    auto originalArgs=arguments(prefs);
    prefs.page=4;prefs.turnPage(-1);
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
            if(page==6 && i+1==prefs.count() && prefs.talents){
                CHECK(settings==defaults);
                prefs.talents=false;prefs.configure(d);
                CHECK(clientPreferences(prefs).at(section).at(item.key)!=defaults.at(section).at(item.key));
                prefs.configure(-d);prefs.talents=true;continue;
            }
            CHECK(settings.at(section).at(item.key)!=defaults.at(section).at(item.key));
            CHECK(arguments(prefs)==originalArgs);
            prefs.configure(-d);CHECK(clientPreferences(prefs)==defaults);
        }
    }
    prefs.option=2;prefs.disableFilter=true;prefs.configure(1);
    CHECK(clientPreferences(prefs)["Flags"]["SelectInLogicFilterByDefault"]==false && prefs.mapValues[2]==1);
    for(int tab:{7,4,5,6}){prefs.turnPage(1);CHECK(prefs.page==tab && prefs.option==0);}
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
        for(int version=1;version<=8;version++){
            metadata["rewardVersion"]=version;
            CHECK(worldRewardVersion(metadata,7)==version);
        }
        for(auto invalid:Json::array({0,-1,9,2.5,"3",false,nullptr})){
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
    setup.move(1);CHECK(setup.row==8 && setup.combatLock);
    setup.adjust(1);CHECK(!setup.combatLock);
    setup.move(1);CHECK(setup.row==15);
    setup.move(1);CHECK(setup.row==9);
    setup.shuffle=true;setup.move(-1);CHECK(setup.row==15);
    CHECK(setup.mainRows().size()==10);
    for(int id:{8,7,6,4,3,2,1,0,9}){setup.move(-1);CHECK(setup.row==id);}
    setup.row=15;
    setup.move(-1);CHECK(setup.row==8);setup.row=9;
    setup.move(1);CHECK(setup.row==0);setup.shuffle=false;
    {
        Talents t,loaded;
        Forge gear,restored;
        SeedValue seed,saved;
        auto legacy=encodeProgress(t,gear,seed);
        legacy.erase("skulls");legacy.erase("lastWell");legacy.erase("combatLock");
        t.combatLock=false;
        for(unsigned bits=0;bits<(1u<<Skulls::Count);++bits){
            t.skulls={};
            for(int i=0;i<Skulls::Count;++i)if(bits&(1u<<i))t.skulls.toggle(i);
            CHECK(t.skulls.count()==std::popcount(bits));
            const auto data=encodeProgress(t,gear,seed);
            CHECK(decodeProgress(data,loaded,restored,saved));
            CHECK(loaded.skulls.mask==bits && !loaded.enabled && !loaded.combatLock);
        }
        CHECK(loaded.skulls.incoming(true)==3.f && loaded.skulls.incoming(false)==2.f);
        CHECK(loaded.skulls.outgoing(true)==1.125f && loaded.skulls.outgoing(false)==1.5f);
        CHECK(loaded.skulls.health(100,false)==150 && loaded.skulls.health(100,true)==150);
        CHECK(loaded.skulls.cooldown(5)==4);
        Skulls sliders;
        CHECK(!sliders.adjust(Skulls::Titan,1) && sliders.titanBonus==50);
        CHECK(Skulls::pointerRow(329,136)==0 && Skulls::pointerRow(434,178)==1);
        CHECK(Skulls::pointerRow(459,151)==-1 && Skulls::pointerRow(500,136)==-1);
        CHECK(Skulls::pointerRow(330,200)==Skulls::Colossus && Skulls::pointerRow(330,240)==Skulls::Fury);
        CHECK(Skulls::move(Skulls::Wrath,1)==Skulls::Colossus && Skulls::move(Skulls::Famine,-1)==Skulls::Fury);
        CHECK(Skulls::move(Skulls::Titan,-1)==Skulls::Iron && Skulls::move(Skulls::Iron,1)==Skulls::Titan);
        Skulls battle;bool lock=true;
        CHECK(battle.readOptions("2111100000000110010400200100",lock));
        CHECK(!lock && battle.mask==3075 && battle.titanBonus==10 && battle.wrathBonus==400);
        CHECK(battle.colossusBonus==200 && battle.furyBonus==100);
        CHECK(battle.adjust(Skulls::Fury,1) && battle.furyBonus==110 && battle.wrathBonus==400);
        CHECK(battle.adjust(Skulls::Fury,-1) && battle.adjust(Skulls::Colossus,1) && battle.colossusBonus==210);
        CHECK(battle.adjust(Skulls::Colossus,-1));
        {
            using Stage=HealthTrace::Stage;
            using Source=HealthTrace::Source;
            HealthTrace trace;
            CHECK(trace.sample(Stage::Spawn,24,1,Source::World));
            CHECK(trace.sample(Stage::Update,24,1,Source::World));
            CHECK(trace.sample(Stage::Update,24,1,Source::Progress));
            CHECK(trace.sample(Stage::Update,24,2,Source::Progress));
            trace.maximum=48;
            for(int i=0;i<10000;++i)CHECK(!trace.sample(Stage::Update,48,2,Source::Progress));
            CHECK(!trace.firstDamage(0) && trace.firstDamage(12) && !trace.firstDamage(12));
            CHECK(trace.sample(Stage::Update,24,2,Source::Progress));
            HealthTrace direct;
            CHECK(direct.sample(Stage::Update,32,2,Source::Campaign) && !direct.spawned);
            for(int i=0;i<1000;++i)direct.sample(Stage::Update,float(i),2,Source::Campaign);
            CHECK(direct.changes==24 && !direct.allowChange() && direct.firstDamage(12));
        }
        SkullEncounter encounter;
        {
            Skulls mods;mods.toggle(Skulls::Titan);mods.titanBonus=100;
            mods.toggle(Skulls::Colossus);mods.colossusBonus=200;
            for(float base:{24.f,32.f}){
                int key=0;
                SkullEncounter::Health hp{base,base};
                CHECK(encounter.scale(&key,hp,mods.factor(Skulls::Titan)));
                CHECK(hp.maximum==base*2 && hp.current==base*2);
                hp.current-=12;
                CHECK(!encounter.scale(&key,hp,2) && hp.current==base*2-12);
                CHECK(hp.current/hp.maximum==(base==24?.75:.8125));
                hp={base,base/2};
                CHECK(encounter.scale(&key,hp,2) && hp.current==base && hp.maximum==base*2);
                encounter.destroy(&key);
                CHECK(encounter.scale(&key,hp,mods.factor(Skulls::Colossus)) && hp.maximum==base*6);
                encounter.destroy(&key);
                hp={base,0};
                CHECK(!encounter.scale(&key,hp,2) && !hp.current);
                hp.current=base;
                CHECK(!encounter.scale(&key,hp,1) && hp.maximum==base);
            }
        }
        int regular=1,boss=2,add=3;
        CHECK(!encounter.spawn(&regular,false,1));
        CHECK(encounter.spawn(&boss,true,1));
        encounter.signal(2.f);
        CHECK(encounter.spawn(&add,false,2.02f));
        CHECK(!encounter.observe(&regular,2.02f));
        int directAdd=0;
        CHECK(encounter.observe(&directAdd,2.02f) && encounter.observe(&directAdd,4.f));
        encounter.destroy(&directAdd);
        CHECK(!encounter.observe(&directAdd,5.f));
        CHECK(!encounter.active(4) && encounter.boss(&add) && !encounter.boss(&regular));
        for(auto* entity:{&add,&boss}){
            CHECK(battle.health(100,encounter.boss(entity))==300);
            CHECK(battle.incoming(true,encounter.boss(entity))==2);
        }
        CHECK(battle.health(100,encounter.boss(&regular))==110 && battle.incoming(true,false)==5);
        CHECK(!encounter.spawn(&add,false,5) && !encounter.boss(&add));
        CHECK(battle.incoming(false,true)==1);
        battle.toggle(Skulls::BloodPact);
        CHECK(battle.incoming(true,true)==4 && battle.incoming(true,false)==10);
        t.skulls=battle;
        CHECK(decodeProgress(encodeProgress(t,gear,seed),loaded,restored,saved));
        CHECK(loaded.skulls.colossusBonus==200 && loaded.skulls.furyBonus==100 && loaded.skulls.mask==battle.mask);
        CHECK(battle.readOptions("21110100100111010400",lock) && lock && battle.wrathBonus==400 && !battle.has(Skulls::Fury));
        CHECK(!battle.readOptions("2111100000000110010400200401",lock));
        CHECK(battle.read(Json{{"skulls",3},{"wrathBonus",400}}));
        CHECK(battle.health(100,true)==100 && battle.incoming(true,true)==1);
        CHECK(sliders.pointerDirection(0,325)==0);
        sliders.toggle(Skulls::Titan);sliders.toggle(Skulls::Wrath);
        CHECK(sliders.pointerDirection(0,325)==-1 && sliders.pointerDirection(1,438)==1);
        CHECK(sliders.pointerDirection(1,375)==0);
        for(int i=0;i<50;i++){sliders.adjust(Skulls::Titan,-1);sliders.adjust(Skulls::Wrath,1);}
        CHECK(sliders.titanBonus==10 && sliders.wrathBonus==400 && sliders.health(100,false)==110);
        CHECK(sliders.health(100,true)==100 && sliders.incoming(true)==5 && sliders.incoming(false)==1);
        sliders.toggle(Skulls::BloodPact);
        CHECK(sliders.incoming(true)==10 && !sliders.adjust(Skulls::BloodPact,1));
        sliders.toggle(Skulls::Titan);
        CHECK(sliders.health(100,false)==100 && !sliders.adjust(Skulls::Titan,1));
        sliders.toggle(Skulls::Titan);
        CHECK(sliders.adjust(Skulls::Titan,1) && sliders.titanBonus==20);
        t.skulls=sliders;
        auto scaled=encodeProgress(t,gear,seed);
        CHECK(decodeProgress(scaled,loaded,restored,saved) && loaded.skulls.titanBonus==20 && loaded.skulls.wrathBonus==400);
        scaled["titanBonus"]=405;
        CHECK(!decodeProgress(scaled,loaded,restored,saved));
        scaled.erase("titanBonus");scaled.erase("wrathBonus");
        CHECK(decodeProgress(scaled,loaded,restored,saved) && loaded.skulls.titanBonus==50 && loaded.skulls.wrathBonus==50);
        CHECK(decodeProgress(legacy,loaded,restored,saved) && loaded.skulls.mask==0 && loaded.combatLock);
        auto meta=Json{{"slot",1},{"seed",1},{"talents",false},{"elements",false},{"skulls",3}};
        CHECK(restoreRandomizedProgress(meta,1,legacy,loaded,restored,saved) && loaded.skulls.mask==3);
        meta["titanBonus"]=400;meta["wrathBonus"]=30;
        CHECK(restoreRandomizedProgress(meta,1,legacy,loaded,restored,saved) && loaded.skulls.health(100,false)==500 && loaded.skulls.wrathBonus==30);
        loaded.skulls.mask=0;loaded.skulls.wellSaved=true;loaded.skulls.x=-522.5f;
        auto edited=encodeProgress(loaded,restored,saved);
        meta["combatLock"]=false;
        CHECK(restoreRandomizedProgress(meta,1,edited,loaded,restored,saved) && !loaded.combatLock);
        meta.erase("combatLock");
        CHECK(restoreRandomizedProgress(meta,1,edited,loaded,restored,saved));
        CHECK(loaded.combatLock);
        CHECK(!loaded.skulls.mask && loaded.skulls.wellSaved && loaded.skulls.x==-522.5f);
        edited["skulls"]=1u<<Skulls::Count;
        CHECK(!decodeProgress(edited,loaded,restored,saved));
    }
    setup.row=1;setup.adjust(1);CHECK(setup.shuffle);
    setup.row=0;setup.adjust(-1);CHECK(setup.difficulty==0);
    for(int page=1;page<=4;page++){
        setup.page=page;
        for(int i=0;i<setup.count();i++){setup.option=i;setup.configure(1);}
    }
    CHECK(setup.logic==1 && setup.doors && setup.trick.back() && setup.header.back() && setup.count()==8);
    setup.page=5;CHECK(setup.count()==5 && std::size(parameters)==71);
    for(int i=0;i<int(std::size(parameters));i++){
        setup.option=i;CHECK(setup.parameterIndex(i)==i);
        setup.configure(1);CHECK(setup.values[i]!=parameters[i].initial);
    }
    CHECK(parameters[0].header==1 && parameters[0].initial==1);
    setup.editing=true;setup.seed=0;setup.adjust(-1);CHECK(setup.seed==900000000);
    setup.digit=8;setup.adjust(1);CHECK(setup.seed==900000001);
    Forge forge;
    {
        Forge gear,loaded;
        Talents t,copy;SeedValue seed;
        auto& q=gear.glades;
        FrostTrial trial;
        CHECK(q.visit(0,0)<0 && !trial.start(q) && !gear.craftHammer());
        CHECK(q.visit(-307,-4153)==0 && q.visit(-306,-4153)<0);
        q.accepted=true;
        CHECK(!q.forgeOpen() && q.visit(-799,-4310)==1 && q.forgeOpen());
        CHECK(trial.start(q) && !trial.start(q));
        CHECK(!trial.tick(1.51f,0,0) && trial.ice[0].delay>0);
        CHECK(!trial.tick(1.31f,2,0));
        CHECK(!trial.strike(66) && trial.secondPhase());
        CHECK(!trial.tick(2.2f,0,0) && trial.ice[2].delay>0);
        CHECK(trial.tick(1.31f,0,0) && !trial.tick(.4f,3,3));
        trial.lose();
        CHECK(!trial.strike(999) && !q.cleared && trial.start(q));
        CHECK(trial.health==120 && !trial.elapsed && !trial.ice[1].delay);
        CHECK(trial.strike(120) && !trial.strike(1));
        q.cleared=true;
        CHECK(!q.rush() && !trial.start(q) && gear.craftHammer() && !gear.craftHammer());
        CHECK(q.visit(-150,-4237)==2 && q.rush() && trial.start(q));
        CHECK(trial.strike(120) && !gear.craftHammer());
        auto saved=encodeProgress(t,gear,seed);
        CHECK(decodeProgress(saved,copy,loaded,seed) && loaded.glades.rush() && !loaded.craftHammer());
        for(auto bad:{Json(-1),Json(64),Json(2.1),Json(0)}){
            auto malformed=saved;malformed["glades"]["memories"]=bad;
            CHECK(!decodeProgress(malformed,copy,loaded,seed) && loaded.glades.rush());
        }
        saved["randomized"]=true;CHECK(!decodeProgress(saved,copy,loaded,seed));
        saved["schema"]=10;saved.erase("glades");
        CHECK(decodeProgress(saved,copy,loaded,seed) && !loaded.glades.accepted && !loaded.craftHammer());
    }
    CHECK(forge.valid() && Forge::lesson(8)==0 && Forge::lesson(7)==450);
    CHECK(Regen{}.native() && Forge{}.recovery==Regen::Base);
    for(int col=1;col<Regen::Count;++col){
        Forge f;
        auto mode=Regen::fromColumn(col);
        CHECK(!f.ownsRecovery(mode) && f.ownsRecovery(Regen::Base));
        CHECK(f.quoteRecovery(col,false,10,999,true)==Forge::NeedsWeapon);
        CHECK(f.quoteRecovery(col,true,10,999,false)==Forge::Locked);
        CHECK(f.quoteRecovery(col,true,10,Forge::price(col)-1,true)==Forge::TooPoor);
        if(col>1)CHECK(f.quoteRecovery(col,true,Forge::discoveries(col)-1,999,true)==Forge::NeedsOre);
        CHECK(f.quoteRecovery(col,true,Forge::discoveries(col),Forge::price(col),true)==Forge::Purchase);
        f.randomized=true;
        CHECK(f.quoteRecovery(col,true,10,999,true)==Forge::Locked);
        f.grantRecovery(mode);
        CHECK(f.quoteRecovery(col,true,0,0,false)==Forge::Equip);
        CHECK(std::popcount(f.recoveryOwned)==1);
        for(float budget:{0.f,.5f,1.f}){
            Regen r{mode};
            CHECK(r.start());
            r.energyCost=.5f;
            int attempts=0;
            auto pay=[&](float cost){++attempts;return budget>=cost;};
            r.advance(.2,true,100);
            CHECK(r.payOnRelease(Regen::Casting,pay) && !attempts);
            r.advance(.8,false,100);
            bool ok=mode==Regen::Wind || budget>=.5f;
            CHECK(r.payOnRelease(Regen::Casting,pay)==ok);
            CHECK(attempts==int(mode!=Regen::Wind));
            if(!ok)CHECK(r.phase==Regen::Idle && !r.heal && !r.guard && !r.gain);
            auto before=r.phase;
            r.advance(.1,false,100);
            CHECK(r.payOnRelease(before,pay) && attempts==int(mode!=Regen::Wind));
            r.reset();r.start();r.advance(.3,true,100);r.interrupt();
            CHECK(r.payOnRelease(Regen::Casting,pay) && attempts==int(mode!=Regen::Wind));
        }
    }
    {
        Forge legacy,loaded;Talents t;SeedValue seed;
        legacy.randomized=true;legacy.recovery=Regen::Fire;
        auto data=encodeProgress(t,legacy,seed);
        data.erase("recoveryOwned");
        CHECK(decodeProgress(data,t,loaded,seed) && loaded.recovery==Regen::Base);
        loaded.grantRecovery(Regen::Fire);loaded.recovery=Regen::Fire;
        auto picked=encodeProgress(t,loaded,seed);
        CHECK(decodeProgress(picked,t,loaded,seed) && loaded.recovery==Regen::Fire);
        data["regenerate"]=int(Regen::Lightning);
        CHECK(decodeProgress(data,t,loaded,seed) && loaded.recovery==Regen::Base);
    }
    for(int col=0;col<Regen::Count;++col){
        Forge gear,loaded;
        gear.recovery=Regen::fromColumn(col);
        gear.grantRecovery(gear.recovery);
        CHECK(Regen{gear.recovery}.column()==col);
        const Regen spell{gear.recovery};
        for(int node=0;node<15;++node){
            const bool compatible=node==6?spell.kind!=Regen::Wind:
                node==8?spell.kind==Regen::Fire:
                node==9?spell.kind==Regen::Frost:node==10?spell.kind==Regen::Lightning:
                node==11?spell.kind==Regen::Radiant:
                (node!=5 && node!=14) || (spell.kind!=Regen::Radiant && !spell.native());
            CHECK(spell.supportsTalent(node)==compatible);
        }
        Talents t;SeedValue seed;
        auto data=encodeProgress(t,gear,seed);
        CHECK(decodeProgress(data,t,loaded,seed) && loaded.recovery==gear.recovery);
        data.erase("regenerate");
        CHECK(decodeProgress(data,t,loaded,seed) && loaded.recovery==Regen::Base);
        for(auto bad:{Json(-1),Json(int(Regen::Count)),Json(1.5),Json("Fire")}){
            data["regenerate"]=bad;
            CHECK(!decodeProgress(data,t,loaded,seed) && loaded.recovery==Regen::Base);
        }
    }
    for(int w=0;w<Forge::weaponCount;w++){
        CHECK(forge.quote(w,0,false,0,0,false)==Forge::NeedsWeapon);
        CHECK(forge.quote(w,0,true,0,0,false)==Forge::Equip);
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
    CHECK(forge.owned==0x1ffffffffffull);
    {
        Talents t;t.enabled=true;t.pickups={8,18};t.selected[15]=16;t.selected[16]=32;
        SeedValue seed;Forge copy;Talents restored;
        forge.torch=true;CHECK(forge.wheel.place(0,12) && forge.wheel.place(1,11));
        auto data=encodeProgress(t,forge,seed);
        CHECK(decodeProgress(Json::parse(data.dump()),restored,copy,seed));
        CHECK(copy.owned==forge.owned && copy.equipped==forge.equipped && restored.selected==t.selected);
        CHECK(copy.torch && copy.wheel.slots==forge.wheel.slots);
        auto legacyStarter=data;legacyStarter["trees"][15]=1;legacyStarter["trees"][16]=2;
        CHECK(decodeProgress(legacyStarter,restored,copy,seed) && restored.unspent()==2);
        CHECK(!restored.selected[15] && !restored.selected[16]);
        for(int button=0;button<3;++button){
            auto bound=data;bound["torchButton"]=button;
            CHECK(decodeProgress(bound,restored,copy,seed) && copy.torchButton==button);
        }
        for(Json invalid:{Json(-2),Json(3),Json(0.5),Json(4294967296ULL)}){
            auto malformed=data;malformed["torchButton"]=invalid;
            CHECK(!decodeProgress(malformed,restored,copy,seed));
        }
        auto unearned=data;unearned["torch"]=false;
        CHECK(!decodeProgress(unearned,restored,copy,seed));
        auto corrupt=data;corrupt["wheel"][1]=0;
        CHECK(!decodeProgress(corrupt,restored,copy,seed));
        corrupt=data;corrupt["wheel"][1]=12;
        CHECK(!decodeProgress(corrupt,restored,copy,seed));
        auto v9=data;v9["schema"]=9;v9.erase("shield");v9.erase("shieldButton");
        v9["equipped"].get_ref<Json::array_t&>().resize(9);v9["variants"]=0x1fffffffffull;
        CHECK(decodeProgress(v9,restored,copy,seed) && copy.torch && !copy.shield);
        CHECK(!copy.placeAbility(2,Wheel::shield,true));
        copy.shield=true;CHECK(copy.placeAbility(2,Wheel::shield,true));
        copy.shieldButton=1;copy.torchButton=0;
        auto both=encodeProgress(t,copy,seed);
        CHECK(decodeProgress(both,restored,copy,seed) && copy.shieldButton==1 && copy.torchButton==0);
        both["shieldButton"]=0;CHECK(!decodeProgress(both,restored,copy,seed));
        auto prior=data;prior["schema"]=8;prior.erase("torch");prior.erase("wheel");
        prior["equipped"].get_ref<Json::array_t&>().resize(8);prior["variants"]=0x1ffffffffull;
        CHECK(decodeProgress(prior,restored,copy,seed) && !copy.torch && copy.wheel.position(11)==11);
        data["schema"]=7;data["trees"].get_ref<Json::array_t&>().resize(15);
        data["equipped"].get_ref<Json::array_t&>().resize(6);
        CHECK(!decodeProgress(data,restored,copy,seed));
        data["variants"]=0x1ffffff;
        CHECK(decodeProgress(data,restored,copy,seed) && copy.equipped[5]==4 && !copy.equipped[6] && !copy.equipped[7]);
        CHECK(!restored.selected[15] && !restored.selected[16]);
        for(int tree:{15,16}){
            CHECK(weaponTree(treeWeapon(tree))==tree);
            for(int i=4;i<15;i++){
                t.selected[tree]=1u<<i;
                bool changed=false;
                for(float gap:{.2f,2.f})for(float range:{2.f,6.f})for(bool air:{false,true}){
                    Contact c{gap,range,air,false,false,true,false};
                    auto hit=t.weaponHit(tree,c,true,true,{1},air?1:2);
                    auto off=t.weaponHit(tree,c,true,false);
                    CHECK(off.power==1 && off.force==1 && !off.stun && !off.energy && !off.life);
                    changed|=hit.power!=1 || hit.force!=1 || hit.stun || hit.energy || hit.life;
                }
                if(i==8)CHECK(t.has(tree,8));else CHECK(changed);
            }
        }
    }
    CHECK(rewardIndex(29)==-1 && rewardIndex(100)==-1 && rewardState(torchReward)==37);
    for(int i=0;i<rewardCount;i++)CHECK(rewardIndex(rewardState(i))==i);
    for(int i=1;i<=4;i++)CHECK(Forge::bit(5,i)==(1u<<(20+i)) && rewardName(47+i)==weapons[5][i].name);
    forge.equipped[0]=6;CHECK(!forge.valid());
    CHECK(Forge::bit(0,5)==(1u<<20) && !Forge::bit(1,5));
    CHECK(currentShopTitle("Tempest Fang")=="Frost Edge");
    CHECK(currentShopDescription("Tempest Fang for Spirit Edge. Miss to send a gust at a nearby visible foe. Requires the base ability to equip.")==shopRewardDescription(47));
    CHECK(weapons[0][5].element==Frost && weapons[0][6].element==Wind);
    CHECK(rewardName(47)=="Frost Edge" && rewardName(30)=="Storm Edge");
    using Choice=Talents::Choice;
    Talents preview;
    preview.enabled=true;
    CHECK(preview.choice(0,4)==Choice::Shared && preview.choice(7,0)==Choice::Exploration);
    CHECK(preview.choice(0,8)==Choice::Prerequisite);
    for(int id=0;id<22;++id)preview.pickups.insert(id);
    for(unsigned mask=0;mask<=0x7fff;mask++){
        if(!Talents::valid_tree(mask,0))continue;
        preview.selected[0]=mask;
        for(int i=0;i<15;i++){
            auto action=preview.choice(0,i);
            bool allowed=Talents::valid_tree(mask^(1u<<i),0);
            CHECK((action==Choice::Buy || action==Choice::Refund)==allowed);
            CHECK(preview.hint(0,i)[0]);
            CHECK(preview.toggle(0,i)==allowed);
            CHECK(preview.selected[0]==(allowed?(mask^(1u<<i)):mask));
            preview.selected[0]=mask;
        }
    }
    preview.selected[0]=0x1110;
    CHECK(preview.choice(0,13)==Choice::Capstone && preview.choice(0,4)==Choice::Dependent);
    preview.selected[0]|=0x60;
    CHECK(preview.choice(0,7)==Choice::Full);
    {
        using Edit=Talents::Edit;
        {
            Talents t;t.enabled=true;t.pickups={28,43};t.selected[0]=80;
            Forge f;
            CHECK(t.valid() && t.unspent()==0);
            LightAccount money{806,17};
            bool writable=false;
            auto commit=[&](int fee){
                return checkout(fee,[&]{return money;},[&](int cost){return money.payRefund(cost,true);},
                    [&](auto prior){money=prior;},[&]{return writable;});
            };
            CHECK(t.editChoice(0,6,806,commit)==Edit::Failed && t.has(0,6));
            CHECK(money.balance==806 && money.totalSpent==17);
            writable=true;
            CHECK(t.editChoice(0,6,806,commit)==Edit::Refunded && t.unspent()==1);
            CHECK(money.balance==756 && money.totalSpent==67);
            CHECK(t.editChoice(0,6,756,commit)==Edit::Learned && t.unspent()==0);
            auto third=[](int i){return i==mapPointCount;};
            CHECK(collectWorldRewards(t,f,true,true,third) && t.unspent()==1);
            CHECK(!collectWorldRewards(t,f,true,true,third) && t.unspent()==1);
            CHECK(money.payRefund(50,false) && money.balance==706 && money.totalSpent==67);
        }
        for(int tree:{0,7}){
            Talents t;t.enabled=true;t.syncOre(3);t.pickups.insert(18);
            LightAccount money{49,17};bool writable=true;
            auto commit=[&](int price){
                return checkout(price,[&]{return money;},[&](int cost){
                    money.balance-=cost;money.totalSpent+=cost;return true;
                },[&](auto prior){money=prior;},[&]{return writable;});
            };
            CHECK(t.editChoice(tree,firstNode(tree),49,commit)==Edit::Learned && money.balance==49);
            CHECK(t.editChoice(tree,firstNode(tree),49,commit)==Edit::Insufficient && t.has(tree,firstNode(tree)));
            money.balance=50;writable=false;
            CHECK(t.editChoice(tree,firstNode(tree),50,commit)==Edit::Failed && t.has(tree,firstNode(tree)));
            CHECK(money.balance==50 && money.totalSpent==17);
            writable=true;
            CHECK(t.editChoice(tree,firstNode(tree),50,commit)==Edit::Refunded && !t.has(tree,firstNode(tree)));
            CHECK(money.balance==0 && money.totalSpent==67 && t.seekerFree()==1 && t.unspent()==1);
        }
        Talents s;s.enabled=true;s.syncOre(12);
        for(int i:{4,5,6,7})CHECK(s.toggle(7,i));
        CHECK(!s.toggle(7,0) && s.valid() && !s.seekerFree() && !s.unspent());
        CHECK(s.choice(7,7)==Talents::Choice::Refund && s.choice(7,8)==Talents::Choice::Disabled);
        Forge gear;SeedValue seed;Talents restored;
        CHECK(decodeProgress(encodeProgress(s,gear,seed),restored,gear,seed) && restored.selected==s.selected);
        CHECK(s.toggle(7,4) && s.toggle(7,0) && s.seekerFree()==0);
        CombatLock lock;lock.restrictChanges=false;lock.engage();CHECK(lock.danger() && !lock.locked());
        std::istringstream input("a, Marsh, Resource, Ore, group, 1, ore, 5, , 2, 1, 0, 0\nb, Marsh, Shard, xx, group, 1, shard, 6, , 9, 5, 0, 0\nc, Other, Shop, Ore, group, 1, xx, 7, , 2, 1, 0, 0\n");
        auto list=parseFieldPickups(input);CHECK(list.size()==2);
        FieldSurvey scan;scan.scan(list,0,1,12,[](int,int id){return id==6;});
        CHECK(scan.ore.size()==1 && scan.dx==2 && !scan.dy && scan.remaining.at("Marsh")==1);
        scan.scan(list,0,1,12,[](int,int){return 1;});
        CHECK(scan.ore.empty() && scan.remaining.at("Marsh")==0 && scan.nearest>1e19f);
    }
    Talents points;
    points.enabled=true;
    CHECK(!points.toggle(0,0));
    for(int id=0;id<22;++id)points.pickups.insert(id);
    points.upgrades=255;
    CHECK(points.unspent()==22 && !points.toggle(0,8));
    for(int i=0;i<5;i++){
        for(int node:{4,8,9,12})CHECK(points.toggle(i,node));
        CHECK(!points.toggle(i,13) && !points.toggle(i,4));
        if(i<2)CHECK(points.toggle(i,10) && !points.toggle(i,11));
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
    CHECK(points.unspent()==5 && points.seekerFree()==0 && points.budget()==27);
    CHECK(!points.toggle(7,1));
    for(int node:{0,1,4,8,12})CHECK(points.toggle(6,node));
    CHECK(points.valid() && !points.unspent() && !points.toggle(5,0));
    {
        Forge gear;SeedValue seed;Talents restored;
        auto saved=Json::parse(encodeProgress(points,gear,seed).dump());
        CHECK(saved["schema"]==12 && !saved.contains("profile") && !saved.contains("builds"));
        CHECK(decodeProgress(saved,restored,gear,seed) && restored.selected==points.selected);
        CHECK(restored.unspent()==0 && restored.budget()==27 && restored.seekerFree()==0);
        saved["shrines"].push_back("sixth");
        CHECK(!decodeProgress(saved,restored,gear,seed));
        CHECK(currentShopTitle("Talent Build Slot")=="Talent Point");
        CHECK(currentShopDescription("Unlock one more talent build. All builds share the same point budget.")==shopRewardDescription(0));
        for(int i=0;i<27;i++)CHECK(rewardName(i)=="Talent Point");
    }
    CHECK(points.contact(0,{.3f},false).energy>=.1f);
    points.upgrades=0;
    CHECK(points.contact(0,{.3f},false).stun==.2f);
    CHECK(points.contact(1,{},false).stun==.4f);
    CHECK(points.contact(2,{},false).force==6);
    CHECK(points.contact(3,{},false).life==1.5f);
    CHECK(points.contact(4,{},false).energy==.2f);
    for(int i=0;i<=Talents::trees;i++)for(int n=0;n<(i==7?int(std::size(seeker)):Talents::choices);n++){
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
        auto legacy=encodeProgress(old,gear,seed);
        legacy["schema"]=5;legacy["equipped"].get_ref<Json::array_t&>().resize(5);
        legacy["trees"].get_ref<Json::array_t&>().resize(8);
        legacy["profile"]=1;
        legacy["builds"]=std::array<std::array<unsigned,7>,6>{};
        legacy["builds"][0][4]=17;
        Talents migrated;
        CHECK(decodeProgress(legacy,migrated,gear,seed));
        CHECK(migrated.selected==old.selected && migrated.has(7,1) && migrated.unspent()==1);
        auto v11=encodeProgress(old,gear,seed);
        v11["schema"]=11;v11["profile"]=1;
        v11["builds"]=std::array<std::array<unsigned,Talents::trees>,6>{};
        v11["builds"][0][4]=17;
        CHECK(decodeProgress(v11,migrated,gear,seed) && migrated.selected==old.selected);
        CHECK(migrated.budget()==3 && migrated.unspent()==1 && migrated.seekerFree()==0);
        CHECK(encodeProgress(migrated,gear,seed)==encodeProgress(old,gear,seed));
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
    {
        Talents t;t.enabled=true;
        int replacements=0;
        for(int tree=0;tree<=Talents::trees;++tree)for(int i=0;i<(tree==7?int(std::size(seeker)):15);++i){
            std::string tip=node(tree,i,false).tip;
            if(tip==node(tree,i,true).tip)continue;
            ++replacements;
            CHECK(!tip.empty() && tip.find("element")==std::string::npos && tip.find("marked")==std::string::npos);
            CHECK(tip.find('\n')==tip.rfind('\n'));
        }
        CHECK(replacements==34);
        CHECK(std::string(node(6,7,false).tip).find("Storm")==std::string::npos);
        t.selected[6]=1u<<7;
        for(float vertical:{-1.f,0.f,1.f}){
            auto reward=t.launchReward(vertical,true,true);
            CHECK(reward.energy==(vertical<=0?.1f:0.f) && !reward.tempo);
            CHECK(!t.launchReward(vertical,false).energy && t.launchReward(vertical,true).tempo==.6f);
        }
        t.selected[6]|=1u<<2;
        CHECK(t.launchReward(1,false,true).energy==.1f && t.launchReward(0,false,true).energy==.1f);
        Contact opening;opening.baseOnly=true;opening.gap=1;opening.range=4;
        Contact repeat=opening;repeat.gap=.999f;repeat.range=4.01f;repeat.air=true;
        for(int tree:{0,1,2,3,4,15,16}){
            t.selected={};t.selected[tree]=1<<8;
            auto hit=opening;hit.gap=2;hit.range=tree==16?2:8;
            auto a=t.weaponHit(tree,hit,true,true);
            CHECK(a.power>1 || a.stun>0 || a.force>1);
            CHECK(t.weaponHit(tree,hit,true,false).power==1);
            hit.baseOnly=false;
            auto original=t.weaponHit(tree,hit,true,true);
            CHECK(original.power==1 && original.force==1 && original.stun==0);
        }
        t.selected={};t.selected[6]=0xf00;
        auto launch=t.launchHit(2,0,false,true);
        CHECK(launch.power==1.12f && launch.stun==.15f && launch.energy==.15f && launch.force==1.5f);
        CHECK(t.launchHit(2.01f,0,false,true).power==1 && t.launchHit(2,0,false,false).power==1);
        for(int tree=8;tree<=11;++tree){
            t.selected={};t.selected[tree]=0xf00;
            auto move=t.motionHit(tree,2,opening);
            CHECK(move.power==1.12f && move.stun==.15f && move.force==1.4f && move.energy==.2f);
            CHECK(t.motionHit(tree,2.01f,opening).power==1 && t.motionHit(tree,2,{}).power==1);
        }
        t.selected={};t.selected[12]=0x180;t.selected[13]=0x500;t.selected[14]=0x300;
        auto a=t.weaponHit(5,opening,false,false),b=t.weaponHit(5,repeat,false,false);
        CHECK(a.power==1.08f && a.energy==.1f && a.stun==0);
        CHECK(b.power==1.12f && std::abs(b.energy-.16f)<.00001f && b.stun==.16f);
        CHECK(t.weaponHit(5,{},false,false).power==1);
        std::cout<<"34 talent replacements for worlds without elemental weapons passed.\n";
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
    CHECK(branches.toggle(13,3) && std::abs(branches.incoming()-.85f)<.001f);
    CHECK(branches.toggle(13,3) && branches.incoming()==1);
    int current=12;
    for(int branch:branchOrder){
        CHECK(branch==current && adjacentBranch(adjacentBranch(branch,1),-1)==branch);
        current=adjacentBranch(current,1);
        if(branch!=7)CHECK(branches.toggle(branch,firstNode(branch)));
    }
    CHECK(current==12 && branches.unspent()==6);
    CHECK(Talents::trees*Talents::choices-7*4==212);
    CHECK(branches.allocated(0)==8 && branches.allocated(1)==2 && branches.allocated(2)==6);
    CHECK(branches.allocated(3)==0 && branches.branchCount(3)==1);
    branches.discoveries={"one","two","three"};
    CHECK(branches.toggle(7,0) && branches.allocated(3)==1 && branches.unspent()==6);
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
    CHECK(branches.contact(0,{},false).life==0 && branches.toggle(0,6));
    CHECK(branches.contact(0,{},false).life==.2f && branches.incoming()==1);
    for(auto lesson:lessons)CHECK(std::string(lesson.tip).find('\n')==std::string::npos);
    {
        // Isolate each modifier from its prerequisites to verify the exact
        // change it contributes. Full legal loadouts are exercised above.
        Talents t;t.enabled=true;
        auto equal=[](Response a,Response b){
            return std::abs(a.power-b.power)<.0001f && std::abs(a.force-b.force)<.0001f &&
                std::abs(a.energy-b.energy)<.0001f && std::abs(a.life-b.life)<.0001f &&
                std::abs(a.stun-b.stun)<.0001f;
        };
        auto checkHit=[&](int w,int i,Contact hit,Response want,bool full=false,bool trained=false){
            t.selected={};t.selected[w]=1u<<i;t.upgrades=trained?1u<<w:0;
            return equal(t.weaponHit(w,hit,full,true),want) && equal(t.weaponHit(weaponTree(Weapon(w)),hit,full,false),{});
        };
        const Contact air{.air=true},charged{.charged=true},elemental{.elemental=true};
        auto technique=[&](int w,int i,Contact hit,StrikeMemory prior,Response want){
            t.selected={};t.selected[w]=1u<<i;t.upgrades=0;
            return equal(t.weaponHit(w,hit,false,true,prior,1),want) &&
                equal(t.weaponHit(w,hit,false,false,prior,1),{});
        };
        CHECK(technique(0,9,{.45f},{1},{.force=.5f,.stun=.12f}));
        CHECK(technique(0,9,{.46f},{1},{}));
        CHECK(technique(0,10,{.5f,1,true},{1},{.power=1.3f}));
        CHECK(technique(0,11,{.6f},{2},{.life=.5f,.energy=.25f}));
        CHECK(technique(1,9,{.35f},{2},{.power=1.35f}));
        CHECK(technique(1,10,{.range=3,.charged=true},{},{.force=2,.stun=.35f}));
        CHECK(technique(1,11,{3,5},{1},{.energy=.7f}));
        CHECK(technique(1,11,{3.01f},{1},{}) && technique(1,11,{1},{2},{}));
        CHECK(technique(2,9,{.range=2},{},{.force=3}));
        CHECK(technique(2,10,{.7f},{1},{.power=1.15f,.force=.5f}));
        CHECK(technique(2,11,{.7f},{2},{.stun=.25f}));
        CHECK(technique(3,9,{1.5f},{1,true},{.power=1.4f}));
        CHECK(technique(3,10,charged,{},{.force=0,.stun=.5f}));
        CHECK(technique(3,11,{2},{1,false,true},{.energy=.5f}));
        CHECK(technique(4,9,{2,7},{1},{.power=1.2f}));
        CHECK(technique(4,9,{2.01f},{1},{}) && technique(4,9,{1},{2},{}));
        CHECK(technique(4,10,{1},{1,false,true},{.power=1.35f}));
        CHECK(technique(4,11,{.5f},{2},{.stun=.15f,.energy=.2f}));
        CHECK(technique(15,9,{1.3f},{1},{.force=0,.stun=.25f}));
        CHECK(technique(15,10,{1.5f,3},{1},{.energy=.35f}));
        CHECK(technique(15,10,{1.51f},{1},{}) && technique(15,10,{1},{},{}));
        CHECK(technique(15,11,{.8f},{2},{.power=1.25f,.life=.25f}));
        CHECK(technique(16,9,{.4f},{2},{.power=1.3f,.stun=.2f}));
        CHECK(technique(16,10,{2,3},{},{.force=3,.life=1}));
        CHECK(technique(16,11,{1.51f},{1},{}) && technique(16,11,{1},{2},{}));
        CHECK(technique(16,10,{1.99f},{},{}));
        CHECK(technique(2,9,{1.99f},{1},{}) && technique(2,9,{2},{1},{.force=3}));
        for(float distance:{0.f,2.01f,6.f,18.f}){
            Contact hit{1.5f,distance};
            CHECK(technique(0,6,hit,{},{.life=.2f}));
            hit.air=true;hit.elemental=true;
            CHECK(technique(0,6,hit,{2},{.life=.2f}));
            CHECK(technique(1,10,hit,{},{}));
            CHECK(technique(1,11,hit,{1},{.energy=.7f}));
            CHECK(technique(2,9,hit,{2},{.force=3}));
            CHECK(technique(4,9,hit,{1},{.power=1.2f}));
            CHECK(technique(15,10,hit,{2},{.energy=.35f}));
            CHECK(technique(16,11,hit,{1},{.power=1.25f,.energy=.2f}));
            hit.charged=true;
            CHECK(technique(1,10,hit,{},{.force=2,.stun=.35f}));
            hit.gap=2;hit.elemental=false;hit.baseOnly=true;
            CHECK(technique(16,8,hit,{},{.stun=.2f}));
            CHECK(technique(16,10,hit,{},{.force=3,.life=1}));
        }
        CHECK(checkHit(0,4,{.gap=.55f},{.power=1.15f,.energy=.1f},false,true));
        CHECK(checkHit(0,4,{.gap=.551f},{},false,true));
        CHECK(checkHit(0,5,air,{.stun=.2f}));
        CHECK(checkHit(0,6,{.range=2},{.life=.2f}));
        CHECK(checkHit(0,7,{.gap=.55f},{.energy=.12f}));
        CHECK(checkHit(0,12,{},{.power=.85f,.stun=.2f}));
        for(float gap:{.219f,.22f,.38f,.381f})
            CHECK(checkHit(0,13,{.gap=gap},{.power=gap==.22f || gap==.38f?1.45f:.9f}));
        CHECK(checkHit(0,14,air,{.life=1}) && checkHit(0,14,{},{.power=.85f}));
        CHECK(checkHit(1,4,charged,{.power=1.25f,.force=1.5f},false,true));
        CHECK(checkHit(1,4,{},{},false,true));
        CHECK(checkHit(1,5,{.range=4.01f},{.stun=.25f}) && checkHit(1,5,{.range=4},{}));
        CHECK(checkHit(1,6,{.range=4},{.energy=.3f}));
        CHECK(checkHit(1,7,air,{.force=1.4f}));
        CHECK(checkHit(1,12,{},{.power=.85f,.stun=.4f}));
        CHECK(checkHit(1,13,{.range=3},{.power=1.55f}) && checkHit(1,13,{.range=3.01f},{.power=.85f}));
        CHECK(checkHit(1,14,charged,{.energy=.6f}) && checkHit(1,14,{},{.power=.8f}));
        CHECK(checkHit(2,4,{.range=5},{.power=1.2f,.life=.2f},false,true));
        CHECK(checkHit(2,4,{.range=5.01f},{},false,true));
        CHECK(checkHit(2,5,{.gap=.65f},{.stun=.08f}));
        CHECK(checkHit(2,6,{.range=5.01f},{.energy=.08f}));
        CHECK(checkHit(2,7,air,{.life=.25f}));
        CHECK(checkHit(2,12,{},{.power=.8f,.force=2}));
        CHECK(checkHit(2,13,{.range=4},{.power=1.45f}) && checkHit(2,13,{.range=4.01f},{.power=.8f}));
        CHECK(checkHit(2,14,{},{.power=.75f,.energy=.2f}));
        CHECK(checkHit(3,4,{},{.stun=.2f,.energy=.12f},false,true));
        CHECK(checkHit(3,5,{.gap=1},{.power=1.2f}) && checkHit(3,5,{.gap=.99f},{}));
        CHECK(checkHit(3,6,{},{.life=.5f}) && checkHit(3,6,air,{}));
        CHECK(checkHit(3,7,air,{.force=1.6f}));
        CHECK(checkHit(3,12,{},{.power=.8f,.life=1.5f}));
        CHECK(checkHit(3,13,charged,{.power=1.6f}) && checkHit(3,13,{},{.power=.85f}));
        CHECK(checkHit(3,14,{.gap=1.2f},{.force=2}) && checkHit(3,14,{.gap=1.19f},{.power=.85f}));
        CHECK(checkHit(4,4,{.gap=.6f},{.stun=.08f,.energy=.1f},false,true));
        CHECK(checkHit(4,4,{.gap=.61f},{},false,true));
        CHECK(checkHit(4,5,charged,{.power=1.25f}));
        CHECK(checkHit(4,6,{.range=7.01f},{.power=1.15f}) && checkHit(4,6,{.range=7},{}));
        CHECK(checkHit(4,7,air,{.stun=.15f}));
        CHECK(checkHit(4,12,{},{.power=.82f,.energy=.2f}));
        CHECK(checkHit(4,13,{.range=6.01f,.charged=true},{.power=1.55f}));
        CHECK(checkHit(4,13,{.range=6,.charged=true},{.power=.9f}) && checkHit(4,13,{.range=7},{.power=.9f}));
        CHECK(checkHit(4,14,air,{.power=1.35f}) && checkHit(4,14,{},{.power=.85f}));
        t.selected={};t.upgrades=0;
        t.selected[12]=(1u<<8)|(1u<<9); // Wild Spark and Pure Force
        t.selected[4]=(1u<<5)|(1u<<9);
        for(bool draw:{false,true}){
            ArrowRule arrow;
            CHECK(arrow.contact(Frost)==Frost);
            Contact frost{.charged=draw,.elemental=true};
            CHECK(equal(t.weaponHit(4,frost,false,true),{.power=draw?1.33f:1.08f}));
            CHECK(arrow.contact(Frost)==Original);
            CHECK(equal(t.weaponHit(4,frost,false,false),{.power=1.08f}));
            CHECK(equal(t.weaponHit(4,{.charged=draw},false,true),{.power=draw?1.35f:1.1f}));
            t.enabled=false;
            CHECK(equal(t.weaponHit(4,frost,true,true),{}));
            t.enabled=true;
        }
        std::cout<<"Weapon modifiers, five merchant lessons and elemental hit checks passed.\n";
        // Every general talent must also work on Light Burst, which has no
        // dedicated branch. Exercise all eight weapon IDs with binding off.
        auto generalCheck=[&](int branch,int i,Contact hit,Response want,bool full=false){
            t.selected={};t.selected[branch]=1u<<i;
            for(int w=0;w<Forge::weaponCount;w++)
                if(!equal(t.weaponHit(weaponTree(Weapon(w)),hit,full,false),want))return false;
            return true;
        };
        CHECK(generalCheck(12,0,{},{.power=1.05f}));
        CHECK(generalCheck(12,1,{},{.force=1.1f}));
        CHECK(generalCheck(12,2,{},{.stun=.04f}));
        CHECK(generalCheck(12,3,{.range=5.1f},{.power=1.08f}) && generalCheck(12,3,{.range=5},{}));
        CHECK(generalCheck(12,4,{.range=3},{.power=1.12f}) && generalCheck(12,4,{.range=3.1f},{}));
        CHECK(generalCheck(12,5,{.gap=.5f},{.power=1.1f}) && generalCheck(12,5,{.gap=.51f},{}));
        CHECK(generalCheck(12,6,charged,{.power=1.12f}) && generalCheck(12,6,{},{}));
        CHECK(generalCheck(12,7,{.marked=true},{.power=1.12f}) && generalCheck(12,7,{},{}));
        CHECK(generalCheck(12,8,elemental,{.power=1.08f}) && generalCheck(12,8,{},{}));
        CHECK(generalCheck(12,9,{},{.power=1.1f}) && generalCheck(12,9,elemental,{}));
        CHECK(generalCheck(12,10,{},{.power=1.1f},true) && generalCheck(12,10,{},{}));
        CHECK(generalCheck(12,11,charged,{.stun=.2f}));
        CHECK(generalCheck(12,12,{},{.power=1.25f}) && std::abs(t.incoming()-1.15f)<.0001f);
        CHECK(generalCheck(12,13,charged,{.power=1.35f}) && generalCheck(12,13,{},{.power=.9f}));
        CHECK(generalCheck(12,14,{},{.power=.9f,.force=2}));
        CHECK(generalCheck(13,0,{},{}) && t.pickupRange(4)==5);
        CHECK(generalCheck(13,1,{},{.energy=.03f}));
        CHECK(generalCheck(13,2,{},{.life=.1f}));
        CHECK(generalCheck(13,3,{},{}) && std::abs(t.incoming()-.85f)<.0001f);
        CHECK(generalCheck(13,4,{},{.life=.3f},true) && generalCheck(13,4,{},{}));
        CHECK(generalCheck(13,5,{},{.energy=.08f}) && generalCheck(13,5,elemental,{}));
        CHECK(generalCheck(13,6,{.gap=1},{.energy=.15f}) && generalCheck(13,6,{.gap=.99f},{}));
        CHECK(generalCheck(13,7,{.range=3},{.life=.25f}) && generalCheck(13,7,{.range=3.1f},{}));
        CHECK(generalCheck(13,8,elemental,{.energy=.06f}));
        CHECK(generalCheck(13,9,charged,{.life=.5f}));
        CHECK(generalCheck(13,10,{.marked=true},{.energy=.1f}));
        CHECK(generalCheck(13,11,{.range=6.01f},{.life=.3f}) && generalCheck(13,11,{.range=6},{}));
        CHECK(generalCheck(13,12,{},{.power=.88f,.energy=.2f}));
        CHECK(generalCheck(13,13,{},{.power=.85f,.life=.8f}));
        CHECK(generalCheck(13,14,{},{.power=.9f}) && std::abs(t.incoming()-.85f)<.0001f);
        CHECK(generalCheck(14,0,air,{.power=1.06f}));
        CHECK(generalCheck(14,1,{},{.stun=.08f}));
        CHECK(generalCheck(14,2,air,{.force=1.2f}));
        CHECK(generalCheck(14,3,{},{.energy=.04f}));
        CHECK(generalCheck(14,4,air,{.life=.2f}));
        CHECK(generalCheck(14,5,{},{.power=1.08f}));
        CHECK(generalCheck(14,6,{.range=3,.air=true},{.power=1.12f}));
        CHECK(generalCheck(14,7,{.range=5.1f,.air=true},{.energy=.1f}));
        CHECK(generalCheck(14,8,{.air=true,.elemental=true},{.stun=.16f}));
        CHECK(generalCheck(14,9,elemental,{.energy=.1f}));
        CHECK(generalCheck(14,10,{.air=true,.charged=true},{.power=1.15f}));
        CHECK(generalCheck(14,11,charged,{.force=1.5f}));
        CHECK(generalCheck(14,12,air,{.power=1.25f}) && generalCheck(14,12,{},{.power=.85f}));
        CHECK(generalCheck(14,13,air,{.power=.85f}) && generalCheck(14,13,{},{.power=1.25f}));
        CHECK(generalCheck(14,14,air,{.power=.9f,.energy=.3f}) && generalCheck(14,14,{},{}));
        t.selected={};t.upgrades=0;
        t.pickups.insert(mapShards.begin(),mapShards.end());t.syncOre(12);
        for(int i=0;i<4;i++)CHECK(t.toggle(7,i));
        CHECK(t.has(7,0) && t.pickupRange(4)==8 && t.toggle(13,0) && t.pickupRange(4)==10);
        CHECK(t.oreRange()==12 && t.chainReward(90)==50 && t.pickupRange(4,false)==5);
        t.upgrades=1u<<7;
        CHECK(t.oreRange()==20 && !t.chainReward(-1) && !t.chainReward(90.01f));
        CHECK(t.toggle(7,2) && !t.oreRange() && t.chainReward(0)==50);
        for(int tree=8;tree<=11;tree++){
            CHECK(t.motionScale(tree)==1 && t.toggle(tree,0) && t.toggle(tree,4));
            CHECK(t.motionScale(tree)==1.1f);
        }
        for(int i:{0,2,3,7})CHECK(t.toggle(6,i));
        auto up=t.launchReward(1,true),down=t.launchReward(-1,false);
        CHECK(t.launchCooldown(10)==9 && up.energy==.1f && up.life==.3f && up.tempo==.6f);
        CHECK(!down.energy && !down.tempo && down.life==.3f);
        CHECK(t.toggle(12,0) && t.toggle(12,4) && t.toggle(14,0));
        CHECK(equal(t.weaponHit(0,air,false,true),{.power=1.23f}));
        t.enabled=false;
        CHECK(!t.has(7,0) && t.pickupRange(4)==4 && t.motionScale(10)==1);
        CHECK(!t.chainReward(0) && !t.launchReward(1,true).energy && t.launchCooldown(10)==10);
        CHECK(equal(t.weaponHit(0,air,false,true),{}));
        t.enabled=true;
        CHECK(t.valid() && t.motionScale(10)==1.1f && t.pickupRange(4)==10);
        CHECK(equal(t.weaponHit(0,air,false,true),{.power=1.23f}));
        std::cout<<"45 general talents across eight weapons, Seeker and movement bonuses passed.\n";
    }
    {
        auto near=[](double a,double b){return std::abs(a-b)<.00001;};
        Talents t;t.enabled=true;
        auto cast=[&](unsigned nodes,Regen::Element kind,double seconds,float life=50,float energy=1){
            Regen r;r.kind=kind;r.start();
            t.selected[5]=nodes;
            const bool full=r.fullRadiant(seconds);
            r.advance(seconds,false,100);
            const auto cost=r.applyTalents(t,Regen::Casting,full,life,100,energy);
            return std::pair{r,cost};
        };
        auto [release,cost]=cast(1|4|64|128,Regen::Base,1,100,.25f);
        CHECK(near(cost,.25) && near(release.heal,4) && near(release.gain,.65));
        release.heal=release.gain=0;
        CHECK(release.applyTalents(t,Regen::Release,false,100,100,1)==0 && !release.heal && !release.gain);
        auto [poor,free]=cast(64|128,Regen::Base,1,99,.24f);
        CHECK(!free && !poor.heal && !poor.gain);
        auto [breeze,windCost]=cast(64,Regen::Wind,.7,50,1);
        CHECK(!windCost && !breeze.heal);
        CHECK(near(cast(8|256,Regen::Fire,1.5).first.heal,5.28));
        CHECK(near(cast(8|256,Regen::Radiant,1).first.heal,11));
        t.upgrades=1u<<5;
        auto low=cast(16,Regen::Radiant,1,29).first;
        CHECK(near(low.heal,14) && near(low.gain,.5));
        auto normal=cast(16,Regen::Radiant,1,30).first;
        CHECK(near(normal.heal,10) && !normal.gain);
        for(float cap:{10.f,30.f,90.f,100.f,120.f}){
            const float edge=cap*3/10;
            for(float life:{std::nextafter(edge,0.f),edge,std::nextafter(edge,cap)}){
                Regen spell;spell.kind=Regen::Radiant;spell.start();spell.advance(1,false,cap);
                spell.applyTalents(t,Regen::Casting,false,life,cap,1);
                CHECK(near(spell.heal,cap*(life<edge?.14:.10)));
                CHECK(near(spell.gain,life<edge?.5:0));
            }
        }
        CHECK(near(cast(512,Regen::Frost,1).first.guard,.25));
        CHECK(!cast(512,Regen::Fire,1).first.guard);
        auto lightning=cast(1024,Regen::Lightning,1).first;
        lightning.hit(t.has(5,10));lightning.hit(t.has(5,10));
        CHECK(near(lightning.gain,.3));
        lightning.advance(.13,false,100);lightning.hit(t.has(5,10));
        CHECK(near(lightning.gain,.6));
        CHECK(near(cast(2048,Regen::Radiant,4).first.heal,30));
        CHECK(near(cast(2048,Regen::Radiant,2.5).first.heal,17.5));
        auto wind=cast(4096,Regen::Radiant,1).first;
        CHECK(near(wind.heal,5) && near(wind.gain,1));
        auto sanctuary=cast(8192|4,Regen::Radiant,1).first;
        CHECK(near(sanctuary.heal,12.5) && near(sanctuary.gain,.075));
        auto glow=cast(16384,Regen::Wind,1).first;
        CHECK(!glow.heal);
        glow.advance(10,false,100);
        glow.applyTalents(t,Regen::Aura,false,50,100,1);
        CHECK(near(glow.heal,5));
        CHECK(!cast(16384,Regen::Radiant,.7).first.heal);
        for(int col=0;col<Regen::Count;++col){
            const auto mode=Regen::fromColumn(col);
            auto spell=cast(16384,mode,1).first;
            CHECK((spell.phase==Regen::Aura)==spell.supportsTalent(5));
            const auto before=spell.phase;
            spell.heal=0;
            spell.advance(spell.duration(),false,100);
            const auto baseHeal=spell.heal;
            spell.applyTalents(t,before,false,50,100,1);
            CHECK(near(spell.heal-baseHeal,spell.supportsTalent(14)?5:0));
        }
        t.selected[5]=2|32;
        CHECK(near(t.regenGuard(false),.04) && near(t.regenGuard(true),.19));
        t.selected[6]=2|16|64|256|4096;t.upgrades=1u<<6;
        CHECK(near(t.launchGuard(1),.5) && near(t.launchGuard(2),.35) && !t.launchGuard(2.01f));
        auto dive=t.launchHit(2,-1,true);
        CHECK(near(dive.power,1.2*1.12*.8) && near(dive.life,1) && near(dive.energy,.2));
        CHECK(near(t.launchHit(2,1,false).power,.8) && !t.launchHit(2,1,true).life);
        CHECK(near(t.launchHit(2.01f,-1,true).power,1) && !t.launchHit(-.01f,-1,true).life);
        t.selected[6]=32|512|1024|2048|8192;
        auto rising=t.launchHit(.7f,1,true);
        CHECK(near(rising.power,1.8) && near(rising.stun,.15) && near(rising.energy,.15) && near(rising.force,1.5));
        CHECK(near(t.launchHit(.71f,0,false).power,.85) && !t.launchHit(.7f,0,false).stun);
        t.selected[6]=16384;
        CHECK(near(t.launchHit(2,0,false).power,.85) && near(t.launchHit(2,0,false).force,2));
        for(int tree=8;tree<=11;tree++){
            t.selected[tree]=32|64|128;
            auto air=t.motionHit(tree,.6f,{.range=6,.air=true});
            auto ground=t.motionHit(tree,.7f,{.range=3});
            if(tree==8){
                CHECK(near(air.power,1.2) && near(air.stun,.2) && !air.life);
                CHECK(near(ground.life,1) && near(ground.power,1) && !ground.stun);
            }else if(tree==9){
                CHECK(near(air.force,1.6) && near(air.power,1) && near(ground.power,1.25));
                CHECK(near(ground.stun,.3) && !t.motionHit(tree,.71f,{}).stun);
            }else if(tree==10){
                CHECK(near(air.power,1.25) && near(air.energy,.3) && !air.stun);
                CHECK(near(ground.power,1) && near(ground.stun,.2) && !ground.energy);
            }else{
                CHECK(near(air.power,1.25) && near(air.energy,.25) && !air.stun);
                CHECK(near(ground.power,1) && near(ground.stun,.25) && !ground.energy);
            }
            t.selected[tree]=1|2|4|8|8192;
            auto hit=t.motionHit(tree,3,{});
            CHECK(near(hit.power,.85) && near(hit.life,.5) && near(hit.energy,.15));
            CHECK(near(t.motionGuard(tree,1),.35) && !t.motionGuard(tree,1.01f));
            CHECK(!t.motionHit(tree,3.01f,{}).life);
            t.selected[tree]=256|512|1024|2048|4096;
            hit=t.motionHit(tree,.8f,{.elemental=true});
            CHECK(near(hit.power,1.52) && near(hit.stun,.15) && near(hit.force,1.4) && near(hit.energy,.2));
            CHECK(near(t.motionHit(tree,.81f,{}).power,.85));
            t.selected[tree]=16384;
            CHECK(near(t.motionHit(tree,2,{}).life,2) && near(t.motionHit(tree,2,{}).power,.8));
        }
        t.enabled=false;
        CHECK(!t.regenGuard(true) && !t.motionGuard(8,.1f) && near(t.launchHit(1,-1,true).power,1));
        std::cout<<"Regenerate talents, Launch and four movement branches passed.\n";
    }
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
    linger.advance(4.5,false);CHECK(linger.markFactor(7)>1);
    linger.advance(.51,false);CHECK(linger.empty());
    points.enabled=false;
    CHECK(points.contact(0,{},true).power==1);
    // Charge modifies native damage and talents, never affinity eligibility.
    for(auto element:{Original,Wind,Ember,Frost,Radiant}){
        ArrowRule arrow;
        CHECK(arrow.available(element)==element && arrow.contact(element)==element);
        CHECK(arrow.contact(element)==(element==Radiant?Radiant:Original));
    }
    for(auto w:{Weapon::Arc,Weapon::Hammer,Weapon::Sentry,Weapon::Spike}){
        auto crystal=Field::make(w,Frost,5,7,0);
        CHECK(!crystal.advance(0) && !crystal.advance(crystal.delay-.1f));
        CHECK(crystal.advance(.1f) && !crystal.advance(.01f));
        CHECK(crystal.touches(5+crystal.radius+.2f,7,.25f,.2f) && !crystal.touches(5,15,0,0));
    }
    CHECK(Field::make(Weapon::Spike,Frost,0,0,0).radius>Field::make(Weapon::Arc,Frost,0,0,0).radius);
    auto gust=Field::make(Weapon::Edge,Wind,0,0,0,-1,0);
    CHECK(!gust.advance(.2f) && gust.x<-4 && gust.advance(.2f) && gust.x<-9);
    for(auto weapon:{Weapon::Arc,Weapon::Edge})for(bool linger:{false,true}){
        const float reach=weapon==Weapon::Arc?(linger?9.2f:7.36f):(linger?11.5f:9.2f);
        auto wave=Field::make(weapon,Wind,3,7,0,3,-4,linger);
        // The last tick can overshoot the lifetime. Movement must stop at maximum range.
        while(!wave.spent && wave.age<1.f)wave.advance(.017f);
        CHECK(wave.spent && std::abs(wave.x-3-.6f*reach)<.0001f && std::abs(wave.y-7+.8f*reach)<.0001f);
        const float end=wave.x;
        wave.advance(.13f);
        CHECK(wave.expired() && end==wave.x);
    }
    for(auto caster:{Weapon::Hammer,Weapon::Edge,Weapon::Arc,Weapon::Burst}){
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
            CHECK(mixed.ready(1));
            CHECK(mixed.sealFactor(1,Weapon(w))==(Weapon(w)==Weapon::Hammer?2.5:4.));
            mixed.hit(1,Weapon(w),element);
            CHECK(!mixed.sealed(1) && mixed.ready(2));
        }
    }
    Effects<int> coexist;
    coexist.hit(1,Weapon::Hammer,Radiant);
    coexist.advance(1,false);
    coexist.hit(1,Weapon::Edge,Ember);
    coexist.advance(3,false);
    CHECK(coexist.sealFactor(1,Weapon::Hammer)*coexist.markFactor(1)==3.125 && coexist.markFactor(1)==1.25);
    coexist.hit(1,Weapon::Spike,Umbral);
    CHECK(!coexist.sealed(1) && coexist.markFactor(1)==.75);
    coexist.hit(1,Weapon::Edge,Radiant);
    coexist.advance(2.9,false);
    coexist.debuff(1,Ember);
    coexist.advance(.1,false);
    CHECK(coexist.ready(1));
    coexist.forget(1);CHECK(coexist.empty());
    Effects<int> hammer;
    hammer.hit(1,Weapon::Hammer,Radiant);hammer.advance(2,false);hammer.hit(1,Weapon::Edge,Original);
    hammer.advance(2,false);CHECK(!hammer.ready(1));hammer.advance(1,false);CHECK(hammer.sealFactor(1,Weapon::Edge)==4);
    hammer.hit(1,Weapon::Edge,Original);CHECK(hammer.empty());
    for(auto weapon:{Weapon::Hammer,Weapon::Edge,Weapon::Arc,Weapon::Burst}){
        Effects<int> marks;
        marks.hit(7,weapon,Radiant,true);
        marks.advance(2.6,false);
        CHECK(!marks.resolveSeal(7));
        marks.advance(2.6,false);
        CHECK(!marks.ready(7) && marks.sealFactor(7,Weapon::Hammer)==1);
        marks.advance(.05,false);
        CHECK(marks.ready(7) && marks.sealFactor(7,Weapon::Hammer)==2.5);
        CHECK(marks.resolveSeal(7) && !marks.resolveSeal(7) && marks.empty());
        marks.hit(7,weapon,Ember,true);
        marks.advance(4.5,false);
        CHECK(!marks.resolveSeal(7) && marks.remaining(7)>.49 && marks.markFactor(7)==1.25);
        marks.advance(.5,false);
        CHECK(marks.remaining(7)==0 && marks.empty());
    }
    auto ice=Field::make(Weapon::Arc,Frost,0,0,0,1,0,true);
    CHECK(ice.chillDuration()==2.5f && ice.delay==Field::make(Weapon::Arc,Frost,0,0,0).delay);
    auto breeze=Field::make(Weapon::Edge,Wind,0,0,0,1,0,true);
    CHECK(breeze.delay==.5f && breeze.dx==23.f);
    {
        ProjectileVariants shots;
        Arsenal gear;
        int cases=0;
        for(auto w:{Weapon::Arc,Weapon::Spike,Weapon::Sentry,Weapon::Burst}){
            for(int fired=0;fired<=4;++fired)for(int switched=0;switched<=4;++switched){
                gear.select(w,fired);shots.launch(gear,w,42,1);
                gear.select(w,switched);shots.launch(gear,w,43,2);
                shots.launch(gear,w,42,2,true);
                gear.tempo=2;gear.remaining=.7;
                {
                    auto collision=shots.resolve(gear,w,42);
                    CHECK(gear.get(w).element==weapons[int(w)][fired].element);
                    {auto nested=shots.resolve(gear,w,43);CHECK(gear.slot[int(w)]==switched);}
                    CHECK(gear.slot[int(w)]==fired);
                }
                CHECK(gear.slot[int(w)]==switched && gear.tempo==2 && gear.remaining==.7);
                shots.expire(11);
                {auto expired=shots.resolve(gear,w,42);CHECK(gear.slot[int(w)]==switched);}
                ++cases;
            }
        }
        CHECK(cases==100);
        shots.clear();
        for(const auto& table:shots.shots)CHECK(table.empty());
        std::cout<<"100 mid-flight affinity switches and nested hits passed.\n";
    }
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
            if(weapon==Weapon::Shield)continue;
            Effects<int> target;
            target.hit(4,weapon,a);
            if(a==Ember && weapon==Weapon::Sentry){
                CHECK(target.empty());target.hit(4,weapon,a);
            }
            if(a==Ember) CHECK(target.markFactor(4)==1.25);
            if(a==Umbral) CHECK(target.markFactor(4)==.75);
            if(weapon!=Weapon::Burst){
                Effects<int> extended;
                extended.hit(4,weapon,a,true);
                if(a==Ember && weapon==Weapon::Sentry)extended.hit(4,weapon,a,true);
                if(a==Ember || a==Umbral){
                    CHECK(extended.remaining(4)==5 && target.remaining(4)==4);
                    extended.advance(4.99,false);CHECK(extended.marked(4));
                    extended.advance(.01,false);CHECK(!extended.marked(4));
                }else if(a==Radiant){
                    extended.advance(2.64,false);CHECK(!extended.ready(4));
                    extended.hit(4,Weapon::Burst,Original);
                    extended.advance(2.64,false);CHECK(!extended.ready(4));
                    extended.advance(.01,false);CHECK(extended.ready(4));
                }else if(a==Storm){
                    Arsenal timed;timed.select(weapon,i);
                    if(weapon==Weapon::Sentry){
                        timed.shot(true);CHECK(std::abs(timed.firing-.82)<.00001);
                    }else{
                        timed.landed(weapon,true);
                        double expected=(weapon==Weapon::Edge || weapon==Weapon::Star || weapon==Weapon::Arc)?1.6:weapon==Weapon::Spike?2.8:2.2;
                        CHECK(std::abs(timed.remaining-expected)<.00001);
                    }
                }else if(a==Frost){
                    CHECK(Field::make(weapon,a,0,0,0,1,0,true).chillDuration()==2.5f);
                }else if(a==Wind){
                    CHECK(Arsenal::windStun(true)==.2f && Arsenal::windStun(false)==0);
                    if(weapon==Weapon::Sentry)CHECK(Arsenal::windRange(true)==1.35f && Arsenal::windRange(false)==1.2f);
                    else CHECK(Field::make(weapon,a,0,0,0,1,0,true).delay==Field::make(weapon,a,0,0,0).delay*1.25f);
                }
            }
            if(a==Frost)CHECK(target.empty());
            if(a==Radiant){target.advance(3,false);CHECK(target.sealFactor(4,weapon)==(weapon==Weapon::Hammer?2.5:4.));}
            if(a==Storm){
                gear.landed(weapon);
                CHECK((gear.damage(weapon)>1)==(weapon==Weapon::Edge || weapon==Weapon::Star || weapon==Weapon::Arc));
                CHECK((gear.rate(weapon)>1)==(weapon==Weapon::Spike || weapon==Weapon::Hammer));
                gear.advance(3);CHECK(gear.damage(weapon)==.95 && gear.rate(weapon)==1);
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
    CHECK(e.markFactor(1)*e.sealFactor(1,Weapon::Edge)==1);
    e.landed(1, first, false);
    e.advance(10,true);
    CHECK(e.markFactor(2)*e.sealFactor(2,Weapon::Edge)==1);
    e.advance(.11,false);
    CHECK(e.markFactor(2)*e.sealFactor(2,Weapon::Edge)*10==40 && e.markFactor(1)*e.sealFactor(1,Weapon::Edge)==1);
    e.landed(2,first,true);
    CHECK(e.markFactor(2)*e.sealFactor(2,Weapon::Edge)==1);
    e.advance(3,false);
    CHECK(e.markFactor(2)*e.sealFactor(2,Weapon::Edge)==1 && e.markFactor(1)*e.sealFactor(1,Weapon::Edge)==4);
    e.forget(1);
    CHECK(e.markFactor(1)*e.sealFactor(1,Weapon::Edge)==1);
    e.landed(1,active,true);
    e.advance(3,false);
    CHECK(e.markFactor(1)*e.sealFactor(1,Weapon::Edge)==1);
    e.clear();
    Effects<int> exact;
    exact.landed(3,first,true);
    exact.advance(3,false);
    CHECK(exact.markFactor(3)*exact.sealFactor(3,Weapon::Edge)==4 && exact.markFactor(3)==1);
    int visible=0;
    exact.visit([&](int id,const std::string& kind,double age,bool ready){
        if(id==3 && kind=="radiant" && ready && age==3) ++visible;
    });
    CHECK(visible==1);
    exact.landed(3,first,true);
    CHECK(exact.empty());
    exact.clear();
    CHECK(exact.markFactor(3)*exact.sealFactor(3,Weapon::Edge)==1);
    for (auto kind : {"ember","umbral"}) {
        first.affinity=kind;
        e.landed(1,first,true);
        const double factor = first.affinity=="ember" ? 1.25 : .75;
        CHECK(e.markFactor(1)*e.sealFactor(1,Weapon::Edge)==factor && e.markFactor(1)==factor);
        e.advance(3.9,false);
        e.advance(8,true);
        CHECK(!e.empty());
        e.landed(1,first,true);
        e.advance(.11,false);
        CHECK(!e.empty());
        e.advance(3.89,false);
        CHECK(e.empty());
        CHECK(e.markFactor(1)*e.sealFactor(1,Weapon::Edge)==1);
    }
    CHECK(Regen::presetLife(90)==22.5f && Regen::presetEnergy(9)==9);
    CHECK(Regen::presetLife(1)==1 && Regen::presetEnergy(3)==3);
    for(int i=0;i<Regen::Count;i++){
        Regen ground;ground.kind=Regen::Element(i);
        for(bool buffered:{false,true}){
            CHECK(!ground.start(buffered,false) && ground.phase==Regen::Idle);
            CHECK(ground.start(buffered,true));
            ground.advance(.4,true,100,true);
            CHECK(ground.phase==Regen::Casting);
            ground.advance(4.5,false,100,false);
            CHECK(ground.phase==Regen::Idle && !ground.heal && !ground.gain && !ground.guard);
            ground.advance(1,true,100,true);
            CHECK(ground.phase==Regen::Idle && ground.kind==i);
        }
        CHECK(ground.start(false,true));
        ground.advance(1.1,false,100,true);
        if(ground.native()){
            CHECK(ground.phase==Regen::Release && !ground.gain && !ground.heal);
            continue; // Input and recasting are handled by the game for Base.
        }
        if(i!=Regen::Radiant){
            CHECK(ground.phase==Regen::Aura && !ground.start(false,false));
            double before=ground.gain;
            ground.advance(.1,false,100,false);
            CHECK(ground.phase==Regen::Aura && (i==Regen::Wind?ground.gain>before:ground.gain==before));
        }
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
        using Input=Regen::RecastInput;
        for(auto source:{Input::Wheel,Input::Keyboard}){
            // Press on the first frame after the benefit activates. The
            // recorded Fire release was at 1.27s, followed by 0.4s of Heal.
            for(int hz:{30,50,60,120})for(double duration:{.3,.4,.5})for(double scale:{1.,.5,.25}){
                Regen spell;spell.kind=Regen::Element(i);
                CHECK(spell.start());
                const double dt=scale/hz;
                const bool radiant=i==Regen::Radiant;
                const double start=spell.castTime();
                spell.advance(start,false,100);
                CHECK(spell.phase==(radiant?Regen::Release:Regen::Aura));
                Input press;
                press.press(source,spell,duration);
                double now=start;
                const double finish=(i==Regen::Wind?.875:1.25)+duration+.02;
                while(now<finish){
                    CHECK(press.consume(spell,dt,true,radiant)==Input::None);
                    spell.advance(dt,radiant,100);
                    now+=dt;
                }
                CHECK(press.consume(spell,dt,false,radiant)==source);
                CHECK(press.consume(spell,dt,false,radiant)==Input::None);
                CHECK(spell.start() && spell.phase==Regen::Casting && !spell.guard && !spell.gain && !spell.heal);
            }
            Input buffer;
            buffer.press(source,queued,.4);
            CHECK(buffer.consume(queued,.1,true,true)==Input::None);
            CHECK(buffer.consume(queued,.2,false,true)==source);
            CHECK(buffer.consume(queued,.01,false,true)==Input::None);
            buffer.press(source,queued,.4);
            for(int tick=0;tick<43;++tick)CHECK(buffer.consume(queued,.02,true,true)==Input::None);
            CHECK(buffer.consume(queued,.02,false,true)==Input::None);
            buffer.press(source,queued,.4);
            CHECK(buffer.consume(queued,.2,false,false)==(i==Regen::Radiant?Input::None:source));
            buffer.press(source,queued,.4);
            auto other=queued;other.cycle();other.kind=Regen::Element((i+1)%Regen::Count);
            CHECK(buffer.consume(other,.1,false,true)==Input::None);
        }
        // A second press restarts every variant while its previous benefit is active.
        CHECK(queued.start() && queued.phase==Regen::Casting && !queued.autoCharge);
        CHECK(!queued.heal && !queued.gain && !queued.guard && queued.age==0);
        queued.advance(.25,true,100);
        CHECK(!queued.start() && queued.age==.25);
        Input early;
        early.press(Input::Wheel,queued,.4);
        CHECK(early.source==Input::None);
        queued.reset();
        CHECK(!queued.autoCharge && queued.kind==i);
    }
    Regen channel;channel.kind=Regen::Radiant;channel.start();channel.advance(1,true,100);
    double faint=channel.intensity();channel.advance(2,true,100);CHECK(channel.intensity()>faint);
    channel.interrupt();CHECK(!channel.heal);
    Regen chargedAction;chargedAction.kind=Regen::Lightning;chargedAction.start();chargedAction.advance(1.1,false,100);
    chargedAction.action();chargedAction.action();CHECK(chargedAction.gain==.08);
    chargedAction.advance(1.5,false,100);chargedAction.action();CHECK(chargedAction.gain==.16);
    Regen r{Regen::Fire};
    r.start();
    for(int i=0;i<360;i++) r.advance(1./60,false,100);
    CHECK(std::abs(r.heal-40)<.001 && !r.gain);
    r.reset(); r.cycle(); r.start();
    r.advance(.9,false,100); CHECK(!r.heal && r.phase==Regen::Idle);
    r.start(); r.advance(1,false,100); CHECK(r.heal==10);
    r.reset(); r.start(); r.advance(2.5,false,100); CHECK(r.heal==17.5);
    r.reset(); r.start(); r.advance(3,true,100); r.interrupt(); CHECK(!r.heal && r.phase==Regen::Idle);
    r.start(); r.advance(4,true,100); CHECK(r.heal==25);
    for(int cap:{100,150}){
        Regen frost{Regen::Frost};
        frost.start(); frost.nativePercent=.25f; frost.nativeFlat=10;
        frost.advance(1,false,cap);
        CHECK(frost.heal==(.25*cap+10)*.5);
    }
    r.reset(); r.cycle(); r.start(); r.nativeFlat=30; r.advance(1,false,100);
    CHECK(r.heal==15 && r.incoming(10)==8 && !r.gain);
    r.heal=0;r.advance(19.99,false,100);CHECK(r.incoming(10)==8 && !r.heal && !r.gain);
    r.advance(.01,false,100);CHECK(r.incoming(10)==10 && r.phase==Regen::Release);
    r.reset(); r.cycle(); r.start(); r.advance(1.4,false,100);
    CHECK(!r.gain); r.hit(); r.hit(); CHECK(r.gain==.2);
    r.advance(1.4,false,100); r.hit(); CHECK(r.gain==.4);
    r.advance(8.19,false,100); r.hit(); CHECK(std::abs(r.gain-.6)<.001 && r.phase==Regen::Aura);
    r.advance(.01,false,100); r.hit(); CHECK(std::abs(r.gain-.6)<.001 && r.phase==Regen::Release);
    r.reset(); r.cycle(); r.start(); r.advance(.7,false,100);
    CHECK(r.phase==Regen::Aura && !r.gain && !r.supportsTalent(6));
    r.advance(5,false,100); CHECK(r.gain==1 && r.phase==Regen::Aura);
    r.advance(5.25,false,100); CHECK(r.gain==2 && r.phase==Regen::Release);
    r.reset(); r.cycle(); r.start(); r.advance(.7,false,100);
    CHECK(r.phase==Regen::Casting);
    r.advance(6,false,100); CHECK(r.native() && !r.gain && !r.heal);
    std::cout << "Genesis loadout and effect tests passed\n";
}
