// Included in Frontier. Game handles expire as soon as the engine drops an actor.
// Names, portraits, meetings and decisions survive through the external profile.
    int candidate{},speaking{},follower{},datePed{},toSpeak{},actor{},contactRow{},speechMale{},warning{};
    float rank{};bool delaying{},tracking{},bait{};
    H partner{},escort{},actorModel{},seenDate{};U paidMeal{},approach{},nextWalk{},deadline{},taskAt{},lastOffer{},nextDate{},leftAt{};
    Key answer=Key::Total;Vec departure{};
    static H regionCode(Vec v){
        int a=int(std::floor(v.x/760.f))+64,b=int(std::floor(v.y/760.f))+64;
        return 0x83000000u|(H(a&255)<<8)|H(b&255);
    }
    static bool citizen(int p,int me){
        return human(p,me)&&!dead(p)&&editable(p)&&!companion(p,me)&&friendly(p,me);
    }
    static H facePrint(int p,H model){
        H value=garments(p)^model*1777u;
        int n=game(0xA622E66EEE92A08D,p);
        for(int i=0;i<n&&n<=192;++i){
            H cat=game<H>(0xCCB97B51893C662F,p,i);
            if(cat!=hash("heads")&&cat!=hash("hair")&&cat!=hash("beards_complete"))continue;
            U draw{},albedo{},normal{},material{};
            if(game(0xA9C28516A6DC9D56,p,i,&draw,&albedo,&normal,&material))
                value^=H(draw)+H(albedo)*397u+H(material)*19u;
        }
        return value;
    }
    Bond& identify(const Context& x,Witness& w,const link3::Notice* m=nullptr){
        auto& b=x.book();auto& h=b.social;Bond* current=h.find(w.id);
        H code=m?(m->id?m->id:jo(m->name)^0x4e454d33u):0;
        if(!current||current->model!=w.model||current->resent==2)current=nullptr;
        if(m&&code){
            auto matched=h.find(code);
            if(!matched)for(auto& r:h.friends)if(r.id&&r.nameSource&&r.model==w.model&&!std::strcmp(r.name,m->name)){matched=&r;break;}
            if(matched&&matched->model==w.model&&matched->resent!=2)current=matched;
            else if(current&&current->nameSource&&std::strcmp(current->name,m->name))current=nullptr;
        }
        H skin=current?current->face:facePrint(w.p,w.model);
        if(!current&&skin){
            for(auto& r:h.friends)if(r.id&&r.model==w.model&&r.face==skin&&r.resent!=2&&!r.nameSource&&
                b.time-r.last<1440*x.c.mod.retention&&distSq(pos(w.p),r.lastPlace)<sq(130.f)){
                bool duplicate=false;for(auto& f:faces)if(f.id==r.id&&f.p!=w.p&&ped(f.p))duplicate=true;
                if(!duplicate){current=&r;break;}
            }
        }
        if(!current){
            if(!code||h.find(code))do{code=0xc0000000u|(++h.nextId&0x0fffffffu);}while(h.find(code));
            current=&h.add(code,w.model);current->face=skin;
        }
        auto& r=*current;
        if(m){
            std::memcpy(r.name,m->name,56);r.nameSource=m->id?2:1;
            if(m->id&&r.id!=m->id&&!h.find(m->id)){
                H old=r.id;r.id=m->id;b.history.rename(old,r.id);b.life.rename(old,r.id);
                for(auto& d:b.diary.pages)if(d.narrator==old){d.narrator=r.id;std::memcpy(d.signature,r.name,56);}
                for(auto& j:faces)if(j.id==old)j.id=r.id;
                if(partner==old)partner=r.id;
                if(escort==old)escort=h.lastAlly=r.id;
                if(hiredFor==old)hiredFor=r.id;
                if(h.plan.id==old)h.plan.id=r.id;
            }
        }
        w.id=r.id;r.lastPlace=pos(w.p);r.seen=r.last=b.time;
        if(r.witness==1&&b.time-r.witnessTime<1440*x.c.mod.retention){w.saw=true;w.last=r.witnessTime;}
        if(h.plan.id==r.id&&h.plan.status==1)datePed=w.p;
        return r;
    }
    void speakLine(const Context& x,int p,Key k,bool show=true){
        pendingLine=quote=-1;answerText.clear();answer=k;actor=p;toSpeak=int(k);speechMale=ped(p)&&game(0x6D9F5FAA7488BA46,p);
        if(x.c.mod.intimacy&&x.c.mod.memory&&p&&ped(p)){
            auto& b=x.book();auto& w=face(p,modelOf(p));
            if(auto r=b.social.find(w.id)){
                auto& m=b.life.person(b.social,*r);
                if(m.voice<0)m.voice=speechMale?0:1+int(r->id%2);
                if(int(k)>0&&k<Key::Total&&std::strncmp(names[int(k)],"Vo",2)==0){
                    m.lastKey=int(k);m.line=-1;
                }
            }
        }
        if(show)x.tell(k);
    }
    static void trust(Bond& r,int a,int fear=0){
        r.trust=std::clamp(r.trust+a,-100,100);r.fear=std::clamp(r.fear+fear,0,100);
    }
    void reward(const Context& x,Bond& r,int amount,bool service=false){
        auto& b=x.book();auto& t=x.c.mod;if(r.resent==2||r.witness==1)return;
        if(!service&&b.time-r.reward<std::max(1,t.socialDelay))return;
        if(service&&b.time-r.reward<1&&r.favour)return;
        bool met=r.trust>=t.rapport;
        r.reward=r.last=b.time;r.visits=std::min(9999,r.visits+1);trust(r,amount,-3);
        if(t.intimacy&&r.id==partner&&speaking&&ped(speaking))introduce(r,r.model,game(0x6D9F5FAA7488BA46,speaking)!=0);
        if(service)r.favour=std::min(999,r.favour+1);
        int score=positive(x.data(),b,x.c,service?HELP:TALK,x.zone(),r.id);
        if(!met&&r.trust>=t.rapport)b.note(FRIEND,x.zone(),int(r.id));
        else b.note(CHAT,x.zone(),score);
        if(t.verbosity>=2)x.log.write("Conversation | loyalty=%d mental=+%d",r.trust,score);
        changed=true;
    }
    void betray(const Context& x,Bond& r){
        if(r.resent==2)return;
        auto& b=x.book();auto& h=b.social;
        if(r.trust>0||r.promises||r.lie||h.lastAlly==r.id){
            x.data().cost(x.c,r.lie?x.c.mod.friendCost+5:x.c.mod.friendCost,false);
            b.note(BETRAYED,x.zone(),int(r.id));b.trust=std::max(0,b.trust-8);
            h.deadFriend=r.id;h.lostTrust=r.id;++h.fearCount;
        }
        if(h.plan.id==r.id){h.plan={};datePed=0;}
        if(escort==r.id)abandon(b);
        r.resent=2;changed=true;
    }
    void links(const Context& x,const People* index=nullptr){
        auto& b=x.book();auto& h=b.social;link3::Notice m;
        for(int i=0;i<32&&link3::queue.take(m);++i){
            if(!x.c.mod.compat||!x.c.mod.bridge)continue;
            bool ok=human(m.ped,x.me)&&!dead(m.ped)&&(!m.model||m.model==modelOf(m.ped))&&distSq(pos(m.ped),x.v)<sq(65.f);
            if(!ok){
                if(!m.ped&&m.type>=2&&m.type<=4&&m.id&&m.model){
                    auto remote=h.find(m.id);
                    if(remote&&remote->model==m.model&&remote->nameSource==2&&remote->resent!=2&&
                       !std::strcmp(remote->name,m.name)&&b.time-remote->last<45&&distSq(remote->lastPlace,x.v)<sq(40.f)){
                        if(m.type==4){trust(*remote,std::max(-35,m.delta),13);remote->resent=1;}
                        else reward(x,*remote,std::clamp(m.delta+4,5,16),m.type==3);
                        ++h.events;changed=true;
                    }
                }
                if(m.type==5&&m.id){
                    auto r=h.find(m.id);
                    if(r&&r->nameSource==2&&r->model==m.model&&!std::strcmp(r->name,m.name)){
                        if(index)matchKin(b,*r,*index,x.zone());
                        betray(x,*r);
                    }
                }
                continue;
            }
            auto& w=face(m.ped,modelOf(m.ped));auto& r=identify(x,w,&m);
            if(index)matchKin(b,r,*index,x.zone());
            if(m.type==1)continue;
            if(m.type<5&&expanded(x)&&!dead(m.ped))meet(x,r,m.ped);
            int before=x.data().mind;
            if(m.type==5){if(m.id&&m.id==r.id&&m.model==r.model)betray(x,r);}
            else if(m.type==4){
                trust(r,std::max(-35,m.delta),13);r.resent=1;
                if(escort==r.id)abandon(b);
                b.note(REJECT,x.zone(),m.delta);
            }else if(m.type==2||m.type==3){
                reward(x,r,std::clamp(m.delta+4,5,16),m.type==3);lastChat=x.now+7000;
            }
            ++h.events;changed=true;
            if(x.c.mod.verbosity)x.log.write("enRAGE event=%d contact=%08X delta=%d mental=%+d",m.type,r.id,m.delta,x.data().mind-before);
        }
    }
    void accuse(const Context& x,Witness& w,Act act){
        auto& b=x.book();auto& r=identify(x,w);
        r.witness=1;r.witnessTime=b.time;r.kind=act==Act::Bite?1:act==Act::Drink?2:3;
        w.saw=true;w.refused=w.reported=false;w.last=b.time;w.maskedAt=x.c.mask&&masked(x.me);w.site=x.zone();
        w.react=w.speakBy=x.now+sec(x.c.mod.listen);
        auto& m=meet(x,r,w.p);
        trust(r,-5,x.c.mod.intimacy?30+(100-m.traits[COURAGE])/7:35);
        if(x.c.mod.react){look(w.p,x.me);game<void>(0x919BE13EED931959,w.p,5200);}
        if(w.p==follower)abandon(b);
        if(!delaying){
            speakLine(x,w.p,r.trust>=x.c.mod.rapport?Key::VoTrust:r.kind==1?Key::VoSeen:r.kind==2?Key::VoBlood:Key::VoCut);
            x.log.write("Witness | location=%d | listen=%ds | masked=%d",x.zone(),x.c.mod.listen,int(w.maskedAt));
            direct=candidate=w.p;
        }
        delaying=changed=true;
    }
    void settleWitness(const Context& x,Witness& w){
        testify(x.book(),w.id,false,w.maskedAt);
        w.speakBy=0;w.saw=w.reported=false;w.refused=true;
        if(auto r=x.book().social.find(w.id)){r->witness=2;r->fear=std::max(0,r->fear-28);}
        x.book().note(WITNESS_TALK,x.zone(),1);changed=true;
    }
    void processReports(const Context& x){
        for(auto& w:faces)if(w.p&&w.speakBy&&speaking!=w.p){
            if(x.now<w.speakBy){
                if(x.now>=w.keep&&x.c.mod.react&&!x.c.mod.safe&&citizen(w.p,x.me)&&modelOf(w.p)==w.model&&
                   distSq(pos(w.p),x.v)<sq(19.f)){
                    game<void>(0x919BE13EED931959,w.p,3100);look(w.p,x.me);w.keep=x.now+2250;
                }
                continue;
            }
            w.speakBy=0;
            if(w.refused||!w.saw||w.reported||!human(w.p,x.me)||dead(w.p)||modelOf(w.p)!=w.model)continue;
            testify(x.book(),w.id,true,w.maskedAt);
            w.reported=true;w.react=x.now+35000;
            if(x.c.mod.react&&editable(w.p))flee(w.p,x.me,42.f);
            if((w.site?x.c.town:x.c.wild)&&x.now>=nextLaw){
                nextLaw=x.now+45000;game<void>(0xF60386770878A98F,x.player,0x4E5F23F2u,0,w.p,int(!w.maskedAt));
                x.tell(w.maskedAt?Key::Masked:Key::Crime);
            }
            if(auto r=x.book().social.find(w.id)){r->witness=3;trust(*r,-10,14);}
            x.book().note(WITNESS_TALK,w.site,-1);changed=true;
        }
    }
    static bool armModel(H h){
        return h==hash("a_m_m_armtownfolk_01")||h==hash("a_m_m_armtownfolk_02")||
          h==hash("a_f_m_armtownfolk_01")||h==hash("a_f_m_armtownfolk_02")||
          h==hash("a_m_m_armcholeracorpse_01")||h==hash("a_f_m_armcholeracorpse_01");
    }
    static bool feverSign(H m,H pose){
        return armModel(m)&&(m==hash("a_m_m_armcholeracorpse_01")||m==hash("a_f_m_armcholeracorpse_01")||
            pose==hash("world_human_vomit")||pose==hash("world_human_vomit_kneel"));
    }
    bool feverAttack(const Context& x,int p,H m,float d){
        auto& b=x.book();auto& h=b.social;auto& t=x.c.mod;
        if(t.safe||!armModel(m)||!editable(p)||p==follower||p==datePed||district(pos(p))!=8)return false;
        auto& w=face(p,m);if(w.grave||w.tested||w.saw)return false;
        H act=scenario(p)?game<H>(0x2D0571BB55879DA2,p):0;
        if(act==hash("world_human_gravedig")||act==hash("world_human_grave_mourning")||
            act==hash("world_human_grave_mourning_kneel")){w.grave=true;return false;}
        if(feverSign(m,act))w.sick=true;
        if(!w.sick||d>sq(float(t.armRange))||h.nextAttack>b.time||!sight(p,x.me))return false;
        Vec v=pos(p);
        if(closeTo(v,-3686,-2623,12)||nearby(v,10.f,{hash("p_shovel01x"),hash("p_shovel02x"),hash("p_shovel03x"),
            hash("p_shovel04x"),hash("p_massgrave01x"),hash("p_coffin01x")})){w.grave=true;return false;}
        U gun{};game(0x3A87E44BB9A01D54,p,&gun,0,0,0);
        if(H(gun)&&H(gun)!=hash("weapon_unarmed"))return false;
        w.tested=true;
        int odds=t.armChance;
        if(t.outbreak&&odds>0&&odds<100)odds=std::clamp(odds+3*b.history.epidemic-2*std::min(b.history.aid,5),1,100);
        if(!b.chance(odds)){notePatient(x,p,m);return false;}
        notePatient(x,0,m);
        h.nextAttack=b.time+60*t.armCooldown;h.illContact=m;b.note(ARM_FEVER,8);
        speakLine(x,p,t.outbreak?Key::VoZWarn:Key::VoFever);game<void>(0xF166E48407BAC484,p,x.me,0,16);
        x.log.write("Armadillo | symptomatic actor %08X, scenario %08X",m,act);
        changed=true;return true;
    }
    #include "Stories.inl"
    #include "Talk.inl"
