// Ambient invitations, branching vignettes and their correspondence.
    int streetTarget{},invited{},storyArea=-1,banner=-1,caption=-1,accent=-1,playedLines{},failedLines{};
    H invitedModel{},captionModel{};
    U streetAt{},bannerEnd{},captionEnd{},inviteEnd{},talkOpen{},gestureEnd{},cueHold{},lastNews{};
    int gesturing{},captionPed{},lastTown=-1; H gestureModel{};
    unsigned voiceLog{};int lastResult{},lastTheme=-1;
    static constexpr int areaBase(int z){return 2112+z*8;}
    static constexpr int sceneBase(int category){return 2264+category*8;}
    static int scriptLine(int z,const Dispatch& d){
        return areaBase(z)+(d.step==4?5+d.choice:d.step==3?3+d.choice:d.step==2?1+d.stance:0);
    }
    bool expanded(const Context& x)const{
        auto& t=x.c.mod;
        return t.bank&&t.intimacy&&t.enabledTalk&&!t.safe&&matches(x.c)&&hasLine(2367);
    }
    bool stories(const Context& x)const{return expanded(x)&&x.c.mod.serials;}
    void clearStreet(){
        streetTarget=invited=captionPed=gesturing=besides=0;noticeUntil=0;speakingCase=0;inviteEnd=bannerEnd=captionEnd=gestureEnd=0;
        banner=caption=accent=storyArea=-1;lastTown=-1;
    }
    void subtitle(const Context& x,int p,int line){
        caption=line;captionPed=p;captionModel=p&&ped(p)?modelOf(p):0;
        captionEnd=x.now+U(std::clamp(int(words(line).size())*64+650,3900,9500));
    }
    bool liveLine(const Context& x,int p,Bond* bond,int n,bool show){
        if(!expanded(x)||n<0||!hasLine(n)||!ped(p))return false;
        auto& b=x.book();
        reader=game(0x6D9F5FAA7488BA46,p)?0:1+int(modelOf(p)%2);
        if(bond){
            auto& m=meet(x,*bond,p);reader=m.voice;
            m.lastKey=0;m.line=n;color=int(bond->id%32);
        }else color=int(modelOf(p)%32);
        quote=pendingLine=n;toSpeak=0;actor=p;speechMale=reader==0;answerText.clear();
        b.diary.remember(n);changed=true;
        if(show)subtitle(x,p,n);
        return true;
    }
    int variant(Story& b,int base,H who)const{
        int roll=int((b.diary.serial*5u+who*7u+H(b.time/13))%8);
        for(int i=0;i<8;++i){
            int k=base+(roll+3*i)%8;
            if(!b.diary.heard(k))return k;
        }
        // The entire set has just played. Select the least recently heard.
        for(int i=0;i<16;++i){
            int k=b.diary.recent[(b.diary.index+i)%16];if(k>=base&&k<base+8)return k;
        }
        return base+roll;
    }
    bool detail(const Context& x,int p,Bond* r,int flavor,bool show=false){
        if(!expanded(x)||flavor<0||flavor>12)return false;
        return liveLine(x,p,r,variant(x.book(),sceneBase(flavor),r?r->id:H(p)),show);
    }
    int contextGroup(const Context& x,Bond* r,bool outdoors){
        auto& b=x.book();auto& t=x.c.mod;int z=x.zone();
        if(r&&(r->resent||r->fear>58||r->promises<0))return 6;
        if(r&&r->witness)return 0;
        if(r&&t.families&&b.life.person(b.social,*r).grieving>b.time)return 7;
        if(t.care&&(b.social.illStage>0||b.history.painUntil>b.time))return 2;
        if(t.care&&(b.history.stench>=55||b.social.hygiene<22||b.life.mud>75))return 3;
        if(t.memory&&t.cases)for(auto& file:b.history.files)if(file.live()&&file.town==z&&!file.found)return 8;
        if(r&&r->trust>=t.rapport&&x.data().mind<40)return 1;
        if(byFire||(!z&&outdoors))return 9;
        if(r&&r->trust>=t.rapport)return 11;
        int hour=game(0xC82CF208C2B19199);return hour<6||hour>=19?5:4;
    }
    bool townReady(const Context& x,int z)const{
        if(!stories(x)||z<0||z>18)return false;
        auto& d=x.book().diary.pages[z];
        return d.step<3||(d.step==3&&x.book().time>=d.due);
    }
    bool offered(const Context& x,int p)const{
        return p&&p==invited&&x.now<inviteEnd&&ped(p)&&modelOf(p)==invitedModel&&
            distSq(x.v,pos(p))<=sq(8.f)&&game(0xFCDFF7B72D23A1AC,x.me,p,17);
    }
    void gesture(const Context& x,int p,int role){
        // Bounded ambient scenarios own their props. No actor is pinned, cloned or cleared.
        if(!x.c.anim||!x.c.mod.gestures||x.c.mod.safe||!x.c.mod.react||!p||p==follower||p==datePed||
           p==patient||!citizen(p,x.me)||scenario(p)||armModel(modelOf(p))||
           game(0x729072355FA39EC9,p)||game(0x138190F64DB4BBD1,p))return;
        if(x.now<gestureEnd)return;
        H type=role==1?hash("world_human_clipboard"):role==2?hash("world_human_stare_stoic"):hash("world_human_stand_waiting");
        int ms=role==1?6900:4300;gesturing=p;gestureModel=modelOf(p);gestureEnd=x.now+U(ms)+350;
        game<void>(0x524B54361229154F,p,type,ms,1,0,-1.f,0);
        look(p,x.me);
    }
    void visitTown(const Context& x){
        if(!stories(x)||lastTown==x.zone())return;
        auto& b=x.book();int z=x.zone();lastTown=z;
        if(z==0&&x.now<lastNews)return;
        auto& d=b.diary.pages[z];
        banner=z;bannerEnd=x.now+5550;
        streetAt=std::max(x.now+1700,std::min(streetAt,x.now+8500));
        if((!b.diary.arrivals[z]||townReady(x,z))&&x.now>=cueHold&&x.c.mod.director){
            accent=z;cueHold=x.now+32000;
        }
        ++b.diary.arrivals[z];lastNews=x.now+40000;
        retryCaller=x.now+14000;
        if(x.c.mod.verbosity)x.log.write("Arrival | area=%d chapter=%d visits=%u",z,d.step,b.diary.arrivals[z]);
        // Normal autosave handles arrivals. Only dialogue choices force an immediate write.
    }
    void hearStreet(const Context& x){
        auto& t=x.c.mod;auto& b=x.book();
        if(!expanded(x)||!t.streets||!t.director||x.now<streetAt||speaking||direct||toSpeak||pendingLine>=0||
           x.now<captionEnd||x.now<talkOpen||game(0x936F967D4BE1CE9D,x.player)||game(0x4859F1FC66A6278E,x.me,0)||
           game(0x729072355FA39EC9,x.me))return;
        const int p=streetTarget;
        if(!p||p==patient||p==datePed||!citizen(p,x.me)||(armModel(modelOf(p))&&!streetSafe(x,p,modelOf(p)))||game(0x729072355FA39EC9,p))return;
        auto& w=face(p,modelOf(p));if(w.speakBy||w.saw||w.refused||request(x,p)||distSq(pos(p),x.v)>sq(8.f))return;
        auto r=b.social.find(w.id);
        int z=x.zone();auto& d=b.diary.pages[z];
        bool local=townReady(x,z)&&(!r||(!r->resent&&!r->witness&&r->fear<50))&&p!=follower;
        int flavor=contextGroup(x,r,true);bool ok=false;
        if(local){
            int n=areaBase(z)+(d.step==3?7:0);
            if(!d.step&&b.diary.heard(n))n+=7;
            if(b.diary.heard(n)&&d.step!=3)n=variant(b,sceneBase(flavor),H(p));
            ok=liveLine(x,p,r,n,true);
        }else if(p==follower)ok=detail(x,p,r,byFire?9:flavor,true);
        else if(flavor==lastTheme&&flavor>=4&&flavor<=5&&stories(x)&&!b.diary.heard(areaBase(z)+7))
            ok=liveLine(x,p,r,areaBase(z)+7,true);
        else ok=detail(x,p,r,flavor,true);
        if(!ok)return;
        lastTheme=flavor;invited=p;invitedModel=w.model;inviteEnd=x.now+18500;
        streetAt=x.now+sec(t.interval);candidate=p;
        if(local&&t.firstContact)gesture(x,p,d.step==3?1:0);
        if(t.verbosity)x.log.write("Street line | zone=%d id=%d invitation=%d",z,quote,int(local));
    }
    bool openLocal(const Context& x,Bond& r){
        if(!stories(x)||r.resent||r.witness||r.fear>55||!speaking)return false;
        int z=x.zone();storyArea=z;auto& b=x.book();auto& d=b.diary.pages[z];
        subjectTab=7;contactRow=0;
        if(!d.step){
            d.step=1;d.narrator=r.id;d.opened=b.time;d.voice=meet(x,r,speaking).voice;
            if(r.name[0])std::memcpy(d.signature,r.name,56);
            d.variant=int(r.id%32);changed=true;
        }
        if(d.step==3&&b.time>=d.due){
            d.step=4;d.finished=b.time;changed=true;
            if(!d.choice){reward(x,r,6);stress(b,x.c,-5);}
            else stress(b,x.c,3);
            accent=z;gesture(x,speaking,1);
        }
        b.diary.latest=z;inviteEnd=0;captionEnd=0;
        int n=scriptLine(z,d);
        if(captionPed==speaking&&caption==n&&x.now<talkOpen){quote=n;pendingLine=-1;toSpeak=0;}
        else liveLine(x,speaking,&r,n,false);
        return true;
    }
    bool branch(const Context& x,Bond& r,int pick){
        if(!stories(x)||pick<0||pick>2||storyArea<0||storyArea>18)return false;
        if(pick==2){subjectTab=0;contactRow=0;return false;}
        auto& b=x.book();auto& d=b.diary.pages[storyArea];
        if(d.step==1){
            d.stance=pick;d.step=2;trust(r,pick?-1:2,pick?1:-1);
            contactRow=0;gesture(x,speaking,pick?2:0);
        }else if(d.step==2){
            d.choice=pick;d.step=3;d.due=b.time+60;
            if(!pick){reward(x,r,8);trust(r,2,-3);stress(b,x.c,-4);}
            else {trust(r,-6,8);stress(b,x.c,4);}
            contactRow=0;gesture(x,speaking,pick?2:1);
        }else if(d.step>=3&&pick==1){
            subjectTab=0;contactRow=0;return false;
        }else if(d.step==3&&b.time>=d.due){openLocal(x,r);return false;}
        if(d.step>=1){
            int n=scriptLine(storyArea,d);liveLine(x,speaking,&r,n,false);
            if(x.c.mod.verbosity)x.log.write("Town story | area=%d step=%d decision=%d due=%lld",storyArea,d.step,pick,d.due);
        }
        return false;
    }
    void moreNews(const Context& x,Bond& r){
        auto& b=x.book();auto& m=meet(x,r,speaking);
        unsigned round=unsigned(m.turns[2])+unsigned(m.turns[18])+unsigned(m.turns[21])+unsigned(m.turns[22])+unsigned(m.turns[23])+unsigned(m.turns[25]);
        int topicId=contextGroup(x,&r,false);int slot=int(round%5);
        if(slot==0){++m.turns[2];detail(x,speaking,&r,topicId);return;}
        if(slot==1&&b.history.copies&&x.c.mod.press){narrate(x,speaking,r,18);return;}
        if(slot==2&&stories(x)&&!b.diary.heard(areaBase(x.zone())+7)){
            ++m.turns[2];liveLine(x,speaking,&r,areaBase(x.zone())+7,false);return;
        }
        if(slot==3){narrate(x,speaking,r,21+int((r.id+round)%3));return;}
        if(slot==4){narrate(x,speaking,r,25);return;}
        narrate(x,speaking,r,2);
    }
