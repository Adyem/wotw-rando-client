    // Resolve at draw time from the active build. Menu focus and shop previews
    // are intentionally not inputs. Frame highlights retain their own colors.
    Affinity active_icon(int id){
        if(!enabled || !inWorld || id<0 || id>=int(std::size(wheelSkills)))return Affinity::Original;
        if(id==Wheel::torch && (!forge.torch || holding_story_torch()))return Affinity::Original;
        return genesis::icon_element(wheelSkills[id].weapon,arsenal,regen.kind,forge.enabled);
    }
    app::Color icon_tint(int id,app::Color neutral){
        auto element=active_icon(id);
        if(element==Affinity::Original)return neutral;
        auto hue=weapon_color(element,neutral.a);
        float peak=std::max({hue.r,hue.g,hue.b});
        return {.16f+.84f*hue.r/peak,.16f+.84f*hue.g/peak,.16f+.84f*hue.b/peak,neutral.a};
    }

    // Only color the renderer that owns the icon. Keep the texture and shared
    // materials intact. The game can reuse this renderer for a different slot.
    app::Texture* wheel_glyph(int id);
    constexpr auto iconTexture=app::UberShaderProperty_Texture__Enum::MainTexture;
    struct IconInstance {
        GCHandleId handle;
        app::Color before,applied;
        bool seen;
        app::Texture* beforeTexture=nullptr;
        app::Texture* assigned=nullptr;
    };
    std::unordered_map<app::Renderer*,IconInstance> iconInstances;
    bool same_icon_rgb(app::Color a,app::Color b){
        return a.r==b.r && a.g==b.g && a.b==b.b;
    }
    void update_icon(app::Renderer* renderer,Gear type){
        auto id=wheel_id(type);
        bool shield=id==Wheel::shield && has_wheel_shield();
        if(!il2cpp::unity::is_valid(renderer) || (!shield && active_icon(id)==Affinity::Original))return;
        auto color=Shader::GetColor_1(renderer,mainColor);
        auto it=iconInstances.find(renderer);
        if(it==iconInstances.end()){
            it=iconInstances.emplace(renderer,IconInstance{il2cpp::gchandle_new(renderer),color,color,true}).first;
        }
        auto& state=it->second;
        state.seen=true;
        if(shield || state.assigned){
            auto* current=Shader::GetTexture(renderer,iconTexture);
            if(shield){
                if(!state.assigned || current!=state.assigned)state.beforeTexture=current;
                state.assigned=wheel_glyph(Wheel::shield);
                if(state.assigned!=current)Shader::SetTexture(renderer,iconTexture,state.assigned);
            }else{
                if(current==state.assigned)Shader::SetTexture(renderer,iconTexture,state.beforeTexture);
                state.assigned=nullptr;
            }
        }
        if(!same_icon_rgb(color,state.applied))state.before=color;
        auto tint=icon_tint(id,shield?app::Color{1,1,1,color.a}:color);
        if(!same_icon_rgb(color,tint)){
            Shader::SetColor_1(renderer,mainColor,tint);
            state.applied=Shader::GetColor_1(renderer,mainColor);
        }
    }
    void refresh_icons(bool title){
        using namespace app::classes;
        static float due=-1;
        float now=U::Time::get_unscaledTime();
        if(!title && now<due)return;
        due=title?-1:now+.075f;
        for(auto& [_,record]:iconInstances)record.seen=false;
        if(!title && enabled){
            auto* ui=types::UI::get_class()->static_fields->SeinUI;
            auto* hud=il2cpp::unity::is_valid(ui)?ui->fields.AbilityBindingUI:nullptr;
            if(il2cpp::unity::is_valid(hud) && U::GameObject::get_activeInHierarchy(hud)){
                auto* cached=ui->fields.m_cachedAbilityIconRenderer;
                auto* player=regen_player();
                if(cached && player && player->fields.PlayerSpells)
                    for(int i=0;i<3 && i<cached->max_length;i++)
                        update_icon(cached->vector[i],SpellInventory::GetBoundEquipmentType(player->fields.PlayerSpells,Slot(i)));
                auto items=il2cpp::unity::get_components_in_children<app::SpellUIBindingItem>(hud,types::SpellUIBindingItem::get_class());
                for(auto* item:items)if(il2cpp::unity::is_valid(item))
                    update_icon(item->fields.IconRenderer,item->fields.m_type);
            }
            auto* wheel=types::EquipmentWheel::get_class()->static_fields->Instance;
            auto* radial=il2cpp::unity::is_valid(wheel)?wheel->fields.RadialSelection:nullptr;
            if(il2cpp::unity::is_valid(radial) && radial->fields.m_isActive && radial->fields.m_itemsRoot){
                if(!wheel->fields.m_isHiding && U::GameObject::get_activeInHierarchy(il2cpp::unity::get_game_object(radial)))restore_custom_wheel(wheel);
                auto* root=il2cpp::unity::get_game_object(radial->fields.m_itemsRoot);
                if(il2cpp::unity::is_valid(root)){
                    auto items=il2cpp::unity::get_components_in_children<app::SpellUIItem>(root,types::SpellUIItem::get_class());
                    for(auto* item:items){
                        if(!il2cpp::unity::is_valid(item) || !item->fields.m_spell || !il2cpp::unity::is_valid(item->fields.IconGO))continue;
                        auto* r=il2cpp::unity::get_component<app::Renderer>(item->fields.IconGO,types::Renderer::get_class());
                        update_icon(r,item->fields.m_spell->fields.m_type);
                    }
                }
            }
        }
        for(auto it=iconInstances.begin();it!=iconInstances.end();){
            auto& record=it->second;
            if(record.seen){++it;continue;}
            auto* r=reinterpret_cast<app::Renderer*>(il2cpp::gchandle_target(record.handle));
            if(il2cpp::unity::is_valid(r)){
                if(record.assigned && Shader::GetTexture(r,iconTexture)==record.assigned)
                    Shader::SetTexture(r,iconTexture,record.beforeTexture);
                auto live=Shader::GetColor_1(r,mainColor);
                if(same_icon_rgb(live,record.applied)){
                    record.before.a=live.a;
                    Shader::SetColor_1(r,mainColor,record.before);
                }
            }
            il2cpp::gchandle_free(record.handle);
            it=iconInstances.erase(it);
        }
    }
