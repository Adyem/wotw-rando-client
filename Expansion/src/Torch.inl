    // The permanent skill owns the slot and button. Only its temporary prop
    // enters the hold system. No native inventory item is ever granted.
    thread_local bool attachingGenesisTorch=false;
    struct PropChange {
        bool prev=attachingGenesisTorch;
        PropChange(){attachingGenesisTorch=true;}
        ~PropChange(){attachingGenesisTorch=prev;}
    };
    IL2CPP_INTERCEPT(void,PlayerAbilities,SetAbility,app::PlayerAbilities* self,SkillId id,bool value){
        if(attachingGenesisTorch && id==SkillId::Torch){
            if(review::running)review::note("skipped story inventory change");
            return;
        }
        next::PlayerAbilities::SetAbility(self,id,value);
    }
    // Each native burn gets its own effect instance. Color it once, while the
    // attacking weapon still identifies the element. Do not recolor the enemy.
    std::set<app::DealDamageOverTime*> torchBurns;
    IL2CPP_INTERCEPT(void,DealDamageOverTime,OnDisable,app::DealDamageOverTime* self){
        torchBurns.erase(self);
        next::DealDamageOverTime::OnDisable(self);
    }
    IL2CPP_INTERCEPT(void,DealDamageOverTime,FixedUpdate,app::DealDamageOverTime* self){
        using namespace app::classes;
        auto& f=self->fields;
        if(f.AbilityType==SkillId::Torch && f.DamageType==app::DamageType__Enum::Heat && torchBurns.insert(self).second){
            auto* go=il2cpp::unity::get_game_object(self);
            if(review::running)review::note(std::format("burn instance {},duration {},permanent {}",il2cpp::unity::get_object_name(go),f.DamageDuration,using_permanent_torch()));
            if(using_permanent_torch() && !il2cpp::unity::get_component<app::EnemyEntity>(go,types::EnemyEntity::get_class())){
                color_object(Weapon::Torch,go,"enemy burn",std::max(.25f,f.DamageDuration+.1f));
            }
        }
        next::DealDamageOverTime::FixedUpdate(self);
    }
    float queuedTorchStrike=-1;
    void tint_torch(){
        static float due=-1;
        static app::FireStick* previous=nullptr;
        static Affinity last=Affinity::Original;
        auto element=arsenal.get(Weapon::Torch).element;
        float now=U::Time::get_time();
        bool changed=element!=last || previous!=permanentStick;
        if(!changed && now<due && due-now<.11f)return;
        due=now+.10f;last=element;previous=permanentStick;
        auto* visuals=permanentStick->fields.GraphicsLitRed;
        if(changed && visuals){
            auto systems=il2cpp::unity::get_components_in_children<app::ParticleSystem>(visuals,app::classes::types::ParticleSystem::get_class());
            for(auto* ps:systems){
                if(!il2cpp::unity::is_valid(ps))continue;
                auto color=torch_hue(element,U::ParticleSystem::get_startColor(ps).a);
                U::ParticleSystem::set_startColor(ps,color);
            }
            if(review::running)review::note(std::format("flame particles {}",systems.size()));
        }
        color_object(Weapon::Torch,visuals,"flame",.24f);
    }
    void put_away_torch(){
        using namespace app::classes;
        auto* stick=permanentStick;
        if(!stick)return;
        PropChange guard;queuedTorchStrike=-1;
        auto* h=torch_holder();
        if(h && SeinHold::get_CurrentHoldable(h)==reinterpret_cast<app::IHoldable*>(stick))
            SeinHold::DropImmediate(h);
        permanentStick=nullptr;
        if(il2cpp::unity::is_valid(stick))
            U::Object::Destroy_2(reinterpret_cast<app::Object_1*>(il2cpp::unity::get_game_object(stick)));
    }
    bool using_permanent_torch(){
        auto* h=torch_holder();
        return permanentStick && h && app::classes::SeinHold::get_CurrentHoldable(h)==reinterpret_cast<app::IHoldable*>(permanentStick);
    }
    auto torch_button(int index){
        using namespace app::classes;
        return Core::Input::GetCommand(SpellInventory::BindingToButton(Slot(index)));
    }
    bool permanent_rig(app::MeleeWeaponTorch* self){
        return permanentStick && forge.torchButton>=0 && app::classes::MeleeWeaponTorch::get_Torch(self)==permanentStick;
    }
    IL2CPP_INTERCEPT(bool,MeleeWeaponTorch,get_IsAttackButtonDown,app::MeleeWeaponTorch* self){
        if(!permanent_rig(self))return next::MeleeWeaponTorch::get_IsAttackButtonDown(self);
        auto* b=torch_button(forge.torchButton);
        return U::Time::get_time()<queuedTorchStrike || (b && b->fields.IsPressed);
    }
    IL2CPP_INTERCEPT(bool,MeleeWeaponTorch,get_OnAttackButtonPressed,app::MeleeWeaponTorch* self){
        if(!permanent_rig(self))return next::MeleeWeaponTorch::get_OnAttackButtonPressed(self);
        auto* b=torch_button(forge.torchButton);
        return U::Time::get_time()<queuedTorchStrike || (b && b->fields.IsPressed && !b->fields.WasPressed);
    }
    IL2CPP_INTERCEPT(bool,MeleeWeaponTorch,get_OnAttackButtonReleased,app::MeleeWeaponTorch* self){
        if(!permanent_rig(self))return next::MeleeWeaponTorch::get_OnAttackButtonReleased(self);
        auto* b=torch_button(forge.torchButton);
        return b && !b->fields.IsPressed && b->fields.WasPressed;
    }
    void update_torch(app::GameController* game){
        using namespace app::classes;
        auto* p=regen_player();
        if(!p || !p->fields.PlayerSpells)return;
        if(!has_wheel_torch() || forge.torchButton<0 ||
           SpellInventory::GetBoundEquipmentType(p->fields.PlayerSpells,Slot(forge.torchButton))!=Gear::None){
            put_away_torch();return;
        }
        auto* menu=Game::UI::get_Menu();
        if(open || (menu && (menu->fields.m_isPaused || MenuScreenManager::IsVisible(menu,ScreenId::EquipmentWheel))) ||
            GameController::get_IsSuspended(game) || GameController::get_InputLocked(game) || !SeinCharacter::get_IsAlive(p))return;
        auto* holder=torch_holder();
        if(!holder)return;
        if(using_permanent_torch())tint_torch();
        for(int i=0;i<3;i++)if(i!=forge.torchButton){
            auto* other=torch_button(i);
            if(other && other->fields.IsPressed){put_away_torch();return;}
        }
        auto* b=torch_button(forge.torchButton);
        if(!b || !b->fields.IsPressed || b->fields.WasPressed)return;
        if(SeinAbilityRestrictZone::IsInside_3(app::SeinAbilityRestrictZoneMask__Enum::Attack))return;
        if(!using_permanent_torch()){
            if(SeinHold::get_CurrentHoldable(holder) || !SeinCharacter::get_CanMove(p))return;
            put_away_torch();
            auto pos=SeinCharacter::get_Position(p);
            PropChange guard;
            auto* go=MeleeWeaponTorch::CreateTorch({pos.x,pos.y+.4f});
            if(!il2cpp::unity::is_valid(go))return;
            auto* stick=il2cpp::unity::get_component<app::FireStick>(go,types::FireStick::get_class());
            if(!stick){U::Object::Destroy_2(reinterpret_cast<app::Object_1*>(go));return;}
            permanentStick=stick;
            stick->fields.HitsToBreak=std::numeric_limits<int>::max();
            U::GameObject::SetActive(go,true);
            light_torch_copy(stick);
            SeinHold::ForcePickup(holder,reinterpret_cast<app::IHoldable*>(stick));
            queuedTorchStrike=U::Time::get_time()+.25f;
            if(using_permanent_torch())tint_torch();
            if(review::running)review::note(std::format("permanent held {},native skill {},lit {}",using_permanent_torch(),PlayerAbilities::HasAbility(p->fields.PlayerAbilities,SkillId::Torch),FireStick::get_IsLit(stick)));
        }
        combat_action();
    }
    app::Texture* wheel_glyph(int id);
    void draw_custom_binding(float width,float height,int id,int button){
        if(!(id==Wheel::shield?has_wheel_shield():has_wheel_torch()) || button<0 || book())return;
        auto* p=regen_player();
        if(!p || !p->fields.PlayerSpells || app::classes::SpellInventory::GetBoundEquipmentType(p->fields.PlayerSpells,Slot(button))!=Gear::None)return;
        auto* ui=app::classes::types::UI::get_class()->static_fields->SeinUI;
        auto* sys=app::classes::types::UI_Cameras::get_class()->static_fields->System;
        if(il2cpp::unity::is_valid(ui) && sys && sys->fields.GUICamera && sys->fields.GUICamera->fields.Camera &&
           ui->fields.AbilityBindingUI && U::GameObject::get_activeInHierarchy(ui->fields.AbilityBindingUI)){
            auto* anchor=button==0?ui->fields.BindButtonXAnchor:button==1?ui->fields.BindButtonYAnchor:ui->fields.BindButtonBAnchor;
            if(il2cpp::unity::is_valid(anchor)){
                auto pt=U::Camera::WorldToScreenPoint_2(sys->fields.GUICamera->fields.Camera,U::Transform::get_position(anchor));
                float size=height*.043f;
                glow(pt.x,height-pt.y,size*1.6f,size*1.6f,{.31f,.91f,1,1},.45f);
                U::GUI::set_color(icon_tint(id,white));
                U::GUI::DrawTexture_1({pt.x-size/2,height-pt.y-size/2,size,size},wheel_glyph(id));
                U::GUI::set_color(white);
            }
        }
    }
