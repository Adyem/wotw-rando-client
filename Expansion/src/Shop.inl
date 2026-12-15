    bool shopPage=false,shopConfirm=false,merchant=false;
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
        constexpr A abilities[]={A::Sword,A::SpiritSpearSpell,A::TurretSpell,A::Hammer,A::Bow};
        auto* p=regen_player();
        return p && p->fields.PlayerAbilities && weapon>=0 && weapon<5 &&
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
    bool buy(int price){
        using namespace app::classes;
        if(talentFile.empty() || !talents.valid() || !forge.valid() || Grdk::Wrapper::get_InitializedOk())return false;
        if(!price)return save_talents();
        if(!at_twillen() || !merchant || price<0)return false;
        auto* inv=currency_inventory();
        int balance=light_balance();
        auto* ui=types::UI::get_class()->static_fields->SeinUI;
        if(!inv || balance<price || !ui || !il2cpp::unity::is_valid(ui))return false;
        auto* wallet=il2cpp::unity::get_component_in_children<app::SpellUIExperience>(
            il2cpp::unity::get_game_object(ui),types::SpellUIExperience::get_class());
        if(!wallet || !il2cpp::unity::is_valid(wallet) || !SpellUIExperience::CanSpend(wallet,price))return false;
        if(!SpellUIExperience::Spend(wallet,price))return false;
        if(light_balance()==balance-price && save_talents())return true;
        inv->fields.m_experience=balance;
        Moon::uberSerializationWisp::PlayerUberStateInventory::RunSetDirtyCallback(inv);
        return false;
    }
    void shop_action(){
        if(shopTab==0){
            int price=Forge::lesson(shopRow);
            if(!talents.enabled || !merchant || !price || talents.trained(shopRow)){feedback="Already learned.";return;}
            if(light_balance()<price){feedback="Not enough Spirit Light.";return;}
            if(!shopConfirm){shopConfirm=true;return;}
            shopConfirm=false;
            talents.upgrades|=1u<<shopRow;
            if(!buy(price)){talents.upgrades&=~(1u<<shopRow);feedback="Purchase failed. No payment taken.";return;}
            feedback="Upgrade learned. Select its talent to activate.";return;
        }
        int w=shopTab-1;
        auto result=forge.quote(w,shopRow,owns_weapon(w),int(talents.discoveries.size()),light_balance(),merchant);
        switch(result){
            case Forge::NeedsWeapon:feedback="Unlock the original ability first.";return;
            case Forge::NeedsOre:feedback="Find more Gorlek Ore first.";return;
            case Forge::TooPoor:feedback="Not enough Spirit Light.";return;
            case Forge::Locked:feedback=forge.randomized?"Find this variant in the world.":"Visit Twillen to forge this variant.";return;
            case Forge::Invalid:feedback="Elemental weapons are disabled.";return;
            default:break;
        }
        if(sample.move || !tints.empty()){feedback="Finish the current swing first.";return;}
        int price=result==Forge::Purchase?Forge::price(shopRow):0;
        if(price && !shopConfirm){shopConfirm=true;return;}
        shopConfirm=false;
        auto prior=forge;
        forge.grant(w,shopRow);forge.equipped[w]=shopRow;
        if(!buy(price)){forge=prior;feedback="Unable to save. No payment taken.";return;}
        if(!w)change(shopRow);else arsenal.select(Weapon(w),shopRow);
        feedback=std::string("Equipped ")+genesis::weapons[w][shopRow].name;
    }
    // Suppress vanilla purchases only while the expansion owns Twillen's panel.
    IL2CPP_INTERCEPT(void, SpiritShardsShopScreen, PurchaseUpdate,app::SpiritShardsShopScreen* self){
        if(!at_twillen() || ((worldClient || !talents.enabled) && !shopPage))next::SpiritShardsShopScreen::PurchaseUpdate(self);
    }
    void enter_shop(bool store){
        enter_debug(0);merchant=store;shopPage=true;shopConfirm=false;
        shopTab=merchant && talents.enabled?0:1;shopRow=0;
        feedback=merchant?"Choose a lesson or an affinity.":"Switch between unlocked variants.";
    }
    void shop_update(){
        unsigned keys=pending;pending=0;
        if(merchant!=at_twillen()){leave_debug();return;}
        if(keys&Back){
            if(shopConfirm){shopConfirm=false;feedback="Purchase cancelled.";return;}
            leave_debug();
            if(merchant && talents.enabled && !worldClient)
                app::classes::MenuScreenManager::HideMenuScreen(app::classes::Game::UI::get_Menu(),false,true);
            return;
        }
        if(keys&(Prev|Next)){
            int first=merchant && talents.enabled?0:1;
            int count=forge.enabled?6-first:1;
            shopTab=first+(shopTab-first+count+((keys&Next)?1:-1))%count;
            shopRow=0;shopConfirm=false;feedback="";return;
        }
        if(keys&(Up|Down)){
            int rows=shopTab?1+genesis::variants(shopTab-1):8;
            shopRow=(shopRow+((keys&Down)?1:rows-1))%rows;
            shopConfirm=false;feedback="";return;
        }
        if(keys&Accept)shop_action();
    }
