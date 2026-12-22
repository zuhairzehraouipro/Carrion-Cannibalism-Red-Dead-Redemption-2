// Conversation and appointments. Don't promote enRAGE actors to mission entities.
    static H provision(const Inventory& bag){
        for(H item:{hash("consumable_apple"),hash("consumable_bread_roll"),hash("consumable_baked_beans_can")})
            if(bag.num(item)>0)return item;
        return 0;
    }
    void endTalk(){planning=card=0;storyArea=-1;quote=-1;answerText.clear();subjectTab=0;speaking=0;partner=actorModel=0;contactRow=0;answer=Key::Total;}
    void abandon(Story& b){trail=hiredFor=0;follower=0;escort=0;b.social.lastAlly=0;bait=false;}
    bool beginTalk(const Context& x){
        if(!x.c.mod.enabledTalk||game(0x936F967D4BE1CE9D,x.player))return false;
        int p=candidate;
        if(offeredUntil<=x.now)speakingCase=0;
        if(!request(x,p)&&offered(x,invited)&&citizen(invited,x.me))p=invited;
        if(direct&&citizen(direct,x.me)&&face(direct,modelOf(direct)).speakBy)p=direct;
        if(Controls::held(VK_RBUTTON)){
            U result{};if(game(0xAE663DDD99C8A670,x.player,&result)&&citizen(int(result),x.me))p=int(result);
        }
        if(!citizen(p,x.me)||distSq(pos(p),x.v)>sq(8.f)||!game(0xFCDFF7B72D23A1AC,x.me,p,17))return false;
        auto& b=x.book();auto& w=face(p,modelOf(p));auto& r=identify(x,w);
        if(!w.speakBy&&distSq(pos(p),x.v)>sq(4.5f)&&!offered(x,p)&&!request(x,p))return false;
        if(!x.c.mod.safe&&x.c.mod.react)look(p,x.me);
        subjectTab=0;speaking=p;partner=r.id;actorModel=w.model;contactRow=0;deadline=x.now+60000;taskAt=0;changed=true;
        Key intro=w.speakBy?(r.trust>=x.c.mod.rapport?Key::VoTrust:r.kind==1?Key::VoSeen:r.kind==2?Key::VoBlood:Key::VoCut):
            r.witness?Key::VoKnown:r.promises<0?Key::VoMiss:r.resent?Key::VoStall:
            b.social.plan.id==r.id&&b.social.plan.status==2?Key::VoMeet:
            b.social.deadFriend&&r.id!=b.social.deadFriend&&!r.visits?Key::VoCold:
            b.social.illStage||b.social.rest<20?Key::VoSick:level(b,x.zone(),x.c.mod)>=3?Key::VoFear:
            r.trust>=x.c.mod.rapport?Key::VoFriend:r.visits?Key::VoReturn:Key::VoStranger;
        if(!w.speakBy)intro=reactTo(x,r,intro);
        if(!w.speakBy&&request(x,p)){
            if(patient==p&&w.sick){intro=Key::VoZPatient;subjectTab=1;contactRow=6;}
            else if(petitioner==p){subjectTab=2;contactRow=1;offeredUntil=0;intro=Key::VoZSearch;}
        }
        auto& t=x.c.mod;
        captionEnd=bannerEnd=0;streetAt=x.now+sec(t.interval);
        if(!w.speakBy&&subjectTab==0&&!request(x,p)&&!r.resent&&!r.witness&&p!=follower&&p!=datePed&&t.firstContact&&
           (offered(x,p)||(!b.diary.pages[x.zone()].step&&!r.visits&&r.trust==0))&&townReady(x,x.zone())&&openLocal(x,r))return true;
        speakLine(x,p,intro,false);
        if(x.c.mod.intimacy&&!x.c.mod.safe){
            auto& m=meet(x,r,p);
            if(w.speakBy){if(!detail(x,p,&r,0))narrate(x,p,r,14);}
            else if(intro==Key::VoZDirt)detail(x,p,&r,3);
            else if(intro==Key::VoZSick||intro==Key::VoSick)detail(x,p,&r,2);
            else if(intro==Key::VoZLate||intro==Key::VoZLeave)detail(x,p,&r,6);
            else if(intro==Key::VoZGrief)detail(x,p,&r,7);
            else if(intro==Key::VoFriend&&expanded(x))detail(x,p,&r,contextGroup(x,&r,false));
            else if(intro==Key::VoStranger||intro==Key::VoReturn||intro==Key::VoFriend)narrate(x,p,r,r.visits?1:0);
            else if(intro==Key::VoZPatient)narrate(x,p,r,27);
            else if(intro==Key::VoZSearch){
                auto f=b.history.find(speakingCase?speakingCase:m.loss);
                if(f&&expanded(x)&&!f->kinship){
                    if(!liveLine(x,p,&r,caseLine(x,*f),false))narrate(x,p,r,10);
                }else if(!f||!chapterLine(x,p,r,lampCue(b,r,*f)))narrate(x,p,r,m.loss?16:10);
            }
            else if(intro==Key::VoZAngry||intro==Key::VoZOld)narrate(x,p,r,28);
        }
        return true;
    }
    Key topic(const Context& x,Bond& r){
        const int area=x.zone();
        if(!r.stage)r.lastLine=(area==8||area==9||area==18)?1:
          (area==10||area==7||area==15||area==16||area==17)?2:
          (area==3||area==6||area==13||area==14||area==12)?3:!area?4:0;
        if(r.stage<3){
            Key line=plus(Key::VoRoad,(r.lastLine%5)*3+r.stage);
            ++r.stage;return line;
        }
        if(r.stage==3){++r.stage;return r.trust>=x.c.mod.rapport?Key::VoHome:Key::VoListen;}
        r.stage=0;
        return x.book().bloody?Key::VoFear:x.data().mind<35?Key::VoAid:x.book().social.illStage?Key::VoSick:Key::VoRelief;
    }
    bool respond(const Context& x,Bond& r,int option){
        auto& t=x.c.mod;auto& b=x.book();auto& h=b.social;auto& w=face(speaking,r.model);
        int p=speaking;int z=x.zone();Key lineKey=Key::VoWait;bool leave=false;
        if(x.now<lastOffer)return false;
        changed=true;lastOffer=x.now+550;deadline=x.now+55000;
        quote=-1;answerText.clear();
        if(!w.speakBy&&subjectTab==7)return branch(x,r,option);
        if(!w.speakBy&&t.intimacy&&!t.safe&&subjectTab>=3)return longerTalk(x,r,option);
        if(!w.speakBy&&t.intimacy&&!t.safe&&subjectTab==1)return privateTalk(x,r,option);
        if(!w.speakBy&&t.intimacy&&!t.safe&&subjectTab==2)return affairs(x,r,option);
        if(w.speakBy){
            bool agree=false;
            if(option==0){
                if(r.fear>30&&!r.resent){trust(r,6,-18);lineKey=Key::VoCalm;}
                else if(r.resent||(b.bloody&&r.fear>65)){lineKey=Key::VoStall;w.speakBy=x.now;leave=true;}
                else{agree=true;lineKey=Key::VoMercy;trust(r,4,-5);}
            }else if(option==1){
                bool genuine=r.trust>=8||b.path==1;
                if(genuine||(!r.resent&&b.chance(42))){agree=true;lineKey=Key::VoMercy;trust(r,5);}
                else{lineKey=Key::VoLiar;w.speakBy=x.now;leave=true;}
            }else if(option==2){
                if(!t.safe&&pay(1000)){agree=true;lineKey=Key::VoPaid;trust(r,-6);b.note(BRIBE,z);}
                else lineKey=Key::VoEmpty;
            }else if(option==3){
                trust(r,-20,32);r.resent=1;lineKey=Key::VoLiar;w.speakBy=x.now;leave=true;
                if(t.memory)rumor(b,z,clothes,10);
            }else return true;
            if(agree){
                settleWitness(x,w);contactRow=0;if(z)b.zones[z].heat=std::max(0,b.zones[z].heat-12);
                else h.heat(h.district,-12,b.time);
                if(option!=2)reward(x,r,4);
            }
        }else if(option==0){
            if(r.resent==1){r.resent=0;trust(r,2,-4);lineKey=Key::VoReturn;}
            else if(r.witness==3){lineKey=Key::VoKnown;r.witness=2;trust(r,1,-7);}
            else{lineKey=topic(x,r);reward(x,r,8);}
        }else if(option==1){
            if(r.trust>=6||r.witness==2||b.path==1){
                lineKey=b.social.illStage?Key::VoSick:x.data().mind<35?Key::VoListen:Key::VoConfess;
                reward(x,r,9);if(r.witness==2&&r.trust>=t.rapport){r.witness=0;b.note(REPAIR,z);}
            }
        }else if(option==2){
            H ration=provision(x.bag);
            if(!ration)lineKey=Key::VoEmpty;
            else if(!t.safe&&(!r.favour||b.time-r.reward>=60)&&x.bag.take(ration)){
                reward(x,r,14,true);lineKey=Key::VoShare;b.note(CARE,z,2);
            }
        }else if(option==3||option==5){
            if(follower==p&&option==3){abandon(b);leave=true;lineKey=Key::VoReleased;}
            else if(t.allowFollowers&&!t.safe&&!follower&&r.trust>=(option==3?t.rapport:t.meeting)&&r.fear<45&&!r.resent){
                follower=p;escort=h.lastAlly=r.id;nextWalk=0;bait=option==5;departure=x.v;
                if(bait)r.lie=1;
                if(h.plan.id==r.id&&h.plan.status==1)h.plan.status=4;
                lineKey=bait?Key::VoBait:Key::VoFollow;leave=true;
            }
        }else if(option==4){
            if(h.plan.status==1&&h.plan.id==r.id){
                h.plan.status=4;datePed=0;lineKey=Key::VoReleased;
            }else if(t.allowMeeting&&!t.safe&&!r.resent&&h.plan.status!=1&&r.trust>=t.meeting&&r.fear<45){
                if(follower==p)abandon(b);
                b.life.appointment=0;b.life.trip=-1;b.history.dateType=0;b.history.meeting=0;
                auto& plan=h.plan;plan={};plan.id=r.id;plan.model=r.model;plan.appearance=r.face;plan.zone=z;
                plan.due=b.time+60;plan.expires=plan.due+90;plan.site=pos(p);plan.status=1;
                plan.hour=(game(0xC82CF208C2B19199)+1)%24;plan.minute=game(0x4E162231B823DBBF);
                datePed=p;nextDate=0;lineKey=Key::VoPlan;leave=true;b.note(PROMISE,z);
            }
        }else if(option==6){lineKey=Key::VoLeave;leave=true;}
        speakLine(x,p,lineKey,leave);
        if(!leave&&!w.speakBy&&lineKey!=Key::VoWait&&!r.resent&&lineKey!=Key::VoKnown){
            if(option==0&&expanded(x))moreNews(x,r);
            else if(option==0&&lineKey>=Key::VoRoad&&int(lineKey)<int(Key::VoRoad)+15)narrate(x,p,r,2);
            if(option==1)narrate(x,p,r,3);
        }
        return leave;
    }
    int waypoint{};H mapped{};
    void removePin(){
        if(waypoint&&game(0xCD82FA174080B3B1,waypoint)){
            U id=H(waypoint);game<void>(0xF2C3C9DA47AAA54A,&id);
        }
        waypoint=0;mapped=0;
    }
    void updatePin(const Context& x){
        const auto& m=x.book().social.plan;auto& t=x.c.mod;
        if(!t.allowMeeting||t.safe||m.status!=1||!t.enabledTalk||!region(m.site)){if(waypoint)removePin();return;}
        if(mapped==m.id&&waypoint&&game(0xCD82FA174080B3B1,waypoint))return;
        removePin();
        waypoint=game(0x554D9D53F696D002,1664425300,m.site.x,m.site.y,m.site.z);
        if(waypoint&&game(0xCD82FA174080B3B1,waypoint)){
            mapped=m.id;game<void>(0x74F74D3207ED525C,waypoint,hash("blip_ambient_companion"),1);
            game<void>(0x9CB1A1623062F402,waypoint,x.lang[Key::Appointment]);
        }else waypoint=0;
    }
    void advancePlan(const Context& x){
        auto& b=x.book();auto& t=x.c.mod;auto& plan=b.social.plan;
        if(!t.allowMeeting||t.safe||plan.status!=1)return;
        if(t.arm&&t.outbreak&&plan.zone==8&&b.life.quarantine>b.time){
            plan.status=4;datePed=0;x.tell(Key::Sanitary);changed=true;return;
        }
        auto r=b.social.find(plan.id);if(!r||r->resent==2){plan={};datePed=0;changed=true;return;}
        if(b.time>plan.expires){
            plan.status=3;
            if(plan.intent){r->promises=-1;trust(*r,-8);x.tell(Key::Missed);}
            else x.tell(Key::Gone);
            b.note(MEETING,plan.zone,-1);changed=true;datePed=0;return;
        }
        auto& l=b.life;
        if(l.appointment==plan.id&&l.trip>=0&&b.time>=plan.due-15){
            if(l.cancel==1||r->fear>62||r->resent){
                plan.status=4;datePed=0;changed=true;x.tell(Key::TripCancelled);return;
            }
            if(l.late){plan.due+=l.late;plan.expires+=l.late;l.late=0;changed=true;x.tell(Key::TripLate);return;}
        }
        if(b.time>=plan.due-15&&!plan.style){plan.style=1;changed=true;x.tell(Key::Reminder);}
        if(!citizen(datePed,x.me)||modelOf(datePed)!=plan.model||face(datePed,plan.model).id!=plan.id){
            datePed=0;
            if(distSq(x.v,plan.site)<sq(70.f)&&!r->nameSource&&plan.appearance){
                int match=0,count=0;
                scan(plan.site,46.f,[&](int p){
                    if(citizen(p,x.me)&&modelOf(p)==plan.model&&facePrint(p,plan.model)==plan.appearance){
                        auto& f=face(p,plan.model);
                        if(!f.id||f.id==plan.id){match=p;++count;}
                    }
                    return false;
                });
                if(count==1){datePed=match;face(datePed,plan.model).id=plan.id;}
            }
        }
        if(!datePed||b.time<plan.due-25||speaking==datePed)return;
        Vec v=pos(datePed);
        if(distSq(v,plan.site)>sq(110.f))return;
        if(distSq(v,plan.site)>sq(4.f)){
            auto q=plan.site;game<void>(0xD76B57B44F1E6F8B,datePed,q.x,q.y,q.z,1.3f,-1,0.f,1.f,0);
        }else if(b.time>=plan.due&&distSq(v,x.v)<sq(8.f)){
            plan.status=2;r->promises=std::max(1,r->promises+1);reward(x,*r,15);
            b.note(MEETING,plan.zone,1);look(datePed,x.me);
            bool visit=t.intimacy&&b.history.meeting==r->id&&b.history.dateType;
            if(visit&&b.history.dateType==1&&t.allowFollowers&&!follower&&r->fear<45&&!r->resent){
                follower=datePed;escort=b.social.lastAlly=r->id;nextWalk=0;bait=false;departure=x.v;
            }
            if(l.appointment==plan.id&&l.trip>=0&&t.intimacy){
                l.person(b.social,*r).lastTrip=l.trip;l.outing=b.time+120;outingAt=x.now+25000;
                if(!narrate(x,datePed,*r,tripTopic(l.trip),true))speakLine(x,datePed,Key::VoMeet);
            }else speakLine(x,datePed,visit?Key::VoZWait:Key::VoMeet);
            changed=true;
        }else{
            if(b.time>=plan.due)plan.intent=1;
            game<void>(0x919BE13EED931959,datePed,3300);
        }
    }
    void journeys(const Context& x){
        auto& b=x.book();auto& t=x.c.mod;
        if(!t.enabledTalk||t.safe)return;
        if(x.now>=nextDate){nextDate=x.now+2600;advancePlan(x);updatePin(x);}
        if(!follower||speaking==follower||x.now<nextWalk)return;
        nextWalk=x.now+1850;auto r=b.social.find(escort);
        if(!r||!citizen(follower,x.me)||modelOf(follower)!=r->model||face(follower,r->model).id!=escort||
            distSq(pos(follower),x.v)>sq(70.f)||!t.allowFollowers){
            abandon(b);x.tell(Key::CompanionGone);changed=true;return;
        }
        if(trail){
            auto f=b.history.find(trail);
            if(!f||!f->live()||!t.cases||!t.families||escort!=hiredFor){abandon(b);changed=true;return;}
        }
        float d=distSq(x.v,pos(follower));r->lastPlace=pos(follower);
        if(bait&&d<sq(6.f)&&distSq(x.v,departure)>sq(50.f)){
            speakLine(x,follower,Key::VoBetray);r->resent=1;trust(*r,-36,38);
            b.note(BETRAYED,x.zone());rumor(b,x.zone(),clothes,8);flee(follower,x.me,55.f);
            abandon(b);changed=true;return;
        }
        if(d<sq(6.f)){
            auto& m=b.life.person(b.social,*r);
            if(t.allies&&!trail&&((r->fear>65&&m.traits[COURAGE]<45)||r->resent||(b.history.stench>80&&m.traits[CAUTION]>75))){
                if(!narrate(x,follower,*r,31,true))speakLine(x,follower,Key::VoZLeave);
                abandon(b);changed=true;return;
            }
            if(t.intimacy&&b.life.appointment==r->id&&b.life.outing>b.time&&b.life.trip>=0&&x.now>=outingAt&&!toSpeak){
                int pick=b.life.trip;outingAt=x.now+65000;
                if((pick==1&&lastPose==hash("world_human_fishing"))||(pick==5&&byFire)||(pick==2&&horse)||
                   (pick==6&&(x.zone()==10||x.zone()==11))||(pick==7&&b.activity[CAMP]>b.social.plan.due)){
                    reward(x,*r,9);stress(b,x.c,-5);b.life.outing=0;b.note(MEETING,x.zone(),pick);
                }
                if(!narrate(x,follower,*r,tripTopic(pick),true))speakLine(x,follower,Key::VoFriend);
                nextScene=x.now+sec(t.pauseScene);changed=true;
            }else watchFriend(x,*r);
        }
        if(t.supporter&&t.allies&&t.director&&t.intimacy&&expanded(x)&&d<sq(3.5f)&&!bait&&!trail&&
            b.life.outing>b.time&&b.life.appointment==r->id&&x.now>=followNews&&!toSpeak&&pendingLine<0&&x.now>talkOpen){
            int activity=b.life.trip;
            if(activity>=0&&activity<8){
                narrate(x,follower,*r,tripTopic(activity),true);followNews=x.now+48000;
                if(t.gestures&&x.c.anim&&t.react&&!scenario(follower)&&!armModel(r->model)&&
                    ((activity==5&&byFire)||(activity==3)||(activity==7))){
                    H action=activity==5?hash("world_human_sit_ground_reading"):activity==7?hash("world_human_clipboard"):hash("world_human_stand_waiting");
                    game<void>(0x524B54361229154F,follower,action,6400,1,0,-1.f,0);nextWalk=x.now+6700;return;
                }
            }
        }
        if(d>sq(3.6f))game<void>(0x6A071245EB0D1882,follower,x.me,2800,2.1f,d>sq(10.f)?2.f:1.15f,0.f,0);
        else game<void>(0x919BE13EED931959,follower,2200);
    }
