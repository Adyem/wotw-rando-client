    using Wheel=genesis::Wheel;
    using Gear=app::EquipmentType__Enum;
    using SkillId=app::AbilityType__Enum;
    struct WheelSkill { Gear item; SkillId ability; const char* name; int weapon; const char* hint; };
    constexpr WheelSkill wheelSkills[]={
        {Gear::Weapon_Sword,SkillId::Sword,"Spirit Edge",0,"Fast close-range strikes."},
        {Gear::Weapon_Bow,SkillId::Bow,"Spirit Arc",4,"Fire an arrow."},
        {Gear::Spell_Spear,SkillId::SpiritSpearSpell,"Spike",1,"Throw a heavy spear."},
        {Gear::Weapon_Hammer,SkillId::Hammer,"Spirit Smash",3,"Smash nearby enemies."},
        {Gear::Spell_Chakram,SkillId::ChakramSpell,"Spirit Star",6,"Hits on its way back."},
        {Gear::Spell_StickyMine,SkillId::Grenade,"Light Burst",5,"Toss an explosive orb."},
        {Gear::Spell_Meditate,SkillId::MeditateSpell,"Regenerate",Forge::weaponCount,"Channel a heal."},
        {Gear::Ability_FeatherFlap,SkillId::FeatherFlap,"Flap",-1,"Push objects with a gust."},
        {Gear::Spell_Blaze,SkillId::Blaze,"Blaze",7,"Ignite nearby enemies."},
        {Gear::Spell_Glow,SkillId::GlowSpell,"Flash",-1,"Light the darkness."},
        {Gear::Spell_Turret,SkillId::TurretSpell,"Sentry",2,"Summon an attacking light."},
        {Gear::Spell_ChargeJump,SkillId::ChargeJump,"Launch",-1,"Aim and launch into the air."},
        {Gear::Weapon_Torch,SkillId::Torch,"Torch",int(Weapon::Torch),"Swing a burning branch."},
        {Gear::Spell_Shield,SkillId::ShieldSpell,"Shield",int(Weapon::Shield),"Raise a barrier for up to 6s."}
    };
    static_assert(std::size(wheelSkills)==Wheel::skills);
    int wheel_id(Gear item){
        for(int i=0;i<Wheel::skills;i++)if(wheelSkills[i].item==item)return i;
        return -1;
    }
    bool wheel_owned(int id){
        auto* p=regen_player();
        if(id==Wheel::shield)return forge.shield;
        if(id==Wheel::torch)return forge.torch;
        return p && p->fields.PlayerAbilities && id>=0 && id<Wheel::count &&
            app::classes::PlayerAbilities::HasAbility(p->fields.PlayerAbilities,wheelSkills[id].ability);
    }
    // Genesis skill 12 lives only in the per-world file. The native wheel needs a
    // familiar icon/type, so expose a transient display item, never a story ability.
    app::SeinHold* torch_holder(){
        auto* p=regen_player();
        auto* wrapper=p && p->fields.Abilities?p->fields.Abilities->fields.HoldWrapper:nullptr;
        return wrapper?wrapper->fields.State:nullptr;
    }
    bool holding_story_torch(){
        auto* h=torch_holder();
        auto* held=h?app::classes::SeinHold::get_CurrentHoldable(h):nullptr;
        return held && held!=reinterpret_cast<app::IHoldable*>(permanentStick) && reinterpret_cast<void*>(held->klass)==reinterpret_cast<void*>(app::classes::types::FireStick::get_class());
    }
    void light_torch_copy(app::FireStick* stick){
        using namespace app::classes;
        if(!il2cpp::unity::is_valid(stick))return;
        FireStick::SetupInstantiatedFlameProperties(stick,app::Flammable_FlameColor__Enum::Red,app::Flammable_FlameState__Enum::Burning);
        FireStick::UpdateFlameGraphics(stick);
    }
    app::FireStick* practiceStick=nullptr;
    void put_away_torch();
    void toggle_practice_torch(){
        using namespace app::classes;
        auto* holder=torch_holder();
        if(!inWorld || Grdk::Wrapper::get_InitializedOk() || !holder)return;
        put_away_torch();
        auto* current=SeinHold::get_CurrentHoldable(holder);
        if(current){
            if(holding_story_torch() && current==reinterpret_cast<app::IHoldable*>(practiceStick)){
                SeinHold::DropImmediate(holder);
                if(il2cpp::unity::is_valid(practiceStick))
                    U::Object::Destroy_2(reinterpret_cast<app::Object_1*>(il2cpp::unity::get_game_object(practiceStick)));
                practiceStick=nullptr;
            }
            return;
        }
        auto pos=SeinCharacter::get_Position(regen_player());
        auto* go=MeleeWeaponTorch::CreateTorch({pos.x,pos.y+.4f});
        if(!il2cpp::unity::is_valid(go))return;
        auto* stick=il2cpp::unity::get_component<app::FireStick>(go,types::FireStick::get_class());
        if(!stick)return;
        practiceStick=stick;
        U::GameObject::SetActive(go,true);
        light_torch_copy(stick);
        SeinHold::ForcePickup(holder,reinterpret_cast<app::IHoldable*>(stick));
        if(review::running)review::note(std::format("practice stick {},held {}",il2cpp::unity::get_object_name(go),holding_story_torch()));
    }
    bool has_wheel_torch(){
        return enabled && inWorld && forge.torch && !holding_story_torch() && forge.wheel.position(Wheel::torch)>=0;
    }
    using InventoryItem=app::PlayerUberStateInventory_InventoryItem;
    bool has_wheel_shield(){
        return enabled && inWorld && forge.shield && forge.wheel.position(Wheel::shield)>=0;
    }
    InventoryItem* custom_display(Gear gear){
        static GCHandleId handles[2]{};
        auto& handle=handles[gear==Gear::Spell_Shield];
        if(!handle){
            auto* item=app::classes::types::PlayerUberStateInventory_InventoryItem::create();
            app::classes::Moon::uberSerializationWisp::PlayerUberStateInventory_InventoryItem::ctor_1(item,gear,nullptr);
            item->fields.m_gained=true;item->fields.m_isNew=false;
            handle=il2cpp::gchandle_new(item);
        }
        auto* displayItem=reinterpret_cast<InventoryItem*>(il2cpp::gchandle_target(handle));
        displayItem->fields.m_gained=true;
        displayItem->fields.m_type=gear;
        return displayItem;
    }
    // Never edit the game's inventory list. Replace only the radial view.
    using WheelList=app::List_1_Moon_uberSerializationWisp_PlayerUberStateInventory_InventoryItem_;
    IL2CPP_INTERCEPT(WheelList*,EquipmentWheel,GetWheelItems){
        auto* all=next::EquipmentWheel::GetWheelItems();
        if(!all || (!has_wheel_torch() && !has_wheel_shield()) || !all->fields._items)return all;
        auto& src=all->fields;
        auto* view=il2cpp::create_object<WheelList>(all->klass);
        auto* arr=il2cpp::array_new<app::PlayerUberStateInventory_InventoryItem__Array>(
            app::classes::types::PlayerUberStateInventory_InventoryItem::get_class(),src._size+2);
        view->fields._items=arr;
        for(int i=0;i<src._size;i++){
            auto* item=src._items->vector[i];
            if(!item)continue;
            int id=wheel_id(item->fields.m_type);
            if(id<0 || (id==Wheel::torch && holding_story_torch()) || (id<Wheel::count && forge.wheel.position(id)>=0))arr->vector[view->fields._size++]=item;
        }
        if(has_wheel_torch())arr->vector[view->fields._size++]=custom_display(Gear::Weapon_Torch);
        if(has_wheel_shield())arr->vector[view->fields._size++]=custom_display(Gear::Spell_Shield);
        if(review::iconCheck)review::note(std::format("wheel view {} torch {} shield {}",view->fields._size,has_wheel_torch(),has_wheel_shield()));
        return view;
    }
    IL2CPP_INTERCEPT(void,EquipmentWheel,GetValidTypesWithRestrictions,app::HashSet_1_EquipmentType_* list){
        next::EquipmentWheel::GetValidTypesWithRestrictions(list);
        if((!has_wheel_torch() && !has_wheel_shield()) || !list)return;
        for(int id=0;id<Wheel::count;id++)if(forge.wheel.position(id)<0){
            auto displaced=wheelSkills[id].item;
            il2cpp::invoke(list,"Remove",&displaced);
        }
        auto item=Gear::Spell_Shield;
        if(has_wheel_shield())il2cpp::invoke(list,"Add",&item);
        if(!has_wheel_torch())return;
        item=Gear::Weapon_Torch;
        il2cpp::invoke(list,"Add",&item);
    }
    IL2CPP_INTERCEPT(InventoryItem*,EquipmentWheel,GetActualInventoryItem,Gear type){
        if((type==Gear::Weapon_Torch && has_wheel_torch()) || (type==Gear::Spell_Shield && has_wheel_shield()))return custom_display(type);
        return next::EquipmentWheel::GetActualInventoryItem(type);
    }
    bool custom_wheel_complete(app::EquipmentWheel* wheel){
        auto* radial=wheel?wheel->fields.RadialSelection:nullptr;
        if(!radial || !radial->fields.m_itemsRoot)return false;
        auto* root=il2cpp::unity::get_game_object(radial->fields.m_itemsRoot);
        bool torch=!has_wheel_torch(),shield=!has_wheel_shield();
        for(auto* item:il2cpp::unity::get_components_in_children<app::SpellUIItem>(root,app::classes::types::SpellUIItem::get_class())){
            if(!item || !item->fields.m_spell || !item->fields.IconGO || !U::GameObject::get_activeInHierarchy(item->fields.IconGO))continue;
            auto gear=item->fields.m_spell->fields.m_type;
            torch|=gear==Gear::Weapon_Torch;
            shield|=gear==Gear::Spell_Shield;
        }
        return torch && shield;
    }
    void restore_custom_wheel(app::EquipmentWheel* self){
        auto* radial=self->fields.RadialSelection;
        if(!radial || (!has_wheel_torch() && !has_wheel_shield()))return;
        // Reopening reuses inactive radial entries. Only restore the two
        // synthetic items which have no counterpart in the save inventory.
        auto* cache=radial->fields.m_itemsCache;
        if(!cache || !cache->fields.entries)return;
        for(int i=0;i<cache->fields.count;++i){
            auto& entry=cache->fields.entries->vector[i];
            if(entry.hashCode<0 || !entry.value)continue;
            if(!(entry.key==Gear::Weapon_Torch && has_wheel_torch()) &&
               !(entry.key==Gear::Spell_Shield && has_wheel_shield()))continue;
            auto* item=entry.value->fields.SpellUIItem;
            if(!il2cpp::unity::is_valid(item))continue;
            auto* go=il2cpp::unity::get_game_object(item);
            if(!item->fields.IconGO)continue;
            if(U::GameObject::get_activeInHierarchy(item->fields.IconGO) && item->fields.m_spell && item->fields.m_spell->fields.m_type==entry.key)continue;
            if(review::iconCheck)review::note(std::format("restore {} self {} hierarchy {} icon {} type {}",int(entry.key),U::GameObject::get_activeSelf(go),U::GameObject::get_activeInHierarchy(go),U::GameObject::get_activeSelf(item->fields.IconGO),item->fields.m_spell?int(item->fields.m_spell->fields.m_type):-1));
            if(!U::GameObject::get_activeSelf(go))U::GameObject::SetActive(go,true);
            if(!item->fields.m_spell || item->fields.m_spell->fields.m_type!=entry.key)app::classes::SpellUIItem::SetSpell(item,custom_display(entry.key));
            if(item->fields.IconGO)U::GameObject::SetActive(item->fields.IconGO,true);
        }

    }
    bool assign_custom(int button,bool shield){
        using namespace app::classes;
        auto* p=regen_player();
        if(!(shield?has_wheel_shield():has_wheel_torch()) || !p || !p->fields.PlayerSpells || button<0 || button>2)return false;
        auto* inv=p->fields.PlayerSpells;
        auto old=forge.torchButton,oldShield=forge.shieldButton;
        auto bound=SpellInventory::GetBoundEquipmentType(inv,Slot(button));
        if(bound==Gear::Weapon_Torch)return false; // leave a story binding alone
        auto& other=shield?forge.torchButton:forge.shieldButton;
        if(other==button)other=-1;
        (shield?forge.shieldButton:forge.torchButton)=button;
        if(!save_talents()){forge.torchButton=old;forge.shieldButton=oldShield;return false;}
        if(bound!=Gear::None)SpellInventory::UnbindItem(inv,bound);
        return true;
    }
    bool assign_torch(int button){return assign_custom(button,false);}
    IL2CPP_INTERCEPT(void,EquipmentWheelUIDetails,UpdateContext,app::EquipmentWheelUIDetails* self,bool right){
        using namespace app::classes;
        auto& f=self->fields;
        bool shield=f.m_item && f.m_item->fields.m_type==Gear::Spell_Shield && has_wheel_shield();
        if(!shield && (!has_wheel_torch() || !f.m_item || f.m_item->fields.m_type!=Gear::Weapon_Torch)){
            next::EquipmentWheelUIDetails::UpdateContext(self,right);return;
        }
        auto display=[](app::GameObject* go,const std::string& value){
            auto* box=il2cpp::unity::get_component<app::MessageBox>(go,types::MessageBox::get_class());
            if(!box)return;
            box->fields.MessageProvider=core::api::system::create_message_provider(value);
            MessageBox::RefreshText_1(box);
        };
        U::GameObject::SetActive(f.UsesEnergyGO,false);
        U::GameObject::SetActive(f.DrainsEnergyGO,false);
        const auto& variant=arsenal.get(shield?Weapon::Shield:Weapon::Torch);
        display(f.NameGO,variant.name);
        display(f.DescriptionGO,shield?variant.detail:"Swing a burning branch.");
    }
    IL2CPP_INTERCEPT(void,EquipmentWheel,OnPressButton,app::EquipmentWheel* self,Slot binding){
        if(has_wheel_torch() || has_wheel_shield()){
            auto* item=app::classes::EquipmentWheel::get_SelectedSpell(self);
            bool shield=item && item->fields.m_type==Gear::Spell_Shield && has_wheel_shield();
            if(shield || (item && item->fields.m_type==Gear::Weapon_Torch && has_wheel_torch())){
                menu_sound(assign_custom(int(binding),shield)?Cue::Equip:Cue::Invalid);
                return;
            }
        }
        next::EquipmentWheel::OnPressButton(self,binding);
        if((has_wheel_torch() && forge.torchButton==int(binding)) || (has_wheel_shield() && forge.shieldButton==int(binding))){
            auto* p=regen_player();
            if(p && p->fields.PlayerSpells &&
               app::classes::SpellInventory::GetBoundEquipmentType(p->fields.PlayerSpells,binding)!=Gear::None){
                if(forge.torchButton==int(binding))forge.torchButton=-1;
                if(forge.shieldButton==int(binding))forge.shieldButton=-1;
                save_talents();
            }
        }
    }
    // Populate positions newly created items but reuses the old transform
    // for cached ones. Move the roots before it builds navigation and highlights.
    void layout_cached_wheel(app::EquipmentRadialSelection* radial){
        auto* cache=radial->fields.m_itemsCache;
        if(!cache || !cache->fields.entries || radial->fields.ItemsPerCircle!=Wheel::count ||
           radial->fields.Radius<=0)return;
        auto center=U::Transform::get_position(U::Component::get_transform(reinterpret_cast<app::Component_1*>(radial)));
        for(int i=0;i<cache->fields.count;++i){
            auto& entry=cache->fields.entries->vector[i];
            if(entry.hashCode<0 || !entry.value)continue;
            int id=wheel_id(entry.key);
            if(id<0 || (id==Wheel::torch && holding_story_torch()))continue;
            int slot=forge.wheel.position(id);
            if(slot<0)continue;
            auto* item=entry.value->fields.EquipmentUIInventoryItem;
            if(!il2cpp::unity::is_valid(item))continue;
            auto* root=U::Component::get_transform(reinterpret_cast<app::Component_1*>(item));
            auto pos=U::Transform::get_position(root);
            auto dir=Wheel::direction(slot);
            float x=center.x+dir.x*radial->fields.Radius,y=center.y+dir.y*radial->fields.Radius;
            if(std::abs(pos.x-x)+std::abs(pos.y-y)>.0001f)
                U::Transform::set_position(root,{x,y,pos.z});
        }
    }
    IL2CPP_INTERCEPT(void,EquipmentRadialSelection,Populate,app::EquipmentRadialSelection* self,
                     app::List_1_System_Object_* inventory,app::Object* context){
        if(enabled && inWorld){
            auto* wheel=app::classes::types::EquipmentWheel::get_class()->static_fields->Instance;
            if(wheel && wheel->fields.RadialSelection==self)layout_cached_wheel(self);
        }
        next::EquipmentRadialSelection::Populate(self,inventory,context);
    }
    IL2CPP_INTERCEPT(int32_t,EquipmentRadialSelection,GetWheelIndex,Gear item){
        const int id=wheel_id(item);
        if(enabled && inWorld && id>=0 && !(id==Wheel::torch && holding_story_torch())){
            int pos=forge.wheel.position(id);
            if(pos>=0)return pos;
        }
        return next::EquipmentRadialSelection::GetWheelIndex(item);
    }
    IL2CPP_INTERCEPT(bool,EquipmentWheel,IsAllowedOnWheel,Gear item){
        const int id=wheel_id(item);
        if(enabled && inWorld && id>=0 && !(id==Wheel::torch && holding_story_torch())){
            if(forge.wheel.position(id)<0)return false;
            if(id==Wheel::shield)return forge.shield;
        if(id==Wheel::torch)return forge.torch;
        }
        return next::EquipmentWheel::IsAllowedOnWheel(item);
    }
    bool wheelPage=false;
    void enter_wheel(int from){
        clear_shop();enter_debug(from);wheelPage=true;
        picker={};feedback.clear();
        for(int i=0;i<Wheel::skills;i++)if(wheel_owned(i)){picker.skill=i;break;}
    }
    bool wheel_place(int slot,int id){
        using namespace app::classes;
        if(combat.locked()){feedback=combatMessage;return false;}
        if(!wheel_owned(id)){feedback="Unlock this ability first.";return false;}
        const auto old=forge.wheel;
        int binding=forge.torchButton,shieldBinding=forge.shieldButton;
        if(!forge.placeAbility(slot,id,wheel_owned(Wheel::launch))){feedback="This slot is reserved. Choose another slot.";return false;}
        if(!save_talents()){forge.wheel=old;forge.torchButton=binding;forge.shieldButton=shieldBinding;feedback="Unable to save the wheel.";return false;}
        auto* p=regen_player();
        int dropped=old.slots[slot];
        if(dropped<Wheel::count && forge.wheel.position(dropped)<0 && p && p->fields.PlayerSpells){
            auto* inv=p->fields.PlayerSpells;
            auto prev=wheelSkills[dropped].item;
            if(SpellInventory::IsItemBound(inv,prev))SpellInventory::UnbindItem(inv,prev);
        }
        feedback=std::format("{} in slot {}.",wheelSkills[id].name,slot+1);
        return true;
    }
    void wheel_update(){
        auto k=pending;pending=0;
        if(!k)return;
        feedback.clear();
        if(k&Back){
            menu_sound(Cue::Cancel);
            if(picker.placing)picker.back();else leave_debug();
            return;
        }
        if(k&(Prev|Next)){
            menu_sound(Cue::Navigate);
            cycle_page(BookTab::Wheel,bool(k&Next));
            return;
        }
        if(k&(Up|Down|Left|Right)){
            if(picker.placing)picker.rotate(forge.wheel,k&(Up|Left)?-1:1);
            else if(k&(Up|Down))picker.browse(k&Up?-1:1);
            else return;
            menu_sound(Cue::Navigate);return;
        }
        if(!(k&Accept))return;
        if(!picker.placing){
            if(picker.begin(forge.wheel,wheel_owned,combat.locked()))menu_sound(Cue::Confirm);
            else menu_sound(Cue::Invalid);
            return;
        }
        if(wheel_place(picker.slot,picker.skill)){
            picker.back();menu_sound(Cue::Equip);
        }else menu_sound(Cue::Invalid);
    }
    bool affinity_visible(int w){
        if(!forge.enabled && w!=Forge::weaponCount)return false;
        for(int id:forge.wheel.slots)if(wheelSkills[id].weapon==w)return wheel_owned(id);
        return false;
    }
    int affinity_step(int tab,int direction){
        constexpr int count=Forge::weaponCount+1;
        for(int n=0;n<count;n++){
            tab=1+(tab-1+direction+count)%count;
            if(affinity_visible(tab-1))return tab;
        }
        return 0;
    }
