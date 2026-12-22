#pragma once
static void volumeImport(const fs::path& scratch,Options c,Log& log,const fs::path& fixture){
    using namespace carrion;
    auto old=std::make_unique<ArchiveV7>();std::string bytes;
    if(fixture.empty()){
        auto sample=std::make_unique<Story>();sample->time=375;sample->intro=1;sample->add({Raw,2,8,355,0});
        sample->social.add(1016,301).trust=22;sample->history.count=sample->history.cursor=1;sample->history.files[0].id=76;sample->diary.pages[3].step=2;
        std::memcpy(old->prefix,sample.get(),sizeof(old->prefix));
        old->data.owner=hash("player_three");old->data.profile=2;old->data.stock.qty[0]=1;old->data.sum=old->data.check();old->token=43;
        old->sum=State::checksum(old.get(),offsetof(ArchiveV7,sum));
        bytes.assign(reinterpret_cast<const char*>(old.get()),sizeof(*old));
    }else{
        bytes=readLimited(fixture,sizeof(*old));assert(bytes.size()==sizeof(*old));std::memcpy(old.get(),bytes.data(),bytes.size());
    }
    c.slot=int(old->data.profile);auto home=scratch/("V7_import_"+std::to_string(old->token));fs::create_directories(home/"CarrionProfiles");
    char name[98]{};std::snprintf(name,sizeof(name),"Cannibalism_%02d_%08X_%08X.v7.dat",c.slot,old->data.owner,old->token);
    auto path=home/"CarrionProfiles"/name;assert(writeAll(path,bytes.data(),bytes.size(),false));
    auto dest=std::make_unique<Storage>();dest->data.owner=old->data.owner;dest->data.profile=old->data.profile;
    assert(dest->openFull(home,old->data.owner,c,log,old->token));assert(dest->location!=path&&dest->location.string().find(".v8.dat")!=std::string::npos);
    assert(!std::memcmp(&dest->story,old->prefix,sizeof(old->prefix))&&!dest->story.five.stage&&!dest->story.five.origins[0].code);
    dest->story.five.stage=5;dest->story.five.picks[4]=2;assert(dest->save(dest->data));
    dest->story.five.stage=21;assert(!dest->save(dest->data));
    assert(dest->loadFull(dest->location)&&dest->story.five.stage==5&&dest->story.five.picks[4]==2);
    assert(readLimited(path,bytes.size())==bytes);
    std::printf("OK 5.0 | %s v7 -> v8, byte for byte prefix, bad state refused, decisions persist\n",fixture.empty()?"synthetic":"local snapshot");
}
static void testVolume(const fs::path& scratch,Options c,Log& log){
    using namespace replay;using namespace carrion;using namespace carrion::volume;
    volumeImport(scratch,c,log,{});
    if(fs::is_directory("imports"))for(auto& path:fs::directory_iterator("imports")){
        if(path.path().extension()==".dat")volumeImport(scratch,c,log,path.path());
    }
    assert(c.mod.folio&&c.mod.vMap&&c.mod.visual&&c.mod.time[13]>3000&&c.mod.vWeek==7&&c.mod.vMail==1440);
    {
        auto record=std::make_unique<Story>();auto& b=*record;
        b.time=72;b.history.cursor=b.history.count=1;auto& history=b.history.files[0];
        history.id=78;history.model=13;history.death=900;history.town=history.source=1;
        auto& f=b.five;auto& last=f.lastDish;last.model=13;last.death=900;last.origin=1;last.male=1;
        rememberLot(b,c);assert(!f.oldCase);
        last.fileId=78;history.subject=666;rememberLot(b,c);assert(!f.oldCase);history.subject=0;
        rememberLot(b,c);assert(f.oldCase==78);b.add({Raw,2,0,72,0},last);b.time+=4320;
        State st{};advanceCase(b,st,c,0);assert(f.identified&&!std::strcmp(f.origins[0].label,"Eli Voss")&&!history.name[0]);
        for(int i=1;i<=4;++i){b.time+=1500;advanceCase(b,st,c,0);}
        assert(history.lead==HONEST&&b.history.copies==1&&b.valid());
        std::puts("OK 5.0 | eligible anonymous meal linked, historical and named records excluded, no actor renamed, statement reaches paper");
    }
    int totals[4]{};int n=0;
    for(int bits=0;bits<16384;++bits)for(int outcome=0;outcome<3;++outcome){
        auto clone=std::make_unique<Story>();auto& b=*clone;auto& f=b.five;State s{};
        for(int i=0;i<15;++i){
            if(f.due>b.time){assert(liveStage(b,c.mod)<0);b.time=f.due;}
            if(i==11){assert(liveStage(b,c.mod)<0);b.time=7*1440;}
            assert(liveStage(b,c.mod)==i);
            int a=i==4?outcome:((bits>>(i-(i>4)))&1);
            advanceCase(b,s,c,a);assert(f.stage==i+1&&f.picks[i]==a);
        }
        assert(b.valid()&&f.ending>0&&f.ending<4&&liveStage(b,c.mod)<0);
        ++totals[f.ending];++n;
        for(int i=0;i<3;++i){
            auto due=f.verdict+f.dayAt(i)*1440;
            assert(!f.ready(due-1,i)&&f.ready(due,i)&&f.nextMail(due)==i);
            assert(f.letterIndex(i)==3*outcome+i);f.readMail|=1<<i;
        }
    }
    assert(totals[1]&&totals[2]&&totals[3]);
    std::printf("OK 5.0 | %d full paths through 6 chapters, endings %d / %d / %d, 9 scheduled letters\n",n,totals[1],totals[2],totals[3]);
    assert(Controls::combine({},0x380,false).folio);assert(!Controls::combine({},0x380,false).journal);
    assert(clinicOpen(0,8*60)&&!clinicOpen(0,18*60)&&clinicOpen(2,7*60)&&!clinicOpen(2,36*60));
    newMap=true;replay::site=volume::site(1);heroModel=hash("player_three");available=false;blade=true;fire=false;watch=false;lost=0;
    mission=online=paused=child=living=animal=protectedNpc=rider=combat=held=cycle=water=mask=arriveEarly=sleepy=cinematic=false;
    auto session=std::make_unique<Session>();auto& mod=*session;mod.cfg=c;mod.cfg.mod.intro=0;mod.cfg.mod.compat=0;
    mod.base=scratch/"testV";fs::create_directories(mod.base);mod.system.init(fs::absolute("../RDR2"),mod.cfg);
    assert(mod.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log,true));
    U now=100;auto frame=[&](U inc,Controls k=Controls{}){now+=inc;mod.frame(now,true,k);};
    auto tap=[&](bool Controls::*key){Controls k{};k.*key=true;frame(750,k);frame(120);};
    auto& p=mod.system.pages;auto& b=mod.bag.file.story;auto& f=b.five;auto& map=mod.system.folioMap;
    frame(0);frame(16000);frame(6500);frame(3900);
    assert(mod.bag.file.ready&&mapPins.size()==2&&mapNameCalls>=2&&map.caption==0&&mod.system.effects.conversation.plays>0);
    int initial=generated;
    frame(2000);assert(generated==initial);
    paused=true;frame(50);assert(mapPins.size()==2);paused=false;frame(50);frame(6500);
    tap(&Controls::journal);assert(p.mode==Pages::Journal);tap(&Controls::up);assert(p.mode==Pages::Volume);
    assert(p.folio.line==0&&mod.system.effects.conversation.plays);
    tap(&Controls::enter);assert(p.folio.detail);tap(&Controls::down);tap(&Controls::enter);
    assert(f.stage==1&&f.picks[0]==1);
    frame(1800);assert(map.pins[0].z==17&&mapPins.size()==2);
    tap(&Controls::enter);tap(&Controls::enter);assert(f.stage==1);
    for(int i=1;i<8;i++){tap(&Controls::next);assert(p.folio.tab==i);tap(&Controls::down);}
    tap(&Controls::back);assert(p.mode==Pages::Closed);
    mission=true;frame(250);assert(mapPins.empty());mission=false;frame(500);frame(6400);assert(mapPins.size()==2);
    auto x=mod.context(replay::site,now);auto& panel=p.folio;auto& w=mod.system.world;
    auto decide=[&](int section,int row,int action){
        panel.enter(section);panel.row=row;FolioPanel::Page page;panel.describe(page,x,10*60,true);
        assert(page.n>action);panel.pick=action;panel.decide(x,w,page,10*60,true);assert(!panel.warning);
    };
    for(int lang=0;lang<2;++lang){
        assert(mod.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),lang?"en":"fr",log,true));
        for(int i=0;i<8;++i)for(int j=0;j<FolioPanel::count(x,i);++j){
            panel.enter(i);panel.row=j;FolioPanel::Page page;panel.describe(page,x,600,true);assert(page.head.size()&&page.top.size()&&page.n<=3);
        }
    }
    for(int i=1;i<15;++i){
        b.time=std::max(b.time,f.due);if(i==11)b.time=std::max(b.time,f.lastSlip+7*1440);
        x.v=volume::site(scenesV[i].town);decide(0,0,i==4?2:0);assert(f.stage==i+1);
    }
    assert(f.ending==1);b.time+=32*1440;
    for(int i=0;i<3;++i){x.v=volume::site(lettersV[f.letterIndex(i)].town);decide(6,i,1);}
    assert(f.readMail==7);
    for(int i=0;i<19;++i){
        x.v=volume::site(i);decide(3,i,1);assert(f.trail[i]==1);b.time=f.arrive[i];x.v=volume::site(atlasV[i].end);
        decide(3,i,1);assert(f.trail[i]==2);
    }
    assert(f.letters==19);
    for(int i=0;i<6;++i){x.v=volume::site(lettersV[i+9].town);decide(2,i,1);assert(f.kin[i].visits==1);}
    for(int i=0;i<8;++i){
        x.v=volume::site(offices[i],true);b.time+=1441;decide(1,i,2);int before=f.vouchers;decide(1,i,1);assert(f.vouchers==before-1);
    }
    f.exposeV(0,100,b.time);f.exposeV(1,100,b.time);f.exposeV(2,100,b.time);
    assert(f.numSick()==2);b.time+=500;x.now+=5000;map.pulse(x,w,false);assert(f.phase[0]==2&&f.phase[1]==2);
    for(int i=0;i<2;++i){x.v=volume::site(destinations[i]);decide(1,0,0);assert(f.phase[i]==3);}
    x.v=volume::site(1,true);decide(1,0,1);assert(f.phase[0]==4&&f.phase[1]==4);
    b.time+=360;x.now+=5000;map.pulse(x,w,false);assert(f.numSick()==0&&f.cured==2);
    f.exposeV(2,105,b.time);b.time+=500;x.now+=5000;map.pulse(x,w,false);assert(f.phase[2]==2);
    x.v=volume::site(6);decide(1,1,0);assert(f.phase[2]==3);x.v=volume::site(1);decide(5,0,0);assert(f.quiet==1);
    decide(5,1,0);b.time+=5;ordinary(x.data(),b,c,Regular,1);x.now+=5000;map.pulse(x,w,false);assert(f.success==1&&!f.resolve);
    for(int i=9;i<=13;++i){
        mod.bag.portion={Raw,2,i,b.time,0};mod.bag.origin={900,501,0,1,0,b.time};
        assert(mod.bag.harvest(c,1)==1&&b.count==1&&f.origins[0].code);
        auto id=f.origins[0].code;decide(4,0,0);assert(f.origins[0].dish==i-8&&f.origins[0].code==id&&x.data().stock.qty[Plain]==1);
        decide(4,0,0);assert(!x.data().stock.sum()&&!b.count&&f.lastDish.code==id);
    }
    assert(f.dayGoal(b.time)==0);
    mod.bag.portion.part=10;assert(mod.bag.harvest(c,1)==1);auto id=f.origins[0].code;
    assert(mod.bag.cook(Act::Roast,c,log)==Key::Ready&&f.origins[0].code==id);
    assert(mod.bag.eat(Plain,c,log)&&f.lastDish.code==id&&!b.count);
    f.pendingAward=1;f.pendingCut=mod.bag.portion;f.pending=mod.bag.origin;f.pending.code=++f.serial;
    decide(4,0,0);assert(!f.pendingAward&&b.count==1);decide(4,0,2);assert(!b.count);
    f.route=7;f.trail[7]=1;map.drawPins(x);assert(mapPins.size()>=2);
    // A v5 wheel portion and an explicit separation have different failure policies.
    assert(Pages::wheelSize(x)==18&&Pages::pieceAt(14)==1&&Pages::pieceAt(17)==4);
    mod.cfg.anim=false;available=true;offset=1;blade=true;watch=false;lost=0;causeTime=5045;limbHit=4;
    auto corpse=Body::identify(body);int before=shots;
    canDetach=false;mod.menu.body=corpse;
    mod.begin(Act::ArmL,replay::site,x.now,1,true);assert(mod.work.detach);mod.finish(replay::site,x.now+300);
    assert(mod.work.struck);mod.finish(replay::site,x.now+800);
    assert(shots==before+1&&!b.count&&!mod.evidence.taken(corpse,Act::ArmL));
    canDetach=true;mod.menu.body=corpse;
    mod.begin(Act::ArmL,replay::site,x.now+1800,1,true);mod.finish(replay::site,x.now+2100);mod.finish(replay::site,x.now+2800);
    assert(shots==before+2&&b.count==1&&b.stock[0].part==1&&!f.pendingAward&&!mod.evidence.part(corpse,10,c));
    assert(!mod.evidence.part(corpse,1,c)&&mod.evidence.part(corpse,9,c));
    std::puts("OK 5.0 | explicit separation, no award on failure, confirmed limb once, shoulder conflict blocked");
    assert(x.save());auto snapshot=f;assert(mod.bag.file.loadFull(mod.bag.file.location));assert(!std::memcmp(&snapshot,&f,sizeof(f)));
    mod.pause(true);assert(mapPins.empty());newMap=false;
    std::puts("OK 5.0 | F4 + Up, 8 tabs, both languages, actual session flow, sticky map, 19 routes, clinics and vouchers, kin, 3 ailments, 6 dishes, relapse, lot ID, retry and reload");
}
