// Included in Frontier. A real FamilyId is required before naming someone as kin.
// Otherwise a resident can act as a concerned neighbour, even after a handle expires.
    H trail{},hiredFor{};
    int subjectTab{},patient{},casePin{},petitioner{};H petitionerModel{};U offeredUntil{};H shownCase{},patientModel{},echoCase{};
    U nextScene{},sceneCheck{},cueAt{},reportAt{},patrolAt{},aidUntil{},lastNotice{};
    Key inner=Key::Total;int groans{};bool inPlace{};
    static void introduce(Bond& r,H model,bool male){
        if(r.nameSource||r.name[0]||r.visits<2||r.trust<8||r.resent)return;
        // A local alias is replaced as soon as an exact enRAGE name arrives.
        static constexpr const char* first[2][16]={
            {"Ida","Etta","Cora","Lou","Maude","Ruth","Lucille","Mabel","Pearl","Clara","Adeline","Nell","Viola","Hattie","Leona","Faye"},
            {"Ezra","Harvey","Elias","Silas","Walter","Otis","Frank","Roy","Amos","Ira","Wesley","Floyd","Caleb","Simon","Oscar","Edwin"}};
        static constexpr const char* last[]={"Cross","Atwood","Gentry","Holloway","Welch","Bell","Hale","Ward","Cobb","Pike","Boone","Russo",
            "Becker","Foley","Santos","Reed","Vega","Porter","Barlow","Quinn","Hayes","Doyle","Bennett","Rivers","Stone","Fox","Baker","Reyes",
            "Morel","Grey","Vaughn","Brooks"};
        H v=r.id*16777619u+model*971u+r.face;
        std::snprintf(r.name,sizeof(r.name),"%s %s",first[int(male)][(v>>17)%16],last[(v>>4)%32]);
    }
    static void matchKin(Story& b,Bond& r,const People& people,int town){
        if(!r.nameSource||!r.name[0])return;
        auto& m=b.history.life(b.social,r);
        if(auto k=people.lookup(r.id,r.model,r.name)){
            if(!m.temper&&k->temper&&!r.visits&&!r.resent&&!r.witness){
                r.trust=std::max(r.trust,std::clamp(k->like/5,0,15));r.fear=std::max(r.fear,std::clamp(k->fear/3,0,30));
            }
            m.temper=k->temper;m.kin=k->kin;
        }else if(auto hint=people.get(r.model,town);hint&&hint->kin&&hint->name==r.name&&(!hint->id||r.id==hint->id))m.kin=hint->kin;
    }
    static int nature(Story& b,Bond& r){
        int n=b.history.life(b.social,r).temper;
        return n?n-1:disposition(r);
    }
    static bool townsfolk(const Context& x,const FileCase& f){
        return x.zone()==f.town||(!x.zone()&&nearestPost(x.v,false)==f.town&&distSq(x.v,f.site)<sq(350.f));
    }
    static FileCase* inquiry(const Context& x,Bond& r){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;
        if(!t.families||!t.memory||!t.cases)return nullptr;
        H kin=a.life(b.social,r).kin;FileCase* local=nullptr;
        for(int i=0;i<a.count;++i){
            auto& f=*a.nth(i);if(!f.live()||r.id==f.subject||f.lead==EXPOSED||f.lead==FALSEHOOD)continue;
            if(b.life.person(b.social,r).loss==f.id||f.caller==r.id||(kin&&f.family==kin))return &f;
            if(townsfolk(x,f)&&(!local||f.id==a.tracked))local=&f;
        }
        return local;
    }
    FileCase* activeInquiry(const Context& x,Bond& r){
        auto& t=x.c.mod;
        if(t.memory&&t.cases&&t.families&&speakingCase&&speaking==petitioner){
            auto f=x.book().history.find(speakingCase);
            if(f&&f->live()&&r.id!=f->subject&&f->lead!=EXPOSED&&f->lead!=FALSEHOOD)return f;
        }
        return inquiry(x,r);
    }
    static void assignCaller(Story& b,FileCase& f,Bond& r){
        auto& life=b.history.life(b.social,r);
        auto& rem=b.life.memory(b.history,f);
        if(f.family&&f.family==life.kin){f.caller=r.id;f.kinship=1;}
        else if(r.id&&(r.id==rem.contacts[0]||r.id==rem.contacts[1]||r.id==rem.contacts[2])){f.caller=r.id;f.kinship=1;}
        else if(!f.caller||!b.social.find(f.caller)){f.caller=r.id;f.kinship=0;}
    }
    static Key reactTo(const Context& x,Bond& r,Key fallback){
        auto& b=x.book();auto& t=x.c.mod;auto& a=b.history;
        if(!t.intimacy||t.safe)return fallback;
        for(auto& f:a.files)if(f.id&&f.caller==r.id&&f.lead==EXPOSED&&!f.lie){f.lie=1;return Key::VoZCaught;}
        if(r.promises<0&&r.resent!=2)return Key::VoZLate;
        if(r.resent&&r.lie)return Key::VoZLeave;
        if(r.resent||r.witness==3)return r.fear>40?Key::VoZAngry:Key::VoZOld;
        if(t.care&&t.decay&&a.stench>=55)return Key::VoZDirt;
        if((b.social.illStage>1||a.painUntil>b.time)&&r.trust>=t.rapport)return Key::VoZSick;
        if(auto f=inquiry(x,r);f&&f->caller==r.id){
            if(f->lead==GATHERED)return Key::VoZReturn;
            if(f->found&&f->lead!=ENROUTE)return Key::VoZGrief;
        }
        return fallback;
    }
    static Key localTale(Story& b,int z){
        auto& a=b.history;
        if(a.notoriety[z]>=34)return Key::VoZLegend;
        for(int i=0;i<a.copies;++i){
            auto& n=a.paper[(a.print+31-i)%32];
            if(n.town==z&&b.time-n.issued<=2880)return n.type==WIRE?Key::VoZWire:Key::VoZPrint;
        }
        return a.notoriety[z]?b.chance(50)?Key::VoZRumor:Key::VoZRumor2:Key::NoTrail;
    }
    static bool supper(const Context& x,const Bond& r){
        auto& b=x.book();auto& a=b.history;auto& plan=b.social.plan;
        return a.dateType==2&&a.meeting==r.id&&plan.status==2&&plan.id==r.id&&
              b.time<=plan.expires+30&&distSq(plan.site,x.v)<sq(18.f);
    }
    void say(const Context& x,int p,Key k,bool leave=false){
        if(k>=Key::VoZFamily&&k<=Key::VoZGhostL)speakLine(x,p,k,leave);
        else{answer=k;toSpeak=0;if(leave)x.tell(k);}
    }
    bool affairs(const Context& x,Bond& r,int option){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;auto z=x.zone();
        if(option==6){subjectTab=contactRow=0;return false;}
        if(option==4){say(x,speaking,localTale(b,z));return false;}
        if(option==5){
            auto k=r.witness==3?Key::VoZWitness:r.witness==2?Key::VoZExcuse:
                r.witness?Key::VoZWitness2:Key::NoTrail;
            say(x,speaking,k);return false;
        }
        auto f=activeInquiry(x,r);
        if(!f){say(x,speaking,Key::NoTrail);return false;}
        assignCaller(b,*f,r);Key result=Key::NoTrail;
        if(option==0){
            if(f->lead==GATHERED)result=Key::VoZReturn;
            else if(f->found)result=Key::VoZGrief;
            else if(f->kinship&&f->caller==r.id)result=f->met?Key::VoZFamily2:Key::VoZFamily;
            else result=f->met?Key::VoZWork2:Key::VoZWork;
            f->met=1;
        }else if(option==1){
            if(f->lead==GATHERED)result=Key::VoZReturn;
            else{
                f->lead=ENROUTE;a.tracked=f->id;result=Key::VoZSearch2;
                if(t.allowFollowers&&r.trust>=t.rapport&&r.fear<45&&!r.resent&&f->caller==r.id&&
                   (!follower||follower==speaking)&&!bait&&b.social.plan.status!=1){
                    follower=speaking;escort=hiredFor=r.id;b.social.lastAlly=r.id;
                    trail=f->id;nextWalk=0;departure=x.v;result=Key::VoZSearch;
                }
                nextDate=0;updateCasePin(x);x.tell(Key::FollowHint);
            }
        }else if(f->lead!=GATHERED)result=Key::NeedSearch;
        else if(option==2||option==3){
            if(option==2){
                f->step=MOURNING;f->lead=HONEST;f->updated=b.time;issue(b,t,*f,VIGIL,f->town);
                reward(x,r,15,true);a.burden=std::max(0,a.burden-12);stress(b,x.c,-8);
                auto& loss=b.life.memory(a,*f);
                if((f->ink&64)&&!loss.aid){loss.aid=1;
                    if(t.care){b.social.sips=3;b.social.dirtyWater=0;b.social.rest=std::min(100,b.social.rest+20);}
                    x.tell(Key::GiftWater);
                }
                result=Key::VoZBurial;b.note(REPAIR,z);
            }else{
                f->lead=f->found?EXPOSED:FALSEHOOD;a.lieCount=std::min(9999,a.lieCount+1);
                stress(b,x.c,12);result=f->found?Key::VoZCaught:Key::VoZLie;
                if(f->found){trust(r,-32,20);r.resent=1;f->lie=1;issue(b,t,*f,CORRECTION,f->town);}
            }
            if(trail==f->id&&hiredFor==escort)abandon(b);
            if(a.tracked==f->id){a.tracked=0;clearCasePin();}
        }
        say(x,speaking,result);
        auto& m=b.life.memory(a,*f);
        if(m.voice<0&&expanded(x)){
            if(option==0){
                int cue=caseLine(x,*f);
                if(b.diary.heard(cue)||!liveLine(x,speaking,&r,cue,false))detail(x,speaking,&r,f->found?7:8);
            }
            else if(option==1&&f->lead==ENROUTE)chapterLine(x,speaking,r,8+int((f->id+H(r.visits))%8));
            else if(option==2&&f->lead==HONEST)chapterLine(x,speaking,r,24+int(f->id%4));
            else if(option==3&&f->lead>=FALSEHOOD)chapterLine(x,speaking,r,f->lead==EXPOSED?28:29);
        }
        if(m.voice>=0){
            if(option==0){chapterLine(x,speaking,r,lampCue(b,r,*f));m.lamp=1;}
            else if(option==1&&f->lead==ENROUTE)chapterLine(x,speaking,r,8+int((r.id+f->id+H(r.visits))%8));
            else if(option==2&&f->lead==HONEST)chapterLine(x,speaking,r,16+((m.strength>20)?m.keepsake:6+int(f->id%2)));
            else if(option==3&&f->lead>=FALSEHOOD)chapterLine(x,speaking,r,f->lead==EXPOSED?28:29);
        }
        return false;
    }
    bool privateTalk(const Context& x,Bond& r,int option){
        auto& b=x.book();auto& t=x.c.mod;auto& h=b.social;auto& a=b.history;
        auto& m=a.life(h,r);int z=x.zone();auto& w=face(speaking,r.model);
        bool leave=false;int style=nature(b,r);Key k=Key::VoZCold;
        if(option==0){
            if(!m.story){k=plus(Key::VoZKind,style);m.story=1;}
            else if(r.trust>=6){
                k=r.visits>=6&&m.story==3?Key::VoZPast4:plus(Key::VoZPast,(m.story+style-1)%3);m.story=m.story%3+1;
            }
            reward(x,r,style==3?5:8);
        }else if(option==1){
            if(r.trust<t.rapport||r.resent||r.fear>54)k=Key::VoZConfess2;
            else if(b.time-m.lastSecret>=180){
                m.lastSecret=b.time;m.secret=1+int(r.trust>=t.confide);a.lastFriend=r.id;
                stress(b,x.c,-(m.secret==2?18:9));a.burden=std::max(0,a.burden-4*m.secret);
                reward(x,r,8);k=m.secret==2?Key::VoZConfess:Key::VoZKind;
            }else k=Key::VoZKind;
        }else if(option==2||option==3){
            if(t.allowMeeting&&h.plan.status!=1&&r.trust>=t.meeting&&r.fear<45&&!r.resent){
                if(follower==speaking)abandon(b);
                auto& plan=h.plan;plan={};plan.id=r.id;plan.model=r.model;plan.appearance=r.face;plan.zone=z;
                int minutes=std::clamp(game(0xC82CF208C2B19199),0,23)*60+std::clamp(game(0x4E162231B823DBBF),0,59);
                plan.hour=option==2?8:19;int waitFor=60*plan.hour-minutes;
                if(option==2||waitFor<30)waitFor+=1440;
                plan.due=b.time+waitFor;plan.expires=plan.due+90;plan.site=pos(speaking);plan.status=1;
                datePed=speaking;nextDate=0;k=option==2?Key::VoZPromise:Key::VoZSupper;leave=true;
                b.life.appointment=0;b.life.trip=-1;a.dateType=option-1;a.meeting=r.id;b.note(PROMISE,z);
            }
        }else if(option==4){
            k=Key::AtFire;
            if((!byFire&&!supper(x,r))||!t.care){say(x,speaking,k);return false;}
            if(b.time-m.shared<180||b.time-a.mealAt<60){say(x,speaking,Key::AlreadyHelped);return false;}
            H itemId=provision(x.bag);
            if(itemId&&x.bag.take(itemId)){
                a.mealAt=m.shared=b.time;m.fed=1;paidMeal=x.now+2500;
                ordinary(x.data(),b,x.c,Regular,z);reward(x,r,14,true);stress(b,x.c,-7);
                b.note(CARE,z,2);k=r.trust>=t.rapport?Key::VoZCamp:Key::VoZShare;
                if(supper(x,r)){a.meeting=0;trust(r,4,-3);k=Key::VoZShare;}
            }
        }else if(option==5&&t.allies&&r.trust>=t.confide&&!r.resent){
            if(b.time-m.helped<720||b.time-a.helpAt<180)k=Key::AlreadyHelped;
            else{
                a.helpAt=m.helped=b.time;m.help=1;
                if(t.care){h.water=std::min(100,h.water+23);h.rest=std::min(100,h.rest+15);}
                stress(b,x.c,-15);recover(x.data(),b,x.c,5,z);k=Key::VoZCare;
            }
        }else if(option==6){
            k=patient==speaking?Key::SupplyNeeded:Key::NoDrink;
            if(t.outbreak&&t.arm&&t.care&&z==8&&w.sick&&!w.grave&&patient==speaking&&patientModel==r.model&&
                x.now<=aidUntil&&h.sips>0&&!h.dirtyWater){
                --h.sips;a.aid=std::min(9999,a.aid+1);a.epidemic=std::max(0,a.epidemic-1);
                if(!a.epidemic&&t.press)a.publish(b.time,QUIET,nullptr,8);
                patient=0;aidUntil=0;reward(x,r,15,true);k=Key::VoZThanks;b.note(CARE,8,3);
            }
        }
        say(x,speaking,k,leave);
        if(!leave&&expanded(x)){
            if(option==0){if(r.visits<2)narrate(x,speaking,r,9);else narrate(x,speaking,r,4);}
            else if(option==1&&k!=Key::VoZConfess2)detail(x,speaking,&r,1);
            else if(option==4&&(k==Key::VoZCamp||k==Key::VoZShare))detail(x,speaking,&r,9);
            else if(option==5&&k==Key::VoZCare)detail(x,speaking,&r,1);
        }
        return leave;
    }
    void clearCasePin(){
        if(casePin&&game(0xCD82FA174080B3B1,casePin)){U ref=H(casePin);game<void>(0xF2C3C9DA47AAA54A,&ref);}
        casePin=0;shownCase=0;
    }
    void updateCasePin(const Context& x){
        auto& a=x.book().history;auto f=a.find(a.tracked);auto& t=x.c.mod;
        if(!f||!t.cases||!t.memory||t.safe||!region(f->site)||f->step>=DORMANT){
            if(casePin)clearCasePin();return;
        }
        if(shownCase==f->id&&casePin&&game(0xCD82FA174080B3B1,casePin))return;
        clearCasePin();auto v=f->site;casePin=game(0x554D9D53F696D002,1664425300,v.x,v.y,v.z);
        if(casePin&&game(0xCD82FA174080B3B1,casePin)){
            shownCase=f->id;game<void>(0x9CB1A1623062F402,casePin,x.lang[Key::LastSeen]);
        }else casePin=0;
    }
    bool request(const Context& x,int p){
        if(!p||!x.c.mod.intimacy||x.c.mod.safe)return false;
        return (p==patient&&x.now<aidUntil&&modelOf(p)==patientModel)||
            (p==petitioner&&x.now<offeredUntil&&modelOf(p)==petitionerModel);
    }
    void returnTrip(const Context& x){
        auto& b=x.book();auto& t=x.c.mod;auto& a=b.history;
        if(!t.cases||!t.memory||t.safe)return;
        auto f=a.find(a.tracked);
        if(f&&f->live()&&f->lead==ENROUTE&&distSq(f->site,x.v)<sq(6.f)&&
           !game(0x460BC76A0E10655E,x.me)&&!game(0x997ABD671D25CA0B,x.me,0)){
            f->lead=GATHERED;f->updated=b.time;a.memory=f->id;
            fieldParty(x,*f);x.tell(Key::CaseFound);stress(b,x.c,6);b.note(TRACK,f->source);changed=true;
        }
    }
    void watchFriend(const Context& x,Bond& r){
        auto& b=x.book();auto& t=x.c.mod;auto& a=b.history;
        if(!t.allies||!t.intimacy||r.trust<t.rapport||bait||speaking||x.now<nextScene)return;
        auto& m=a.life(b.social,r);
        if(b.time-m.helped<360||b.time-a.helpAt<120)return;
        if(t.care&&r.trust>=t.confide&&(b.social.water<20||b.social.rest<20||a.panic>=65)){
            b.social.water=std::min(100,b.social.water+16);b.social.rest=std::min(100,b.social.rest+10);
            stress(b,x.c,-12);speakLine(x,follower,Key::VoZCare);
        }else if(t.stress&&a.panic>=45){
            stress(b,x.c,-11);speakLine(x,follower,nature(b,r)==1?Key::VoZGuard:Key::VoZScare);
            look(follower,x.me);
        }else return;
        a.helpAt=m.helped=b.time;nextScene=x.now+sec(t.pauseScene);changed=true;
    }
    #include "Scenes.inl"
