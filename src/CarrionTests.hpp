#pragma once
static void migrationV3(const fs::path& dir,Options c,Log& log){
    using namespace carrion;
    assert(c.mod.quality[3]==126&&c.mod.on[3]&&c.mod.time[8]==4800&&c.mod.guide==VK_F2&&c.mod.journal==VK_F4);
    H m=hash("player_three");auto root=dir/"chronicle";fs::create_directories(root);
    H slot=slotCode("0123ABCD/SRDR30001\n");assert(slot&&slot!=slotCode("0123ABCD/SRDR30002")&&!slotCode("../../bad"));
    auto old=root/"Cannibalism_01_00B69710.v2.dat";
    State original{};original.owner=m;original.profile=1;original.stock.qty[0]=5;original.mind=0;original.dependent=1;
    original.sum=original.check();assert(writeAll(old,&original,sizeof(original),false));
    Storage a;a.data.owner=m;a.data.profile=1;
    assert(a.openFull(root,m,c,log,slot)&&a.data.mind==0&&a.story.count==5&&a.data.stock.qty[0]==5);
    a.story.note(MEAL);a.story.intro=1;a.story.trust=27;assert(a.save(a.data));
    a.story.trust=38;assert(a.save(a.data));
    Storage b;b.data.owner=m;b.data.profile=1;
    assert(b.openFull(root,m,c,log,slot+1)&&b.story.count==0&&b.data.mind==100&&!b.story.intro);
    assert(b.openFull(root,m,c,log,slot)&&b.story.trust==38&&b.story.intro&&b.story.entries==1);
    auto bytes=readLimited(old,56);assert(bytes.size()==56&&!std::memcmp(bytes.data(),&original,56));
    std::ofstream(a.location)<<"bad";assert(b.openFull(root,m,c,log,slot)&&b.rescued&&b.story.trust==27);
    assert(b.save(b.data));a.story.count=99;assert(!a.save(a.data));
    wchar_t file[512]{};
    if(GetEnvironmentVariableW(L"CBA_TEST_STATE2",file,512)&&*file){
        Storage test;test.data.owner=m;test.data.profile=1;assert(test.readOne(file));
        std::printf("OK existing v2 read only, mind %d stock %d, no writes to original\n",test.data.mind,test.data.stock.sum());
        auto sample=dir/"external";fs::create_directories(sample);fs::copy_file(file,sample/old.filename());
        Storage cloned;assert(cloned.open(sample,m,c,log)&&cloned.data.mind==test.data.mind&&cloned.data.stock.sum()==test.data.stock.sum());
    }
    if(GetEnvironmentVariableW(L"CBA_TEST_STATE3",file,512)&&*file){
        Storage test;test.data.owner=m;test.data.profile=1;
        auto raw=readLimited(file,65536);ArchiveV3 header{};assert(raw.size()==sizeof(header));
        std::memcpy(&header,raw.data(),sizeof(header));auto sample=dir/"migration3";fs::create_directories(sample);
        fs::copy_file(file,sample/fs::path(file).filename());
        assert(test.openFull(sample,m,c,log,header.token));
        assert(test.data.mind==header.data.mind&&test.data.stock.sum()==header.data.stock.sum());
        assert(test.story.comfort==-1&&test.story.social.water==100&&test.story.gain==0);
        std::printf("OK import v3, mind %d, meals %d, stock %d, active mode %d, archive %u bytes\n",test.data.mind,test.story.meals,test.data.stock.sum(),c.mod.comfort,unsigned(sizeof(Archive)));
        assert(test.save(test.data)&&readLimited(file,65536)==raw);
        if(test.data.mind==0){
            auto& save=test.story;int before=test.data.mind;save.time+=5;
            ordinary(test.data,save,c,Regular,8);
            int afterMeal=test.data.mind;
            positive(test.data,save,c,TALK,8,212);
            assert(afterMeal-before==11&&test.data.mind==21);
            std::printf("OK imported profile recovery %d -> %d (food) -> %d (conversation)\n",before,afterMeal,test.data.mind);
        }
    }
    if(GetEnvironmentVariableW(L"CBA_PEOPLE",file,512)&&*file){
        People test;test.open(file);
        int reads=0;while(!test.done&&reads<4096){test.tick(c.mod,log);++reads;}
        assert(test.done&&test.records.size()>0&&reads>4);
        unsigned families=0;
        for(auto& it:test.exact){
            auto& e=it.second;
            if(e.kin&&!e.ambiguous){assert(test.lookup(it.first,e.model,e.name.c_str())==&e);++families;}
        }
        std::printf("OK real enRAGE read only, %u bounded reads, %u local groups, %u identities, %u family records\n",
            reads,unsigned(test.records.size()),unsigned(test.exact.size()),families);
    }
    std::puts("OK v3 import once, separate saves, exact migration, invalid record rejection, recovery");
}
static void simulation(Options c){
    using namespace carrion;
    auto& t=c.mod;State s{};Story b{};Bus bus{};
    assert(excluded(hash("cs_jackmarston"))&&excluded(hash("a_m_y_nbxstreetkids_01"))&&!excluded(hash("a_m_m_valtownfolk_01")));
    assert(category(hash("consumable_apple"))==Regular&&category(hash("consumable_tonic"))==Tonic&&
        category(hash("consumable_tender_pork_cooked"))==Regular&&category(hash("consumable_horse_medicine"))==Unknown);
    assert(tier(35,0,t)==2&&tier(36,2,t)==2&&tier(39,2,t)==1&&tier(15,1,t)==3);
    s.satiety=0;t.disease=0;
    meal(s,b,c,{Raw,2,0,0,0},false,false,1);
    assert(s.dependent&&s.satiety==40&&b.tolerance==3&&s.mind==100-c.lossMeal[0]-t.shock);
    b.time=90;ordinary(s,b,c,Regular,1);assert(s.satiety==53&&s.mind<100);
    b.path=2;ordinary(s,b,c,Regular,1);assert(s.satiety==53);
    b.path=1;t.vomit=100;s.satiety=92;b.lastEat=b.time-1;
    meal(s,b,c,{Plain,3,1,b.time,0},false,false,1);assert(b.vomiting&&s.satiety<92);
    t.days=2;t.daily=14;b.time=500;s.mind=30;b.gain=0;recover(s,b,c,99,1);assert(s.mind==35);
    b.time=5000;b.gain=0;recover(s,b,c,99,1);assert(s.mind==49&&!recover(s,b,c,99,1));
    t.disease=1;t.maxIll=2;
    for(int i=0;i<4;++i){t.risk[i]=100;t.delay[i]=1;expose(b,i,100,t);}
    assert(b.illness[0].onset&&b.illness[1].onset&&!b.illness[2].onset);
    advance(s,b,c,0,60,false,bus);assert(active(b,0,t)&&active(b,1,t));bus.count=0;
    treat(b,0,240);advance(s,b,c,0,1,false,bus);assert(!b.illness[0].onset);
    expose(b,2,100,t);advance(s,b,c,0,60,false,bus);assert(active(b,2,t));
    b.illness[1]={};meal(s,b,c,{Plain,2,8,b.time,0},false,false,1);assert(b.illness[3].onset);
    advance(s,b,c,0,60,false,bus);assert(stage(b,t)==1);
    b.time+=2*60*t.length[3];assert(stage(b,t)==3&&!b.illness[3].end);
    rumor(b,1,123,80);spread(b,1,t,false);assert(!b.zones[10].heat);b.time+=60*t.rumor+1;spread(b,1,t,false);
    assert(b.zones[10].heat>0&&b.zones[10].outfit==123&&b.zones[4].heat==0);
    People index;std::string row=R"([{"Name":"Nina","Met":true,"Model":76,"Town":"Valentine","FamilyId":"a","Log":["}"]}])";
    for(auto ch:row)index.consume(&ch,1);index.done=true;assert(index.get(76,1)&&index.get(76,1)->name=="Nina"&&!index.get(76,2));
    row.replace(row.find("Nina"),4,"Name");index.consume(row.c_str(),row.size());assert(!index.get(76,1));
    b=Story{};s={};b.rng=7;bus={};
    for(int i=0;i<365*24;++i){
        if(i%11==0)meal(s,b,c,{i%4,1+i%3,i%9,b.time,0},false,false,i%19);
        if(i%4==0)ordinary(s,b,c,Regular,i%19);
        if(i%19==0)rumor(b,i%19,H(i),16);
        advance(s,b,c,i%19,60,false,bus);bus.count=0;
        b.tier=tier(s.mind,b.tier,t);s.sum=s.check();assert(s.valid(0,0)&&b.valid());
    }
    assert(b.entries==64&&b.time==525600);
    std::puts("OK 8760 game hours, thresholds, caps, exposure, treatment, chronic stages, gossip, ambiguous names");
}
static void playCarrion(const fs::path& dir,Options c,Log& log){
    using namespace replay;
    using namespace carrion;
    auto home=dir/"play";fs::create_directories(home);Session s;s.base=home;s.cfg=c;
    s.system.init(fs::absolute("../RDR2"),s.cfg);
    assert(s.system.parts.n==4);
    assert(s.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log));
    H model=hash("player_three");heroModel=model;available=true;blade=true;fire=false;watch=false;lost=0;
    mission=online=paused=child=living=animal=protectedNpc=rider=combat=held=cycle=water=mask=arriveEarly=sleepy=false;
    offset=1;causeTime=500;stream=true;customInMemory=satchelInMemory=true;
    U now=1;auto frame=[&](U inc,Controls k=Controls{}){now+=inc;s.frame(now,true,k);};
    Controls back{},right{},enter{},book{},guide{},journal{},down{};
    back.back=true;right.next=true;enter.enter=true;book.book=true;guide.guide=true;journal.journal=true;down.down=true;
    auto& p=s.system.pages;auto& file=s.bag.file;
    frame(0);frame(16000);frame(5500);
    assert(file.ready&&file.modern&&p.mode==Pages::Intro);
    frame(300,back);assert(p.mode==Pages::Intro);frame(3000);
    for(int i=0;i<5;++i){frame(30,enter);frame(30);}
    assert(p.tab==5);frame(30,down);frame(30,right);frame(30);frame(30,enter);
    assert(file.story.intro&&p.mode==Pages::Closed&&file.story.comfort==1&&file.story.gore==2);
    frame(600);assert(s.menu.body.p==body&&s.selected==Act::Harvest&&s.menu.n==3);
    held=true;frame(50);held=false;assert(p.mode==Pages::Wheel);frame(50);
    frame(50,right);frame(50);int oldShots=shots;frame(50,enter);assert(s.work.a==Act::ArmL&&s.work.part==1);
    frame(410);frame(4000);assert(!s.work.body.p&&file.data.stock.qty[0]==1&&file.story.stock[0].part==1&&shots==oldShots);
    Body target=Body::identify(body);assert(!s.evidence.part(target,1,c)&&s.evidence.part(target,2,c));
    frame(800);watch=true;s.begin(Act::Harvest,site,now,5);frame(400);frame(3450);
    assert(file.story.total==1&&file.story.count==2&&file.story.skill==2&&file.story.zones[1].heat>0);
    watch=false;frame(800);s.begin(Act::Harvest,site,now,8);frame(320);mission=true;frame(2600);
    assert(s.work.a==Act::None&&file.story.count==2&&!heldByCarrion&&prompt.empty()&&!asset);
    auto minute=file.story.time;frame(3500);assert(minute==file.story.time);
    mission=false;frame(100);frame(5200);assert(p.mode==Pages::Closed&&file.story.time==minute);
    frame(300,journal);assert(p.mode==Pages::Journal);frame(80);
    for(int i=0;i<3;++i){frame(80,right);frame(80);}
    frame(10,enter);frame(1100,enter);assert(file.story.path==1&&p.mode==Pages::Closed);
    available=false;fire=true;frame(500);frame(100,book);frame(30);
    assert(s.keys.open&&s.selected==Act::Roast);
    frame(10,enter);frame(2100,enter);frame(2600);
    assert(file.data.stock.qty[1]==1&&file.story.count==2&&file.story.stock[1].part==1);
    frame(900,book);frame(40);assert(s.selected==Act::EatPlain);frame(20,enter);frame(1400,enter);frame(2600);
    assert(file.data.stock.sum()==1&&file.story.count==1&&file.story.meals==1&&file.story.stock[0].part==5);
    frame(600);frame(60,guide);assert(p.mode==Pages::Intro);frame(40,back);assert(p.mode==Pages::Closed);
    frame(300);assert(s.system.pages.mode==Pages::Closed);
    cinematic=true;frame(200);assert(prompt.empty()&&s.system.last==0);cinematic=false;frame(100);frame(5400);
    frame(100);fire=false;simulateHunt=true;
    auto& sys=s.system;sys.world.byFire=false;sys.posse.maySpawn=now;sys.posse.check=0;
    file.story.zones[1].heat=100;file.story.nextHunt=0;
    sys.posse.tick(s.context(site,now),sys.world,false);assert(sys.posse.deadline);
    sys.posse.tick(s.context(site,now+200),sys.world,false);
    std::printf("hunt: spawned=%d armed=%d maps=%d expires=%llu kin=%d deadline=%llu\n",hunters,armedHunters,maps,sys.posse.until,sys.posse.kin,sys.posse.deadline);
    assert(hunters==2&&armedHunters==2&&sys.posse.until&&maps==0);
    mission=true;frame(300);assert(removed==2&&!sys.posse.until);mission=false;simulateHunt=false;
    s.pause(true);Storage reloaded;assert(reloaded.open(home,model,c,log)&&reloaded.story.meals==1&&reloaded.story.intro);
    assert(prompt.empty()&&created==disposed&&!maps&&!clipLoads&&!asset);
    // Isolated and disposable state. No access to a game process.
    s.bag.file=reloaded;s.me=hero;s.player=0;s.bag.id=1;s.cfg=c;
    auto x=s.context(site,now);auto& b=x.book();auto& w=s.system.world;
    x.data().mind=3;b.tier=3;b.time=600;b.total=1;s.cfg.mod.chance=100;auto& perception=s.system.effects;
    perception.next=1;w.byFire=false;perception.status(x,w,false);
    assert(perception.delirium&&perception.shadow&&b.today==1&&b.hourly==1);
    w.byFire=true;perception.status(x,w,false);assert(!perception.delirium&&!perception.until&&!perception.shadow);
    w.byFire=false;x.now+=181000;perception.status(x,w,false);assert(!perception.delirium&&b.today==1);
    perception.stop();
    fire=true;w.byFire=true;auto stock=s.bag.list().sum();
    assert(stock==1&&w.choose(4,x)&&s.bag.list().sum()==0&&b.stewUntil>b.time&&!w.choose(4,x));
    fire=false;watch=false;available=true;causeTime=6500;
    Body id=Body::identify(body);auto& record=x.ev.mark(hero,id,b.time,s.cfg,Act::Harvest);
    w.record(x,id,record,0,Act::Harvest,false,s.system.people);
    assert(record.victim>=0);
    auto& victim=b.victims[record.victim];
    water=true;w.evidence(x);assert(victim.disposal==2&&record.hidden);
    water=false;watch=true;w.interlocutor=eye;b.time=victim.follow+1;w.evidence(x);
    assert(victim.found==1||victim.found==-1);watch=false;
    const auto offsetTable=s.system.parts.get(3,model);assert(offsetTable.prop==hash("s_severedleg_l"));
    auto& prop=s.system.props;prop.request(site,offsetTable,x.now);prop.tick(site,x.now+100);assert(asset&&prop.obj&&maps==1);
    prop.tick(site,x.now+19000);assert(!asset&&!prop.obj&&!maps);
    s.pause(true);assert(prompt.empty()&&created==disposed);
    std::puts("OK limited episode, camp anchor, stew exactly once, water disposal, prop expiry");
    std::puts("OK cinematic pause, pair of offscreen bounty hunters, weapons, cleanup on mission");
    std::puts("OK live-logic replay: intro lock, 6 pages, comfort, 9-sector wheel, per-cut records, witness, mission abort, F4, F3, cooking, meal, F2, reload");
}
