#pragma once
#include "Survival.hpp"

namespace pose {
constexpr int bones[4][2]={{37873,53675},{46065,54187},{65478,55120},{6884,43312}};
inline bool point(int p,int bone,Vec& v){
    if(game(0x3F428D08BE5AAE31,p,bone)<0)return false;
    v=game<Vec>(0x17C07FC640E86B4E,p,bone,0.f,0.f,0.f);
    return region(v)&&distSq(v,pos(p))<sq(2.4f);
}
inline Vec mix(Vec a,Vec b,float t){
    return {a.x+(b.x-a.x)*t,0,a.y+(b.y-a.y)*t,0,a.z+(b.z-a.z)*t,0};
}
inline bool joint(Body b,Act action,Vec& spot){
    if(!cutting(action))return false;
    const int* ids=bones[limbIndex(action)];
    Vec a{},d{};
    if(!point(b.p,ids[0],a)||!point(b.p,ids[1],d))return false;
    if(distSq(a,d)<sq(.09f)||distSq(a,d)>sq(.8f))return false;
    spot=mix(a,d,.76f);return true;
}
inline bool safeSpot(Body b,Act a,int me,Vec& spot){
    if(!joint(b,a,spot)||distSq(pos(me),spot)<sq(.42f)||game<float>(0xFB6BA510A533DF81,b.p)>.63f)return false;
    Vec other{};
    if(!point(b.p,21030,other)||distSq(spot,other)<sq(.26f))return false;
    if(!point(b.p,14413,other)||distSq(spot,other)<sq(.21f))return false;
    bool occupied=false;
    scan(spot,1.35f,[&](int p){
        if(p==me||p==b.p||!ped(p))return false;
        occupied=true;return true;
    });
    return !occupied;
}
// RDR2 reports missing parts per limb but does not guarantee a detachable model.
// One short local damage event per hold. Never retry or claim success without confirmation.
inline bool impact(Body b,Act a,int me,Vec here,const Options& c){
    if(!c.cut||!cutting(a)||!b.close(me,here,c)||severed(b.p,a))return false;
    Vec p{};if(!safeSpot(b,a,me,p))return false;
    game<void>(0x867654CBC7606F2C,p.x,p.y,p.z+.22f,p.x,p.y,p.z-.055f,260,1,
        hash("weapon_shotgun_doublebarrel"),0,0,1,220.f,0);
    return true;
}
struct Motion{
    static constexpr auto mouthDict="mech_inventory@eating@multi_bite@wedge_a4-2_b0-75_w8_h9-4_eat_cheese";
    static constexpr auto drinkDict="amb_misc@world_human_wash_kneel_river@male_a@idle_a";
    const char* dict{};const char* clip{};
    int actor{},object{};H model{};
    bool played{},hand{},reached{},heldPose{};float rise{};U verifyAt{};
    U at{},finish{},first{};
    void release(){
        if(object&&game(0xD42BD6EB2E0F1677,object)&&game(0x0A27A546A375FDEF,object)&&modelOf(object)==model){
            U ref=H(object);game<void>(0x931914268722C263,&ref);
        }
        if(dict){
            if(played&&ped(actor)&&game(0xDEE49D5CA6C49148,actor,dict,clip,3))
                game<void>(0x97FF36A1D40EA00A,actor,dict,clip,3.f);
            game<void>(0x4763145053A33D46,dict);
        }
        if(model)game<void>(0x4AD96EF928BD4F9A,model);
        *this={};
    }
    void request(int me,Body b,Act a,U now,const Options& cfg){
        release();actor=me;first=now;
        if(!cfg.anim)return;
        if(b.p){
            Vec target{};bool oriented=cutting(a)?joint(b,a,target):point(b.p,14413,target);
            if(oriented&&cfg.mod.live){
                auto base=pos(b.p);rise=std::clamp(target.z-base.z,-.24f,.24f);
                if(cutting(a)){
                    Vec nearJoint{};
                    if(point(b.p,bones[limbIndex(a)][0],nearJoint))target=mix(nearJoint,target,.67f);
                }else if(a==Act::Drink||a==Act::Bite){
                    Vec upper{};if(point(b.p,21030,upper)&&distSq(upper,target)<sq(1.3f))target=mix(target,upper,.3f);
                }
            }
            if(oriented)game<void>(0x1DDA930A0AC38571,me,target.x,target.y,target.z,340);
            else game<void>(0x5AD23D40115353AC,me,b.p,340,0.f,0.f,0.f);
        }
        if(a==Act::Bite||a==Act::Drink||eating(a)){
            const char* name=a==Act::Drink?drinkDict:mouthDict;
            if(game(0x537F44CB0D7F150D,name)){
                dict=name;clip=a==Act::Drink?"idle_a":"quick_right_hand";
                game<void>(0xA862A2AD321F94B4,dict);
            }
        }
        H prop=0;
        if(a==Act::Bite||eating(a))prop=hash("p_meatchunk_sm01x");
        else if(cutting(a)&&!knife(me))prop=hash("p_butcherknife01x");
        if(cfg.props&&prop&&game(0x392C8D8E07B70EFC,prop)){
            model=prop;game<void>(0xFA28FE3A6246FC30,model,0);
        }
    }
    bool ready()const{return dict&&game(0x27FF6FE8009B40CA,dict);}
    void play(int duration,int flags){
        played=true;
        game<void>(0xEA47FE3719165B94,actor,dict,clip,4.f,-3.f,duration,flags,0.f,0,0,0,
                   static_cast<const char*>(nullptr),0);
    }
    void attach(bool tool){
        if(!model||hand||!game(0x1283B8B89DD5D1B6,model))return;
        hand=true;
        int bone=game(0x3F428D08BE5AAE31,actor,22798);if(bone<0)return;
        Vec v{};if(!point(actor,22798,v))return;
        object=game(0x9A294B2138ABB884,model,v.x,v.y,v.z,0,1,0,0);
        if(!object||!game(0xD42BD6EB2E0F1677,object)||!game(0x0A27A546A375FDEF,object)||modelOf(object)!=model){
            object=0;return;
        }
        game<void>(0xF66F820909453B8C,object,0,0);
        game<void>(0x6B9BBD38AB0796DF,object,actor,bone,tool?.055f:.075f,tool?.015f:-.01f,-.015f,
                   tool?85.f:5.f,tool?-20.f:40.f,tool?-70.f:0.f,0,0,0,0,2,1,0,0);
    }
    void checkHand(U now){
        if(!object||now<verifyAt)return;
        verifyAt=now+180;
        if(!game(0xD42BD6EB2E0F1677,object)||!game(0x0A27A546A375FDEF,object)||modelOf(object)!=model){object=0;return;}
        Vec grip{};if(point(actor,22798,grip)&&distSq(grip,pos(object))>sq(.42f)){
            U ref=H(object);game<void>(0x931914268722C263,&ref);object=0;
        }
    }
    void start(Act a,H hero,U now,int duration){
        at=now;finish=now+U(duration);
        if(scenario(actor)){
            heldPose=true;
            if(eating(a)&&campSeat(actor)&&ready()){heldPose=false;reached=true;play(duration,24);}
            return;
        }
        if(a==Act::Drink&&ready()){play(duration,0);return;}
        const bool kneel=a==Act::Harvest&&hero==hash("player_zero");
        H anim=kneel?hash("world_player_dynamic_kneel"):hash("world_human_crouch_inspect");
        H variant=kneel?hash("world_player_dynamic_kneel_arthur"):0;
        if(cooking(a)||a==Act::Calm||eating(a)||(a==Act::Bite&&!ready())){
            anim=hash("world_player_camp_fire_kneel2");
            if(eating(a)||a==Act::Bite)variant=hash("world_player_dynamic_kneel_eatknife");
            else if(cooking(a)&&hero==hash("player_zero"))variant=hash("world_player_dynamic_kneel_cook_knife_arthur");
        }
        if(eating(a)&&a!=Act::EatRaw&&campFire(pos(actor),5.f)){
            anim=hash("world_player_camp_fire_sit");variant=0;
        }else if(eating(a)&&a!=Act::EatRaw&&ready())return;
        game<void>(0x524B54361229154F,actor,anim,duration,1,variant,0.f,0);
    }
    void tick(Act a,U now){
        if(!at||now>=finish||heldPose)return;
        checkHand(now);
        U delay=U(std::clamp(420-int(rise*460.f),300,555));
        if(cutting(a)&&now>=at+delay)attach(true);
        if((a==Act::Bite||eating(a))&&now>=at+(a==Act::Bite?630+delay:70)&&now+300<finish){
            if(!reached){
                reached=true;
                // RDR3 AF_UPPERBODY | AF_SECONDARY, over the crouch/inspection pose.
                if(ready())play(int(finish-now),24);
            }
            if(played&&now+420<finish)attach(false);
        }
    }
};
}
