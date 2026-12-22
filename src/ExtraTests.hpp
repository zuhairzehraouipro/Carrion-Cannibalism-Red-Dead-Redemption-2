#pragma once
static void importAndCamp(const fs::path& dir,Options cfg,Log& log){
    using namespace replay;
    const auto model=hash("player_three");heroModel=model;
    static_assert(hash("player_three")==0x00B69710u);
    State original{};original.owner=model;original.profile=1;original.stock.qty[Plain]=4;
    original.magic=0x43424131u;
    unsigned char legacy[40]{};std::memcpy(legacy,&original,36);
    H oldHash=State::checksum(legacy,36);std::memcpy(legacy+36,&oldHash,4);
    wchar_t file[512]{};
    if(GetEnvironmentVariableW(L"CBA_TEST_STATE",file,512)&&*file){
        Storage verify;verify.data.owner=model;verify.data.profile=1;
        assert(verify.legacy(file));
        std::printf("OK live v1 file validated read-only, %d roast / %d raw\n",verify.data.stock.qty[Plain],verify.data.stock.qty[Raw]);
    }
    const auto area=dir/"camp";fs::create_directories(area);
    const auto path=area/"Cannibalism_01_00B69710.dat";
    assert(writeAll(path,legacy,40,false));
    Storage bad;bad.data.owner=model;bad.data.profile=2;assert(!bad.legacy(path));
    Session s;s.cfg=cfg;s.base=area;
    assert(s.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log));
    fire=true;available=false;blade=false;crouching=false;stream=true;watch=false;
    const auto clock=[&](U ms,Controls key=Controls{}){s.frame(ms,true,key);};
    clock(1);clock(46000);clock(50000);
    assert(s.bag.file.ready&&s.selected==Act::EatPlain&&s.amounts.qty[Plain]==4);
    assert(s.bag.file.location.filename()==L"Cannibalism_01_00B69710.v2.dat");
    fire=false;clock(51000);assert(!s.menu.n);
    Controls f9{true,false,false,false},enter{false,false,false,true};
    clock(51200,f9);assert(s.keys.open&&s.selected==Act::EatPlain&&prompt.empty());
    clock(51210,enter);clock(52100,enter);clock(52130);
    assert(s.bag.list().sum()==4&&s.work.a==Act::None&&s.keys.progress==0);
    clock(52200,enter);clock(53400,enter);assert(s.work.a==Act::EatPlain);
    clock(53640);clock(53950);assert(asset&&moves>0);
    clock(56000);assert(s.bag.list().qty[Plain]==3&&s.bag.file.data.mind==95);
    assert(!asset&&!clipLoads&&!maps);
    Storage check;assert(check.open(area,model,cfg,log)&&check.data.mind==95&&check.data.stock.sum()==3);
    const auto bytes=readLimited(path,40);assert(bytes.size()==40&&!std::memcmp(bytes.data(),legacy,40));
    // Replace a selection mid-hold: never consume an unexpected portion.
    Menu m{};m.build({{1,1,1,1}},true,true,cfg,true);assert(m.n==8);
    Shortcut q;q.open=true;q.sample(enter);
    assert(!q.done(m,m.entries[3],500,cfg)&&!q.done(m,m.entries[4],3500,cfg)&&q.locked);
    fire=true;clock(57500);assert(s.menu.find(Act::Calm)>=0);
    s.begin(Act::Calm,site,57510);clock(57800);clock(59800);
    assert(s.bag.file.data.mind==100&&s.bag.file.data.calmLock==cfg.breakHours);
    assert(!s.bag.perform(Act::Calm,cfg));assert(s.bag.harvest(cfg)==2);
    clock(61200);assert(s.selected==Act::Roast);
    clock(61400,f9);assert(s.selected==Act::EatPlain&&s.keys.open);
    clock(61480);clock(61890,Controls{false,false,true,false});
    clock(62300);assert(s.selected==Act::EatRaw);
    clock(62700,f9);assert(!s.keys.open);s.pause(true);fire=false;
    std::puts("OK 1.0 to 1.1 migration, no re-import or writes to v1, standing at fire, F9, cancel hold, eat, calm");
}
static void bodyActions(const fs::path& dir,Options cfg,Log& log){
    using namespace replay;
    Session s;s.cfg=cfg;s.cfg.slot=4;s.base=dir;
    assert(s.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log));
    available=true;mask=false;offset=1;fire=false;watch=false;stream=true;
    int poolsBefore=bloodPools,movesBefore=moves;
    U now=1;auto frame=[&](U ms,Controls k=Controls{}){now+=ms;s.frame(now,true,k);};
    frame(1);frame(46000);frame(2700);assert(s.menu.n==7);
    Controls right{false,false,true,false},left{false,true,false,false};
    offset=1.75f;s.begin(Act::Drink,site,now);assert(s.work.approach);
    frame(1300);assert(s.work.a==Act::None&&s.bag.file.data.mind==100);
    offset=1;frame(1000);
    frame(100,right);assert(s.selected==Act::Bite);frame(50);frame(60,left);assert(s.selected==Act::Harvest);
    frame(50);frame(100,right);frame(50);assert(s.selected==Act::Bite);
    held=true;frame(100);held=false;frame(410);frame(1200);assert(asset);
    combat=true;frame(40);combat=false;
    assert(!asset&&!maps&&!clipLoads&&s.bag.file.data.mind==100&&!s.bag.file.data.dependent);
    frame(950);s.begin(Act::Bite,site,now);frame(400);frame(1200);assert(asset);frame(2900);
    auto b=Body::identify(body);
    assert(s.bag.file.data.mind==82&&!s.bag.list().sum()&&s.bag.file.data.dependent&&!asset);
    assert(!s.evidence.offers(b,Act::Bite,cfg)&&s.evidence.offers(b,Act::Harvest,cfg));
    frame(1000);s.begin(Act::Bite,site,now);assert(s.work.a==Act::None&&s.bag.file.data.mind==82);
    frame(1000);s.begin(Act::Drink,site,now);frame(450);frame(3700);
    assert(s.bag.file.data.mind==68&&!s.evidence.offers(b,Act::Drink,cfg)&&moves>=movesBefore+3);
    frame(1000);s.begin(Act::Harvest,site,now);frame(450);frame(2400);
    assert(s.bag.list().sum()==2&&s.evidence.taken(b)&&s.bag.file.data.mind==68);
    assert(bloodPools-poolsBefore==1);
    auto attempt=[&](Act a,bool allow){
        frame(1000);limbHit=limbIds[limbIndex(a)];canDetach=allow;
        s.begin(a,site,now);frame(400);frame(550);frame(2700);
        assert(s.work.struck);frame(500);assert(s.work.a==Act::None&&!asset);
    };
    attempt(Act::ArmL,false);assert(s.bag.file.data.mind==68&&shots==1&&!s.evidence.taken(b,Act::ArmL));
    for(auto a:{Act::ArmL,Act::ArmR,Act::LegL,Act::LegR}){
        attempt(a,true);assert(!s.evidence.offers(b,a,cfg));
    }
    assert(shots==5&&s.bag.file.data.mind==56&&s.evidence.closest(hero,site,cfg).p==0);
    frame(1000);causeTime+=1;lost=0;watch=true;blade=true;crouching=true;
    s.begin(Act::LegL,site,now);assert(s.work.a==Act::None&&shots==5);
    watch=false;s.pause(true);
    assert(!maps&&!clipLoads&&propCount==drops&&detached==drops&&created==disposed);
    assert(prompt.empty()&&deleted==registered);
    State st{};st.cost(cfg,18,true);st.cost(cfg,18,true);assert(st.mind==62&&st.chain==2);
    st.recover(6,cfg);assert(!st.chain&&st.mind==62);
    st.recover(2,cfg);assert(st.mind==68);
    for(int i=0;i<20;i++)st.cost(cfg,18,true);
    assert(st.mind==0&&condition(st.mind)==Key::Broken&&condition(22)==Key::Paranoid&&condition(50)==Key::Uneasy);
    gauge::Meter indicator;indicator.change(42,0,1100);indicator.echo(8200,st,cfg,false);
    assert(indicator.until>8200&&indicator.phrase>=0&&indicator.phrase<5);
    st.recover(48,cfg);assert(st.mind==100);
    indicator.echo(8500,st,cfg,false);assert(indicator.until==0);
    cfg.psyche=false;st.cost(cfg,18,true);assert(st.mind==100);
    log.write("New interactions done.");
    std::puts("OK direct meal, drink, 4 limb confirmations, rejected impact, occupied space, no duplicate, model cleanup and sanity");
}
