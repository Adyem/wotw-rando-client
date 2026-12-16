#pragma once
#include <algorithm>
namespace genesis {
struct Regen {
    enum Element {Fire, Radiant, Frost, Lightning, Wind, Base, Count};
    Element kind=Fire;
    enum Phase {Idle, Casting, Aura, Release};
    Phase phase=Idle;
    bool chained=false,autoCharge=false;
    static float presetLife(float maxHealth){return std::max(1.f,.25f*maxHealth);}
    static float presetEnergy(float maxEnergy){return maxEnergy;}
    double age=0, gap=0, shield=0, gain=0, heal=0;
    const char* name() const {
        constexpr const char* names[]={"Fire","Radiant","Frost","Lightning","Wind","Base"};
        return names[kind];
    }
    void reset(){*this=Regen{kind};}
    void cycle(){if(phase==Idle) kind=Element((kind+1)%Count);}
    // A fresh press replaces a lingering benefit. Never stack two auras.
    bool start(bool queued=false){
        if(phase==Casting) return false;
        reset();phase=Casting;autoCharge=queued;
        return true;
    }
    double castTime() const {return kind==Wind?.7:1.;}
    double charge() const {return std::clamp((age-1.)/3.,0.,1.);}
    bool fullRadiant(double dt)const{return kind==Radiant && phase==Casting && age+dt+1e-6>=4.;}
    bool releasedFrom(Phase before)const{return before==Casting && (phase==Aura || phase==Release);}
    void interrupt(){if(phase==Casting) reset();}
    double absorb(double damage){
        if(phase!=Aura || kind!=Frost || damage<=0) return damage;
        double used=std::min(shield,damage);
        shield-=used;
        return damage-used;
    }
    double intensity()const{
        return kind==Radiant && phase==Casting?.65+charge()*.85:1.;
    }
    void action(){
        if(phase==Aura && kind==Lightning && (gap>=.35 || !chained)){
            chained=true;gain+=.08;gap=0;
        }
    }
    void hit(){
        if(phase==Aura && kind==Lightning && (gap>=.12 || !chained)){
            chained=true;
            gain+=.2;
            gap=0;
        }
    }
    void advance(double dt,bool held,double maxHealth){
        if(dt<=0 || phase==Idle) return;
        age+=dt;
        if(phase==Release){if(age>=.48) reset();return;}
        if(phase==Casting){
            if(kind==Radiant){
                if((held || autoCharge) && age+1e-6<4) return;
                if(age+1e-6<1){reset();return;}
                heal=maxHealth*(.1+.15*charge());
                phase=Release;
                age=0;
                return;
            }
            if(age+1e-6<castTime()) return;
            age=std::max(0.,age-castTime());
            dt=age;
            phase=Aura;
            if(kind==Frost) shield=maxHealth*.1;
        }
        double step=std::max(0.,std::min(dt,5.-age+dt));
        if(kind==Lightning) gap+=step;
        else gain+=step*.2;
        if(kind==Fire) heal+=step*.08*maxHealth;
        if(age+1e-6>=5 || gap+1e-6>=1.5){
            phase=Release;
            shield=0;
            age=0;
        }
    }
};
}
