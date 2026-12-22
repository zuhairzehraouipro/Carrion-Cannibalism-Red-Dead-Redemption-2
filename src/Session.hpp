#pragma once
#include "Runtime.hpp"

struct Work{
    Act a{Act::None};Body body{};Vec origin{};
    U turn{},finish{};int part{},stars=2;Vec spot{};H cause{};bool sick{},detach{};bool covert{},observed{},startScenario{},struck{};U checkWitness{},approach{};
};
struct Session{
    carrion::Runtime system{};
    carrion::Context context(Vec v,U now){return {cfg,lang,bag,evidence,ui,log,me,player,v,now};}
    Options cfg{};Lang lang{};Log log{};fs::path base{};
    Catalog::Status catalogStatus=Catalog::Status::Off;
    bool prepared{},warned{},blocked{},imageLogged{},releaseKey{};
    int delay=150,me{},player{};H model{};
    U warm{},settle{},nextScan{},nextTime{},cool{},assetDeadline{},hint{};
    Minute minute{};
    Inventory bag{};Survival needs{};Honor honor{};Evidence evidence{};
    Feed ui{};Prompts buttons{};Menu menu{};Act selected{Act::None};Work work{};
    gauge::Meter meter{};Shortcut keys{};pose::Motion motion{};Portions amounts{};
    void init(const fs::path& dir){
        base=dir;cfg.read(base/L"Cannibalism.ini");
        if(!cfg.enabled)return;
        if(cfg.mod.live)system.init(dir,cfg);
        log.init(base/L"Cannibalism.log",cfg.log);
        meter.pulsePath=base/L"lml"/L"Cannibalism"/L"sounds"/L"pulse.wav";
        log.write("INI=%d | language=%s | slot=%d | scan=%d ms | delay=%d s",
            int(fs::exists(base/L"Cannibalism.ini")),cfg.lang.c_str(),cfg.slot,cfg.scan,cfg.start);
        if(!lang.load(base/L"lml"/L"Cannibalism"/L"languages",cfg.lang,log)){
            log.write("Missing required language keys. Script disabled.");cfg.enabled=false;
        }
    }
    void closeMenu(){
        buttons.hide();menu={};selected=Act::None;nextScan=0;
    }
    void pause(bool reset=false,bool mapOpen=false){
        if(cfg.mod.live){
            if(system.inSession&&bag.file.ready&&system.world.changed&&bag.file.save(bag.file.data))system.world.changed=false;
            if(system.pages.mode==carrion::Pages::Intro&&!bag.file.story.intro)system.pages.read=false;
            system.close(reset,mapOpen);
        }
        motion.release();keys.close();meter.stop();
        closeMenu();work={};needs.pause();ui.release();nextTime=0;settle=0;releaseKey=true;minute=0;
        evidence.wetAt=0;
        if(reset){me=0;model=0;blocked=false;bag={};needs={};evidence={};}
    }
    void prepare(){
        if(prepared)return;
        honor.init(cfg,log);
        catalogStatus=Catalog::build(base/L"lml",cfg,log);prepared=true;
    }
    void loadProfile(){
        if(!bag.file.open(base,model,cfg,log)){
            ui.message(lang[Key::Blocked]);log.write("Cannot open profile %08X. Actions disabled.",model);
            blocked=true;return;
        }
        bag.init(me,cfg,log);
        if(!warned&&cfg.catalog&&!bag.native){
            ui.message(lang[catalogStatus==Catalog::Status::Created?Key::Built:Key::Missing]);
            warned=true;
        }
        log.write("Profile %08X active. Stored portions=%d | craving=%d",model,bag.list().sum(),bag.file.data.dependent);
    }
    void refresh(Vec v,U now){
        const bool offeredCooking=menu.find(Act::Roast)>=0;
        nextScan=now+U(cfg.scan);menu={};
        const bool seated=campSeat(me);
        if(!seated&&scenario(me)&&!keys.open)return;
        Body body=(seated||keys.open)?Body{}:evidence.closest(me,v,cfg);
        if(body.p){
            bool blade=knife(me),sneak=stealth(me);
            bool watched=cfg.stealth&&!(sneak&&blade)&&seen(v,me,cfg);
            Key label=gate(watched,sneak,blade,cfg);
            if(label!=Key::Harvest){
                if(cfg.mod.live&&label==Key::NeedKnife&&(cfg.bite||cfg.drink)){
                    menu.body=body;
                    for(Act a:{Act::Bite,Act::Drink})if(evidence.offers(body,a,cfg))menu.entries[menu.n++]={a,a==Act::Bite?Key::Bite:Key::Drink,0};
                    if(menu.n)return;
                }
                if(now>=hint){ui.message(lang[label]);hint=now+6500;}
                return;
            }
            menu.actions(body,evidence,cfg);return;
        }
        const bool low=stealth(me)||seated;
        if(!low&&cfg.crouch&&!keys.open)return;
        amounts=bag.list();
        bool relax=bag.file.data.canCalm(cfg);
        H ration=cfg.mod.live&&keys.open?carrion::Frontier::provision(bag):0;
        bool carry=cfg.mod.live&&cfg.mod.care&&keys.open;
        bool atSource=carry&&game(0xDDE5C125AC446723,me);
        if(!amounts.sum()&&!relax&&!ration&&!(carry&&(atSource||bag.file.story.social.sips))){
            if(keys.open){ui.message(lang[Key::Empty]);keys.close();}
            return;
        }
        bool fire=(cfg.mod.live&&seated)||campFire(v,cfg.camp);
        bool canEat=keys.open||low||fire;
        menu.build(amounts,fire,canEat,cfg,relax);
        if(ration)menu.entries[menu.n++]={Act::Ordinary,ration==hash("consumable_apple")?Key::Apple:
            ration==hash("consumable_bread_roll")?Key::Bread:Key::Beans,1};
        if(carry){
            auto& h=bag.file.story.social;
            if(h.sips)menu.entries[menu.n++]={Act::Sip,h.dirtyWater?Key::SipMud:Key::Sip,h.sips};
            if(atSource&&h.sips<3)menu.entries[menu.n++]={Act::Fill,Key::Fill,0};
            if(fire&&h.sips&&h.dirtyWater)menu.entries[menu.n++]={Act::Purify,Key::Purify,0};
        }
        if(!menu.n&&keys.open){ui.message(lang[Key::Empty]);keys.close();}
        const bool justOpened=keys.open&&selected==Act::None;
        if(!offeredCooking&&menu.find(Act::Roast)>=0)selected=Act::Roast;
        if(justOpened&&fire){
            for(Act a:{Act::EatPlain,Act::EatMint,Act::EatRoot})if(menu.find(a)>=0){selected=a;break;}
        }
    }
    void dismiss(U now,Key msg=Key::Total){
        if(msg!=Key::Total)ui.message(lang[msg]);
        if(cfg.mod.live)system.props.release();
        motion.release();keys.close();closeMenu();work={};releaseKey=true;cool=now+700;
    }
    void react(Vec v,int target,bool observed,bool first=true){
        if(cfg.honor&&first){
            const int amount=honor.apply(cfg.loss);
            if(amount)ui.message(lang.format(Key::Honor,amount));
        }
        if(!observed||!(district(v)?cfg.town:cfg.wild))return;
        const bool hidden=cfg.mask&&masked(me);
        game<void>(0xF60386770878A98F,player,0x4E5F23F2u,0,target,int(!hidden));
        ui.message(lang[hidden?Key::Masked:Key::Crime]);
        log.write("Witness | location=%d | masked=%d",district(v),int(hidden));
    }
    void finish(Vec v,U now){
        const Act a=work.a;const Body b=work.body;
        int previous=bag.file.data.mind;
        if(remains(a)){
            const bool modern=cfg.mod.live!=0;
            const bool collect=modern&&(a==Act::Harvest||cutting(a));
            if(!b.close(me,v,cfg)||(!work.struck&&!(collect&&cfg.mod.wheel?evidence.part(b,work.part,cfg):evidence.offers(b,a,cfg))))
                return dismiss(now,Key::Interrupted);
            if(modern){
                int stars=work.stars;
                if(a==Act::Drink&&ageSeconds(b)>cfg.mod.drinkAge*35)stars=1;
                bag.origin={b.model,b.time,0,district(v),0,bag.file.story.time};
                if(cfg.mod.folio&&!cfg.mod.safe)bag.origin.male=game(0x6D9F5FAA7488BA46,b.p)!=0;
                if(auto rec=evidence.find(b);rec&&rec->victim>=0&&rec->victim<96){
                    auto& victim=bag.file.story.victims[rec->victim];
                    if(victim.model==b.model&&victim.death==b.time)std::memcpy(bag.origin.label,victim.name,56);
                }
                bag.portion={Raw,stars,work.part,bag.file.story.time-int(ageSeconds(b)>300)*(60*cfg.mod.fresh+1),work.sick?1:0};
            }
            const bool observer=seen(v,me,cfg);
            if(!work.struck&&observer&&cfg.stealth&&!work.covert)return dismiss(now,Key::Watched);
            if(cutting(a)&&(!modern||work.detach)){
                if(!work.struck){
                    pose::joint(b,a,work.spot);
                    if(!pose::impact(b,a,me,v,cfg)){
                        return dismiss(now,Key::TooClose);
                    }else{
                    work.struck=true;work.startScenario=false;work.finish=now+430;
                        work.observed|=observer;
                        return;
                    }
                }
                if(!severed(b.p,a)){
                    log.write("No sever confirmation for part=%d. No automatic retry.",limbIndex(a));
                    return dismiss(now,Key::Resist);
                }
            }
            if(a==Act::Harvest||collect){
                int quantity=modern?(work.part==0&&work.stars>1?cfg.portion:1):0;
                if(modern&&work.struck){
                    auto& f=bag.file.story.five;bag.origin.code=++f.serial;
                    f.pending=bag.origin;f.pendingCut=bag.portion;f.pendingAward=1;
                }
                int n=bag.harvest(cfg,quantity);
                if(n<=0&&modern&&work.struck){
                    auto& done=evidence.mark(me,b,minute,cfg,a);done.parts|=1u<<work.part;
                    system.world.changed=true;log.write("5.0 | confirmed part awaiting satchel space");
                }
                if(n<=0)return dismiss(now,!n?Key::Full:Key::InventoryError);
                if(!modern||cfg.mod.messages)ui.message(lang.format(Key::Collected,lang[Key::Raw],n),Raw);
                if(modern){
                    if(cfg.mod.messages)ui.message(lang.format(Key::CollectedCut,cutName(lang,work.part),work.stars));
                    if(cutting(a)){
                        bag.file.data.cost(cfg,cfg.lossCut,false);
                        if(cfg.mod.parts&&work.struck&&severed(b.p,a))
                            system.props.request(work.spot,system.parts.get(work.part,b.model),now);
                    }
                }
            }else{
                if(!bag.perform(a,cfg))return dismiss(now,Key::InventoryError);
                if(a==Act::Bite||a==Act::Drink){
                    if(a==Act::Bite)needs.meal(me,Raw,now,minute,cfg);
                    else{
                        if(modern)changeCore(me,0,cfg.mod.bloodHP);
                        changeCore(me,1,modern?cfg.mod.bloodSP:20);changeCore(me,2,modern?cfg.mod.bloodDE:12);
                        needs.last=minute;needs.partial=0;needs.fx.start(now,true,cfg);
                    }
                    ui.message(lang[a==Act::Bite?Key::Fed:Key::Sipped]);
                }else ui.message(lang[Key::Severed]);
            }
            auto& record=evidence.mark(me,b,minute,cfg,a);
            bool report=(observer||work.observed)&&!record.reported;
            bool first=record.used==actionBit(a)&&!record.parts;
            if(modern)system.world.record(context(v,now),b,record,work.part,a,observer||work.observed,system.people);
            if(modern&&record.victim>=0&&record.victim<96){
                auto& story=bag.file.story;auto& victim=story.victims[record.victim];
                auto identify=[&](carrion::LotV& lot){
                    if(!lot.code||!lot.death||victim.death!=lot.death||victim.model!=lot.model||lot.when!=story.time||lot.origin!=district(v))return;
                    if(victim.name[0])std::memcpy(lot.label,victim.name,56);
                    if(auto related=carrion::sameCase(story,record.victim))lot.fileId=related->id;
                };
                if(collect)for(int j=story.count-1;j>=0&&story.five.origins[j].code==story.five.serial;--j)identify(story.five.origins[j]);
                if(a==Act::Bite||a==Act::Drink){identify(story.five.lastDish);carrion::rememberLot(story,cfg);}
            }
            react(v,b.p,report&&!(modern&&system.world.delaying),first);
            record.reported|=report&&(district(v)?cfg.town:cfg.wild);
        }else if(cooking(a)||a==Act::Calm){
            if(!(cfg.mod.live&&campSeat(me))&&!campFire(v,cfg.camp))return dismiss(now,Key::Interrupted);
            if(a==Act::Calm){
                if(!bag.perform(a,cfg))return dismiss(now,Key::InventoryError);
                needs.fx.stop();meter.stop();ui.message(lang[Key::Settled]);
            }else{
                Key result=bag.cook(a,cfg,log);
                if(result!=Key::Ready)return dismiss(now,result);
                Part kind=a==Act::Roast?Plain:a==Act::WithMint?Mint:Root;
                ui.message(lang.format(Key::CookedCount,lang[caption[kind]],bag.list().qty[Raw]),kind);
            }
        }else if(canteen(a)&&cfg.mod.live&&cfg.mod.care){
            auto& h=bag.file.story.social;
            if((a==Act::Sip&&(!h.sips||h.water>=100))||
               (a==Act::Purify&&(!h.dirtyWater||!h.sips||(!campSeat(me)&&!campFire(v,cfg.camp))))||
               (a==Act::Fill&&(h.sips>=3||!game(0xDDE5C125AC446723,me))))return dismiss(now,Key::NoAction);
            if(!bag.commit(bag.file.data,[&](State&,carrion::Story& book){
                auto& care=book.social;
                if(a==Act::Sip){
                    --care.sips;care.drinkTime=book.time;care.water=std::min(100,care.water+38);
                    if(care.dirtyWater)carrion::expose(book,0,85,cfg.mod);
                    else carrion::treat(book,2,2);
                    if(!care.sips)care.dirtyWater=0;
                }else if(a==Act::Fill){care.sips=3;care.dirtyWater=1;}
                else care.dirtyWater=0;
                ++care.flash;book.note(carrion::CARE,district(v),int(a));
            }))return dismiss(now,Key::Blocked);
            ui.message(a==Act::Sip?lang.format(Key::WaterLevel,h.water,h.sips):std::string(lang[a==Act::Purify?Key::Boiled:Key::Refilled]));
        }else if(a==Act::Ordinary&&cfg.mod.live){
            H ration=work.cause;
            if(!bag.take(ration))return dismiss(now,Key::InventoryError);
            if(!bag.commit(bag.file.data,[&](State& state,carrion::Story& b2){
                carrion::ordinary(state,b2,cfg,carrion::Regular,district(v));
            })){
                if(!bag.give(ration,1))log.write("Ordinary ration refund failed");
                return dismiss(now,Key::InventoryError);
            }
            system.world.paidMeal=now+800;changeCore(me,0,10);changeCore(me,1,15);
            system.effects.audio.play(cfg,"chew",cfg.mod.volume);ui.message(lang[Key::MealDone]);
        }else if(eating(a)){
            Part kind=edible(a);
            if(!bag.eat(kind,cfg,log))return dismiss(now,Key::InventoryError);
            needs.meal(me,kind,now,minute,cfg);
            ui.message(lang.format(Key::Eaten,lang[caption[kind]]),kind);
        }
        if(cfg.mod.live){
            auto x=context(v,now);
            if(eating(a)||a==Act::Bite||a==Act::Drink)system.bus.emit(a==Act::Drink?carrion::Signal::Drink:carrion::Signal::Eat,work.part,x.zone());
            if(cutting(a)||a==Act::Harvest)system.bus.emit(carrion::Signal::Harvest,work.part,x.zone());
            system.dispatch(x);system.updateTier(x);
            if(!x.save())system.world.changed=true;
        }
        meter.change(previous,bag.file.data.mind,now);
        if(cfg.mod.live&&bag.file.data.mind>previous)ui.message(lang.format(Key::Gain,bag.file.data.mind-previous,bag.file.data.mind));
        if(cfg.sound&&!eating(a)&&a!=Act::Bite&&a!=Act::Drink)game<void>(0x67C540AA08E4A6F5,"SELECT","HUD_SHOP_SOUNDSET",1,0);
        amounts=bag.list();
        log.write("Completed action=%d | raw=%d roast=%d mint=%d root=%d | satiety=%d mind=%d",int(a),amounts.qty[0],
            amounts.qty[1],amounts.qty[2],amounts.qty[3],bag.file.data.satiety,bag.file.data.mind);
        dismiss(now);
    }
    void begin(Act a,Vec v,U now,int piece=-1,bool detach=false){
        auto b=menu.body;
        Work pending{a,b,v,now,now+240};
        bool seated=campSeat(me);
        if(remains(a)){
            if(!b.close(me,v,cfg)||!evidence.offers(b,a,cfg)||scenario(me))return dismiss(now,Key::Interrupted);
            if(cfg.mod.live&&cfg.mod.wheel&&a==Act::Harvest&&piece<0){
                system.pages.wheel(b,now);closeMenu();keys.close();delay=0;return;
            }
            if(cfg.mod.live){
                pending.part=piece>=0?piece:cutting(a)?1+limbIndex(a):0;
                if(pending.part<0||pending.part>13)return dismiss(now,Key::Interrupted);
                pending.detach=cutting(a)&&cfg.mod.visual&&cfg.gore&&!cfg.mod.safe&&(detach||!cfg.mod.folio);
                if(pending.detach&&bag.file.story.five.pendingAward)return dismiss(now,Key::Full);
                pending.stars=carrion::quality(b,bag.file.story.skill,carrion::special(me));
                pending.sick=b.model==hash("a_m_m_armcholeracorpse_01")||b.model==hash("a_f_m_armcholeracorpse_01");
                if(cfg.mod.wheel&&(cutting(a)||a==Act::Harvest)&&!evidence.part(b,pending.part,cfg))return dismiss(now,Key::Interrupted);
            }
            bool blade=knife(me),sneak=stealth(me);
            pending.observed=seen(v,me,cfg);pending.covert=sneak&&blade;
            Key restriction=gate(pending.observed,sneak,blade,cfg);
            if(cfg.mod.live&&(a==Act::Bite||a==Act::Drink)&&restriction==Key::NeedKnife)
                restriction=cfg.stealth&&pending.observed&&!pending.covert?Key::Watched:Key::Harvest;
            if(restriction!=Key::Harvest)return dismiss(now,restriction);
            if(cutting(a)&&!cfg.mod.live){
                Vec target{};if(!pose::safeSpot(b,a,me,target))return dismiss(now,Key::TooClose);
            }
            if((a==Act::Harvest||(cfg.mod.live&&cutting(a)))&&bag.list().sum()>=cfg.limit)return dismiss(now,Key::Full);
            pending.checkWitness=now+550;
            if(cfg.anim){
                pending.startScenario=true;pending.turn=now+360;
                int duration=a==Act::Bite?3960:a==Act::Drink?3660:cutting(a)?3160:2250;
                if(cfg.mod.live&&(a==Act::Harvest||cutting(a))){
                    int rate=100-std::min(32,bag.file.story.skill*2)-(carrion::special(me)?9:0);
                    duration=std::max(1150,cfg.mod.time[pending.part]*rate/100);
                    if(cfg.mod.decay){
                        int seconds=ageSeconds(b);
                        if(seconds>=100&&seconds<720)duration+=400;
                        if(bag.file.story.life.damp>50)duration+=180;
                        if(std::abs(v.z-pos(b.p).z)>.58f)duration+=240;
                    }
                }
                pending.finish=pending.turn+U(duration);
            }
        }else if(cooking(a)||a==Act::Calm){
            if((cfg.crouch&&!keys.open&&!stealth(me)&&!seated)||(!(cfg.mod.live&&seated)&&!campFire(v,cfg.camp)))return dismiss(now,Key::Interrupted);
            if(a!=Act::Calm&&!bag.list().qty[Raw])return dismiss(now,Key::InventoryError);
            if((a==Act::WithMint||a==Act::WithRoot)&&!bag.availableHerb(a))
                return dismiss(now,a==Act::WithMint?Key::NoMint:Key::NoRoot);
            if(cfg.anim&&!scenario(me)){pending.startScenario=true;pending.finish=now+2150;}
        }else{
            if(canteen(a)&&cfg.mod.live&&cfg.mod.care&&keys.open){
                pending.finish=now+(a==Act::Purify?2200:750);
            }else if(a==Act::Ordinary&&cfg.mod.live&&keys.open){
                pending.cause=carrion::Frontier::provision(bag);
                if(!pending.cause)return dismiss(now,Key::InventoryError);
                pending.finish=now+480;
            }else{
            if(!eating(a)||(!keys.open&&!stealth(me)&&!seated&&!campFire(v,cfg.camp)))return dismiss(now,Key::Interrupted);
            if(!bag.list().qty[edible(a)])return dismiss(now,Key::InventoryError);
            if(cfg.anim&&!scenario(me)){pending.startScenario=true;pending.turn=now+190;pending.finish=now+2350;}
            }
        }
        if(pending.startScenario){
            if((a==Act::Bite||a==Act::Drink)&&distSq(v,pos(b.p))>sq(1.16f)){
                pending.approach=now+1200;pending.turn+=1200;pending.finish+=1200;
                game<void>(0x6A071245EB0D1882,me,b.p,1150,.8f,1.f,0.f,0);
            }else motion.request(me,b,a,now,cfg);
        }
        if(cfg.mod.live&&b.p)system.props.keep(b,cfg);
        keys.close();work=pending;closeMenu();delay=25;
    }
    void updateWork(Vec v,U now){
        delay=33;
        if(now>work.finish+1600||distSq(work.origin,v)>sq(work.approach?1.58f:1.05f))return dismiss(now,Key::Interrupted);
        if(work.body.p&&!work.body.close(me,v,cfg))return dismiss(now,Key::Lost);
        if(work.approach){
            if(now<work.approach)return;
            if(distSq(v,pos(work.body.p))>sq(1.38f))return dismiss(now,Key::Lost);
            work.approach=0;work.origin=v;motion.request(me,work.body,work.a,now,cfg);
        }
        if(cfg.mod.live&&cfg.anim&&work.body.p&&!work.struck&&(std::abs(v.z-pos(work.body.p).z)>1.35f||
            game<float>(0xFB6BA510A533DF81,work.body.p)>1.0f))return dismiss(now,Key::Interrupted);
        if(work.body.p&&!work.struck&&now>=work.checkWitness){
            work.checkWitness=now+550;
            if(seen(v,me,cfg)){
                work.observed=true;
                if(cfg.stealth&&!work.covert)return dismiss(now,Key::Watched);
            }
        }
        if(work.startScenario&&now>=work.turn){
            work.startScenario=false;
            motion.start(work.a,model,now,int(work.finish-work.turn)-140);
        }
        motion.tick(work.a,now);
        if(now>=work.finish)finish(v,now);
    }
    bool freeHands()const{
        return game(0x01FEE67DB37F59B2,me)&&!game(0x460BC76A0E10655E,me)&&
            !game(0x4859F1FC66A6278E,me,0)&&!game(0xA911EE21EDF69DAF,me)&&
            !game(0x936F967D4BE1CE9D,player)&&!game(0x9DE327631295B4C2,me)&&
            !game(0x3AA24CCC0D451379,me)&&!game(0xBBCCE00B381F8482,me)&&
            !game(0xEC7E480FF8BD0BED,me);
    }
    void interact(Vec v,U now,Controls input){
        if(!freeHands()){
            if(work.a!=Act::None)dismiss(now);else closeMenu();
            keys.close();keys.last=input;return;
        }
        if(work.a!=Act::None){keys.last=input;return updateWork(v,now);}
        if(now<cool||game<float>(0xFB6BA510A533DF81,me)>0.88f){
            keys.close();keys.last=input;closeMenu();return;
        }
        if(releaseKey){if(pressed(cfg.action))return;releaseKey=false;}
        bool prior=keys.open;keys.sample(input);
        if(prior!=keys.open){closeMenu();if(prior){cool=now+250;return;}}
        if(now>=nextScan)refresh(v,now);
        if(!menu.n){buttons.hide();selected=Act::None;return;}
        if(menu.body.p&&!menu.body.close(me,v,cfg)){closeMenu();return;}
        int i=std::max(0,menu.find(selected));selected=menu.entries[i].a;
        delay=0;
        if(keys.direction&&menu.n>1&&!pressed(cfg.action)&&!input.enter){
            selected=menu.entries[(i+menu.n+keys.direction)%menu.n].a;buttons.hide();return;
        }
        if(keys.open){
            buttons.hide();
            if(keys.done(menu,menu.entries[i],now,cfg))begin(selected,v,now);
            return;
        }
        Event event=buttons.draw(cfg,lang,menu,i);
        if(event==Event::Next){
            selected=menu.entries[(i+1)%menu.n].a;buttons.hide();
        }else if(event==Event::Held)begin(selected,v,now);
        else if(event==Event::Drink)begin(Act::Drink,v,now);
        else if(event==Event::Retry){log.write("Prompt refused. Retrying later.");dismiss(now);}
    }
    void frame(U now,bool focus,Controls input={}){
        delay=150;
        if(!cfg.enabled)return;
        if(!warm)warm=now+sec(cfg.start);
        if(now<warm)return;
        if(game(0xD83C2B94E7508980)){
            if(cfg.mod.live&&system.inSession)link3::queue.enable(false);
            // Never mutate online state, including UI and script globals.
            if(cfg.mod.live&&system.inSession){system.effects.audio.stop();system.effects.conversation.stop();system.effects.ambience.stop();heldByCarrion=0;system=carrion::Runtime{};system.init(base,cfg);}
            menu={};buttons={};ui={};needs={};work={};motion={};keys={};meter={};model=0;me=0;settle=0;bag={};evidence={};blocked=false;
            return;
        }
        if(!focus||(cfg.mod.live&&(game(0xBF7C780731AADBF8)||!game(0x8660EA714834E412)))||game(0xB15CD1CF58771DE1))return pause();
        if(game(0x535384D6067BA42E))return pause(false,true);
        if(!game(0x37F9A426FBCF4AF2))return pause();
        player=game(0x217E9DC48139933D);
        if(player<0||!game(0xBFFB35986CAAE58C,player)||game(0xC8183AE963C58374,player,1))return pause(true);
        const int hero=game(0x096275889B8E0EE0);
        if(!ped(hero)||dead(hero))return pause(true);
        if(!game(0x7964097FCE4C244B,player)||!rendered(hero))return pause();
        const H current=modelOf(hero);
        if(current!=hash("player_zero")&&current!=hash("player_three"))return pause(true);
        if(me!=hero||current!=model){pause(true);me=hero;model=current;}
        if(!settle)settle=now+(cfg.mod.live?sec(cfg.mod.grace):2200);
        if(now<settle||blocked)return;
        const Vec v=pos(me);if(!region(v))return pause();
        prepare();
        if(!bag.file.ready)loadProfile();
        if(!bag.file.ready)return;
        if(cfg.mod.live&&system.inSession&&system.moved(cfg,now,log))return pause(true);
        ui.poll(now,cfg);
        if(!assetDeadline)assetDeadline=now+6200;
        if(!imageLogged&&((ui.ready&&ui.satchel.ready)||now>assetDeadline)){
            log.write("Icons enabled=%d inventory=%d raw=%s/%s loaded=%d | fallback=text",int(cfg.icons),
                int(ui.ready),rawDictionary,symbols[Raw],int(ui.satchel.ready));imageLogged=true;
        }
        needs.fx.tick(now);
        if(now>=nextTime){
            nextTime=now+500;minute=clockMinute();evidence.tick(me,minute,now,cfg);
            int previous=bag.file.data.mind;
            auto result=cfg.mod.live?Key::Total:needs.tick(me,v,now,minute,bag.file,cfg);
            meter.change(previous,bag.file.data.mind,now);
            if(result!=Key::Total)ui.message(lang[result]);
        }
        delay=45;
        if(cfg.mod.live){
            auto x=context(v,now);bool busy=work.a!=Act::None;
            int before=x.data().mind;system.tick(x,minute,busy||keys.open);meter.change(before,x.data().mind,now);
            if(x.data().mind>before)ui.message(lang.format(Key::Gain,x.data().mind-before,x.data().mind));
            bool unsafe=game(0x4859F1FC66A6278E,me,0)||game(0x47E4E977581C5B55,me)||game(0x3AA24CCC0D451379,me);
            auto& p=system.pages;
            if(unsafe&&p.mode!=carrion::Pages::Closed){
                if(p.mode==carrion::Pages::Intro&&!x.book().intro)p.read=false;
                p.close();system.world.endTalk();
            }
            before=x.data().mind;
            if(p.mode!=carrion::Pages::Dream&&system.world.inner>=Key::VoZGhostA&&system.world.inner<=Key::VoZGhostL)system.world.inner=Key::Total;
            // Do not treat the held D-pad from LB + RB + Left (open) as a second command.
            bool changeLanguage=(p.tab==0&&input.prev&&!p.was.prev&&!p.was.guide&&!input.guide&&!input.next)||
                (cfg.languageKey&&input.language&&!p.was.language);
            if(changeLanguage&&p.mode==carrion::Pages::Intro&&!busy&&!unsafe&&!keys.open&&!input.back&&!input.enter){
                if(system.switchLanguage(x,base))closeMenu();
            }else if(input.sample&&!p.was.sample&&p.mode==carrion::Pages::Intro)system.effects.tryChapter(x,system.world);
            if(input.test&&!p.was.test&&p.mode==carrion::Pages::Intro)system.effects.test(x);
            if(p.frame(x,system.world,input,busy||unsafe||(keys.open&&!(input.journal||input.guide)))){
                if(p.mode!=carrion::Pages::Chat)system.world.endTalk();
                if(p.mode==carrion::Pages::Volume&&input.enter)system.folioMap.next=0;
                if(x.data().mind>before&&p.mode==carrion::Pages::Chat)ui.message(lang.format(Key::Gain,x.data().mind-before,x.data().mind));
                if(p.mode==carrion::Pages::Closed&&system.world.changed&&x.save())system.world.changed=false;
                keys.close();keys.last=input;closeMenu();delay=0;releaseKey=true;
                cfg.fx=system.baseFx&&!cfg.mod.comfort;cfg.mod.camera=cfg.mod.comfort?0:system.baseCamera;
                if(p.go>=0){
                    menu.body=p.body;int piece=p.go;p.go=-1;
                    Act action=piece>=1&&piece<=4?Act(int(Act::ArmL)+piece-1):Act::Harvest;
                    begin(action,v,now,piece,p.detach);p.body={};
                }
                return;
            }
            if(input.back&&!busy&&keys.open){keys.close();closeMenu();cool=now+250;}
            auto& board=system.folioMap;
            if(!busy&&!unsafe&&!keys.open&&board.arrival>now&&!game(0x71B72B478F8189DC)){
                gauge::Brush r{p.width,p.width*.5f-338,100,1,ui.ready,ui.satchel.ready,ui.generic.ready,ui.menuArt.ready};
                r.plate(0,676,board.caption>=0?159.f:122.f);
                std::string legendKey=Controls::usingPad?"LB + RB + RS":carrion::numberKey(cfg.mod.journal)+lang.pick(" puis Haut"," then Up");
                std::string by=board.caption>=0?carrion::scenesV[board.caption].actor:"CARRION  V";
                r.text((by+"      /      "+legendKey).c_str(),22,9,.315f,gauge::ochre);
                r.paragraph(board.banner,22,50,53,gauge::cream,.28f);
            }
            if(!busy&&!unsafe&&!keys.open&&cfg.mod.folio&&cfg.mod.vSignal&&!cfg.mod.safe&&board.arrival<=now&&!game(0x71B72B478F8189DC)){
                auto i=carrion::volume::liveStage(x.book(),cfg.mod);
                if(i>=0&&carrion::volume::present(x,carrion::scenesV[i].town)){
                    auto point=carrion::volume::site(carrion::scenesV[i].town);float sx{},sy{};
                    bool onScreen=point.z!=0&&carrion::project(point,sx,sy);
                    float left=onScreen?std::clamp(sx*p.width-210,20.f,p.width-440):p.width-458;
                    float top=onScreen?std::clamp(sy*1080-95,74.f,872.f):260.f;
                    gauge::Brush r{p.width,left,top,1,ui.ready,ui.satchel.ready,ui.generic.ready,ui.menuArt.ready};
                    r.plate(0,420,82);r.text(carrion::scenesV[i].title[lang.english],16,5,.293f,gauge::cream);
                    std::string actionKey=Controls::usingPad?"LB + RB + RS":carrion::numberKey(cfg.mod.journal)+lang.pick(" puis Haut"," then Up");
                    r.text((actionKey+lang.pick("    /    Répondre","    /    Reply")).c_str(),16,43,.258f,gauge::ochre);
                }
            }
            p.HUD(x);if(!busy&&!unsafe&&!keys.open&&!system.walk.active())p.streetHUD(x,system.world);system.effects.draw(x,system.world,p.width,busy);delay=0;
        }
        interact(v,now,input);
        if(meter.draw(now,cfg,bag.file.data,lang,ui,menu,selected,amounts,keys,work.a!=Act::None,cfg.mod.live?bag.file.story.tier:-1,cfg.mod.live?&bag.file.story:nullptr))delay=0;
    }
};
