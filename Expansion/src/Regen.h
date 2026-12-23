#pragma once
#include <algorithm>
#include "Talents.h"
namespace genesis {
struct Regen {
    enum Element {Fire, Radiant, Frost, Lightning, Wind, Base, Count};
    enum Phase {Idle, Casting, Aura, Release};
    Element kind=Base;
    bool native()const{return kind==Base;}
    bool passiveEnergy()const{return kind==Wind;}
    bool paidVariant()const{return !native() && kind!=Wind;}
    float energyCost=-1;
    float nativePercent=0, nativeFlat=0;
    double duration()const{return kind==Frost?20.:(kind==Lightning || kind==Wind)?10.:5.;}
    template<class Pay> bool payOnRelease(Phase previous,Pay pay){
        if(!releasedFrom(previous) || !paidVariant())return true;
        if(energyCost>=0 && (energyCost==0 || pay(energyCost)))return true;
        reset();
        return false;
    }
    Phase phase=Idle;
    bool chained=false,autoCharge=false;
    static float presetLife(float maxHealth){return std::max(1.f,.25f*maxHealth);}
    static float presetEnergy(float maxEnergy){return maxEnergy;}
    double age=0, gap=0, guard=0, gain=0, heal=0;
    static constexpr Element fromColumn(int column){return column==0?Base:Element(column-1);}
    int column()const{return kind==Base?0:int(kind)+1;}
    static const char* nameOf(Element element){
        constexpr const char* names[]={"Fire","Radiant","Frost","Lightning","Wind","Base"};
        return names[element];
    }
    const char* name() const {return nameOf(kind);}
    // The native heal and Radiant have no lingering aura.
    bool supportsTalent(int node) const {
        switch(node){
            case 5: case 14:return kind!=Radiant && !native();
            case 6:return kind!=Wind;
            case 8:return kind==Fire;
            case 9:return kind==Frost;
            case 10:return kind==Lightning;
            case 11:return kind==Radiant;
            default:return true;
        }
    }
    static const char* description(Element element){
        constexpr const char* descriptions[]={
            "Heal 8% of maximum life per second for 5s.",
            "Hold 1–4s to heal 10–25% of maximum life.",
            "Half the Base heal. Take 20% less damage for 20s.",
            "Attacks and hits restore energy for 10s.",
            "Free cast in 0.7s. Restore 2 energy over 10s.",
            "Use the original grounded heal and its normal energy cost."
        };
        return descriptions[element];
    }
    void reset(){*this=Regen{kind};}
    // One fresh press can land during the tail of the native heal animation.
    // Never queue another cast while the current spell is still charging.
    struct RecastInput {
        enum Source {None,Wheel,Keyboard};
        Source source=None;
        Element affinity=Base;
        double remaining=0;
        void press(Source input,const Regen& spell,double healDuration){
            if(spell.phase==Casting)return;
            // A benefit can start before the native charge animation ends.
            // Keep one press through the remaining charge and heal animation,
            // allowing a few physics ticks for the return to Idle.
            const double tail=std::max(0.,spell.releaseTime()-spell.castTime()-spell.age);
            source=input;affinity=spell.kind;
            remaining=std::clamp(tail+healDuration+.10,.35,.85);
        }
        // Count only simulation steps, just like the native spell timeline.
        Source consume(const Regen& spell,double fixedDelta,bool animating,bool held){
            if(source==None)return None;
            remaining-=std::max(0.,fixedDelta);
            if(remaining < -1e-6 || spell.kind!=affinity || spell.phase==Casting || (affinity==Radiant && !held)){
                source=None;return None;
            }
            if(animating)return None;
            auto input=source;source=None;return input;
        }
    };
    void cycle(){if(phase==Idle) kind=Element((kind+1)%Count);}
    // A fresh press replaces a lingering benefit. Never stack two auras.
    bool start(bool queued=false,bool grounded=true){
        if(!grounded || phase==Casting) return false;
        reset();phase=Casting;autoCharge=queued;
        return true;
    }
    double castTime() const {return kind==Wind?.7:1.;}
    double releaseTime() const {return castTime()*1.25;}
    double charge() const {return std::clamp((age-1.)/3.,0.,1.);}
    bool fullRadiant(double dt)const{return kind==Radiant && phase==Casting && age+dt+1e-6>=4.;}
    bool releasedFrom(Phase before)const{return before==Casting && (phase==Aura || phase==Release);}
    // Apply this tick's rewards once. The caller pays the returned energy cost.
    float applyTalents(const Talents& talents,Phase prev,bool fullyCharged,float life,float cap,float energy){
        float cost=0;
        auto on=[&](int n){return talents.has(5,n) && supportsTalent(n);};
        const bool released=releasedFrom(prev);
        if(released){
            if(on(0)) heal+=1;
            if(on(2)) gain+=.15;
            if(on(6) && energy>=.25f){
                cost=.25f;heal+=3;
            }
            if(on(7) && life>=cap) gain+=.5;
            if(on(9)) guard=.25;
            if(on(11) && fullyCharged) heal+=cap*.05;
            if(on(12)) gain+=1;
        }
        if(on(14) && prev==Aura && phase==Release) heal+=cap*.05;
        if(on(8)) heal*=1.2;
        if(on(3)) heal*=1.1;
        // Multiplying by .3f rounds the threshold above 30 for a cap of 100.
        if(on(4) && 10.0*life<3.0*cap){
            heal*=1.4;
            if(talents.trained(5) && released)gain+=.5;
        }
        if(on(12)) heal*=.5;
        if(on(13)){heal*=1.25;gain*=.5;}
        return cost;
    }
    void interrupt(){if(phase==Casting) reset();}
    double incoming(double damage)const{
        return phase==Aura && kind==Frost && damage>0?damage*(1.-guard):damage;
    }
    double intensity()const{
        return kind==Radiant && phase==Casting?.65+charge()*.85:1.;
    }
    void action(){
        if(phase==Aura && kind==Lightning && (gap>=.35 || !chained)){
            chained=true;gain+=.08;gap=0;
        }
    }
    void hit(bool conductor=false){
        if(phase==Aura && kind==Lightning && (gap>=.12 || !chained)){
            chained=true;
            gain+=conductor?.3:.2;
            gap=0;
        }
    }
    void advance(double dt,bool held,double maxHealth,bool grounded=true){
        if(!grounded && phase==Casting){interrupt();return;}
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
            if(native()){phase=Release;age=0;return;}
            phase=Aura;
            if(kind==Frost){heal=(nativePercent*maxHealth+nativeFlat)*.5;guard=.20;}
        }
        double step=std::max(0.,std::min(dt,duration()-age+dt));
        if(kind==Lightning) gap+=step;
        else if(passiveEnergy()) gain+=step*(2./duration());
        if(kind==Fire) heal+=step*.08*maxHealth;
        if(age+1e-6>=duration()){
            phase=Release;
            guard=0;
            age=0;
        }
    }
};
}
