#pragma once
// The fixture is optional. Only read an existing v6. All writes stay in the test scratch directory.
static void upgradeReplay(const fs::path& scratch,Options c,Log& log,const fs::path& fixture){
    using namespace carrion;
    auto old=std::make_unique<ArchiveV6>();std::string input;
    if(!fixture.empty()){
        input=readLimited(fixture,sizeof(*old));assert(input.size()==sizeof(*old));
        std::memcpy(old.get(),input.data(),sizeof(*old));
    }else{
        old->magic=0x43424136;old->version=6;old->token=0x5234;old->size=sizeof(*old);
        old->data.owner=replay::heroModel;old->data.profile=1;old->data.mind=25;old->data.sum=old->data.check();
        auto sample=std::make_unique<Story>();sample->time=964;sample->gain=52;sample->intro=1;
        for(H i=1;i<=11;++i){auto& r=sample->social.add(i,700+i);r.nameSource=1;r.trust=8;}
        std::memcpy(old->prefix,sample.get(),sizeof(old->prefix));
        old->sum=State::checksum(old.get(),offsetof(ArchiveV6,sum));
        input.assign(reinterpret_cast<const char*>(old.get()),sizeof(*old));
    }
    auto home=scratch/(fixture.empty()?"V6_generated":"V6_import");
    fs::create_directories(home/"CarrionProfiles");
    c.slot=int(old->data.profile);c.mod.live=1;
    auto save=std::make_unique<Storage>();
    save->data.owner=old->data.owner;save->data.profile=old->data.profile;
    char name[98]{};std::snprintf(name,sizeof(name),"Cannibalism_%02d_%08X_%08X.v6.dat",c.slot,old->data.owner,old->token);
    auto p=home/"CarrionProfiles"/name;
    assert(writeAll(p,input.data(),input.size(),false));
    assert(save->openFull(home,old->data.owner,c,log,old->token));
    assert(!std::memcmp(&save->story,old->prefix,sizeof(old->prefix)));
    assert(save->location!=p&&save->location.filename().string().find(".v8.dat")!=std::string::npos);
    auto& b=save->story;int initial=save->data.mind;int daily=b.gain;
    auto next=save->data;b.time+=6;int got=positive(next,b,c,TALK,1,774);
    if(initial<50&&daily==52&&c.mod.emergencyLimit==50){
        assert(got>0&&next.mind==initial+got);
        assert(!positive(next,b,c,TALK,1,774));
        for(int i=1;i<20;++i){b.time+=6;positive(next,b,c,TALK,1,774);}
        assert(next.mind==50);
    }
    int originalCount=b.history.count;auto before=b.history;
    int recovered=reconcileHistory(b,c);
    assert(b.history.count==originalCount+recovered);
    assert(!reconcileHistory(b,c));
    for(int i=0;i<originalCount;++i)assert(!std::memcmp(&before.files[i],&b.history.files[i],sizeof(FileCase)));
    std::printf("OK history | existing=%d recovered=%d other deaths excluded, idempotent and prior decisions kept\n",originalCount,recovered);
    assert(save->save(next)&&readLimited(p,input.size())==input);
    auto file=save->location;assert(save->loadFull(file)&&save->data.mind==next.mind);
    if(!fixture.empty()){
        assert(readLimited(fixture,input.size())==input);
        using namespace replay;
        auto previous=site;
        auto trial=std::make_unique<Session>();auto& s=*trial;
        s.cfg=c;s.me=hero;s.bag.id=1;s.base=home;s.bag.file=*save;
        s.system.init(fs::absolute("../RDR2"),s.cfg);
        assert(s.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log));
        site={towns[1].x,0,towns[1].y,0,20,0};auto x=s.context(site,780000);
        fire=blade=water=mission=online=mask=paused=combat=held=cycle=sleepy=rider=child=animal=false;
        watch=true;available=false;activeFx=false;npcOffset=3;extraPose=extraModel=0;
        auto& world=s.system.world;auto& state=x.book();auto& society=state.social;
        s.system.attach(x);
        auto& resident=society.add(0x5D6767,modelOf(eye));resident.visits=1;resident.nameSource=2;
        world.face(eye,resident.model).id=resident.id;
        int checked=0;
        for(int i=0;i<originalCount;++i){
            auto& f=state.history.files[i];if(f.subject||f.lead!=NONE||f.step>=DORMANT||!f.town)continue;
            site=x.v={towns[f.town].x,0,towns[f.town].y,0,20,0};
            state.time=std::max(state.time,f.due)+1;updateCase(state,s.cfg,f);
            if(!f.live())continue;
            x.now+=190000;world.nextScene=0;world.retryCaller=0;world.captionEnd=0;world.pendingLine=-1;world.toSpeak=0;
            state.history.tracked=f.id;
            assert(world.callForHelp(x,eye,s.system.people)&&world.speakingCase==f.id);
            // A second incident in the same town uses the neighbour set if the town line was just heard.
            assert((world.pendingLine>=2368&&world.pendingLine<2432)||
                   (world.pendingLine>=Frontier::sceneBase(8)&&world.pendingLine<Frontier::sceneBase(9)));
            s.system.effects.playSpeech(x,world);
            assert(world.beginTalk(x)&&world.subjectTab==2&&world.activeInquiry(x,resident)==&f);
            x.now+=1800;assert(!world.respond(x,resident,1)&&f.lead==ENROUTE);
            world.endTalk();world.clearCasePin();world.abandon(state);++checked;
        }
        std::printf("OK existing profile simulation | %d anonymous cases -> callback -> right file -> search; no original save written\n",checked);
        site=previous;npcOffset=0;s.system.close(false);
    }
    std::printf("OK v6 -> v8 %s | original prefix %u bytes intact, contacts=%d, cases=%d, mind=%d +%d after 6 min, limit test=%d\n",
        fixture.empty()?"generated":"existing profile copy",unsigned(sizeof(old->prefix)),b.social.contactCount,b.history.count,initial,got,next.mind);
}
static void streetReplay(const fs::path& scratch,Options c,Log& log,bool en=false){
    auto dir=scratch/(en?"English":"French");fs::create_directories(dir);
    const std::string source=en?"en":"fr",target=en?"fr":"en";
    using namespace replay;using namespace carrion;
    auto prev=site;
    auto home=dir/"streets";fs::create_directories(home);c.lang=source;c.mod.live=1;
    auto gameDir=fs::absolute("../RDR2");auto o=std::make_unique<Session>();auto& s=*o;
    s.base=home;s.cfg=c;s.me=hero;s.player=0;s.bag.id=1;s.system.init(gameDir,s.cfg);
    assert(s.lang.load(gameDir/"lml/Cannibalism/languages",source,log,true));
    assert(s.bag.file.open(home,heroModel,c,log));
    fire=blade=water=mission=online=mask=paused=combat=held=cycle=sleepy=rider=child=animal=false;
    watch=true;available=false;activeFx=false;npcOffset=3;extraPose=extraModel=0;
    auto x=s.context(site,560000);auto& b=x.book();auto& t=x.c.mod;
    auto& rt=s.system;auto& w=rt.world;auto& pg=rt.pages;auto& fx=rt.effects;
    b.time=600;b.intro=1;rt.attach(x);
    auto tap=[&](bool Controls::*key){
        Controls in{};in.*key=true;x.now+=1800;pg.frame(x,w,in,false);fx.playSpeech(x,w);x.now+=80;pg.frame(x,w,{},false);
        if(pg.mode==Pages::Closed)w.endTalk();
    };
    assert(w.stories(x));
    H id=342;auto& r=b.social.add(id,modelOf(eye));r.visits=3;r.nameSource=2;r.trust=32;
    strcpy_s(r.name,"Simulated resident");w.face(eye,r.model).id=id;
    for(int branchId=0;branchId<4;++branchId)for(int z=0;z<19;++z){
        site=x.v=z?Vec{towns[z].x,0,towns[z].y,0,45,0}:Vec{5500,0,4100,0,60,0};
        assert(x.zone()==z);r.trust=39;r.fear=0;r.resent=0;
        b.time+=70;x.now+=190000;w.clearStreet();w.streetAt=0;w.talkOpen=0;w.lastNews=0;
        auto& d=b.diary.pages[z];d={};
        w.peopleTick(x,rt.people);assert(w.streetTarget==eye);x.now+=2400;
        w.peopleTick(x,rt.people);assert(w.offered(x,eye)&&w.caption>=2112&&w.pendingLine>=2112);
        fx.playSpeech(x,w);assert(w.playedLines>0);
        auto k=w.quote;w.hearStreet(x);assert(w.pendingLine<0&&w.quote==k);
        tap(&Controls::talk);assert(w.subjectTab==7&&pg.mode==Pages::Chat&&d.step==1);
        if(branchId&1)tap(&Controls::down);
        tap(&Controls::enter);assert(d.step==2&&d.stance==(branchId&1));
        if(branchId&2)tap(&Controls::down);
        tap(&Controls::enter);assert(d.step==3&&d.choice==(branchId>>1));
        assert(w.quote==2112+z*8+3+d.choice&&d.due==b.time+60);
        tap(&Controls::back);assert(pg.mode==Pages::Closed);
        ++b.time;assert(!w.townReady(x,z));
        b.time+=59;assert(w.townReady(x,z));x.now+=75000;
        w.peopleTick(x,rt.people);assert(w.offered(x,eye));tap(&Controls::talk);
        assert(d.step==4&&w.quote==2112+z*8+5+d.choice&&d.finished==b.time);
        tap(&Controls::next);assert(w.subjectTab==0);
        tap(&Controls::back);tap(&Controls::journal);tap(&Controls::enter);
        assert(pg.mode==Pages::Letters&&pg.letterArea==z&&pg.letterBeat==3);
        tap(&Controls::enter);assert(pg.listen&&pg.heardId==2112+z*8+5+d.choice);pg.listen=false;
        tap(&Controls::back);tap(&Controls::back);assert(pg.mode==Pages::Closed);
        assert(b.valid());
    }
    assert(x.save());auto raw=s.bag.file.location;
    b.diary={};assert(s.bag.file.loadFull(raw));for(auto& page:b.diary.pages)assert(page.step==4);
    t.streets=0;w.clearStreet();x.now+=200000;w.peopleTick(x,rt.people);assert(!w.invited);
    t.streets=1;t.safe=1;w.peopleTick(x,rt.people);assert(!w.invited&&!w.expanded(x));
    t.safe=0;combat=true;w.peopleTick(x,rt.people);assert(!w.invited);combat=false;
    x.c.lang=target;assert(!w.expanded(x));x.c.lang=source;
    w.endTalk();w.candidate=eye;assert(w.beginTalk(x));w.subjectTab=0;
    std::set<int> variation;
    for(int j=0;j<20;++j){x.now+=2100;b.time+=6;w.respond(x,r,0);assert(w.hasLine(w.quote));variation.insert(w.quote);}
    assert(variation.size()>=16);
    std::printf("OK 76 street paths | enRAGE-named resident, trigger -> choices -> hour -> letter -> replay -> reload | %u replies in 20 news requests\n",unsigned(variation.size()));
    rt.close(false);site=prev;npcOffset=0;
    // Drive the session, not just the individual callbacks. Use an existing intro-complete profile.
    auto zhome=dir/"realtime";fs::create_directories(zhome);
    auto play=std::make_unique<Session>();auto& test=*play;
    test.base=zhome;test.cfg=c;test.cfg.mod.compat=0;test.cfg.mod.bridge=0;test.cfg.mod.binding=0;
    test.system.init(gameDir,test.cfg);assert(test.lang.load(gameDir/"lml/Cannibalism/languages",source,log,true));
    auto clone=std::make_unique<Storage>();assert(clone->open(zhome,heroModel,test.cfg,log));
    clone->story.intro=1;clone->story.time=964;clone->story.gain=52;
    clone->data.mind=25;assert(clone->save(clone->data));
    test.prepared=true;U clockMs=7742000;site={-289,0,791,0,32,0};watch=true;available=false;npcOffset=3.f;
    auto frame=[&](U inc,Controls input=Controls{}){clockMs+=inc;test.frame(clockMs,true,input);};
    frame(0);frame(16000);frame(5300);
    for(int i=0;i<40;++i)frame(100);
    auto& life=test.system.world;
    assert(test.system.inSession&&life.offered(test.context(site,clockMs),eye));
    assert(life.caption==2120&&life.playedLines>=1&&test.system.pages.mode==Pages::Closed);
    Controls y{},enter{},back{};y.talk=true;enter.enter=true;back.back=true;
    frame(100,y);frame(100);assert(test.system.pages.mode==Pages::Chat&&life.subjectTab==7);
    frame(850,enter);frame(100);frame(850,enter);frame(100);frame(800,back);frame(100);
    assert(test.bag.file.story.diary.pages[1].step==3);
    auto ini=zhome/"Cannibalism.ini";
    fs::copy_file(gameDir/"Cannibalism.ini",ini);
    if(en)assert(WritePrivateProfileStringW(L"Language",L"Code",L"en",ini.c_str()));
    auto original=readLimited(ini,50000);assert(!original.empty());
    auto& guide=test.system.pages;
    auto& diary=test.bag.file.story.diary;
    auto saved=diary.pages[1];
    Controls change{},help{},book{},sample{};change.prev=true;help.guide=true;book.journal=true;sample.sample=true;
    auto press=[&](Controls k){frame(84,k);frame(70);};
    press(change);assert(test.cfg.lang==source);
    press(help);assert(guide.mode==Pages::Intro);
    auto prior=life.words(2120);assert(test.lang.english==en&&life.linesEnglish==en);
    test.system.effects.audio.waiting=Key::Wh8;
    frame(90,change);frame(130,change);frame(180,change);frame(100);
    assert(test.cfg.lang==target&&guide.languageResult==1&&guide.mode==Pages::Intro);
    assert(test.lang.english==!en&&life.linesEnglish==!en&&life.words(2120)!=prior);
    assert(life.words(2120).find(en?"couturière":"seamstress")!=std::string::npos);
    assert(std::string(Pages::heading(1,test.lang))==(en?"Les lettres du manteau":"Letters in the Coat"));
    assert(life.stories(test.context(site,clockMs)));
    assert(diary.pages[1].step==3&&diary.pages[1].choice==saved.choice&&diary.pages[1].narrator==saved.narrator&&diary.pages[1].due==saved.due);
    assert(test.system.effects.audio.waiting==Key::Total&&life.pendingLine<0);
    Options readback;readback.read(ini);assert(readback.lang==target&&readback.languageKey==0);
    auto reloaded=std::make_unique<Runtime>();reloaded->init(gameDir,readback);
    assert(reloaded->world.words(2120)==life.words(2120));reloaded->close(true);assert(reloaded->world.matches(readback));
    press(sample);assert(test.system.effects.conversation.plays>0);
    press(back);press(book);press(enter);
    assert(guide.mode==Pages::Letters&&guide.letterArea==1);
    press(enter);assert(guide.heardId==2123+saved.choice&&guide.heardColor==saved.variant);
    press(back);press(back);press(help);
    auto pad=Controls::combine({},4,true);assert(pad.prev&&!pad.guide);
    assert(!Controls::combine({},4,false).prev&&!Controls::combine({},0x304,true).prev);
    Controls nextPage{};nextPage.next=true;press(nextPage);assert(guide.tab==1);
    press(pad);assert(guide.tab==0&&test.cfg.lang==target);
    press(pad);assert(test.cfg.lang==source&&guide.languageResult==1);
    assert(life.words(2120)==prior&&life.linesEnglish==en&&test.lang.english==en);
    assert(readLimited(ini,50000)==original);
    auto validRoot=test.system.lml;test.system.lml=dir/"unavailable";
    press(change);assert(guide.languageResult<0&&test.cfg.lang==source&&life.words(2120)==prior&&readLimited(ini,50000)==original);
    test.system.lml=validRoot;auto normalBase=test.base;test.base=dir/"no-config";
    press(change);assert(guide.languageResult==2&&test.cfg.lang==target&&readLimited(ini,50000)==original);
    test.base=normalBase;press(change);assert(test.cfg.lang==source);
    press(back);
    auto chord=Controls::combine({},0x304,false);frame(120,chord);frame(120,pad);frame(120,pad);frame(120);
    assert(test.cfg.lang==source&&guide.mode==Pages::Intro);
    press(back);
    std::printf("OK %s -> %s -> %s | keyboard edge, guide only, pad, save, reload, spoken letters, INI exact, missing and unwritable resources\n",source.c_str(),target.c_str(),source.c_str());
    int voices=life.playedLines;
    mission=true;frame(500);frame(20000);
    assert(life.playedLines==voices&&!life.invited&&!life.captionEnd&&test.system.pages.mode==Pages::Closed);
    mission=false;test.pause(true);npcOffset=0;site=prev;
    std::puts("OK full session | imported intro bypass, Valentine invitation, Y, two answers, mission silence, prompt cleanup");

}
