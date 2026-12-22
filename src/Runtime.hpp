#pragma once
#include "Pages.hpp"
#include "Posse.hpp"
#include "Nightwalk.hpp"
namespace carrion {
struct Runtime{
    FolioMap folioMap{};bool volumeAudio{};
    Apparition shadow{};Nightwalk walk{};
    Bus bus{};Posse posse{};Perception effects{};Rest props{};Frontier world{};Pages pages{};LimbTable parts{};People people{};
    Minute last{};U saveAt{},peopleAt{},itemAt{},next{},slotAt{},at{},timeSeen{},nextCost{},retry{};
    int weight{},strikes{},baseGore{},baseComfort{},baseCamera{};bool baseFx{},inSession{};
    H token{},pending{};int stable{};bool boot{};fs::path lml;
    void init(const fs::path& dir,Options& c){
        lml=dir/L"lml"/L"Cannibalism";parts.load(lml);effects.audio.directory=lml/L"sounds";effects.conversation.directory=effects.ambience.directory=effects.audio.directory;
        if(c.mod.bank)world.loadLines(lml,c.lang=="en");
        baseGore=c.gore;baseComfort=c.mod.comfort;baseCamera=c.mod.camera;baseFx=c.fx;
    }
    #include "Language.inl"
    void close(bool reset,bool mapOpen=false){
        link3::queue.enable(false);volumeAudio=false;
        if(!mapOpen){folioMap.clear();world.removePin();world.clearCasePin();}
        if(reset)folioMap={};world.endTalk();world.inner=Key::Total;world.toSpeak=0;world.pendingLine=world.song=-1;
        shadow.clear(world);walk.stop();world.startWalk=false;posse.clear();props.release();props.clear();effects.stop();pages.close();bus.count=0;last=0;
        pages.listen=false;world.clearStreet();world.patient=world.petitioner=0;world.aidUntil=world.offeredUntil=0;
        world.lastItem=0;world.chat=false;world.nextDate=0;world.nextCostume=0;peopleAt=next=itemAt=0;
        if(reset){auto lines=std::move(world.lines);auto en=world.linesEnglish;world={};world.lines=std::move(lines);world.linesEnglish=en;pages={};people=People{};saveAt=slotAt=0;inSession=false;pending=0;stable=0;}
    }
    bool moved(const Options& c,U now,Log& log){
        if(!c.mod.binding||!c.mod.compat||now<slotAt)return false;
        slotAt=now+1800;H code=slotToken(c.mod);
        if(code==token||!code){pending=0;stable=0;return false;}
        if(pending!=code){pending=code;stable=1;return false;}
        if(++stable<2)return false;
        log.write("Changing save profile %08X -> %08X",token,code);return true;
    }
    void attach(const Context& x){
        auto& b=x.book();auto& t=x.c.mod;
        token=x.bag.file.token;inSession=true;
        t.comfort=b.comfort<0?baseComfort:b.comfort;x.c.gore=b.gore<0?baseGore:b.gore;
        x.c.fx=baseFx&&!t.comfort;t.camera=t.comfort?0:baseCamera;
        x.ev.dirty=b.bloody!=0;world.dirty=x.ev.dirty;
        b.tier=x.c.psyche?tier(x.data().mind,b.tier,t):0;
        if(t.bank&&!world.matches(x.c))x.log.write("Dialogue table missing or invalid for %s. Using base dialogue.",x.c.lang.c_str());
        b.sync(x.bag.list());
        if(t.reconcile&&!t.safe&&t.memory&&t.cases&&!b.diary.reconciled){
            auto recovered=reconcileHistory(b,x.c);
            if(t.verbosity)x.log.write("4.2 | recovered=%d records=%d active history=%d",recovered,b.total,b.history.count);
            world.changed=true;
        }else if(!t.reconcile)restoreHistory(b,x.c);
        if(world.expanded(x)){
            if(!b.diary.revision){
                b.diary.revision=1;world.changed=true;
                x.log.write("4.2 | upgrade in place | lucidity=%d gained=%d limit=%d assistedTo=%d",x.data().mind,b.gain,t.daily,t.emergencyLimit);
            }
            x.log.write("5.0 | lines=%u stories=%d street=%d interval=%d subtitle=%d",unsigned(world.lines->size()),t.serials,t.streets,t.interval,t.subtitle);
        }else x.log.write("5.0 | local stories inactive | fr=%d rows=%u intimacy=%d talk=%d safety=%d",
                    int(x.c.lang=="fr"),unsigned(world.lines?world.lines->size():0),t.intimacy,t.enabledTalk,t.safe);
        effects.seenIssue=b.history.edition;world.groans=b.history.cramps;world.nextScene=x.now+12500;
        x.log.write("v8 active | comfort=%d voices=%d shots=%d enRAGE=%d",t.comfort,t.whisper,t.levelVoice,t.compat&&t.bridge?1:0);
        x.log.write("5.0 beta 1 | Folio=%d map=%d care=%d case step=%d | native save untouched",t.folio,t.vMap,t.vCare,b.five.stage);
        saveAt=x.now+sec(t.autosave);
        if(t.verbosity)x.log.write("Slot=%08X active | skill=%d, stage=%d, events=%d, intro=%d, safe=%d",token,b.skill,b.tier,b.entries,b.intro,t.safe);
    }
    void updateTier(const Context& x){
        auto& b=x.book();auto& s=x.data();auto& t=x.c.mod;
        int n=x.c.psyche?tier(s.mind,b.tier,t):0;
        if(b.tier!=n){
            b.tier=n;b.note(CHANGE,x.zone(),n);world.changed=true;
            if(x.c.psyche){
                x.tell(plus(Key::Stable,n));
                if(!(b.shock&1)&&t.tips){x.tell(Key::FirstStage);b.shock|=1;}
            }
        }
    }
    void dispatch(const Context& x){
        auto& b=x.book();auto& s=x.data();auto& c=x.c;auto& t=c.mod;
        bus.flush([&](Message event){
            switch(event.id){
            case Signal::Eat:case Signal::Drink:
                effects.audio.play(c,"chew",t.volume);
                if(t.tips&&b.meals==1)x.tell(Key::FirstFood);
                break;
            case Signal::Observe:
                x.tell(plus(Key::Fever0,event.value));
                if(!(b.shock&2)&&t.tips){x.tell(Key::Sick);b.shock|=2;}
                world.changed=true;break;
            case Signal::Restore:x.tell(Key::Note6);world.changed=true;break;
            case Signal::Hour:
                if(c.crave&&s.dependent&&!s.satiety){
                    for(int i=0;i<3;++i)changeCore(x.me,i,-c.penalty[i]);
                    if(b.fast==1)x.tell(Key::Dry);
                }
                if(active(b,2,t)&&b.time-b.lastRest>720)changeCore(x.me,0,-t.power[2]);
                if(active(b,0,t))changeCore(x.me,1,-t.power[0]);
                if(active(b,1,t))changeCore(x.me,1,-t.power[1]*severity(b,1,t));
                if(t.care&&t.signals&&!t.safe){
                    if(c.crave&&!s.dependent&&t.normalHunger&&s.satiety<t.low)changeCore(x.me,1,-2);
                    auto& h=b.social;
                    if(h.water<25)changeCore(x.me,1,h.water?-2:-5);
                    if(h.rest<20)changeCore(x.me,2,h.rest?-2:-4);
                    if(h.hygiene<20&&b.bloody)b.trust=std::max(0,b.trust-1);
                }
                if(!s.dependent&&b.first&&!(b.shock&4)){b.shock|=4;x.tell(Key::Note20);}
                break;
            default:break;
            }
            if(t.verbosity>=2)x.log.write("Signal=%d value=%d zone=%d t=%lld satiety=%d mind=%d",int(event.id),event.value,event.where,b.time,s.satiety,s.mind);
        });
    }
    void readScene(const Context& x,int line){
        auto& t=x.c.mod;
        if(line<0||line>=int(std::size(voiceV))||!t.vVoice||!t.npcAudio||!x.c.sound||!t.talkVoice||t.safe)return;
        int voice=voiceV[line];
        if(x.lang.english&&line<36)voice=voice==0?((line==5||line==16||line==21||line==29)?2:0):1;
        if(t.readerV)voice=t.readerV-1;
        std::string clip=std::string("@five/")+(x.lang.english?"en/":"")+"v"+std::to_string(voice)+"/"+std::to_string(line);
        bool ok=effects.conversation.play(x.c,clip.c_str(),t.talkVoice,4,3);
        if(!ok||t.verbosity)x.log.write("5.0 | speech=%d language=%s ok=%d",line,x.c.lang.c_str(),int(ok));
    }
    void tick(const Context& x,Minute minute,bool busy){
        auto& b=x.book();auto& s=x.data();auto& t=x.c.mod;
        if(!inSession)attach(x);
        pages.currentClock=minute;
        bool halt=busy||pages.mode!=Pages::Closed;
        if(world.startWalk){
            world.startWalk=false;
            if(halt||!walk.begin(x,world,effects,shadow))x.tell(Key::WakeHint);
        }
        walk.tick(x,world,effects,halt);shadow.tick(x,world,halt);
        if(walk.active())busy=true;
        effects.audio.pump(x);effects.conversation.pump(x);
        effects.soundscape(x,busy||pages.mode!=Pages::Closed);
        if(effects.fx&&x.now>=effects.effectEnd)effects.clearFilter();
        if(t.compat&&t.bridge&&!link3::queue.active())link3::queue.enable(true);
        props.tick(x.v,x.now);x.bag.area=x.zone();
        if(x.now>=itemAt){
            itemAt=x.now+80;world.item(x);if(t.compat&&t.bridge)world.links(x,&people);
        }
        if(x.now>=next){
            next=x.now+500;
            if(world.dirty&&!x.ev.dirty&&b.bloody){
                positive(s,b,x.c,WASH,x.zone());world.dirty=false;world.changed=true;
            }
            if(!b.bloody&&world.dirty){world.dirty=false;x.ev.dirty=false;}
            if(minute>0&&last>0&&minute>last&&minute-last<=1440){
                if(t.care&&t.climate){
                    float temp=game<float>(0xB98B78C3768AF6E0,x.v.x,x.v.y,x.v.z);
                    if(t.sky&&!t.safe){
                        auto rain=game<float>(0x931B5F4CC130224B),snow=game<float>(0x1E5D727041BE1709);
                        bool outdoors=!game(0xB417689857646F61,x.me);
                        bool wet=outdoors&&((std::isfinite(rain)&&rain>.08f)||(std::isfinite(snow)&&snow>.08f));
                        auto& l=b.life;
                        l.damp=std::clamp(l.damp+int(std::min<Minute>(60,minute-last))*(wet?2:world.byFire?-5:-1),0,100);
                    }
                    conditions(b.social,temp,game(0x57E457CD2C0FC168,x.me)!=0,world.byFire,int(minute-last));
                }
                int previous=s.satiety;
                advance(s,b,x.c,x.zone(),int(minute-last),world.hidden,bus);
                if(previous>t.low&&s.satiety<=t.low)x.tell(Key::Low);
            }
            last=minute;world.costume(x);if(!busy&&pages.mode==Pages::Closed)world.journeys(x);
            updateTier(x);dispatch(x);
            world.timeline(x,busy||pages.mode!=Pages::Closed||game(0x4859F1FC66A6278E,x.me,0));
            if(!busy&&pages.mode==Pages::Closed&&world.inner!=Key::Total){shadow.cue(x,world.echoCase);effects.memory(x,world,false);}
            int priorSequence=effects.sequence;
            effects.status(x,world,busy||pages.mode!=Pages::Closed);
            if(priorSequence!=effects.sequence&&effects.shadow){
                H clue=b.history.memory;
                for(int i=0;i<b.history.count;++i){
                    auto f=b.history.nth(i);
                    if(f->step!=WAITING&&f->town==x.zone()){clue=f->id;if(f->subject)break;}
                }
                shadow.cue(x,clue);
            }
        }
        if(x.now>=peopleAt&&!busy&&pages.mode==Pages::Closed){
            auto begin=GetTickCount64();
            world.peopleTick(x,people);
            auto elapsed=GetTickCount64()-begin;
            if(elapsed>U(t.budget)){
                strikes=std::min(5,strikes+1);
                if(t.verbosity>=2||strikes==1)x.log.write("Population pass %llu ms. Backoff step %d",elapsed,strikes);
            }else if(strikes)--strikes;
            peopleAt=x.now+1050+U(strikes)*690;
        }
        if(pages.mode==Pages::Dream&&world.inner!=Key::Total)effects.memory(x,world,true);
        if(pages.listen){
            pages.listen=false;
            if(pages.mode==Pages::Letters&&world.stories(x)&&x.c.sound&&t.npcAudio){
                bool ok=effects.conversation.take(x.c,pages.heardId,pages.heardVoice,pages.heardColor,t.talkVoice,0,false,2);
                if(!ok)x.tell(Key::ChapterError);
                if(t.verbosity)x.log.write("Journal | replay id=%d started=%d error=%d",pages.heardId,int(ok),effects.conversation.error);
            }
        }
        folioMap.pulse(x,world,busy||pages.mode!=Pages::Closed);
        if(pages.mode==Pages::Volume){
            if(!volumeAudio){effects.conversation.stop();world.toSpeak=0;world.pendingLine=-1;volumeAudio=true;}
            int line=pages.folio.queued;pages.folio.queued=-1;
            if(line>=0)readScene(x,line);
            folioMap.arrival=0;
        }else{
            if(volumeAudio){effects.conversation.stop();volumeAudio=false;}
            effects.playSpeech(x,world);
            if(folioMap.readNow>=0){
                int line=folioMap.readNow;folioMap.readNow=-1;
                if(!busy&&pages.mode==Pages::Closed)readScene(x,line);
            }
        }
        if((effects.conversation.stream||effects.conversation.fallback)&&game(0x4859F1FC66A6278E,x.me,0))effects.conversation.stop();
        if(!shadow.loading&&!shadow.id)posse.tick(x,world,busy||pages.mode!=Pages::Closed);
        if(t.compat&&t.sharing&&x.now>=timeSeen&&!people.done){
            timeSeen=x.now+45;people.tick(t,x.log);
            if(people.done){
                for(auto& r:b.social.friends)if(r.id&&r.nameSource)Frontier::matchKin(b,r,people,district(r.lastPlace));
                for(auto& f:b.history.files)if(f.id&&f.subject&&!f.family)
                    if(auto r=b.social.find(f.subject))f.family=b.history.life(b.social,*r).kin;
            }
        }
        if((world.changed||x.now>=saveAt)&&x.now>=retry){
            if(x.save()){world.changed=false;saveAt=x.now+sec(t.autosave);}
            else retry=x.now+12000;
        }
    }
};
}
