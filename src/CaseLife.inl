// A caller can be a neighbour. Observing a local case never manufactures a relative.
    H speakingCase{},lastPress{};
    int besides{},noticeArea{},paperType=-1; U noticeUntil{},noticeAt{},followNews{},vigilAt{},caseAt{},retryCaller{};
    bool streetSafe(const Context& x,int p,H m){
        if(!p||p==specter||p==patient||p==datePed||p==follower||!citizen(p,x.me))return false;
        auto& w=face(p,m);if(w.grave||w.sick||w.saw||w.refused||w.speakBy)return false;
        if(armModel(m)){
            auto act=game<H>(0x2D0571BB55879DA2,p);
            if(feverSign(m,act)||act==hash("world_human_gravedig")||act==hash("world_human_grave_mourning")||
                act==hash("world_human_grave_mourning_kneel"))return false;
        }
        return !game(0x729072355FA39EC9,p);
    }
    void bulletin(const Context& x){
        if(x.now<noticeAt)return;
        auto& b=x.book();auto& a=b.history;auto& d=b.diary;auto& t=x.c.mod;
        noticeAt=x.now+1900;
        if(!t.press||!t.memory||t.safe||!t.tips||!a.copies||!expanded(x))return;
        if(!d.paperNo)d.paperNo=std::max(0,a.edition-1);
        if(d.paperNo>=a.edition||x.now<bannerEnd||x.now<captionEnd||x.now<noticeUntil)return;
        // Acknowledge one local edition at a time, in order. Other towns stay in the Gazette.
        int n=std::min(a.copies,a.edition-d.paperNo);
        while(n>0){
            auto& item=a.paper[(a.print+32-n)%32];d.paperNo=a.edition-n+1;--n;
            if(item.town!=x.zone()&&item.source!=x.zone())continue;
            noticeArea=item.town;paperType=item.type;lastPress=item.id;noticeUntil=x.now+7100;noticeAt=x.now+25000;
            if(t.verbosity)x.log.write("Gazette | edition=%d type=%d area=%d",d.paperNo,paperType,noticeArea);
            break;
        }
    }
    int caseLine(const Context& x,FileCase& f){
        auto& loss=x.book().life.memory(x.book().history,f);
        if(f.lead==EXPOSED)return 2429;
        if(f.step==MOURNING)return 2428;
        if(f.lead==GATHERED)return 2427;
        if(f.lead==ENROUTE)return 2425;
        if(loss.reopened)return 2430;
        if(f.found)return 2431;
        if(f.met||f.reports||f.evidence>=20)return 2406+f.town;
        return 2368+f.town;
    }
    bool callForHelp(const Context& x,int p,People& people){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;int z=x.zone();
        if(!expanded(x)||!hasLine(2431)||!t.streets||!t.requesters||!t.families||!t.memory||!t.cases||!t.director||
           !t.react||!z||x.now<caseAt||x.now<nextScene||x.now<retryCaller||speaking||direct||pendingLine>=0||toSpeak||x.now<talkOpen||
           x.now<captionEnd||!p||!streetSafe(x,p,modelOf(p))||distSq(x.v,pos(p))>sq(7.f)||
           game(0x936F967D4BE1CE9D,x.player)||game(0x729072355FA39EC9,x.me))return false;
        auto& w=face(p,modelOf(p));auto& diary=b.diary;
        FileCase* chosen=nullptr;int best=-1;
        for(int i=0;i<a.count;++i){
            auto& f=*a.nth(i);if(!f.live()||f.town!=z||f.lead==EXPOSED||f.lead==FALSEHOOD||(f.subject&&f.subject==w.id))continue;
            if(diary.invitedCase[z]==f.id&&diary.caseDue[z]>b.time)continue;
            if(f.met&&b.time-f.lastAsked<240)continue;
            if(f.lead==ENROUTE&&b.time-f.updated<180)continue;
            int value=(f.id==a.tracked?60:0)+(f.lead==GATHERED?40:0)+(f.caller&&w.id==f.caller?25:0)+
                (!f.met?20:0)+(f.subject?10:0);
            if(value>best){best=value;chosen=&f;}
        }
        if(!chosen)return false;
        auto& r=identify(x,w);
        if(r.resent||r.witness||r.fear>50||r.id==chosen->subject)return false;
        matchKin(b,r,people,z);auto& f=*chosen;assignCaller(b,f,r);auto& loss=b.life.memory(a,f);
        int n=caseLine(x,f);
        if(loss.voice>=0&&f.caller==r.id&&f.kinship)n=2048+lampCue(b,r,f);
        if(b.diary.heard(n)&&!f.kinship)n=variant(b,sceneBase(8),r.id);
        if(!liveLine(x,p,&r,n,true))return false;
        f.lastAsked=b.time;f.met=1;diary.invitedCase[z]=f.id;diary.caseDue[z]=b.time+720;
        petitioner=candidate=p;petitionerModel=w.model;offeredUntil=x.now+34000;invited=p;invitedModel=w.model;inviteEnd=offeredUntil;
        speakingCase=f.id;nextScene=x.now+sec(t.pauseScene);caseAt=x.now+sec(t.pauseScene);
        streetAt=x.now+sec(t.interval);gesture(x,p,f.found?2:1);changed=true;
        if(t.verbosity)x.log.write("Case invitation | file=%u area=%d speakerKnown=%d anonymous=%d line=%d",f.id,z,r.nameSource,int(!f.subject),n);
        return true;
    }
    void communal(const Context& x){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;auto& d=b.diary;
        if(t.safe||!t.memory||!t.director||!t.vigils||!t.cases||!t.react||!expanded(x)||!hasLine(2431)||x.now<vigilAt||
           speaking||toSpeak||direct||pendingLine>=0||x.now<talkOpen||x.now<captionEnd||!streetTarget||x.zone()==0)return;
        for(int i=0;i<a.count;++i){
            auto& f=*a.nth(i);auto z=x.zone();
            if(f.town!=z||f.step!=MOURNING||f.lead!=HONEST||d.lastColumn[z]==f.id||b.time-f.updated>1440||
               (f.ink&(1<<20))||b.time-f.updated<15)continue;
            auto p=streetTarget;if(!streetSafe(x,p,modelOf(p))||armModel(modelOf(p)))return;
            auto& w=face(p,modelOf(p));auto r=b.social.find(w.id);
            if(!liveLine(x,p,r,2428,true))return;
            gesture(x,p,2);if(t.gestures)look(p,x.me);
            if(besides&&ped(besides)&&besides!=p&&streetSafe(x,besides,modelOf(besides))&&!scenario(besides)&&t.gestures)
                look(besides,p);
            d.lastColumn[z]=f.id;d.lastGathering=b.time;f.ink|=1<<20;changed=true;
            song=b.life.memory(a,f).tune;nextScene=x.now+sec(t.pauseScene);vigilAt=x.now+120000;
            streetAt=x.now+sec(t.interval);return;
        }
    }
    void fieldParty(const Context& x,FileCase& f){
        auto& t=x.c.mod;
        if(!t.parties||!t.requesters||!t.director||!t.react||!expanded(x)||!hasLine(2431)||t.safe||
            !f.live()||f.lead!=GATHERED||!follower||f.id!=trail||!citizen(follower,x.me)||distSq(x.v,pos(follower))>sq(10.f))return;
        if(auto r=x.book().social.find(escort);r&&modelOf(follower)==r->model&&face(follower,r->model).id==escort){
            look(follower,x.me);liveLine(x,follower,r,2426,true);
            if(t.gestures&&!scenario(follower)){
                game<void>(0x524B54361229154F,follower,hash("world_human_crouch_inspect"),4100,1,0,-1.f,0);
                nextWalk=x.now+4400;
            }
        }
    }
