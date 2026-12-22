#pragma once
static void migrationV4(const fs::path& dir,Options c,Log& log){
    using namespace carrion;
    auto home=dir/"migration4";fs::create_directories(home);
    H m=hash("player_three");auto sample=std::make_unique<ArchiveV4>();
    wchar_t file[512]{};auto n=GetEnvironmentVariableW(L"CBA_TEST_STATE4",file,512);assert(n<512);
    std::string external;
    if(n){
        external=readLimited(file,65536);assert(external.size()==sizeof(ArchiveV4));
        std::memcpy(sample.get(),external.data(),external.size());
    }else{
        sample->magic=0x43424134;sample->version=4;sample->size=sizeof(ArchiveV4);
        sample->token=0x22446688;sample->data.owner=m;sample->data.profile=1;sample->data.mind=22;
        sample->data.sum=sample->data.check();Story src;src.social.add(6,123).trust=55;
        std::memcpy(sample->prefix,&src,sizeof(sample->prefix));
        sample->sum=State::checksum(sample.get(),offsetof(ArchiveV4,sum));
    }
    wchar_t name[96]{};swprintf_s(name,L"Cannibalism_01_%08X_%08X.v4.dat",m,sample->token);
    auto path=home/name;assert(writeAll(path,sample.get(),sizeof(*sample),false));
    auto bytes=readLimited(path,65536);
    auto current=std::make_unique<Storage>();current->data.owner=m;current->data.profile=1;
    assert(current->openFull(home,m,c,log,sample->token));
    assert(current->location!=path&&current->location.filename().string().find(".v8.dat")!=std::string::npos);
    assert(!std::memcmp(&current->story,sample->prefix,sizeof(sample->prefix)));
    assert(current->data.mind==sample->data.mind&&current->data.stock.sum()==sample->data.stock.sum());
    auto& b=current->story;
    restoreHistory(b,c);int count=b.history.count;restoreHistory(b,c);assert(count==b.history.count);
    assert(current->save(current->data));
    auto saved=b.history.count;b.history.count=49;assert(!current->save(current->data));b.history.count=saved;
    auto other=std::make_unique<Storage>();other->data.owner=m;other->data.profile=1;
    assert(other->openFull(home,m,c,log,sample->token)&&other->story.history.count==count);
    assert(readLimited(path,65536)==bytes);
    if(n)assert(readLimited(file,65536)==external);
    std::printf("OK %s v4 -> v6. Exact 39424 byte prefix, mind %d, meals %d, bonds %d, cases %d. Input unchanged\n",
        n?"real copy":"synthetic",current->data.mind,b.meals,b.social.contactCount,count);
    auto bad=home/"bad";fs::create_directories(bad);std::ofstream(bad/name)<<"bad";
    auto failed=std::make_unique<Storage>();failed->data.owner=m;failed->data.profile=1;
    assert(!failed->openFull(bad,m,c,log,sample->token));assert(!fs::exists(failed->location));
    auto backup=bad/name;backup+=L".bak";fs::copy_file(path,backup);
    assert(failed->openFull(bad,m,c,log,sample->token)&&readLimited(bad/name,64)=="bad");
    std::puts("OK corrupt v4 rejected, good sibling backup imported without overwrite");
}
static void caseTests(Options c){
    using namespace carrion;
    Story b;auto& a=b.history;auto& t=c.mod;State st;
    assert(t.cases&&t.press&&t.intimacy&&t.director&&t.families&&t.pauseScene==95&&t.confide==40);
    b.time=600;auto& v=b.victims[0];v.when=b.time;v.model=45;v.death=900;v.origin=1;v.where=replay::site;
    v.bits=1;v.kin=58;strcpy_s(v.name,"Marie Valmont");v.outfit=656;
    t.cases=0;assert(!openCase(b,c,0));t.cases=1;
    auto f=openCase(b,c,0);assert(f&&f->step==WAITING&&f==openCase(b,c,0)&&a.count==1);
    assert(!updateCase(b,c,*f));attachWitness(*f,100);attachWitness(*f,101);
    testify(b,100,false,false);testify(b,100,false,false);
    assert(f->settled==1&&f->reports==0&&!f->evidence);
    testify(b,101,true,true);assert(f->reports==1&&f->evidence==12);
    assert(updateCase(b,c,*f)&&f->step==POSTED&&!a.copies);
    b.time+=61;assert(updateCase(b,c,*f)&&f->step==HUNTING&&a.copies==1);
    b.time+=60*t.edition;assert(updateCase(b,c,*f)&&a.copies==3);
    b.time+=60*t.rumor;assert(updateCase(b,c,*f)&&a.copies==4&&f->publicity&&f->publicity!=1);
    auto count=a.copies;assert(!updateCase(b,c,*f)&&a.copies==count);
    auto& r=b.social.add(230,23);r.trust=32;f->caller=r.id;f->lead=FALSEHOOD;v.found=1;
    assert(updateCase(b,c,*f)&&f->step==QUESTIONING&&f->lead==EXPOSED&&r.resent&&r.trust==0);
    assert(a.copies>=6&&f->found&&f->decay>=2);
    a.tracked=f->id;b.time+=1440*t.retention;assert(updateCase(b,c,*f)&&f->step==DORMANT&&!a.tracked);
    for(int i=1;i<=128;++i){
        auto& next=b.victims[i%96];next={};next.model=H(i+1);next.when=++b.time;next.death=H(i+1000);next.bits=1;
        next.where={-3710,0,-2600,0,50,0};auto e=openCase(b,c,i%96);assert(e&&e->town==8);
        a.publish(b.time,MISSING,e,e->town);
    }
    assert(a.count==48&&a.copies==32&&a.nth(47)&&!a.nth(48)&&b.valid());
    a.nth(2)->evidence=200;assert(!b.valid());a.nth(2)->evidence=0;
    a.paper[10].type=PAPER_COUNT;assert(!b.valid());a.paper[10].type=VIGIL;
    std::puts("OK staged cases, sealed and masked statements, wire, delayed editions, correction, regional mapping, bounded history");
    b.social.hygiene=8;b.bloody=1;a.digestion=0;
    meal(st,b,c,{Raw,1,1,0,1},false,true,8);
    assert(a.digestion>=72);auto water=b.social.water;
    advanceBody(b,c);assert(a.cramps==1&&a.painUntil>b.time&&b.social.water<water);
    positive(st,b,c,WASH,8);assert(!b.bloody&&!a.stench);
    st.mind=15;b.gain=0;t.dreamChance=100;positive(st,b,c,SLEEP,8);
    assert(readyDream(b,c,st)&&!readyDream(b,c,st)&&a.night);
    int stressBefore=a.panic;assert(!dreamTurn(b,st,c,1,8)&&a.dreamStep);
    assert(dreamTurn(b,st,c,1,8)&&a.panic<stressBefore&&a.nightCount==1&&!a.night);
    assert(!dreamTurn(b,st,c,0,8));
    b.time+=2000;t.comfort=2;positive(st,b,c,SLEEP,8);assert(!readyDream(b,c,st));
    assert(Audio::occupied(400,1000,false,3,1)&&!Audio::occupied(1001,1000,false,3,1)&&!Audio::occupied(410,1000,true,3,1));
    {
        auto endurance=std::make_unique<Story>();auto& root=*endurance;
        t.comfort=0;
        for(int hourNo=0;hourNo<9600;++hourNo){
            root.time+=60;
            if(hourNo%8==0){
                int slot=(hourNo/8)%96;
                auto& row=root.victims[slot];row={};row.when=root.time;row.model=H(hourNo+1);row.origin=hourNo%19;
                row.death=H(100+hourNo);row.where=replay::site;row.bits=1;auto q=openCase(root,c,slot);
                assert(q);if(hourNo%3==0)row.found=1;
                if(hourNo%5==0){attachWitness(*q,42);testify(root,42,true,false);}
                if(hourNo%16==0)root.history.tracked=q->id;
            }
            advanceBody(root,c);
            for(auto& q:root.history.files)if(q.id)updateCase(root,c,q);
            assert(root.valid());
        }
        assert(root.history.count==48&&root.history.copies==32&&root.history.serial==1200);
        std::puts("OK 400 simulated days, 1200 cases, repeated ledger rotation and bounded press");
    }
    std::puts("OK digestion, hygiene, cramps, stress recovery, sleep gate, two choices, quiet mode, stale audio priority expiry");
}
static void playCases(const fs::path& dir,Options c,Log& log){
    using namespace carrion;using namespace replay;
    auto home=dir/"acts";fs::create_directories(home);auto owned=std::make_unique<Session>();auto& s=*owned;
    s.base=home;s.cfg=c;s.me=hero;s.player=0;s.bag.id=1;s.system.init(fs::absolute("../RDR2"),s.cfg);
    assert(s.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log));
    assert(s.bag.file.open(home,heroModel,c,log));
    fire=blade=water=mission=online=mask=paused=combat=held=cycle=sleepy=rider=child=animal=false;
    watch=true;available=false;activeFx=false;npcOffset=0;extraPose=extraModel=0;
    auto x=s.context(site,180000);auto& b=x.book();auto& t=s.cfg.mod;auto& h=b.social;auto& a=b.history;
    auto& w=s.system.world;auto& pages=s.system.pages;auto& fx=s.system.effects;
    s.system.attach(x);b.intro=1;b.time=600;h.district=Frontier::regionCode(site);
    w.candidate=eye;assert(w.beginTalk(x));auto r=h.find(w.partner);assert(r);
    r->trust=52;r->nameSource=2;strcpy_s(r->name,"Luc Martin");
    Bond local{};local.id=500;local.visits=1;local.trust=22;Frontier::introduce(local,36,true);assert(!local.name[0]);
    ++local.visits;Frontier::introduce(local,36,true);assert(local.name[0]&&!local.nameSource);
    auto& life=a.life(h,*r);People family;family.done=true;
    People remote;std::string json=R"([{"Id":"B48C","Name":"Émile","Model":7091,"Town":"Big Valley","FamilyId":"a","Temper":"Coward","Fear":33,"Like":30,"Met":true}])";
    remote.consume(json.data(),json.size());remote.done=true;
    H code=People::stableId("b48c");auto hit=remote.lookup(code,7091,"Émile");
    assert(hit&&hit->temper==3&&!remote.lookup(code,7091,"Other")&&!remote.lookup(code,7092,"Émile"));
    auto& contact=h.add(code,7091);contact.nameSource=2;strcpy_s(contact.name,"Émile");
    Frontier::matchKin(b,contact,remote,0);
    assert(Frontier::nature(b,contact)==2&&contact.fear==11&&contact.trust==6&&a.life(h,contact).kin==jo("a"));
    family.records[(U(r->model)<<8)|1]={r->model,418,1,r->name,false};
    Frontier::matchKin(b,*r,family,1);assert(life.kin==418);
    auto& v=b.victims[0];v.model=1010;v.death=47;v.where=site;v.origin=1;
    v.when=1;v.kin=418;v.bits=1;strcpy_s(v.name,"Sarah Martin");
    auto f=openCase(b,c,0);assert(f&&updateCase(b,c,*f)&&f->step==POSTED);
    auto act=[&](int i){x.now+=1000;return w.respond(x,*r,i);};
    w.subjectTab=2;assert(!act(0)&&f->kinship&&f->caller==r->id&&w.answer==Key::VoZFamily);
    assert(!act(1)&&a.tracked==f->id&&f->lead==ENROUTE&&pin&&w.follower==eye);
    x.v.x+=20;w.returnTrip(x);assert(f->lead==ENROUTE);x.v=site;w.returnTrip(x);assert(f->lead==GATHERED);
    assert(!act(2)&&!w.follower&&f->step==MOURNING&&f->lead==HONEST&&!pin&&a.copies&&a.paper[0].type==VIGIL);
    fx.soundscape(x,false);assert(fx.ambience.plays==1);fx.soundscape(x,false);assert(fx.ambience.plays==1);
    w.subjectTab=1;assert(!act(1)&&life.secret==2);a.panic=70;h.water=10;assert(!act(5)&&h.water==33&&a.panic==55);
    assert(!act(5)&&h.water==33);
    w.byFire=true;H fruit=hash("consumable_apple");goods[fruit]=2;
    assert(!act(4)&&goods[fruit]==1);assert(!act(4)&&goods[fruit]==1);
    assert(act(2)&&h.plan.status==1&&h.plan.hour==8&&h.plan.due>b.time);w.endTalk();
    b.time=h.plan.due;w.advancePlan(x);assert(h.plan.status==2&&w.follower==eye);w.abandon(b);w.datePed=0;
    std::puts("OK family by index, interview, search pin, site, vigil, companion aid, ration anti-repeat, next morning walk");
    auto tap=[&](bool Controls::*key){
        Controls in{};in.*key=true;x.now+=1800;pages.frame(x,w,in,false);x.now+=100;pages.frame(x,w,{},false);
    };
    w.candidate=eye;tap(&Controls::talk);assert(pages.mode==Pages::Chat);
    tap(&Controls::next);assert(w.subjectTab==1);tap(&Controls::next);assert(w.subjectTab==2);
    tap(&Controls::back);w.endTalk();assert(pages.mode==Pages::Closed);
    x.data().mind=5;b.tier=3;b.total=1;a.burden=65;t.dreamChance=100;positive(x.data(),b,c,SLEEP,1);
    assert(readyDream(b,s.cfg,x.data()));tap(&Controls::journal);
    for(int i=1;i<=8;++i){tap(&Controls::next);assert(pages.tab==i);}
    tap(&Controls::enter);assert(pages.mode==Pages::Dream);
    fx.memory(x,w,true);assert(fx.audio.plays==1);
    tap(&Controls::down);tap(&Controls::enter);assert(a.dreamChoice==1&&a.dreamStep);
    tap(&Controls::back);assert(a.night&&a.dreamStep);
    tap(&Controls::journal);tap(&Controls::prev);tap(&Controls::enter);tap(&Controls::enter);
    assert(!a.night&&pages.mode==Pages::Closed);
    assert(fx.conversation.line(x,Key::VoZKind,true,2)&&fx.audio.plays==1&&fx.conversation.plays==1);
    std::puts("OK first 3 dialogue tabs, 9 journal tabs, interactive dream, back/resume, distinct voice and whisper channels");
    auto old=site;site={-3650,0,-2603,0,39,0};x.v=site;t.armChance=0;
    extraModel=hash("a_m_m_armtownfolk_01");extraPose=hash("world_human_vomit");w.toSpeak=0;
    assert(!w.feverAttack(x,eye,extraModel,5)&&w.patient==eye&&a.epidemic==1);
    w.candidate=eye;assert(w.beginTalk(x));r=h.find(w.partner);assert(r);w.subjectTab=1;h.sips=2;h.dirtyWater=1;
    assert(!act(6)&&h.sips==2&&a.aid==0);h.dirtyWater=0;
    assert(!act(6)&&h.sips==1&&a.aid==1&&!a.epidemic);
    assert(!act(6)&&h.sips==1);w.endTalk();site=x.v=old;extraPose=extraModel=0;
    assert(x.save());auto copy=std::make_unique<Storage>();assert(copy->open(home,heroModel,c,log));
    assert(copy->story.history.aid==1&&copy->story.history.nightCount==1&&copy->story.history.nth(0)->step==MOURNING);
    s.pause(true);assert(!pin&&!activeFx);watch=false;
    std::puts("OK clean water assistance, no double reward, saved decisions, load and teardown");
}
