    U readyHint{};
    void notePatient(const Context& x,int p,H m){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;
        if(!t.outbreak||!t.arm||t.safe)return;
        if(b.time-a.lastSick>=60){
            a.lastSick=b.time;if(!a.epidemic&&t.press)a.publish(b.time,OUTBREAK,nullptr,8);
            a.epidemic=std::min(3,a.epidemic+1);a.epidemicEnd=b.time+480;changed=true;
            if(a.epidemic==3&&b.life.quarantine<=b.time){
                b.life.quarantine=b.time+720;if(t.press)a.publish(b.time,SANITARY,nullptr,8);
                if(p&&t.react&&!scenario(p)&&editable(p)&&!face(p,m).grave)flee(p,x.me,24.f);
                x.tell(Key::Sanitary);return;
            }
            if(a.epidemic==2&&p&&t.react&&editable(p)&&!scenario(p)&&!face(p,m).grave){
                game<void>(0x524B54361229154F,p,hash("world_human_vomit_kneel"),4200,1,0,0.f,0);
            }
        }
        if(!p||!t.enabledTalk||!t.intimacy||!t.care||x.now<aidUntil||speaking||toSpeak)return;
        patient=p;patientModel=m;aidUntil=x.now+65000;speakLine(x,p,Key::VoZPatient);
        nextScene=x.now+sec(t.pauseScene);
    }
    void patrol(const Context& x,FileCase& f,int p){
        auto& a=x.book().history;auto& t=x.c.mod;auto d=distSq(x.v,f.site);
        if(t.parties&&t.police&&f.step==HUNTING&&!f.found&&!f.searched&&d<sq(38.f)&&x.now>=patrolAt&&
           !armModel(modelOf(p))&&!scenario(p)&&distSq(pos(p),f.site)<sq(30.f)){
            patrolAt=x.now+60000;f.searched=1;
            Vec v=f.site;game<void>(0xD76B57B44F1E6F8B,p,v.x,v.y,v.z,1.05f,6000,0.f,1.f,0);
            speakLine(x,p,f.decay>=2?Key::VoZFlies:Key::VoZSearch2);changed=true;
        }else if(t.police&&f.step==QUESTIONING&&x.book().time-f.lastAsked>=360&&f.reports){
            H faction=game<H>(0x7DBDD04862D95F04,p);
            if(faction!=hash("rel_cop")&&faction!=hash("rel_law"))return;
            if(hidden||(!f.outfit&&f.reports<2)||(f.outfit!=clothes&&f.reports<2))return;
            f.lastAsked=x.book().time;look(p,x.me);speakLine(x,p,Key::VoZReport);changed=true;
            a.memory=f.id;stress(x.book(),x.c,7);
        }
    }
    void scenes(const Context& x,People& people){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;
        if(t.safe||!t.memory||!t.cases||!t.director||!t.react||x.now<nextScene||
            speaking||toSpeak||direct||game(0x4859F1FC66A6278E,x.me,0))return;
        int p=interlocutor;if(!p||p==follower||p==datePed||!citizen(p,x.me)||!sight(p,x.me)||
           distSq(x.v,pos(p))>sq(11.f)||armModel(modelOf(p)))return;
        auto& w=face(p,modelOf(p));if(w.speakBy||w.saw||w.react>x.now)return;
        // An ambiguous model must never grant kinship. It can still carry neutral local news.
        if(!t.enabledTalk||!t.intimacy)return;
        if(t.intimacy&&t.enabledTalk){
            if(auto r=b.social.find(w.id);r&&r->resent!=2){
                auto& q=b.life.person(b.social,*r);
                if(t.families&&q.loss&&q.grieving>b.time&&b.time>=q.revisit){
                    if(auto f=a.find(q.loss)){
                        q.revisit=b.time+720;assignCaller(b,*f,*r);look(p,x.me);
                        petitioner=candidate=p;petitionerModel=w.model;offeredUntil=x.now+26000;speakingCase=f->id;
                        int k=f->lead==EXPOSED?12:f->found||f->step==MOURNING?8:f->kinship?16:17;
                        if(!chapterLine(x,p,*r,lampCue(b,*r,*f),true)&&!narrate(x,p,*r,k,true))speakLine(x,p,f->kinship?Key::VoZFamily:Key::VoZWork);
                        nextScene=x.now+sec(t.pauseScene);changed=true;return;
                    }
                }
                if(t.allies&&r->trust>=t.confide&&b.time-q.lastAid>1440&&b.time-r->reward>240&&!r->resent&&r->fear<32){
                    q.lastAid=b.time;look(p,x.me);
                    if(t.care&&b.social.sips<3&&!b.social.dirtyWater&&q.traits[KINDNESS]>=50){
                        ++b.social.sips;recover(x.data(),b,x.c,4,x.zone());x.tell(Key::GiftWater);
                    }
                    if(!narrate(x,p,*r,1,true))speakLine(x,p,Key::VoFriend);
                    nextScene=x.now+sec(t.pauseScene);changed=true;return;
                }
            }
        }
        int hour=game(0xC82CF208C2B19199);
        if(t.ambience&&t.families&&t.enabledTalk&&t.intimacy&&x.zone()&&(hour>=18||hour<2)){
            for(int i=0;i<a.count;++i){
                auto& f=*a.nth(i);if(f.town!=x.zone()||f.step==WAITING||(w.id&&f.subject==w.id))continue;
                auto& loss=b.life.memory(a,f);
                if(loss.airPlayed||b.time-f.when<1440||(loss.voice<0&&!f.met))continue;
                auto& r=identify(x,w);
                int melody=loss.spouse?32+int(loss.voice>0):f.town==1?36:34+int(f.id%6);
                if(!(loss.voice>=0&&chapterLine(x,p,r,melody,true))&&!narrate(x,p,r,19,true))speakLine(x,p,Key::VoZPast);
                song=loss.tune+(loss.voice>0?8:0);loss.airPlayed=1;a.memory=f.id;nextScene=x.now+sec(t.pauseScene);
                changed=true;return;
            }
        }
        for(int i=0;i<a.count;++i){
            auto& f=*a.nth(i);if(!f.live()||(!townsfolk(x,f)&&distSq(x.v,f.site)>sq(38.f)))continue;
            if((!t.compat||!people.get(w.model,x.zone()))&&(!w.id||w.id!=f.subject))patrol(x,f,p);
            if(toSpeak||pendingLine>=0)break;
            if(t.families&&t.enabledTalk&&t.intimacy&&x.zone()==f.town&&!f.met&&!f.caller&&(!expanded(x)||!t.requesters)&&
               f.lead==NONE&&distantEnough(b,f)){
                auto& r=identify(x,w);matchKin(b,r,people,x.zone());
                if(r.resent||r.witness||r.id==f.subject||r.fear>40)continue;
                assignCaller(b,f,r);f.met=1;f.lastAsked=b.time;
                if(!detail(x,p,&r,f.kinship?7:8,true))speakLine(x,p,f.kinship?Key::VoZFamily:Key::VoZWork);
                gesture(x,p,1);
                petitioner=candidate=p;petitionerModel=w.model;offeredUntil=x.now+34000;look(p,x.me);changed=true;break;
            }
        }
        if(!toSpeak&&pendingLine<0&&a.notoriety[x.zone()]>=12&&b.time-a.lastVisit>=240){
            a.lastVisit=b.time;auto k=localTale(b,x.zone());if(k!=Key::NoTrail)speakLine(x,p,k);
        }
        if(toSpeak||pendingLine>=0)nextScene=x.now+sec(t.pauseScene);
    }
    static bool distantEnough(const Story& b,const FileCase& f){return b.time-f.lastAsked>=120;}
    static bool closeHome(Story& b,FileCase& f,Vec point){
        auto r=b.social.find(f.subject);
        if(!r||b.life.memory(b.history,f).strength<18)return false;
        return distSq(point,b.life.person(b.social,*r).home)<sq(15.f);
    }
    void timeline(const Context& x,bool quiet){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;
        if(x.now<sceneCheck)return;
        sceneCheck=x.now+1100;bool newCase=false;
        if(t.memory&&t.cases){
            for(auto& f:a.files){
                if(!f.id)continue;int old=f.step;
                if(updateCase(b,x.c,f)){changed=true;if(old==WAITING&&f.live())newCase=true;}
            }
        }
        if(quiet||t.safe)return;
        if(patient&&(x.now>aidUntil||!citizen(patient,x.me)||modelOf(patient)!=patientModel)){patient=0;aidUntil=0;}
        if(newCase&&x.now>=lastNotice){lastNotice=x.now+45000;x.tell(Key::CaseNew);}
        if(readyHint&&x.now>=readyHint){readyHint=0;if(t.families&&t.intimacy&&t.tips&&t.enabledTalk)x.tell(Key::InquestHint);}
        else if(newCase&&!readyHint)readyHint=x.now+7400;
        if(t.gut&&t.care&&a.cramps>groans){
            groans=a.cramps;
            if(b.time<a.painUntil){x.tell(Key::Cramps);changed=true;}
        }
        if(readyDream(b,x.c,x.data())){x.tell(Key::DreamReady);changed=true;}
        if(x.now>=reportAt){reportAt=x.now+3300;updateCasePin(x);}
        returnTrip(x);
        if(!t.memory||!t.cases||!t.stress||!x.c.psyche||!t.illusions||!x.c.echoes||t.comfort==2||
           !t.director||b.hourly>=t.cap||b.tier<1||inner!=Key::Total)return;
        bool close=false;
        for(int i=0;i<a.count;++i){
            auto& f=*a.nth(i);if(b.time-f.when<80||b.time-f.when>t.retention*1440||(distSq(x.v,f.site)>sq(float(t.trace))&&!closeHome(b,f,x.v)))continue;
            close=true;
            if(!inPlace&&b.time-a.lastOmen>=180&&x.now>=cueAt&&x.now>=nextScene){
                echoCase=a.memory=f.id;a.lastOmen=b.time;cueAt=x.now+90000;
                inner=f.lead==FALSEHOOD?Key::VoZGhostI:f.subject?Key::VoZGhostC:f.ink?Key::VoZGhostF:Key::VoZGhostE;
                stress(b,x.c,8);++b.hourly;changed=true;
            }
            break;
        }
        inPlace=close;
    }
