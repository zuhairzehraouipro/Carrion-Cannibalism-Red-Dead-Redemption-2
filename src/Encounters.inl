// Extra conversations share a single immutable table. No audio clips preloaded.
    std::shared_ptr<std::vector<std::string>> lines;
    bool linesEnglish{};
    bool matches(const Options& cfg)const{return lines&&linesEnglish==(cfg.lang=="en");}
    int quote=-1,pendingLine=-1,reader{},color{},song=-1;
    int planning{},outing{},venue{},atHour{},card{},cardPick{};H invitation{};
    std::string answerText;
    U reminderAt{},outingAt{};
    bool loadLines(const fs::path& mod,bool english=false){
        auto data=readLimited(mod/L"dialogues"/(english?L"en.tsv":L"fr.tsv"),1024*1024);
        if(!english){
        auto chapter=readLimited(mod/L"dialogues"/L"lampe.tsv",64000);
        if(!data.empty()&&data.back()!='\n')data.push_back('\n');
        data+=chapter;
        auto replies=readLimited(mod/L"dialogues"/L"veilles.tsv",96000);
        if(!chapter.empty()&&!replies.empty()){
            if(data.back()!='\n')data.push_back('\n');
            data+=replies;
            auto inquest=readLimited(mod/L"dialogues"/L"enquete.tsv",32000);
            if(!inquest.empty()){
                if(data.back()!='\n')data.push_back('\n');
                data+=inquest;
            }
        }
        }
        auto cache=std::make_shared<std::vector<std::string>>();cache->reserve(2432);
        size_t start=0;
        while(start<data.size()){
            auto last=data.find('\n',start);if(last==std::string::npos)last=data.size();
            auto split=data.find('\t',start);
            if(split>=last||last-split>230||last-split<3||data.substr(start,split-start)!=std::to_string(cache->size()))return false;
            std::string s=trim(data.substr(split+1,last-split-1));
            if(s.empty()||!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0)||s.find_first_of("~%<>")!=std::string::npos||s.find('\0')!=std::string::npos)return false;
            cache->push_back(s);start=last+1;
        }
        if(cache->size()!=2432&&(english||(cache->size()!=2048&&cache->size()!=2112&&cache->size()!=2368)))return false;
        linesEnglish=english;lines=std::move(cache);return true;
    }
    bool hasLine(int i)const{return i>=0&&lines&&size_t(i)<lines->size();}
    const std::string& words(int i)const{return lines->at(size_t(i));}
    static void linkSocial(Story& b,Bond& who,Person& m){
        auto& h=b.social;auto& a=b.history;
        if(!m.town||who.resent==2)return;
        H kin=a.life(h,who).kin;
        for(auto& r:h.friends){
            if(!r.id||r.resent==2||!r.visits||r.id==who.id)continue;
            auto& o=b.life.person(h,r);if(m.town!=o.town)continue;
            bool exists=false;for(H i:m.ties)if(i==r.id)exists=true;
            if(exists)continue;
            bool family=kin&&kin==a.life(h,r).kin;
            // Anonymous local arcs are fictional. Never manufacture an enRAGE FamilyId.
            bool local=!who.nameSource&&!r.nameSource&&!kin&&!a.life(h,r).kin;
            bool couple=local&&m.voice>=0&&o.voice>=0&&(m.voice==0)!=(o.voice==0)&&!m.ties[0]&&!o.ties[0];
            int k=family?1+int((r.id^who.id)%2):couple?0:
                m.trade==o.trade?4:m.traits[TEMPER]+o.traits[TEMPER]>135?5:3;
            if(!m.ties[k]&&!o.ties[k]){m.ties[k]=r.id;o.ties[k]=who.id;}
        }
    }
    Person& meet(const Context& x,Bond& r,int p){
        auto& b=x.book();auto& m=b.life.person(b.social,r);
        if(m.voice<0)m.voice=(ped(p)&&game(0x6D9F5FAA7488BA46,p))?0:1+int(r.id%2);
        if(!m.town&&x.zone()){m.home=r.lastPlace;m.town=x.zone();}
        if(x.c.mod.families&&x.c.mod.intimacy)linkSocial(b,r,m);
        return m;
    }
    bool narrate(const Context& x,int p,Bond& r,int subject,bool show=false){
        auto& b=x.book();
        if(subject<0||subject>31||!x.c.mod.bank||!x.c.mod.intimacy||x.c.mod.safe||!matches(x.c))return false;
        auto& m=meet(x,r,p);auto& turns=m.turns[subject];
        int seed=int((r.id^(r.face>>8))%64)+m.traits[subject%8]+int(b.time/480%64)+x.zone()*5+int(hidden)*17;
        int n=subject*64+(seed+int(turns++)*19)%64;if(n==m.line)n=subject*64+((n+19)%64);
        m.lastKey=0;quote=pendingLine=m.line=n;reader=m.voice;color=int(r.id%32);actor=p;answerText.clear();
        speechMale=reader==0;changed=true;
        if(show)x.ui.message(words(n));return true;
    }
    bool chapterLine(const Context& x,int p,Bond& r,int cue,bool show=false){
        if(!x.c.mod.bank||!x.c.mod.intimacy||x.c.mod.safe||!matches(x.c)||cue<0||cue>=64||!hasLine(2048+cue))return false;
        auto& m=meet(x,r,p);m.lastKey=0;quote=pendingLine=m.line=2048+cue;
        reader=m.voice;actor=p;color=int(r.id%32);speechMale=reader==0;answerText.clear();changed=true;
        if(show)x.ui.message(words(quote));return true;
    }
    static int lampCue(Story& b,Bond& r,FileCase& f){
        auto& m=b.life.memory(b.history,f);
        bool spouse=m.spouse&&m.contacts[0]==r.id&&!r.nameSource;
        if(f.lead==EXPOSED)return r.resent?31:30;
        if(f.step==MOURNING||f.lead==HONEST)return 24+int((b.time/720)%4);
        if(f.lead==GATHERED||f.found)return 16+m.keepsake;
        if(m.lastTrip>=0&&m.lamp>0)return 56+m.lastTrip;
        if(spouse)return (r.trust>=18&&(r.promises>0||r.visits>=3)?0:2)+int(m.voice!=0);
        return (r.fear>40?6:r.trust>=26?5:r.visits>=2?4:7);
    }
    static int tripTopic(int choice){constexpr int topics[]={5,21,23,24,22,20,25,6};return topics[std::clamp(choice,0,7)];}
    void feedback(const Context& x,Key k){quote=pendingLine=-1;toSpeak=0;answer=k;answerText=x.lang[k];}
    void startPlan(const Context& x,Bond& r){
        auto& h=x.book().social;auto& t=x.c.mod;
        if(h.plan.status==1){feedback(x,Key::BusyVisit);return;}
        if(!t.allowMeeting||r.resent||r.fear>=45||r.trust<t.meeting){feedback(x,Key::VoWait);return;}
        planning=1;outing=venue=0;atHour=(std::clamp(game(0xC82CF208C2B19199),0,23)+2)%24;invitation=r.id;deadline=x.now+100000;
    }
    Vec destination(const Context& x,Person& m)const{
        if(venue==1)return m.home;
        if(venue==2)return x.book().pot;
        return pos(speaking);
    }
    bool choosePlan(const Context& x,Bond& r,int vertical,int horizontal,bool enter){
        auto& b=x.book();auto& h=b.social;auto& t=x.c.mod;
        if(!planning||r.id!=invitation||!t.allowMeeting||t.safe||h.plan.status==1||r.resent||r.fear>=45){planning=0;return false;}
        auto& m=meet(x,r,speaking);planning=1+(planning-1+4+vertical)%4;
        if(planning==1)outing=(outing+8+horizontal)%8;
        if(planning==2)venue=(venue+3+horizontal)%3;
        if(planning==3)atHour=(atHour+24+horizontal)%24;
        if(!enter)return false;
        if(planning!=4){++planning;return false;}
        auto v=destination(x,m);
        if(!region(v)||(venue==2&&v.x==0&&v.y==0)||distSq(v,pos(speaking))>sq(95.f)){x.tell(Key::FarVisit);planning=2;return false;}
        auto& l=b.life;int minutes=60*std::clamp(game(0xC82CF208C2B19199),0,23)+std::clamp(game(0x4E162231B823DBBF),0,59);
        int delta=60*atHour-minutes;if(delta<25)delta+=1440;
        if(follower==speaking)abandon(b);auto& plan=h.plan;plan={};
        plan.id=r.id;plan.model=r.model;plan.appearance=r.face;plan.site=v;plan.zone=district(v);
        plan.status=1;plan.hour=atHour;plan.due=b.time+delta;plan.expires=plan.due+90;
        l.appointment=r.id;l.trip=outing;l.late=b.chance(10+(100-m.traits[LOYALTY])/5)?15+int(b.rng%21):0;
        l.cancel=b.chance((m.traits[CAUTION]+r.fear)/15)?1:0;l.outing=0;
        b.history.dateType=outing?1:2;b.history.meeting=r.id;datePed=speaking;nextDate=0;planning=0;
        b.note(PROMISE,plan.zone);changed=true;removePin();speakLine(x,speaking,Key::VoPlan);
        return true;
    }
    bool longerTalk(const Context& x,Bond& r,int opt){
        auto& b=x.book();auto& t=x.c.mod;auto& a=b.history;
        auto& m=meet(x,r,speaking);
        if(subjectTab==5&&opt==6){startPlan(x,r);return false;}
        constexpr int options[][7]={{4,5,6,7,8,9,19},{10,11,12,13,15,16,17},{18,29,30,26,2,28,0},{20,21,22,23,24,25,3}};
        int n=options[std::clamp(subjectTab-3,0,3)][opt];
        auto f=inquiry(x,r);
        if(!f&&m.loss)f=a.find(m.loss);
        if(!f&&a.tracked)f=a.find(a.tracked);
        bool goodwill=!r.resent&&r.fear<50&&r.trust>=t.rapport;
        if((n==4&&r.visits<2)||(n==3&&!goodwill)||(n==5&&!goodwill)||(n==9&&m.traits[CAUTION]>r.trust+50)){
            feedback(x,Key::VoWait);return false;
        }
        if((n==8||(n>=10&&n<=17))&&(!t.memory||!t.cases||!f)){
            feedback(x,Key::NoTrail);return false;
        }
        if(n==18&&(!t.press||!a.copies)){feedback(x,Key::PressEmpty);return false;}
        if(n==30&&a.notoriety[x.zone()]<12){feedback(x,Key::NoTrail);return false;}
        if(r.resent&&n!=7&&n!=12&&n!=13&&n!=15)n=31;
        if(n==7){
            if(!r.resent&&r.trust>=0&&!r.witness&&r.promises>=0){feedback(x,Key::AlreadyHelped);return false;}
            if(b.time-m.lastAid<180){feedback(x,Key::AlreadyHelped);return false;}
            m.lastAid=b.time;
            if(m.traits[KINDNESS]+r.trust>m.traits[CAUTION]/2&&r.resent!=2){
                r.resent=0;r.promises=0;trust(r,6,-14);b.note(REPAIR,x.zone());
            }else n=31;
        }else if(n==8&&f){if(b.time-m.lastAid>=360){reward(x,r,9);m.lastAid=b.time;stress(b,x.c,-4);}}
        else if(n==6&&goodwill&&m.jobAt<=b.time){m.jobAt=b.time+720;m.promise=1;x.tell(Key::WorkHelp);}
        else if(n==12&&f){
            if(f->lead!=FALSEHOOD&&f->lead!=EXPOSED&&!f->lie){feedback(x,Key::NoTrail);return false;}
            if(f->lead==FALSEHOOD&&m.traits[CURIOSITY]+m.traits[MEMORY]>85){
                f->lead=EXPOSED;f->evidence=std::min(100,f->evidence+18);r.resent=1;trust(r,-14,10);
                issue(b,t,*f,CORRECTION,f->town);
            }
        }else if(n==13&&f){
            if(!f->live()||!t.police){feedback(x,Key::NoAction);return false;}
            auto& loss=b.life.memory(a,*f);
            if(loss.scandal){feedback(x,Key::AlreadyHelped);return false;}
            loss.scandal=1;f->evidence=std::min(100,f->evidence+38);f->updated=b.time;
            attachWitness(*f,r.id);testify(b,r.id,true,false);trust(r,-15,22);stress(b,x.c,-5);
            a.burden=std::max(0,a.burden-8);r.resent=m.traits[LOYALTY]>45?1:0;
        }else if(n==15&&f&&f->live()&&t.police){
            auto& loss=b.life.memory(a,*f);
            if(!loss.reported){
                loss.reported=b.time+1;f->evidence=std::min(100,f->evidence+(m.traits[MEMORY]/10+3));
                issue(b,t,*f,TESTIMONY,f->town);
            }
        }else if(n==19){
            int motif=m.tune;int sex=m.voice>0;
            if(f){auto& loss=b.life.memory(a,*f);motif=loss.tune;sex=loss.voice>0;}
            song=motif+8*sex;reward(x,r,5);
        }else if(n==4||n==2||n==5||n==3||n==29){
            reward(x,r,4+m.traits[KINDNESS]/25+(n==29?m.traits[FAITH]/24:0));
        }else if(n==24&&goodwill){
            b.chance(50);card=2+int(b.rng%11);cardPick=0;
        }
        if(f&&n==13&&chapterLine(x,speaking,r,54+int(r.resent!=0)))return false;
        if(f&&n==15&&chapterLine(x,speaking,r,48+int((f->id+H(f->reports))%6)))return false;
        if(f&&n==12&&chapterLine(x,speaking,r,30+int(r.resent!=0)))return false;
        if(f&&n==8&&chapterLine(x,speaking,r,24+int(f->id%4)))return false;
        if(n==6&&detail(x,speaking,&r,12))return false;
        if(!narrate(x,speaking,r,n))speakLine(x,speaking,n==31?Key::VoStall:n==8?Key::VoZGrief:n==30?Key::VoZLegend:Key::VoListen,false);
        return false;
    }
    void cards(const Context& x,Bond& r){
        auto& b=x.book();b.chance(50);int nextCard=1+int(b.rng%13);
        bool won=cardPick?nextCard>card:nextCard<card;
        if(won)reward(x,r,6);
        answerText=x.lang.format(nextCard==card?Key::DrawCard:won?Key::WonCard:Key::LostCard,nextCard);
        quote=-1;card=0;changed=true;
    }
