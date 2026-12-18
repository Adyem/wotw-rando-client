    // Borrow the game's shared boss HUD only while no native encounter needs it.
    // Leave the native vitals provider and show predicate untouched.
    struct KeeperBar {
        GCHandleId barHandle{},priorName{},keeperName{};
        float priorMin{},priorMax{},priorChange{};
        bool second=false;
        app::BossHealthbar2* current()const{
            if(!barHandle)return nullptr;
            auto* bar=reinterpret_cast<app::BossHealthbar2*>(il2cpp::gchandle_target(barHandle));
            return bar && il2cpp::unity::is_valid(bar)?bar:nullptr;
        }
        bool owns(app::BossHealthbar2* bar)const{
            if(!bar || bar!=current() || !keeperName)return false;
            auto* box=bar->fields.BossName;
            return box && il2cpp::unity::is_valid(box) &&
                box->fields.MessageProvider==reinterpret_cast<app::MessageProvider*>(il2cpp::gchandle_target(keeperName));
        }
        void release(){
            if(auto* bar=current();owns(bar)){
                auto& f=bar->fields;
                app::classes::BossHealthbar2::Hide(bar);
                f.m_minValue=priorMin;f.m_maxValue=priorMax;f.m_lastChange=priorChange;
                f.BossName->fields.MessageProvider=priorName?
                    reinterpret_cast<app::MessageProvider*>(il2cpp::gchandle_target(priorName)):nullptr;
                if(priorName)app::classes::MessageBox::RefreshText_1(f.BossName);
            }
            for(auto id:{barHandle,priorName,keeperName})if(id)il2cpp::gchandle_free(id);
            *this={};
        }
        bool update(app::BossHealthbar2* bar){
            using namespace app::classes;
            auto& f=bar->fields;
            if(!enabled || !inWorld || !frostTrial.active() || !frostKeeper.started || talents.skulls.has(Skull::Eclipse)){
                if(barHandle)release();
                return false;
            }
            if(barHandle && !owns(bar)){release();return false;}
            if(BossHealthbar2::get_ShouldBeShown(bar)){
                release();return false;
            }
            if(!barHandle){
                if(f.m_visible || !f.BossName || !il2cpp::unity::is_valid(f.BossName) ||
                   !f.BarRenderer || !f.BarDamageRenderer || !f.BarVisualsParent)return false;
                barHandle=il2cpp::gchandle_new(bar);
                if(f.BossName->fields.MessageProvider)priorName=il2cpp::gchandle_new(f.BossName->fields.MessageProvider);
                priorMin=f.m_minValue;priorMax=f.m_maxValue;priorChange=f.m_lastChange;
                f.m_minValue=f.m_maxValue=1.f;
                f.m_lastChange=Unity::Time::get_time();
            }
            if(!keeperName || second!=frostTrial.secondPhase()){
                second=frostTrial.secondPhase();
                auto* name=core::api::system::create_message_provider(std::string(second?
                    "Keeper of Rime  /  Shattering Ice":"Keeper of Rime"));
                f.BossName->fields.MessageProvider=name;
                if(keeperName)il2cpp::gchandle_free(keeperName);
                keeperName=il2cpp::gchandle_new(name);
                MessageBox::RefreshText_1(f.BossName);
            }
            if(!f.m_visible)BossHealthbar2::Show(bar);
            BossHealthbar2::UpdateValue(bar);
            BossHealthbar2::UpdateVisuals(bar);
            return true;
        }
    } keeperBar;
    IL2CPP_INTERCEPT(float,BossHealthbar2,get_Value,app::BossHealthbar2* bar){
        if(keeperBar.owns(bar))return frostTrial.health/genesis::FrostTrial::maxHealth;
        return next::BossHealthbar2::get_Value(bar);
    }
