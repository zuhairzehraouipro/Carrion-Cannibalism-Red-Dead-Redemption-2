#pragma once
#include "Towns.hpp"
#include "Inventory.hpp"

inline bool dead(int p){return game(0x7D5B1F88E7504BBA,p)!=0;}
inline bool stealth(int p){return game(0x7C2AC9CA66575FBF,p)||game(0xD5FE956C70FF370B,p);}
inline bool scenario(int p){return game(0x57AB4A3080F85143,p)!=0;}
inline bool knife(int p){
    U held{};
    game(0x3A87E44BB9A01D54,p,&held,0,0,0);
    for(H id:{hash("weapon_melee_knife"),hash("weapon_melee_knife_jawbone"),
        hash("weapon_melee_knife_miner"),hash("weapon_melee_knife_vampire"),
        hash("weapon_melee_knife_civil_war"),hash("weapon_melee_knife_bear"),
        hash("weapon_melee_knife_horror"),hash("weapon_melee_knife_rustic")})
        if(H(held)==id)return true;
    return false;
}
inline bool masked(int p){
    // Enumerate clothing categories. Neckwear on its own does not hide a face.
    const int count=game(0xA622E66EEE92A08D,p);
    if(count<=0||count>192)return false;
    for(int i=0;i<count;++i){
        H cat=game<H>(0xCCB97B51893C662F,p,i);
        if(cat==hash("masks")||cat==hash("masks_large"))return true;
    }
    return false;
}
constexpr H campSeats[]={
    hash("world_player_camp_fire_kneel1"),hash("world_player_camp_fire_kneel2"),
    hash("world_player_camp_fire_kneel3"),hash("world_player_camp_fire_kneel4"),
    hash("world_player_camp_fire_sit"),hash("world_player_camp_fire_sit_tent"),
    hash("world_player_camp_fire_squat"),hash("world_camp_fire_seated_ground"),
    hash("world_camp_fire_sit_ground"),hash("world_camp_fire_sit_ground_recline"),
    hash("prop_camp_fire_seated"),hash("prop_camp_fire_seat_chair"),hash("prop_camp_fire_seat_bench"),
    hash("prop_human_camp_fire_seat_box"),hash("prop_camp_fire_seat_log_lean"),
    hash("world_human_fire_tend_kneel")
};
inline bool campSeat(int p){
    if(!scenario(p))return false;
    H typ=game<H>(0x2D0571BB55879DA2,p);
    return std::find(std::begin(campSeats),std::end(campSeats),typ)!=std::end(campSeats);
}
inline bool campFire(Vec v,float r){
    constexpr H props[]={hash("p_campfirecombined01x"),hash("p_campfirecombined02x"),
        hash("p_campfirecombined03x"),hash("p_campfirecombined04x"),hash("p_campfire01x"),
        hash("p_campfire02x"),hash("p_campfire03x"),hash("p_campfire04x"),
        hash("p_campfirecook01x"),hash("p_campfirecook02x"),hash("p_campfire05x"),
        hash("p_campfire02x_script"),hash("p_campfire02x_dynamic"),hash("p_campfire02x_combo"),
        hash("p_campfire02xb"),hash("p_campfire05x_script"),hash("p_campfire_win2_01x"),
        hash("p_campfirebasin01x"),hash("p_campfirefresh01x"),hash("p_campfirenosmoke01x"),
        hash("p_cs_campfirecmbnd01x"),hash("p_campfire02_amb")};
    for(H id:props)if(game(0xBFA48E2FF417213F,v.x,v.y,v.z,r,id,0))return true;
    if(game(0xF9617BC6FAE61E08,v.x,v.y,v.z,r)<=0)return false;
    for(H id:campSeats)
        if(game(0x6EEAD6AF637DA752,v.x,v.y,v.z,id,r,0))return true;
    return false;
}
template<class F> inline void scan(Vec v,float radius,F visit){
    const int set=game(0xA1AF16083320065A,1);
    if(!game(0xD30765D153EF5C76,set))return;
    const int n=game(0x59B57C4B06531E1E,v.x,v.y,v.z,radius,set,1);
    const int count=std::min({n,game(0x55F2E375AC6018A9,set),48});
    for(int i=0;i<count;++i)if(visit(game(0x275A2E2C0FAB7612,i,set)))break;
    game<void>(0x712BC69F10549B92,set);
}
inline bool excluded(H id){
    switch(id){
    case hash("a_m_y_asbminer_01"):
    case hash("a_m_y_asbminer_02"):
    case hash("a_m_y_asbminer_03"):
    case hash("a_m_y_asbminer_04"):
    case hash("a_m_y_nbxstreetkids_01"):
    case hash("a_m_y_nbxstreetkids_slums_01"):
    case hash("a_m_y_sdstreetkids_slums_02"):
    case hash("a_m_y_unicorpse_01"):
    case hash("cs_jackmarston"):
    case hash("cs_jackmarston_teen"):
    case hash("cs_mixedracekid"):
    case hash("cs_sd_streetkid_01"):
    case hash("cs_sd_streetkid_01a"):
    case hash("cs_sd_streetkid_01b"):
    case hash("cs_sd_streetkid_02"):
    case hash("cs_sdstreetkidthief"):
    case hash("cs_wapitiboy"):
    case hash("cs_jack"):
    case hash("cs_teenager_01"):
    case hash("cs_teenager_02"):
    case hash("cs_streetkid"):
    case hash("cs_braithwaiteboy"):
    case hash("cs_davidgeddes"):
    case hash("cs_germandaughter"):
    case hash("cs_germanson"):
    case hash("cs_germangirl"):
    case hash("cs_germanboy"):
    case hash("cs_sd_streetkid_03"):
    case hash("cs_sdstreetkid_01"):
    case hash("a_m_y_sdstreetkids_01"):
    case hash("a_m_y_sdstreetkids_slums_01"):
    case hash("a_m_y_nbxstreetkids_slums_02"):
    case hash("u_m_y_shackkid_01"):
    case hash("u_m_y_cajun_01"):
    case hash("cs_crackpotinventor_kid"):
    case hash("cs_kid"):
    case hash("cs_kidnappedboy"):
        return true;
    default:return false;
    }
}
inline int heldByCarrion{};
inline bool human(int p,int me){
    return p!=me&&ped(p)&&game(0xB980061DA992779D,p)&&!game(0x12534C348C6CB68B,p)
        &&!game(0x137772000DAF42C5,p)&&!excluded(modelOf(p));
}
inline bool eligible(int p,int me,const Options& c){
    return human(p,me)&&dead(p)&&game(0x82368787EA73C0F7,p)<=0
        &&(p==heldByCarrion||(!c.mod.live&&c.story)||!game(0x138190F64DB4BBD1,p))&&!game(0xEE6AD63ABF59C0B7,p)
        &&!game(0x5170DDA6D63ACAAA,p);
}
inline bool seen(Vec here,int me,const Options& c){
    bool found=false;
    scan(here,c.sight,[&](int p){
        if(!human(p,me)||dead(p)||game(0x3317DEDB88C95038,p,1)||game(0xB655DB7582AEC805,p))return false;
        const Vec there=pos(p);
        if(!region(there)||distSq(there,here)>sq(c.sight))return false;
        if(c.murfree){
            H group=game<H>(0x7DBDD04862D95F04,p);
            if(group==hash("rel_gang_murfreebrood")||group==hash("rel_gang_murfree_brood")
                ||modelOf(p)==hash("g_m_m_unimountainmen_01"))return false;
        }
        found=game(0xD71649DB0A545AA3,p,me,95.f)&&game(0xFCDFF7B72D23A1AC,p,me,17);
        return found;
    });
    return found;
}
struct Body{
    int p{};H model{},time{};
    static Body identify(int handle){return {handle,modelOf(handle),game<H>(0x1E98817B311AE98A,handle)};}
    bool operator==(Body b)const{return p==b.p&&model==b.model&&time==b.time;}
    bool valid(int me,const Options& c)const{return p&&eligible(p,me,c)&&*this==identify(p);}
    bool close(int me,Vec v,const Options& c)const{
        if(!valid(me,c))return false;
        const Vec other=pos(p);
        return region(other)&&distSq(v,other)<=sq(c.distance)&&game(0xFCDFF7B72D23A1AC,me,p,17);
    }
};
constexpr int limbIds[]={4,7,10,13};
inline int ageSeconds(Body b){
    H ticks=game<H>(0x4F67E8ECA7D3F667);
    return !b.time?0:int((ticks-b.time)/1000);
}
inline bool severed(int p,Act a){
    return cutting(a)&&game(0xBA208A8D6399A3AC,p,limbIds[limbIndex(a)])!=0;
}
struct Evidence{
    struct Record{Body id;Minute due;H used{};bool reported{},pool{};H parts{};int victim=-1;bool hidden{};};
    Record records[128]{};
    size_t cursor{};
    bool dirty=false;U wetAt{},nextAge{};
    bool taken(Body body,Act action=Act::Harvest)const{
        for(auto& e:records)if(e.id==body)return (e.used&actionBit(action))!=0;
        return false;
    }
    const Record* find(Body b)const{for(auto& r:records)if(r.id==b)return &r;return nullptr;}
    bool part(Body b,int i,const Options& c)const{
        if(i<0||i>13||!c.mod.part[i])return false;
        auto r=find(b);
        if(r&&(r->parts&(1u<<i)))return false;
        // A whole cut and its component are mutually exclusive.
        constexpr H conflicts[14]={(1u<<11),1u<<10,1u<<10,(1u<<12)|(1u<<13),(1u<<12)|(1u<<13),0,0,0,0,0,6,1,24,24};
        if(r&&(r->parts&conflicts[i]))return false;
        if(i==10&&(severed(b.p,Act::ArmL)||severed(b.p,Act(int(Act::ArmL)+1))))return false;
        if((i==12||i==13)&&(severed(b.p,Act(int(Act::ArmL)+2))||severed(b.p,Act(int(Act::ArmL)+3))))return false;
        return i==0||i>4||(c.cut&&!severed(b.p,Act(int(Act::ArmL)+i-1)));
    }
    bool offers(Body b,Act action,const Options& c)const{
        if(c.mod.live&&c.mod.wheel&&action==Act::Harvest){
            for(int i=0;i<14;++i)if(part(b,i,c))return true;
            return false;
        }
        if(c.mod.live&&action==Act::Drink&&(!b.time||ageSeconds(b)>c.mod.drinkAge*60))return false;
        if(taken(b,action))return false;
        if(action==Act::Harvest)return true;
        if(action==Act::Bite)return c.bite;
        if(action==Act::Drink)return c.drink;
        return c.cut&&cutting(action)&&!severed(b.p,action);
    }
    Body closest(int me,Vec v,const Options& c)const{
        Body result{};float radius=sq(c.distance);
        scan(v,c.distance,[&](int p){
            if(!eligible(p,me,c))return false;
            if(auto r=find(Body::identify(p));r&&r->hidden)return false;
            Vec other=pos(p);
            if(!region(other)||distSq(v,other)>sq(c.distance))return false;
            auto id=Body::identify(p);
            if(!game(0xFCDFF7B72D23A1AC,me,p,17))return false;
            bool usable=false;
            for(Act a:{Act::Harvest,Act::Bite,Act::Drink,Act::ArmL,Act::ArmR,Act::LegL,Act::LegR})
                if(offers(id,a,c)){usable=true;break;}
            if(!usable)return false;
            if(result.p&&((!taken(result)&&taken(id))||(taken(result)==taken(id)&&distSq(v,other)>radius)))return false;
            radius=distSq(v,other);result=id;return false;
        });
        return result;
    }
    Record& mark(int me,Body b,Minute minute,const Options& c,Act a){
        Record* target=nullptr;
        for(auto& e:records)if(e.id==b){target=&e;break;}
        if(!target){
            target=&records[cursor];*target={b,c.age?std::max<Minute>(1,minute+c.minutes):0};
            cursor=(cursor+1)%std::size(records);
        }
        target->used|=actionBit(a);
        if(c.blood&&c.gore){
            auto stain=[](int p,const char* packName){game<void>(0x46DF918788CB093F,p,packName,1.f,1.f);};
            stain(b.p,"PD_Blood_Spray_FRONT_V1");stain(me,"PD_Dead_John_bloody_hands");
            if(c.gore>=2){
                stain(b.p,"PD_Blood_throat_chest");
                stain(me,"PD_Blood_Soak_Right_Arm_Murder_for_Hire_Bump");
                if(a==Act::Bite||a==Act::Drink)stain(me,"PD_Blood_face_left");
            }
            if(c.gore>=3){
                stain(b.p,"PD_Victim_Dead_Knife_Wounds1");
                stain(me,"PD_Blood_Spray_Front_att");
                if(a==Act::Bite||a==Act::Drink)stain(me,"PD_Blood_face_right");
                else stain(me,"PD_Blood_Soak_Left_Arm_Murder_for_Hire_Bump");
            }
            if(c.pools&&(!target->pool||(c.mod.live&&a==Act::Harvest&&c.gore>1))){
                game<void>(0xDFCE8CE9F3EBE93F,b.p);target->pool=true;
            }
            dirty=true;wetAt=0;
        }
        return *target;
    }
    void tick(int me,Minute minute,U now,const Options& c){
        if(dirty&&c.water){
            if(!game(0xDDE5C125AC446723,me)&&!game(0x9DE327631295B4C2,me))wetAt=0;
            else if(!wetAt)wetAt=now;
            else if(now-wetAt>=2200){game<void>(0x8FE22675A5A45817,me);dirty=false;wetAt=0;}
        }
        if(!minute||!c.age||now<nextAge)return;
        nextAge=now+1800;
        for(auto& e:records)if(e.due&&minute>=e.due&&e.id.p!=heldByCarrion){
            e.due=0;
            if(e.id.valid(me,c)){
                if(c.blood&&c.gore)game<void>(0x46DF918788CB093F,e.id.p,"PD_Human_aged_carcass_Lit",1.f,1.f);
                game<void>(0x674B90BE1115846D,e.id.p,1);
            }
            break;
        }
    }
};
inline Key gate(bool observer,bool sneaking,bool blade,const Options& c){
    if(c.knife&&!blade)return Key::NeedKnife;
    if(c.stealth&&observer&&!(sneaking&&blade))return Key::Watched;
    return Key::Harvest;
}
