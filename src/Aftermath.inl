// Pure story simulation. Town 0 is open country, not a single town spanning the map.
inline int nearestPost(Vec v,bool wired,int omit=-1){
    float best=1.e12f;int result=0;
    for(int i=1;i<19;++i){
        auto& m=towns[i];if(i==omit||(wired&&!m.wired))continue;
        float d=sq(m.x-v.x)+sq(m.y-v.y);
        if(d<best){best=d;result=i;}
    }
    return result;
}
inline int disposition(const Bond& r){
    H seed=r.face?r.face:r.model;
    return int(((seed*2654435761u)^(r.id*3511u))>>30);
}
inline int relationship(const Bond& r,const Tuning& t){
    return r.resent==2?5:r.resent||r.fear>64||r.trust<0?0:
        r.trust>=t.confide?4:r.trust>=t.rapport?3:r.visits?2:1;
}
inline void stress(Story& b,const Options& c,int points){
    if(!c.psyche||!c.mod.stress)return;
    auto& a=b.history;
    a.panic=std::clamp(a.panic+points,0,100);
    if(points>0)a.lastPanic=b.time;
}
inline int legendOf(int town);
inline void holdMemory(Story&,FileCase&,const Options&);
inline FileCase* sameCase(Story& b,int slot){
    if(slot<0||slot>=96)return nullptr;
    auto& r=b.victims[slot];
    for(auto& f:b.history.files)if(f.id&&f.slot==slot&&r.death==f.death&&r.when==f.when&&r.model==f.model)return &f;
    return nullptr;
}
inline FileCase* openCase(Story& b,const Options& c,int slot,H who=0,bool restore=false){
    auto& t=c.mod;if(!t.memory||!t.cases||slot<0||slot>=96)return nullptr;
    auto& r=b.victims[slot];if(!r.model||!region(r.where))return nullptr;
    auto& a=b.history;
    if(auto f=sameCase(b,slot)){f->site=r.where;if(who)f->subject=who;return f;}
    auto& f=a.files[a.cursor];
    if(f.id&&f.id==a.tracked)a.tracked=0;
    if(f.id&&f.id==a.memory)a.memory=0;
    a.cursor=(a.cursor+1)%48;a.count=std::min(48,a.count+1);
    f={};if(!++a.serial)++a.serial;f.id=a.serial;
    f.model=r.model;f.death=r.death;f.slot=slot;f.when=r.when;f.outfit=r.outfit;
    f.site=r.where;f.source=r.origin;f.town=f.source?f.source:nearestPost(f.site,false);
    f.subject=who;f.family=r.kin;std::memcpy(f.name,r.name,56);
    f.due=r.when+60*t.lostHours*(who?1:r.known?2:3)/2;
    f.updated=r.when;f.signal=r.saw>0;
    holdMemory(b,f,c);
    if(!restore){
        stress(b,c,who?18:7);a.memory=f.id;
        if(t.stress&&c.psyche)a.burden=std::min(100,a.burden+(who?19:6));
    }
    return &f;
}
inline int reconcileHistory(Story& b,const Options& c){
    auto& a=b.history;auto& diary=b.diary;auto& t=c.mod;
    if(diary.reconciled||!t.reconcile||t.safe||!t.memory||!t.cases)return 0;
    diary.reconciled=1;
    // Keep active investigations, decisions and their original identifiers.
    // Backfill only recorded body interactions, never reclassify unrelated deaths.
    int slots[48]{},n=0;
    for(int age=1;age<=std::min(b.total,96)&&n+a.count<48;++age){
        int i=(96+b.nextVictim-age)%96;auto& v=b.victims[i];
        if(!v.bits||!v.model||!region(v.where)||v.when<0||b.time<v.when||b.time-v.when>=1440*t.retention||sameCase(b,i))continue;
        slots[n++]=i;
    }
    for(int k=n-1;k>=0;--k){
        auto f=openCase(b,c,slots[k],0,true);
        if(!f)continue;
        // Recovered records are staggered so one load cannot flood the press.
        f->due=std::max(f->due,b.time+30*(n-k));
        ++diary.backfilled;
    }
    return diary.backfilled;
}
inline void restoreHistory(Story& b,const Options& c){
    auto& a=b.history;if(!c.mod.cases||!c.mod.memory||a.serial||!b.total)return;
    for(int n=std::min(b.total,12);n>0;--n){
        int i=(96+b.nextVictim-n)%96;auto& r=b.victims[i];
        if(r.bits&&b.time-r.when<1440*c.mod.retention)openCase(b,c,i,0,true);
    }
}
inline void attachWitness(FileCase& f,H id){
    if(!id)return;
    for(auto& j:f.testifiers){if(j==id)return;if(!j){j=id;return;}}
}
inline void testify(Story& b,H id,bool spoke,bool maskedAt){
    if(!id)return;
    for(int i=0;i<b.history.count;++i){
        auto& f=*b.history.nth(i);
        for(auto& j:f.testifiers)if(j==id){
            j=0;if(spoke){
                f.reports=std::min(4,f.reports+1);f.due=std::min(f.due,b.time);
                f.evidence=std::min(100,f.evidence+(maskedAt?12:32));f.updated=b.time;
            }else f.settled=std::min(4,f.settled+1);
            return;
        }
    }
}
inline int decayStage(const FileCase& f,const Story& b){
    auto age=b.time-f.when;
    if(b.life.damp>50&&b.social.weather>=0)age+=age/4;
    if(b.social.weather==1)age+=age/2;else if(b.social.weather<0)age/=2;
    return age>=2160?3:age>=480?2:age>=100?1:0;
}
inline void issue(Story& b,const Tuning& t,FileCase& f,int kind,int city){
    if(t.press)b.history.publish(b.time,kind,&f,city,f.reports);
}
inline void escalate(Story& b,FileCase& f,int points){
    int& heat=b.history.notoriety[f.town];heat=std::min(100,heat+points);
}
#include "Bloodlines.inl"
inline bool updateCase(Story& b,const Options& c,FileCase& f){
    const auto& t=c.mod;auto& a=b.history;const Minute now=b.time;
    if(!f.id||!t.cases||!t.memory)return false;
    bool changed=false;auto& r=b.victims[f.slot];
    bool tied=r.model==f.model&&r.death==f.death&&r.when==f.when;
    if(tied){f.site=r.where;f.signal|=int(r.saw>0);}
    if(t.decay)f.decay=std::max(f.decay,decayStage(f,b));
    auto& loss=b.life.memory(a,f);
    if(f.step==DORMANT&&t.police&&!loss.reopened&&((tied&&r.found==1&&!f.found)||(f.reports&&f.updated>f.when+1440*t.retention))){
        f.step=QUESTIONING;loss.reopened=now;f.opened=now;f.updated=now;
        f.evidence=std::min(100,f.evidence+18);issue(b,t,f,REOPENED,f.town);changed=true;
    }
    if(tied&&r.found==1&&!f.found){
        f.found=1;f.due=std::min(now,f.due);
        f.evidence=std::min(100,f.evidence+std::max(9,34-7*f.decay)+7*int(r.bits!=0));
        f.updated=now;changed=true;
        if(f.lead==FALSEHOOD){
            f.lead=EXPOSED;f.evidence=std::min(100,f.evidence+22);
            if(auto p=b.social.find(f.caller)){p->resent=1;p->trust=std::max(-100,p->trust-32);}
            issue(b,t,f,CORRECTION,f.town);escalate(b,f,15);
        }
    }
    if(f.step==MOURNING)return changed;
    if(loss.reopened?now-loss.reopened>10080:now-f.when>1440*t.retention){
        if(f.step!=DORMANT){
            if(f.step!=WAITING)issue(b,t,f,CLOSED,f.town);
            f.step=DORMANT;if(a.tracked==f.id)a.tracked=0;return true;
        }
        return changed;
    }
    if(f.step==WAITING&&now>=f.due){
        f.step=POSTED;f.opened=now;f.next=now+60;f.updated=now;changed=true;
        escalate(b,f,6+int(f.subject!=0)*6+(f.signal&&f.reports?3:0));
    }
    if(!f.live())return changed;
    if(t.families&&loss.relatives){int last=loss.vigil;informFamily(b,f,loss);if(last!=loss.vigil)changed=true;}
    if(t.police&&f.found&&!(f.ink&32)&&now-f.updated>=360){
        f.ink|=32;f.evidence=std::min(100,f.evidence+7+3*f.reports);
        issue(b,t,f,INQUEST,f.town);changed=true;
    }
    if(t.families&&!f.found&&loss.relatives&&!(f.ink&64)&&now-f.opened>=720){
        f.ink|=64;issue(b,t,f,REWARDPOST,f.town);changed=true;
    }
    if(t.police&&f.reports==1&&f.evidence<24&&!f.found&&!(f.ink&128)&&now-f.opened>=2160){
        f.ink|=128;issue(b,t,f,MISTAKE,f.town);changed=true;
    }
    if(circulate(b,t,f,loss))changed=true;
    if(t.police&&t.parties&&f.step==POSTED&&now>=f.next){
        f.step=HUNTING;f.next=now+180;changed=true;
        issue(b,t,f,SEARCH,f.town);
    }
    if(t.police&&f.evidence>=30&&f.step!=QUESTIONING){
        f.step=QUESTIONING;escalate(b,f,12);
        // Suspicion is local. No native crime or forced bounty from a newspaper.
        if(f.reports)rumor(b,f.town,f.outfit,std::min(18,5+f.reports*4));
        changed=true;
    }
    if(now-f.opened>=t.edition*60){
        if(!(f.ink&1)){f.ink|=1;issue(b,t,f,f.found?RECOVERED:MISSING,f.town);if(f.found)f.ink|=2;changed=true;}
        if(f.found&&!(f.ink&2)){f.ink|=2;issue(b,t,f,RECOVERED,f.town);changed=true;}
        if(f.reports&&t.police&&!(f.ink&4)){f.ink|=4;issue(b,t,f,TESTIMONY,f.town);changed=true;}
        if(t.police&&!(f.ink&8)&&towns[f.town].wired&&(f.reports||f.found)&&now-f.opened>=60*(t.edition+t.rumor)){
            int dest=nearestPost(f.site,true,f.town);f.ink|=8;f.publicity=dest;
            a.notoriety[dest]=std::min(100,a.notoriety[dest]+7);
            issue(b,t,f,WIRE,dest);changed=true;
        }
        if(!(f.ink&16)&&a.notoriety[f.town]>=34){f.ink|=16;issue(b,t,f,LEGEND,f.town);changed=true;}
    }
    return changed;
}
inline void advanceBody(Story& b,const Options& c){
    auto& a=b.history;auto& t=c.mod;
    if(c.psyche&&t.stress){
        if(b.time-a.lastPanic>=60)stress(b,c,-(b.social.rest>50?4:2));
        if(b.time%360==0&&b.time-b.lastHuman>360)a.burden=std::max(0,a.burden-4);
    }
    if(t.care&&t.gut){
        if(a.digestion>=72&&b.time>=a.gutAt){
            a.gutAt=b.time+180;a.painUntil=b.time+25;a.cramps=std::min(999,a.cramps+1);
            b.malaise=std::max(b.malaise,a.painUntil);b.social.water=std::max(0,b.social.water-6);
            stress(b,c,4);
        }
        a.digestion=std::max(0,a.digestion-(b.social.water>35?12:6));
    }
    if(t.decay&&t.care){
        a.stench=std::clamp(a.stench+(b.bloody?5:-6)+(b.social.hygiene<25?5:0),0,100);
    }
    if(b.time%360==0)for(auto& n:a.notoriety)n=std::max(0,n-2);
    if(t.arm&&t.outbreak&&a.epidemic&&b.time>=a.epidemicEnd){
        a.epidemicEnd=b.time+480;
        if(--a.epidemic==0&&t.press)a.publish(b.time,QUIET,nullptr,8);
    }
}
inline bool readyDream(Story& b,const Options& c,const State& s){
    auto& t=c.mod;auto& a=b.history;auto slept=b.activity[SLEEP];
    if(!slept||slept==a.lastSleep)return false;
    a.lastSleep=slept;
    if(!t.dreams||!t.stress||!c.psyche||t.safe||t.comfort==2||a.night||b.time<a.nextDream||
       (!b.total&&!b.meals&&!b.social.deadFriend)||(s.mind>t.haunt&&a.burden<45)||!b.chance(t.dreamChance))return false;
    a.sleepCase=a.memory?a.memory:(a.count?a.nth(0)->id:0);
    a.night=b.social.deadFriend?3:a.lieCount||a.burden>=45?2:1;
    a.dreamStep=a.dreamChoice=0;a.nextDream=b.time+1080;return true;
}
inline bool dreamTurn(Story& b,State& s,const Options& c,int choice,int z){
    auto& a=b.history;if(!a.night||choice<0||choice>2)return false;
    if(a.dreamStep==0){a.dreamChoice=choice;a.dreamStep=1;return false;}
    bool rest=choice==0,face=choice==1;
    if(rest){stress(b,c,-16);b.social.rest=std::min(100,b.social.rest+10);recover(s,b,c,3,z);}
    if(face){
        a.burden=std::max(0,a.burden-12);stress(b,c,-6);recover(s,b,c,a.dreamChoice==1?7:4,z);
        if(auto f=a.find(a.sleepCase);f&&f->live()&&c.mod.cases&&!a.tracked)a.tracked=f->id;
    }
    if(choice==2){stress(b,c,5);b.social.rest=std::min(100,b.social.rest+18);}
    a.nightCount=std::min(1000000,a.nightCount+1);a.night=a.dreamStep=a.dreamChoice=0;return true;
}
