#pragma once
static void newFeatures(const fs::path& dir,Options c,Log& log){
    using namespace carrion;using namespace replay;
    auto home=dir/"continuity";fs::create_directories(home);c.lang="fr";c.mod.live=1;
    auto root=fs::absolute("../RDR2");auto mod=root/"lml/Cannibalism";
    auto s=std::make_unique<Session>();s->base=home;s->cfg=c;s->me=hero;s->player=0;s->bag.id=1;s->system.init(root,s->cfg);
    assert(s->lang.load(mod/"languages","fr",log));assert(s->bag.file.open(home,heroModel,c,log));
    fire=blade=water=mission=online=mask=paused=combat=held=cycle=sleepy=rider=child=animal=false;
    watch=true;available=false;activeFx=false;npcOffset=0;extraPose=extraModel=0;
    auto x=s->context(site,220000);auto& b=x.book();auto& t=x.c.mod;auto& h=b.social;auto& a=b.history;auto& l=b.life;
    auto& w=s->system.world;auto& fx=s->system.effects;
    assert(w.hasLine(2111)&&w.hasLine(2431)&&!w.hasLine(2432)&&!w.hasLine(-1));
    s->system.attach(x);b.intro=1;b.time=600;h.district=Frontier::regionCode(site);w.candidate=eye;
    assert(w.beginTalk(x));auto& r=*h.find(w.partner);
    r.trust=64;r.visits=6;r.promises=1;
    auto& wife=l.person(h,r);wife.voice=1;wife.town=1;wife.home=site;strcpy_s(r.name,"Anne");
    auto& husband=h.add(500,88);husband.visits=9;husband.trust=70;husband.lastPlace=site;strcpy_s(husband.name,"Elie");
    auto& q=l.person(h,husband);q.voice=0;q.met=1;Frontier::linkSocial(b,husband,q);
    assert(q.ties[0]==r.id&&wife.ties[0]==husband.id&&wife.rank(r)==5);
    for(int k=0;k<32;++k){
        bool seen[64]{};q.line=-1;
        for(int i=0;i<64;++i){
            assert(w.narrate(x,eye,husband,k));int n=w.quote-64*k;
            assert(n>=0&&n<64&&!seen[n]&&!w.words(w.quote).empty());seen[n]=true;
        }
    }
    assert(w.narrate(x,eye,husband,19));int last=w.quote;
    fx.playSpeech(x,w);assert(fx.conversation.plays==1);
    auto& v=b.victims[0];b.total=1;v.model=88;v.death=77;v.origin=1;v.where=site;
    v.when=b.time=30*1440;strcpy_s(v.name,"Elie");v.bits=1;
    auto f=openCase(b,c,0,500);assert(f);auto& m=l.memory(a,*f);
    assert(m.line==last&&m.voice==0&&m.contacts[0]==r.id&&m.strength>70&&m.spouse);
    b.time+=180;assert(updateCase(b,c,*f));assert(wife.loss==f->id&&wife.grieving>b.time);
    assert(Frontier::lampCue(b,r,*f)==0&&Pages::posted(b,1,b.time)==0&&Pages::posted(b,2,b.time)<0);
    w.subjectTab=2;assert(!w.respond(x,r,0)&&w.quote==2048);
    x.now+=900;assert(!w.respond(x,r,1)&&f->lead==ENROUTE);w.returnTrip(x);
    assert(f->lead==GATHERED);x.now+=900;assert(!w.respond(x,r,2)&&f->step==MOURNING);
    assert(w.quote>=2064&&w.quote<2072&&m.line==last);w.endTalk();
    assert(x.save());auto copy=std::make_unique<Storage>();assert(copy->open(home,heroModel,c,log));
    auto& recovered=copy->story;auto oldCase=recovered.history.find(f->id);
    assert(oldCase&&oldCase->step==MOURNING&&recovered.life.memory(recovered.history,*oldCase).line==last);
    assert(recovered.life.person(recovered.social,*recovered.social.find(r.id)).loss==f->id);
    w.inner=Key::VoZGhostA;w.echoCase=f->id;fx.memory(x,w,false);assert(fx.audio.plays==1&&m.echo);
    assert(Pages::posted(b,1,b.time)<0);
    fx.tryChapter(x,w);assert(fx.tune==0);x.now+=7000;fx.playSpeech(x,w);assert(fx.tune<0&&fx.ambience.plays);
    std::puts("OK named notices, guide voice and melody trigger");
    std::puts("OK Valentine: 2048 reachable variations, spouse, search, truth, keepsake, last voice and saved memory");
    auto& other=b.victims[1];other.model=69;other.when=b.time;other.where=site;other.origin=1;other.death=52;other.bits=1;
    auto cold=openCase(b,c,1);assert(cold);b.time+=600;updateCase(b,c,*cold);assert(cold->live());
    cold->reports=1;b.time+=10000;updateCase(b,c,*cold);
    auto& coldMem=l.memory(a,*cold);assert((coldMem.network&0x7fffeu)==0x7fffeu);
    b.time+=1440*t.retention+1;updateCase(b,c,*cold);assert(cold->step==DORMANT);
    other.found=1;assert(updateCase(b,c,*cold)&&coldMem.reopened==b.time&&cold->live());
    b.time+=10081;updateCase(b,c,*cold);assert(cold->step==DORMANT);
    assert(routeMinutes(1,14)>routeMinutes(1,10));assert(b.valid());
    std::puts("OK 18 destinations, new evidence, reopened for seven days, no repeated reopening");
    assert(Controls::combine({},0x8300,false).talk&&Controls::combine({},0x302,false).journal);
    assert(Controls::combine({},0x1000,true).enter&&!Controls::combine({},0x1000,false).enter);
    assert(Controls::combine({},0x2000,true).back&&Controls::combine({},0x304,false).guide);
    w.candidate=eye;r.resent=0;r.trust=88;r.fear=0;assert(w.beginTalk(x));
    for(int k=0;k<8;++k){
        h.plan={};w.startPlan(x,r);assert(w.planning==1);w.outing=k;w.planning=4;
        assert(w.choosePlan(x,r,0,0,true)&&h.plan.status==1&&h.plan.due>b.time&&l.trip==k);
        b.time=h.plan.due;l.cancel=0;l.late=10;w.endTalk();w.advancePlan(x);
        assert(h.plan.status==1&&h.plan.due==b.time+10);
        b.time=h.plan.due;w.advancePlan(x);assert(h.plan.status==2&&wife.lastTrip==k);
        w.abandon(b);w.candidate=eye;assert(w.beginTalk(x));
    }
    h.plan={};w.startPlan(x,r);w.planning=4;assert(w.choosePlan(x,r,0,0,true));
    l.cancel=1;w.endTalk();b.time=h.plan.due;w.advancePlan(x);assert(h.plan.status==4);
    std::puts("OK chorded controller, eight plans, delays, meetings, cancellation");
    for(int k=0;k<6;++k){
        Nightwalk walk;walk.kind=k;walk.origin=site;walk.point=site;
        assert(!walk.passed(site,0,0.f));Vec target=site;target.y+=13;
        if(k==2||k==5){assert(!walk.passed(target,5100,180.f)&&walk.phase);assert(walk.passed(site,5400,180.f));}
        else assert(walk.passed(k==1?site:target,5100,180.f));
    }
    b.illness[0]={b.time+60*t.delay[0],b.time+60*t.delay[0]+3000,0};
    symptoms(b,t);assert(l.stages[0]==1);++b.time;symptoms(b,t);assert(l.stages[0]==2);
    b.time=b.illness[0].onset;symptoms(b,t);assert(l.stages[0]==3);b.time+=721;symptoms(b,t);assert(l.stages[0]==4);
    b.illness[0]={};l.convalescence[0]=b.time+500;symptoms(b,t);assert(l.stages[0]==5);
    b.time+=240;symptoms(b,t);assert(l.stages[0]==6);b.time+=300;symptoms(b,t);assert(!l.stages[0]);
    l.sweat=l.mud=80;positive(x.data(),b,c,WASH,1);assert(!l.mud&&!l.sweat);
    auto hiddenLines=w.lines;w.lines.reset();assert(!w.narrate(x,eye,r,0));w.lines=hiddenLines;
    std::puts("OK six walking dream objectives, six illness phases, wash, missing data fallback");
    auto legacy=std::make_unique<ArchiveV5>();legacy->magic=0x43424135;legacy->version=5;legacy->size=sizeof(ArchiveV5);
    legacy->data=copy->data;legacy->token=copy->token;std::memcpy(legacy->prefix,&recovered,sizeof(legacy->prefix));
    legacy->sum=State::checksum(legacy.get(),offsetof(ArchiveV5,sum));
    auto old=dir/"migration5";fs::create_directories(old);auto file=copy->location.filename().wstring();
    file.replace(file.find(L".v8."),4,L".v5.");assert(writeAll(old/file,legacy.get(),sizeof(*legacy),false));
    auto migrated=std::make_unique<Storage>();assert(migrated->open(old,heroModel,c,log));
    assert(!std::memcmp(&migrated->story,legacy->prefix,sizeof(legacy->prefix)));
    for(int i=0;i<4;i++){migrated->story.life.energy=42+i;assert(migrated->save(migrated->data));}
    auto target=migrated->location;
    for(auto ext:{L"",L".bak",L".bak.2"}){
        auto path=target;path+=ext;std::ofstream(path,std::ios::binary|std::ios::trunc)<<"corrupt";
    }
    auto rescue=std::make_unique<Storage>();assert(rescue->open(old,heroModel,c,log)&&rescue->rescued&&rescue->story.life.energy==42);
    assert(rescue->save(rescue->data)&&readLimited(old/file,100000).size()==sizeof(*legacy));
    assert(b.valid());wife.line=2432;assert(!b.valid());wife.line=-1;
    std::puts("OK 4.0 archive -> v8 migration, triple corruption recovery, bounds and preserved original");
}
