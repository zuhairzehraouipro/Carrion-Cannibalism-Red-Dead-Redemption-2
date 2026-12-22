#pragma once
#include "People.hpp"
#include "Link.hpp"
namespace carrion {
struct Context{
    Options& c;Lang& lang;Inventory& bag;Evidence& ev;Feed& ui;Log& log;int me,player;Vec v;U now;
    Story& book()const{return bag.file.story;}
    State& data()const{return bag.file.data;}
    int zone()const{return district(v);}
    bool save()const{
        if(bag.file.save(data()))return true;
        ui.message(lang[Key::Blocked]);log.write("v8 write failed. Previous snapshot preserved.");return false;
    }
    void tell(Key k)const{ui.message(lang[k]);}
};
struct Frontier{
    int specter{};bool startWalk{};
    Witness faces[64]{};int cursor{},friendPed{},interlocutor{},clergy{},direct{},gator{},horse{},nearDead{};
    Body kills[48]{};int newest{},lastLevel=-1,prey[12]{},marks{},victimHint=-1;
    U nextLaw{},nextSpeech{},nextReact{},nextAnimal{},nextCostume{},nextKill{},posseUntil{},lastChat{};
    int posse{};H clothes{},lastItem{},lastPose{};int again{},group{};
    bool hidden{},byFire{},company{},dirty{},chat{},changed{},gameTalk{};Vec poster{};
    U itemAt{},post{},speak{},inspect{},nextMood{};int voice{};bool showPoster{};
    Witness& face(int p,H h){
        for(auto& x:faces)if(x.p==p&&x.model==h)return x;
        auto& current=faces[cursor];cursor=(cursor+1)%64;current={p,h};return current;
    }
    void speakNow(const Context& x,Key msg,U duration=3900){
        if(x.now<speak)return;
        speak=x.now+duration;voice=int(msg);x.tell(msg);
    }
    static bool friendly(int p,int me){
        return !game(0x4859F1FC66A6278E,p,me)&&!game(0xBBCCE00B381F8482,p)&&!game(0x3AA24CCC0D451379,p);
    }
    #include "Veilles.inl"
    #include "CaseLife.inl"
    #include "Encounters.inl"
    #include "Society.inl"
    void costume(const Context& x){
        if(x.now<nextCostume)return;
        nextCostume=x.now+2700;
        auto& b=x.book();clothes=garments(x.me,&hidden);
        if(!x.c.mask)hidden=false;
        if(clothes&&b.apparel&&b.apparel!=clothes&&b.bloody){
            b.bloody=0;dirty=false;x.ev.dirty=false;
            if(x.c.blood&&x.c.gore)game<void>(0x8FE22675A5A45817,x.me);
            positive(x.data(),b,x.c,WASH,x.zone());changed=true;
        }
        if(clothes)b.apparel=clothes;
    }
    void item(const Context& x){
        auto& b=x.book();
        if(game(0xEC7E480FF8BD0BED,x.me)){
            H id=game<H>(0x804425C4BBD00883,x.me);
            if(id&&category(id)!=Unknown&&lastItem!=id){lastItem=id;itemAt=x.now;}
        }else if(lastItem){
            Item kind=category(lastItem);lastItem=0;
            if(x.now-itemAt>60000||x.now<paidMeal)return;
            ordinary(x.data(),b,x.c,kind,x.zone());
            if(kind==Regular&&(byFire||company))positive(x.data(),b,x.c,CAMP,x.zone());
            if(kind==Liquor&&x.zone()&&interlocutor&&ped(interlocutor)&&friendly(interlocutor,x.me)&&
                distSq(pos(interlocutor),x.v)<sq(4.f)&&positive(x.data(),b,x.c,TALK,x.zone(),modelOf(interlocutor)^H(interlocutor)))
                x.tell(Key::Saloon);
            if(kind==Regular&&x.c.crave&&x.data().dependent&&x.c.mod.tips)
                x.ui.message(x.lang.format(Key::Hunger,x.data().satiety));
            changed=true;
        }
    }
    void routine(const Context& x){
        auto& b=x.book();auto& s=x.data();auto& c=x.c;int z=x.zone();
        H current=scenario(x.me)?game<H>(0x2D0571BB55879DA2,x.me):0;
        if(current&&current!=lastPose){
            int activity=-1;
            switch(current){
            case hash("world_player_sleep_bedroll"):case hash("world_player_sleep_ground"):
            case hash("world_human_sleep_ground_arm"):case hash("world_human_sleep_ground_pillow"):
            case hash("prop_human_sleep_bed_pillow"):case hash("prop_human_sleep_bed_pillow_left"):
            case hash("prop_human_sleep_bed_pillow_right"):activity=SLEEP;break;
            case hash("world_human_grave_mourning"):case hash("world_human_grave_mourning_kneel"):activity=PRAY;break;
            case hash("world_human_pitch_hay_scoop"):case hash("world_human_pitch_hay_spread"):
            case hash("world_human_saw_wood"):case hash("world_human_broom_working"):
            case hash("world_human_washboard"):case hash("world_human_clean_table"):
            case hash("world_human_clean_window"):case hash("world_human_fire_tend_kneel"):activity=CAMP;break;
            case hash("world_human_wash_face_bucket_ground"):case hash("world_human_wash_kneel_river"):
            case hash("world_human_bathing"):case hash("world_human_shave"):activity=WASH;break;
            case hash("world_human_sit_guitar"):case hash("world_human_guitar_pickup"):
            case hash("prop_human_piano"):case hash("world_human_banjo_pickup"):
            case hash("world_human_fishing_pole_pickup"):case hash("world_human_fishing"):
            case hash("prop_human_seat_chair_table_poker"):activity=PLAY;break;
            default:break;
            }
            if(activity>=0){positive(s,b,c,activity,z);changed=true;}
        }
        lastPose=current;
        if(c.water&&game(0xDDE5C125AC446723,x.me)&&(!b.lastWater||b.time-b.lastWater>=90)){
            b.lastWater=b.time+1;treat(b,2,3);positive(s,b,c,WASH,z);changed=true;
        }
        if(byFire&&company&&c.mod.camp){
            b.homeVisit=b.time;
            if(b.time-b.lastHuman>360&&b.trust>20)positive(s,b,c,CAMP,z);
            if(x.now>=nextMood&&(b.bloody||b.tier==3||level(b,z,c.mod)>=4)){
                nextMood=x.now+120000;b.trust=std::max(0,b.trust-(b.bloody?5:1));
                if(b.trust<35){speakNow(x,Key::Resting);b.note(REJECT,z);}
                changed=true;
            }
        }
        if(c.mod.stew&&b.stewUntil&&b.time>b.stewUntil)b.stewUntil=0;
    }
    int registerBody(const Context& x,Body id,People& people,bool killed){
        auto& b=x.book();auto& t=x.c.mod;int z=x.zone();
        for(int i=0;i<96;++i)if(b.victims[i].model==id.model&&b.victims[i].death==id.time&&
            b.time-b.victims[i].when<1440&&distSq(b.victims[i].where,pos(id.p))<sq(3.f))return i;
        int n=b.nextVictim;b.nextVictim=(b.nextVictim+1)%96;b.total=std::min(b.total+1,10000000);
        auto& r=b.victims[n];r={};r.model=id.model;r.death=id.time;r.where=pos(id.p);r.when=b.time;
        r.hour=game(0xC82CF208C2B19199);r.area=r.origin=z;r.faction=game<H>(0x7DBDD04862D95F04,id.p);
        r.group=game(0xF162E133B4E7A675,id.p);r.cause=game<H>(0x16FFE42AB2D2DC59,id.p);r.outfit=clothes;r.dirty=b.bloody;
        auto& relative=face(id.p,id.model);
        if(auto known=b.social.find(relative.id)){
            r.known=1;std::memcpy(r.name,known->name,56);
            matchKin(b,*known,people,z);r.kin=b.history.life(b.social,*known).kin;
            if(killed)betray(x,*known);
        }
        if(companion(id.p,x.me))r.known=2;
        if(killed&&relative.id)openCase(b,x.c,n,relative.id);
        if(killed&&r.known)x.data().cost(x.c,r.known==2?t.friendCost:t.named,false);
        changed=true;return n;
    }
    void record(const Context& x,Body id,Evidence::Record& mark,int which,Act a,bool watched,People& people){
        auto& b=x.book();auto& t=x.c.mod;int z=x.zone();
        delaying=false;
        bool first=mark.parts==0&&mark.used==actionBit(a);
        if(a==Act::Harvest||cutting(a))mark.parts|=1u<<which;
        if(first)x.data().cost(x.c,t.victim,false);
        if(x.c.blood&&x.c.gore){b.bloody=1;b.scent=b.time;dirty=true;}
        if(!t.memory&&!t.traces)return;
        int n=mark.victim;
        if(n<0||b.victims[n].model!=id.model||b.victims[n].death!=id.time){
            n=registerBody(x,id,people,game(0x93C8B64DEB84728C,id.p)==x.me);mark.victim=n;
        }
        Victim& r=b.victims[n];r.bits|=int(actionBit(a));r.where=pos(id.p);r.outfit=clothes;r.dirty=b.bloody;
        if(first&&r.known)x.data().cost(x.c,t.named+(a==Act::Bite?t.friendCost:0),false);
        if(!t.memory)return;
        auto f=openCase(b,x.c,n,face(id.p,id.model).id);
        if(f){b.history.memory=f->id;if(watched)f->signal=1;}
        if(t.care&&t.decay&&b.bloody){
            b.history.stench=std::min(100,b.history.stench+(first?28:11));
            b.social.hygiene=std::max(0,b.social.hygiene-8);
        }
        int i=0;
        scan(x.v,x.c.sight,[&](int p){
            if(p==specter||!human(p,x.me)||dead(p)||!friendly(p,x.me))return false;
            H h=modelOf(p);
            if(!sight(p,x.me)){
                if(t.noise&&distSq(pos(p),x.v)<sq(float(t.noise))&&t.react&&editable(p))look(p,x.me);
                return false;
            }
            auto& w=face(p,h);w.saw=true;w.last=b.time;
            if(i<4)r.witness[i]=h;++i;
            if(companion(p,x.me)){if(t.camp)b.trust=std::max(0,b.trust-18);}
            else if(t.enabledTalk&&editable(p)&&!t.safe&&i<=4&&distSq(pos(p),x.v)<=sq(24.f)){
                accuse(x,w,a);if(f)attachWitness(*f,w.id);
            }else if(t.react&&editable(p))flee(p,x.me,42.f);
            return false;
        });
        if((i||watched)&&!r.saw){
            r.saw=std::clamp(i,1,4);rumor(b,z,clothes,hidden?13:24);b.note(SEEN,z);
            r.revenge=b.chance(t.revenge)?1:0;
        }
    }
    void evidence(const Context& x){
        auto& b=x.book();auto& t=x.c.mod;
        if(!t.traces)return;
        nearDead=0;
        for(auto& e:x.ev.records){
            if(!e.id.p||e.victim<0)continue;
            auto& r=b.victims[e.victim];
            if(r.model!=e.id.model||r.death!=e.id.time||!e.id.valid(x.me,x.c))continue;
            auto where=pos(e.id.p);if(!region(where))continue;
            if(!e.hidden)r.where=where;
            if(!e.hidden&&distSq(where,x.v)<sq(2.8f))nearDead=e.id.p;
            if(!r.disposal){
                if(game(0x1BD7C371CE257C3E,e.id.p)){r.disposal=3;r.follow=b.time+20;}
                else if(game(0xDDE5C125AC446723,e.id.p)){r.disposal=2;r.follow=b.time+240;}
                else if(gator&&ped(gator)&&!dead(gator)&&distSq(where,pos(gator))<sq(3.5f)){r.disposal=4;r.follow=b.time+60;}
                if(r.disposal){e.hidden=true;b.note(HIDE,x.zone());changed=true;}
            }
        }
        if(!t.memory||!interlocutor||!human(interlocutor,x.me)||dead(interlocutor))return;
        Vec there=pos(interlocutor);
        for(auto& r:b.victims){
            if(!r.bits||r.found||b.time-r.when<10||b.time-r.when>(t.retention+14)*1440||distSq(r.where,there)>sq(9.f))continue;
            if(r.follow&&b.time<r.follow)continue;
            if(r.disposal){
                int risk=r.disposal==1?16:r.disposal==2?72:r.disposal==3?24:12;
                if(!b.chance(risk)){r.found=-1;changed=true;continue;}
            }
            if(!r.disposal&&distSq(x.v,r.where)<sq(2.f))continue;
            r.found=1;b.note(DISCOVER,r.area);int town=district(r.where);
            H faction=game<H>(0x7DBDD04862D95F04,interlocutor);
            bool badge=faction==hash("rel_cop")||faction==hash("rel_law");
            rumor(b,town,r.outfit,badge?32:17);r.revenge=b.chance(t.revenge)?1:r.revenge;
            speakNow(x,Key::Note9);changed=true;break;
        }
    }
    void animal(const Context& x,int p,H m,float d,int hour){
        auto& b=x.book();auto& t=x.c.mod;
        if(m==hash("a_c_alligator_01")||m==hash("a_c_alligator_02"))gator=p;
        if(!t.animals||x.now<nextAnimal||!editable(p))return;
        bool dog=m==hash("a_c_dogamericanfoxhound_01")||m==hash("a_c_dogstreet_01")||
            m==hash("a_c_doglab_01")||m==hash("a_c_dogcollie_01")||m==hash("a_c_dogcatahoulacur_01");
        bool wolf=m==hash("a_c_wolf")||m==hash("a_c_wolf_medium")||m==hash("a_c_coyote_01")||m==hash("a_c_panther_01");
        bool bird=m==hash("a_c_vulture_01");
        if(dog&&b.bloody&&d<sq(12.f))game<void>(0x83BFC1F836B2F3F2,p,x.me,hash("agitated"));
        else if((bird||(wolf&&(hour>=20||hour<5)))&&nearDead&&ped(nearDead)&&dead(nearDead)){
            game<void>(0x6A071245EB0D1882,p,nearDead,7000,2.4f,1.3f,0.f,0);b.note(TRACK,x.zone());
        }else if(x.data().dependent&&x.data().satiety<t.low&&d<sq(12.f)&&
            (m==hash("a_c_deer_01")||m==hash("a_c_rabbit_01")||m==hash("a_c_buck_01")))flee(p,x.me,20.f);
        else return;
        nextAnimal=x.now+16500;
    }
    void mount(const Context& x){
        auto& b=x.book();auto& t=x.c.mod;
        horse=game(0x4C8B59171957BCF7,x.me);if(!ped(horse)||dead(horse)||distSq(pos(horse),x.v)>sq(8.f)){horse=0;return;}
        if(!t.animals||b.time<b.nextHorse||game(0x460BC76A0E10655E,x.me))return;
        int body=game(0xD806CD2A4F2C2996,horse);
        bool has=human(body,x.me)&&dead(body)&&x.ev.find(Body::identify(body));
        if(!has&&!b.bloody)return;
        b.nextHorse=b.time+90;
        if(has)b.horse=std::max(0,b.horse-7);
        int bond=std::clamp(game(0xA4C8E23E29040DE0,horse,7),0,4);
        if(b.chance(std::max(0,t.horseFear-10*bond-b.horse/5))){
            game<void>(0xBAE08F00021BFFB2,horse,0);b.note(WILD,x.zone());speakNow(x,Key::Note22);
        }
    }
    void response(const Context& x,int p,H h,float d,int heat,People& people){
        auto& b=x.book();auto& c=x.c;auto& t=c.mod;int z=x.zone();
        auto& w=face(p,h);
        if(w.saw&&b.time-w.last>1440*t.retention)w.saw=false;
        if(p==speaking||p==follower||w.speakBy||w.refused)return;
        if(auto r=b.social.find(w.id))if(r->trust>=t.rapport&&!w.saw&&!b.bloody)return;
        if(w.saw&&d<sq(6.f))direct=p;
        if(!t.memory||!t.react||!editable(p)||x.now<w.react||x.now<nextReact)return;
        bool same=b.zones[z].outfit&&clothes==b.zones[z].outfit;
        float range=float(t.radius)*(hidden?.58f:1.f)*(same?1.12f:.79f)*(b.bloody?1.58f:1.f);
        if(d>sq(range)||!sight(p,x.me))return;
        int danger=std::max(heat,w.saw?3:(b.bloody?1:0));
        if(t.cases&&t.director&&z&&b.history.notoriety[z]>=34&&d<sq(6.f))danger=std::max(1,danger);
        if(t.care&&t.decay&&b.history.stench>55&&d<sq(4.f))danger=std::max(1,danger);
        if(!danger)return;
        w.react=x.now+24000;
        if(!w.saw&&!b.chance(std::clamp(danger*16+(same?18:0)+(b.bloody?32:0)-(hidden?20:0),5,100)))return;
        nextReact=x.now+1700;
        U held{};game(0x3A87E44BB9A01D54,p,&held,0,0,0);
        bool armed=H(held)&&H(held)!=hash("weapon_unarmed");
        if(armed&&t.hunters&&!t.spawn&&(!t.compat||!people.get(h,z))&&(b.time>=b.nextHunt||(posse&&x.now<posseUntil))){
            auto groupHash=game<H>(0x7DBDD04862D95F04,p);
            for(auto& r:b.victims)if(r.model&&r.revenge==1&&b.time>r.when+360&&b.time-r.when<1440*t.retention&&
                (r.origin==z||(groupHash&&groupHash==r.faction))){
                r.revenge=2;b.note(AVENGE,z);b.nextHunt=b.time+720;speakNow(x,Key::Revenge);
                game<void>(0xF166E48407BAC484,p,x.me,0,16);changed=true;return;
            }
            if(danger>=5){
                if(x.now>=posseUntil){posse=2;posseUntil=x.now+18000;}
                if(posse){--posse;b.nextHunt=b.time+720;game<void>(0xF166E48407BAC484,p,x.me,0,16);
                    speakNow(x,Key::Bounty);return;}
            }
        }
        if(danger==1)look(p,x.me);
        else if(danger<4)flee(p,x.me,danger==2?6.f:44.f);
        else{
            if(x.now>=nextLaw&&(z?c.town:c.wild)){
                nextLaw=x.now+90000;game<void>(0xF60386770878A98F,x.player,0x4E5F23F2u,0,p,int(!hidden));
            }
            game<void>(0x3EB1FE9E8E908E15,p,4800,x.me,static_cast<const char*>(nullptr));
            speakNow(x,Key::Fright);
        }
    }
    void peopleTick(const Context& x,People& people){
        auto& b=x.book();auto& c=x.c;auto& t=c.mod;int z=x.zone();
        b.social.district=regionCode(x.v);
        int heat=level(b,z,t);
        processReports(x);
        if(lastLevel>=0&&heat!=lastLevel&&t.memory)x.ui.message(x.lang.format(Key::LevelChange,heat,t.levels));
        lastLevel=heat;
        // Keep the bond until the scan has classified this death.
        for(auto& w:faces)if(w.p&&(!ped(w.p)||modelOf(w.p)!=w.model))w={};
        friendPed=interlocutor=clergy=direct=gator=marks=0;candidate=streetTarget=besides=0;rank=1e6f;company=false;
        int hour=game(0xC82CF208C2B19199);
        byFire=campSeat(x.me)||campFire(x.v,c.camp);mount(x);
        bool talking=game(0x729072355FA39EC9,x.me)!=0;
        int i=0;
        scan(x.v,float(std::max(24,t.radius+12)),[&](int p){
            if(!ped(p)||p==x.me||p==specter)return false;
            Vec where=pos(p);if(!region(where))return false;
            float d=distSq(where,x.v);H h=modelOf(p);
            if(!human(p,x.me)){
                if(game(0x9A100F1CF4546629,p)&&!dead(p))animal(x,p,h,d,hour);
                return false;
            }
            if(dead(p)){
                if(t.memory&&d<sq(22.f)&&game(0x93C8B64DEB84728C,p)==x.me&&!game(0x138190F64DB4BBD1,p)){
                    auto id=Body::identify(p);if(ageSeconds(id)>180)return false;
                    for(auto& seenId:kills)if(seenId==id)return false;
                    kills[newest]=id;newest=(newest+1)%48;registerBody(x,id,people,true);
                }
                return false;
            }
            if(!friendly(p,x.me))return false;
            bool ally=companion(p,x.me);
            if(!ally&&p!=speaking&&d<sq(26.f)&&t.arm&&z==8&&feverAttack(x,p,h,d))return false;
            if(t.enabledTalk&&!ally&&d<sq(8.f)&&editable(p)&&game(0xFCDFF7B72D23A1AC,x.me,p,17)){
                auto& w=face(p,h);
                if(!w.speakBy&&!w.saw&&!w.refused&&!w.grave&&!w.sick&&p!=patient&&p!=datePed&&
                   (!armModel(h)||streetSafe(x,p,h))){
                    if(!streetTarget||d<distSq(pos(streetTarget),x.v)){besides=streetTarget;streetTarget=p;}
                    else if(!besides)besides=p;
                }
                float priority=d-(w.speakBy?120.f:request(x,p)?70.f:0.f);
                if(priority<rank&&(w.speakBy||d<sq(4.5f))){candidate=p;rank=priority;}
            }
            if(ally&&d<sq(10.f)){friendPed=p;company=true;}
            if(byFire&&d<sq(12.f)&&scenario(p)){
                H act=game<H>(0x2D0571BB55879DA2,p);
                if(act==hash("world_human_sit_guitar")||act==hash("world_human_banjo_pickup")||act==hash("prop_human_piano"))
                    if(positive(x.data(),b,c,PLAY,z,h))changed=true;
            }
            if(priest(h)&&d<sq(6.f))clergy=p;
            if(d<sq(13.f)&&(!interlocutor||d<distSq(pos(interlocutor),x.v)))interlocutor=p;
            if(!ally&&marks<12&&t.prey&&d<sq(24.f)&&game(0xFCDFF7B72D23A1AC,x.me,p,17))prey[marks++]=p;
            if(t.society&&p!=speaking&&!face(p,h).saw&&d<sq(5.5f)&&x.now>=lastChat&&sight(p,x.me)&&
                (talking||game(0x729072355FA39EC9,p))&&(game(0x27F89FDC16688A7A,x.player,p,0)||(talking&&Controls::held(VK_RBUTTON)))&&
                !game(0x936F967D4BE1CE9D,x.player)){
                lastChat=x.now+7500;auto& r=identify(x,face(p,h));reward(x,r,4);changed=true;
            }
            if(t.stew&&b.stewUntil>b.time&&distSq(where,b.pot)<sq(10.f)&&
                (game(0xEC7E480FF8BD0BED,p)&&category(game<H>(0x804425C4BBD00883,p))==Regular)){
                if(std::find(std::begin(b.diners),std::end(b.diners),h)==std::end(b.diners)){
                    b.diners[b.sickCook%8]=h;++b.sickCook;b.note(STEWMEAL,z);
                    b.trust=std::max(0,b.trust-12);x.data().cost(c,6,false);speakNow(x,Key::Note11);
                    if(t.react&&editable(p)&&!ally)game<void>(0x524B54361229154F,p,hash("world_human_vomit"),3200,1,0,0.f,0);
                    changed=true;
                }
            }
            if(ally&&t.camp&&b.trust<45&&t.react&&editable(p)&&x.now>nextReact){
                if(b.trust<20)flee(p,x.me,5.f);else look(p,x.me);
                nextReact=x.now+26000;
            }else if(!ally&&i++<24)response(x,p,h,d,heat,people);
            return false;
        });
        for(auto& w:faces)if(w.p&&dead(w.p)&&!w.id)w={};
        if(candidate&&t.compat&&t.families){
            auto& w=face(candidate,modelOf(candidate));
            if(auto r=b.social.find(w.id))matchKin(b,*r,people,z);
        }
        routine(x);evidence(x);
        if(!game(0x4859F1FC66A6278E,x.me,0)){
            visitTown(x);bulletin(x);communal(x);
            if(!callForHelp(x,streetTarget,people)){
                if(x.now>=captionEnd&&x.now>=talkOpen&&pendingLine<0)scenes(x,people);
                hearStreet(x);
            }
            if(!direct&&offered(x,invited)&&citizen(invited,x.me)&&!request(x,candidate))candidate=invited;
        }
    }
    bool choose(int option,const Context& x){
        auto& b=x.book();auto& t=x.c.mod;int z=x.zone();auto& s=x.data();
        if(option>=3&&(game(0x460BC76A0E10655E,x.me)||game(0x997ABD671D25CA0B,x.me,0)))return false;
        if(option<2){
            if(!t.paths||b.path==option+1)return false;
            b.path=option+1;b.note(option?YIELD:ABSTAIN,z);
        }else if(option==3){
            if(!t.society||(!clergy&&!nearby(x.v,5.f,{hash("p_grave06x"),hash("p_gravestoneclean01x"),hash("p_gravestoneclean02x"),
                hash("p_gravestoneclean03x"),hash("p_gravestoneclean04x"),hash("p_gravestoneclean05x"),hash("p_gravestoneclean06x"),
                hash("p_gravestonejohndoe01x"),hash("p_gravestonejanedoe01x"),
                hash("p_massgrave01x"),hash("p_gravestonegunslinger01x")})&&!closeTo(x.v,-233,830,26)))return false;
            if(!positive(s,b,x.c,PRAY,z))return false;
            if(!scenario(x.me)&&x.c.anim)game<void>(0x524B54361229154F,x.me,hash("world_human_grave_mourning"),3800,1,0,0.f,0);
        }else if(option==4){
            if(!t.stew||!byFire||b.stewUntil>b.time||!x.bag.list().qty[0]||
              !nearby(x.v,5.f,{hash("p_pot01x"),hash("p_pot02x"),hash("p_pot01bx"),hash("p_craftingpot01x"),
                hash("p_cs_pot01x"),hash("p_cs_meatstew01x"),hash("p_beefstew01x"),hash("p_campfirecook01x"),hash("p_campfirecook02x")}))return false;
            if(x.bag.native){if(!x.bag.take(food[0]))return false;}else --s.stock.qty[0];
            b.pop(0);b.pot=x.v;b.stewUntil=b.time+360;b.sickCook=0;std::fill(std::begin(b.diners),std::end(b.diners),0u);b.note(STEWPOT,z);
            if(seen(x.v,x.me,x.c)){b.trust=std::max(0,b.trust-50);s.cost(x.c,12,false);b.note(REJECT,z);}
        }else if(option==5||option==8){
            if(!t.traces||t.safe||!ped(nearDead)||!eligible(nearDead,x.me,x.c))return false;
            auto id=Body::identify(nearDead);auto p=pos(nearDead);if(distSq(p,x.v)>sq(3.f))return false;
            for(auto& e:x.ev.records)if(e.id==id&&e.victim>=0&&!e.hidden){
                auto& r=b.victims[e.victim];if(r.death!=id.time||r.model!=id.model)return false;
                if(option==5){
                    if(z||!nearby(x.v,7.f,{hash("p_shovel01x"),hash("p_shovel02x"),hash("p_shovel03x"),
                        hash("p_shovel04x"),hash("p_shovel05x"),hash("p_hangingshovel01x")}))return false;
                    if(x.c.anim&&!scenario(x.me))game<void>(0x524B54361229154F,x.me,hash("world_human_gravedig"),4800,1,0,0.f,0);
                    e.hidden=true;r.disposal=1;r.follow=b.time+720;
                    game<void>(0x239A3351AC1DA385,nearDead,p.x,p.y,p.z-1.6f,0,0,0);
                }else{e.pool=false;r.follow=b.time+90;}
                game<void>(0x86DE59FA02902B40,p.x,p.y,p.z,1.35f);b.note(HIDE,z);return x.save();
            }
            return false;
        }else if(option==6){
            if(t.safe||!doctor(x.v)||!active(b,1,t)||!pay(500))return false;
            b.illness[1]={};b.note(CURED,z,1);
        }else if(option==7){
            if(t.safe||!t.memory||!z||!human(direct,x.me)||dead(direct)||distSq(pos(direct),x.v)>sq(6.f)||
                !b.zones[z].heat||!pay(1000))return false;
            auto& observer=face(direct,modelOf(direct));settleWitness(x,observer);b.zones[z].heat=std::max(0,b.zones[z].heat-25);b.note(BRIBE,z);
        }else if(option==9){
            if(t.safe||!t.society||!human(interlocutor,x.me)||dead(interlocutor)||distSq(pos(interlocutor),x.v)>sq(4.f)||
               (b.activity[HELP]&&b.time-b.activity[HELP]<180))return false;
            if(!x.bag.take(hash("consumable_apple"))&&!x.bag.take(hash("consumable_bread_roll"))&&
                !x.bag.take(hash("consumable_baked_beans_can")))return false;
            positive(s,b,x.c,HELP,z);
            if(t.react&&editable(interlocutor))look(interlocutor,x.me);
        }else return false;
        return x.save();
    }
};
}
