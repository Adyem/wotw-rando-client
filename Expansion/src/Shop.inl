    bool shopPage=false,shopConfirm=false,merchant=false;
    std::filesystem::path paidShopSave;
    int shopTab=0,shopRow=0;
    bool at_twillen(){
        if(!enabled || !inWorld)return false;
        auto* menu=app::classes::Game::UI::get_Menu();
        if(!menu)return false;
        auto screen=menu->fields.CurrentScreen;
        return screen==ScreenId::ShardsShop || screen==ScreenId::ShardUpgradeShop;
    }
    bool owns_weapon(int weapon){
        using A=app::AbilityType__Enum;
        constexpr A abilities[]={A::Sword,A::SpiritSpearSpell,A::TurretSpell,A::Hammer,A::Bow,A::Grenade,A::ChakramSpell,A::Blaze,A::Torch};
        if(weapon==int(Weapon::Shield))return forge.shield;
        if(weapon==int(Weapon::Torch))return forge.torch;
        auto* p=regen_player();
        return p && p->fields.PlayerAbilities && weapon>=0 && weapon<Forge::weaponCount &&
            app::classes::PlayerAbilities::HasAbility(p->fields.PlayerAbilities,abilities[weapon]);
    }
    auto* currency_inventory(){
        auto* p=regen_player();
        return p && p->fields.Inventory?app::classes::SeinInventory::get_PlayerUberInventory(p->fields.Inventory):nullptr;
    }
    int light_balance(){
        auto* inv=currency_inventory();
        return inv?inv->fields.m_experience:0;
    }
    bool buy(int price,bool refund=false){
        using namespace app::classes;
        if(talentFile.empty() || !talents.valid() || !forge.valid() || Grdk::Wrapper::get_InitializedOk())return false;
        if(!price)return save_talents();
        if(price<0 || (refund?(!talentPage || price!=genesis::Talents::refundCost):(!at_twillen() || !merchant)))return false;
        auto* inv=currency_inventory();
        int balance=light_balance();
        if(!inv || balance<price)return false;
        app::SpellUIExperience* wallet=nullptr;
        if(!refund){
            auto* ui=types::UI::get_class()->static_fields->SeinUI;
            if(!ui || !il2cpp::unity::is_valid(ui))return false;
            wallet=il2cpp::unity::get_component_in_children<app::SpellUIExperience>(
                il2cpp::unity::get_game_object(ui),types::SpellUIExperience::get_class());
            if(!wallet || !il2cpp::unity::is_valid(wallet) || !SpellUIExperience::CanSpend(wallet,price))return false;
        }
        auto* spent=worldClient?randomized_stat(4):nullptr; // RandoStats.spiritLightSpent
        if(worldClient && !spent)return false;
        auto read=[&]{return genesis::LightAccount{light_balance(),spent?Moon::SerializedIntUberState::get_Value(spent):0};};
        auto write=[&](genesis::LightAccount account){
            if(inv->fields.m_experience!=account.balance)
                Moon::uberSerializationWisp::PlayerUberStateInventory::set_Experience(inv,account.balance);
            if(spent && Moon::SerializedIntUberState::get_Value(spent)!=account.totalSpent)
                Moon::SerializedIntUberState::set_Value(spent,account.totalSpent);
        };
        // The paused talent menu can hide the shop HUD. Pay from the same inventory the menu displays.
        const bool paid=genesis::checkout(price,read,[&](int amount){
            if(!refund)return SpellUIExperience::Spend(wallet,amount);
            auto account=read();
            if(!account.payRefund(amount,spent!=nullptr))return false;
            write(account);
            return read()==account;
        },write,save_talents);
        if(paid)paidShopSave=talentFile;
        return paid;
    }
    std::string lesson_status(int tree){
        if(!talents.has(tree,talents.lessonNode(tree)))
            return std::format("Select {} in Talents to activate.",genesis::lessons[tree].name);
        if(!talent_bound(tree))
            return std::format("Bind {} to the hotbar to activate.",genesis::treeNames[tree]);
        return talents.trained(tree)?"Lesson active in this build.":"Lesson will activate on purchase.";
    }
    constexpr int recoveryTab=Forge::weaponCount+1;
    bool owns_regenerate(){
        auto* p=regen_player();
        return p && p->fields.PlayerAbilities && active.equipped("regen") &&
            app::classes::PlayerAbilities::HasAbility(p->fields.PlayerAbilities,app::AbilityType__Enum::MeditateSpell);
    }
    constexpr int gladesTab=recoveryTab+1;
    const char* recovery_hint(){
        if(!forge.enabled)return "Elemental variants are disabled.";
        if(!forge.randomized)return "Visit Twillen to buy this variant.";
        return recoveryRewards?"Find this variant in the world.":"This older seed has no Regenerate variant pickups.";
    }
    bool recovery_action(){
        if(playingRegen || regen.phase==Regen::Casting){feedback="Finish casting Regenerate first.";return false;}
        auto result=forge.quoteRecovery(shopRow,owns_regenerate(),int(talents.discoveries.size()),light_balance(),merchant);
        switch(result){
            case Forge::NeedsWeapon:feedback="Unlock Regenerate first.";return false;
            case Forge::NeedsOre:feedback="Find more Gorlek Ore first.";return false;
            case Forge::TooPoor:feedback="Not enough Spirit Light.";return false;
            case Forge::Locked:case Forge::Invalid:feedback=recovery_hint();return false;
            default:break;
        }
        int price=result==Forge::Purchase?Forge::price(shopRow):0;
        if(price && !shopConfirm){shopConfirm=true;return true;}
        shopConfirm=false;
        auto prior=forge;
        forge.recovery=Regen::fromColumn(shopRow);
        forge.grantRecovery(forge.recovery);
        if(!buy(price)){forge=prior;feedback="Unable to save. No payment taken.";return false;}
        if(regen.kind!=forge.recovery){
            reset_regen_player();queuedCast=false;
            regen.kind=forge.recovery;
        }
        feedback=std::format("Equipped {} Regenerate.",regen.name());
        return true;
    }
#ifndef GENESIS_GLADES_TRIAL
    constexpr bool has_quest_tab(){return false;}
#else
    bool has_quest_tab(){return merchant && forge.enabled && !forge.randomized && !talentFile.empty();}
    bool glades_action(){
        if(!has_quest_tab() || frostTrial.active())return false;
        auto& quest=forge.glades;
        if(!quest.accepted){
            quest.accepted=true;
            if(!save_talents()){quest.accepted=false;feedback="Unable to save the quest.";return false;}
            feedback=quest.forgeOpen()?"The forge is ready. Choose Challenge.":"Save at the Glades well and one other listed well.";
            return true;
        }
        if(!quest.forgeOpen()){feedback="Collect the Glades memory and one other.";return false;}
        if(quest.cleared && !quest.crafted){
            auto prior=forge;
            bool owned=forge.unlocked(int(Weapon::Hammer),2);
            if(!forge.craftHammer() || !save_talents()){forge=prior;feedback="Unable to save the blueprint.";return false;}
            feedback=owned?"Blueprint recorded. You already own Frost Hammer.":"Frost Hammer forged. Equip it in Affinities.";
            return true;
        }
        if(quest.cleared && !quest.rush()){feedback="Collect three Memory Wisps to open Boss Rush.";return false;}
        if(trialQueued){end_trial();feedback="Trial cancelled.";return true;}
        trialSlot=talentFile;trialQueued=true;
        feedback="Close the shop and approach the Glades Spirit Well.";
        return true;
    }
#endif
    bool shop_action(){
        if(combat.locked()){shopConfirm=false;feedback=combatMessage;return false;}
#ifdef GENESIS_GLADES_TRIAL
        if(merchant && shopTab==gladesTab)return glades_action();
#endif
        if(shopTab==recoveryTab)return recovery_action();
        if(shopTab==0){
            int price=Forge::lesson(shopRow);
            if(!talents.enabled || !merchant || !price || talents.trained(shopRow)){feedback="Already learned.";return false;}
            if(light_balance()<price){feedback="Not enough Spirit Light.";return false;}
            if(!shopConfirm){shopConfirm=true;return true;}
            shopConfirm=false;
            talents.upgrades|=1u<<shopRow;
            if(!buy(price)){talents.upgrades&=~(1u<<shopRow);feedback="Purchase failed. No payment taken.";return false;}
            feedback=std::format("Learned {} from Twillen.",genesis::lessons[shopRow].name);return true;
        }
        int w=shopTab-1;
        bool& ownedBase=w==int(Weapon::Shield)?forge.shield:forge.torch;
        if((w==int(Weapon::Torch) || w==int(Weapon::Shield)) && !shopRow && !ownedBase && merchant && forge.enabled && !forge.randomized){
            if(light_balance()<Forge::torchPrice){feedback="Not enough Spirit Light.";return false;}
            if(!shopConfirm){shopConfirm=true;return true;}
            shopConfirm=false;ownedBase=true;
            if(!buy(Forge::torchPrice)){ownedBase=false;feedback="Unable to buy this ability.";return false;}
            feedback=std::format("{} unlocked. Equip it in Ability Wheel.",genesis::weapons[w][0].name);return true;
        }
        auto result=forge.quote(w,shopRow,owns_weapon(w),int(talents.discoveries.size()),light_balance(),merchant);
        switch(result){
            case Forge::NeedsWeapon:feedback="Unlock the original ability first.";return false;
            case Forge::NeedsOre:feedback="Find more Gorlek Ore first.";return false;
            case Forge::TooPoor:feedback="Not enough Spirit Light.";return false;
            case Forge::Locked:feedback=forge.randomized?"Find this variant in the world.":"Visit Twillen to forge this variant.";return false;
            case Forge::Invalid:feedback="Elemental weapons are disabled.";return false;
            default:break;
        }
        if(sample.move || !tints.empty()){feedback="Finish the current swing first.";return false;}
        int price=result==Forge::Purchase?Forge::price(shopRow):0;
        if(price && !shopConfirm){shopConfirm=true;return true;}
        shopConfirm=false;
        auto prior=forge;
        forge.grant(w,shopRow);forge.equipped[w]=shopRow;
        if(!buy(price)){forge=prior;feedback="Unable to save. No payment taken.";return false;}
        if(!w)change(shopRow);else arsenal.select(Weapon(w),shopRow);
        feedback=std::string("Equipped ")+genesis::weapons[w][shopRow].name;
        return true;
    }
    // Suppress vanilla purchases only while the expansion owns Twillen's panel.
    IL2CPP_INTERCEPT(void, SpiritShardsShopScreen, PurchaseUpdate,app::SpiritShardsShopScreen* self){
        if(!at_twillen() || ((worldClient || !talents.enabled) && !shopPage))next::SpiritShardsShopScreen::PurchaseUpdate(self);
    }
    void enter_shop(bool store){
        enter_debug(0);merchant=store;shopPage=true;shopConfirm=false;
        shopTab=merchant && talents.enabled?0:1;shopRow=0;
        feedback=!merchant?"Switch between unlocked variants.":!talents.enabled?"Choose a weapon affinity.":
            !forge.enabled?"Choose a talent lesson.":"Choose a lesson or an affinity.";
    }
    void enter_affinities(int from){
        enter_shop(false);
        enteredFrom=from;
        shopTab=affinity_step(0,1);
        shopRow=shopTab==recoveryTab?regen.column():shopTab?forge.equipped[shopTab-1]:0;
        feedback.clear();
    }
    void affinity_update(unsigned keys){
        if(keys&(Prev|Next)){cycle_page(BookTab::Affinities,bool(keys&Next));return;}
        if(!shopTab)return;
        if(keys&(Up|Down|Left|Right)){
            feedback.clear();
            if(keys&(Up|Down)){
                shopTab=affinity_step(shopTab,(keys&Down)?1:-1);
                shopRow=std::min(shopRow,shopTab==recoveryTab?int(Regen::Count)-1:genesis::variants(shopTab-1));
            }else{
                int count=shopTab==recoveryTab?int(Regen::Count):1+genesis::variants(shopTab-1);
                shopRow=(shopRow+count+((keys&Right)?1:-1))%count;
            }
        }else if(keys&Accept){
            if(combat.locked()){feedback=combatMessage;menu_sound(Cue::Invalid);return;}
            if(shopTab==recoveryTab){
                menu_sound(recovery_action()?Cue::Equip:Cue::Invalid);
                return;
            }
            if(!owns_weapon(shopTab-1)){feedback="Unlock the original ability first.";menu_sound(Cue::Invalid);return;}
            menu_sound(shop_action()?Cue::Equip:Cue::Invalid);
        }
    }
    void shop_update(){
        unsigned keys=pending;pending=0;
        if(merchant!=at_twillen()){leave_debug();return;}
        if(!(keys&Accept) && !(keys&Prev && !merchant && enteredFrom<0))sound_input(keys);
        if(keys&Back){
            if(shopConfirm){shopConfirm=false;feedback="Purchase cancelled.";return;}
            leave_debug();
            if(merchant && talents.enabled && !worldClient)
                app::classes::MenuScreenManager::HideMenuScreen(app::classes::Game::UI::get_Menu(),false,true);
            return;
        }
        if(!merchant){affinity_update(keys);return;}
        if(keys&(Prev|Next)){
            int first=merchant && talents.enabled?0:1;
            int count=forge.enabled?recoveryTab+1-first+int(has_quest_tab()):1;
            shopTab=first+(shopTab-first+count+((keys&Next)?1:-1))%count;
            shopRow=0;shopConfirm=false;feedback="";return;
        }
        if(keys&(Up|Down)){
            if(shopTab==gladesTab)return;
            int rows=shopTab==recoveryTab?int(Regen::Count):shopTab?1+genesis::variants(shopTab-1):8;
            shopRow=(shopRow+((keys&Down)?1:rows-1))%rows;
            shopConfirm=false;feedback="";return;
        }
        if(keys&Accept)menu_sound(shop_action()?Cue::Confirm:Cue::Invalid);
    }
