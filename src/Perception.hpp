#pragma once
#include "Frontier.hpp"
namespace carrion {
struct Audio{
    fs::path directory;
    HWAVEOUT stream{};WAVEHDR header{};std::string bytes;
    U ends{};int error{};Key waiting=Key::Total;U retry{},expires{};bool maleAgain{};int volumeType{},tries{};
    static bool occupied(U now,U until,bool done,int oldPriority,int weight){
        return !done&&now<until&&(oldPriority>weight||weight==0);
    }
    void stop(){
        waiting=Key::Total;ends=0;
#if !defined(TESTING) || defined(CARRION_WAVE_REPLAY)
        if(fallback){PlaySoundW(nullptr,nullptr,0);fallback=false;}
        if(stream){waveOutReset(stream);waveOutUnprepareHeader(stream,&header,sizeof(header));waveOutClose(stream);}
#endif
        stream=nullptr;header={};bytes.clear();
    }
    int priority{};bool fallback{};int plays{};
    #include "Acoustics.inl"
    bool play(const Options& c,const char* clip,int volume=100,int weight=0,int timbre=3,int side=0,bool inside=false){
        error=0;if(!c.sound||!volume){error=1;return false;}
#if defined(TESTING) && !defined(CARRION_WAVE_REPLAY)
        (void)timbre;(void)side;(void)inside;(void)clip;(void)weight;++plays;return true;
#else
        if(directory.empty()){error=2;return false;}
        if((stream||fallback)&&occupied(GetTickCount64(),ends,stream&&(header.dwFlags&WHDR_DONE),priority,weight)){
            error=3;return false;
        }
        stop();priority=weight;
        bool compressed=clip[0]=='@',field=clip[0]=='#';
        auto file=compressed?directory.parent_path()/L"dialogues"/(std::string(clip+1)+".ima"):
            field?directory.parent_path()/L"field"/(std::string(clip+1)+".wav"):directory/(std::string(clip)+".wav");
        bytes=compressed?expand(readLimited(file,140000),timbre):readLimited(file,1000044);error=4;
        if(bytes.size()<=44||bytes.compare(0,4,"RIFF")||bytes.compare(8,8,"WAVEfmt ")||
          bytes.compare(36,4,"data")||bytes.size()%2)return false;
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,24000,48000,2,16,0};
        if(std::memcmp(&fmt,bytes.data()+20,16))return false;
        error=0;const U duration=U(bytes.size()-44)/48+325;
        if(volume<100)for(size_t i=44;i+1<bytes.size();i+=2){
            short n{};std::memcpy(&n,bytes.data()+i,2);n=short(n*volume/100);std::memcpy(bytes.data()+i,&n,2);
        }
        if(compressed&&c.mod.stereo)spatial(bytes,fmt,side,inside);
        auto rc=waveOutOpen(&stream,WAVE_MAPPER,&fmt,0,0,CALLBACK_NULL);
        if(rc==MMSYSERR_NOERROR){
            header.lpData=bytes.data()+44;header.dwBufferLength=DWORD(bytes.size()-44);
            rc=waveOutPrepareHeader(stream,&header,sizeof(header));
            if(!rc)rc=waveOutWrite(stream,&header,sizeof(header));
            if(!rc){ends=GetTickCount64()+duration;++plays;return true;}
            waveOutReset(stream);waveOutUnprepareHeader(stream,&header,sizeof(header));waveOutClose(stream);stream=nullptr;header={};
        }else stream=nullptr;
        fallback=!bytes.empty()&&PlaySoundW(reinterpret_cast<LPCWSTR>(bytes.data()),nullptr,SND_MEMORY|SND_ASYNC|SND_NODEFAULT|SND_NOSTOP)!=0;
        error=100+int(rc);if(fallback){ends=GetTickCount64()+duration;++plays;}return fallback;
#endif
    }
    bool line(const Context& x,Key k,bool male,int priorityLevel,bool fromQueue=false){
        if(!fromQueue){waiting=Key::Total;tries=0;expires=x.now+8200;}
        const auto& c=x.c;auto file=c.lang+(male?"-m-":"-f-")+names[int(k)];
        bool result=play(c,file.c_str(),priorityLevel==2?c.mod.talkVoice:c.mod.levelVoice,priorityLevel);
        if(!result&&c.mod.voiceQueue&&priorityLevel!=3&&error>=3&&x.now<expires&&tries<2){
            waiting=k;maleAgain=male;volumeType=priorityLevel;
            retry=error==3&&ends>x.now?std::min(ends+20,expires):x.now+(tries?1200:460);++tries;
        }else waiting=Key::Total;
        if(!result||c.mod.verbosity>=2||priorityLevel==3||fromQueue)
            x.log.write("Voice %s | started=%d fallback=%d result=%d queued=%d",file.c_str(),int(result),int(fallback),error,int(waiting!=Key::Total));
        return result||waiting!=Key::Total;
    }
    void pump(const Context& x){
        if(waiting!=Key::Total&&x.now>=retry){
            if(x.now>expires||!x.c.sound||(volumeType==1&&x.c.mod.comfort==2))waiting=Key::Total;
            else line(x,waiting,maleAgain,volumeType,true);
        }
#if !defined(TESTING) || defined(CARRION_WAVE_REPLAY)
        if(ends&&x.now>=ends&&waiting==Key::Total)stop();
#endif
    }
};
inline bool project(Vec v,float& x,float& y){
    U a{},b{};if(!region(v)||!game(0xCB50D7AFCC8B0EC6,v.x,v.y,v.z,&a,&b))return false;
    std::memcpy(&x,&a,4);std::memcpy(&y,&b,4);
    return x>.03f&&x<.97f&&y>.06f&&y<.94f;
}
struct Perception{
    Audio audio{},conversation{},ambience{};int seenIssue{};U swarmAt{};bool bonus{},stamina{},sway{},delirium{},shadow{},slowed{},fx{};
    U until{},next{},rush{},again{},lastAudio{},shook{},effectEnd{},lastDrain{},wait{};
    int say{},owner=-1,carry{};Vec phantom{};int meters{};
    const char* filter{};int lastHits{},sequence{};
    U landscapeAt{},tuneAt{};int tune=-1;
    void playSpeech(const Context& x,Frontier& world){
        auto& t=x.c.mod;
        if(world.accent>=0){
            int z=world.accent;world.accent=-1;
            if(t.director&&x.c.sound&&t.storyVolume&&t.comfort!=2&&!t.safe&&t.ambience&&tune<0&&
               !game(0x4859F1FC66A6278E,x.me,0)){
                bool ok=ambience.play(x.c,("#sign"+std::to_string(z)).c_str(),t.storyVolume,1);
                if(ok)landscapeAt=x.now+17500;
                if(t.verbosity&&(!ok||world.voiceLog<10))x.log.write("Location audio | area=%d started=%d result=%d",z,int(ok),ambience.error);
            }
        }
        if(!t.npcAudio||!x.c.sound){world.toSpeak=0;world.pendingLine=world.song=-1;tune=-1;return;}
        if(world.toSpeak||world.pendingLine>=0){
            int p=world.actor;
            bool available=ped(p)&&!dead(p)&&distSq(x.v,pos(p))<sq(22.f);
            if(available&&!game(0x4859F1FC66A6278E,x.me,0)){
                bool played=false;conversation.waiting=Key::Total;
                if(world.pendingLine>=0){
                    Vec v=pos(p);float u{},y{};
                    int pan=project(v,u,y)?int((u-.5f)*146):0;
                    int volume=t.talkVoice*std::clamp(110-int(5.f*std::sqrt(distSq(v,x.v))),25,100)/100;
                    played=conversation.take(x.c,world.pendingLine,world.reader,world.color,volume,pan,game(0xB417689857646F61,x.me)!=0);
                    if(played){++world.playedLines;world.talkOpen=std::max(x.now+1600,conversation.ends);}
                    else ++world.failedLines;
                    world.lastResult=conversation.error;
                    if(!played&&t.stereo&&conversation.error>=100){
                        auto old=t.stereo;t.stereo=0;
                        played=conversation.take(x.c,world.pendingLine,world.reader,world.color,volume,0,false);
                        t.stereo=old;
                        if(played){++world.playedLines;--world.failedLines;world.talkOpen=conversation.ends;}
                    }
                    if(t.verbosity&&(!played||world.voiceLog<32||t.verbosity>=2||world.voiceLog%25==0))
                        x.log.write("Speech | area=%d line=%d voice=%d volume=%d started=%d result=%d total=%d failed=%d",
                                  x.zone(),world.pendingLine,world.reader,volume,int(played),conversation.error,world.playedLines,world.failedLines);
                    ++world.voiceLog;
                    if(!played&&world.failedLines==1&&conversation.error>=4)x.tell(Key::ChapterError);
                }
                if(!played&&world.toSpeak)conversation.line(x,Key(world.toSpeak),world.speechMale!=0,2);
                if(played&&world.caption==world.pendingLine&&world.captionEnd>x.now)
                    world.captionEnd=std::max(world.captionEnd,conversation.ends);
                if(!played&&world.pendingLine>=0&&!world.toSpeak&&conversation.error==4)
                    conversation.line(x,Key::VoListen,world.speechMale!=0,2);
            }
            world.pendingLine=-1;world.toSpeak=0;
        }
        if(world.song>=0){tune=world.song;tuneAt=std::max(x.now+500,conversation.ends+120);world.song=-1;}
        if(tune>=0&&x.now>=tuneAt&&x.now>=conversation.ends){
            if(t.ambience&&!t.safe&&t.comfort!=2&&!game(0x4859F1FC66A6278E,x.me,0))
                if(!ambience.play(x.c,("#air"+std::to_string(tune)).c_str(),t.ambience,1)&&ambience.error==4)x.tell(Key::ChapterError);
            tune=-1;
        }
    }
    void clearFilter(){
        if(filter&&game(0x4A123E85D7C4CA0B,filter))game<void>(0xB4FD7446BAB2F394,filter);
        fx=false;filter=nullptr;effectEnd=0;
    }
    void screen(const Context& x,const char* name,int ms){
        if(x.c.mod.safe||!x.c.fx||x.c.mod.comfort||x.c.mod.reduced)return;
        if(filter)clearFilter();
        if(game(0x4A123E85D7C4CA0B,name))return;
        filter=name;fx=true;effectEnd=x.now+U(ms);
        game<void>(0x3A9A281FF71249E9,filter,ms);
    }
    void tryChapter(const Context& x,const Frontier& world){
        auto& t=x.c.mod;
        if(!world.hasLine(2080)||!t.npcAudio||!t.ambience||t.comfort==2||t.safe||
            !conversation.take(x.c,2080,1,3,t.talkVoice,42,false,2)){
            x.tell(Key::ChapterError);return;
        }
        x.ui.message(world.words(2080));tune=0;tuneAt=std::max(x.now+500,conversation.ends+120);
    }
    void test(const Context& x){
        if(audio.line(x,Key::Wh8,true,3)){x.tell(Key::Wh8);screen(x,"PlayerDrugsHalluc01",2400);}
        else x.tell(Key::AudioFail);
    }
    void release(){
        if(bonus&&owner>=0){
            game<void>(0x4DE44FA389DCA565,owner,1.f);
            game<void>(0xD15CC2D493160BE3,owner,1.f);
        }
        if(stamina&&owner>=0)game<void>(0xFECA17CF3343694B,owner,1.f);
        if(sway&&game(0xEA4C5F4AA0A4DBEF))game<void>(0xE0DE43D290FB65F9,1);
        clearFilter();
        bonus=stamina=sway=fx=false;owner=-1;
    }
    void stop(){
        release();audio.stop();conversation.stop();ambience.stop();landscapeAt=tuneAt=0;tune=-1;until=next=rush=again=shook=effectEnd=lastAudio=wait=0;delirium=shadow=false;carry=0;
    }
    static Key remembered(const Context& x,int seq,Key fallback){
        auto& b=x.book();auto& a=b.history;
        if(!x.c.mod.stress||!x.c.mod.director||seq%3==0)return fallback;
        if(b.social.plan.status==1&&b.social.plan.due-b.time<=60)return Key::VoZGhostJ;
        if(a.lieCount&&seq%2==1)return Key::VoZGhostI;
        if(a.stench>35)return Key::VoZGhostD;
        if(auto f=a.find(a.memory)){
            if(f->subject)return Key::VoZGhostC;
            if(f->ink)return Key::VoZGhostF;
            if(f->caller)return Key::VoZGhostB;
        }
        if(a.panic>=45||a.burden>=45)return plus(Key::VoZGhostG,seq%2);
        return fallback;
    }
    void soundscape(const Context& x,bool quiet){
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;
        ambience.pump(x);
        if(t.safe||t.comfort==2||!t.ambience||!x.c.sound||!t.director){seenIssue=a.edition;return;}
        if(seenIssue!=a.edition&&a.copies){
            int count=std::min(a.copies,std::max(0,a.edition-seenIssue));seenIssue=a.edition;landscapeAt=x.now+20000;
            for(int i=0;i<count;++i){
                auto& n=a.paper[(a.print+31-i)%32];
                if(n.type==VIGIL){ambience.play(x.c,"vigil",t.ambience,1);return;}
                if(n.type==WIRE&&(x.zone()==n.town||x.zone()==n.source)){ambience.play(x.c,"telegraph",t.ambience,1);return;}
            }
        }
        if(!quiet&&t.field&&x.now>=landscapeAt&&x.now>=ambience.ends&&tune<0&&x.now>=conversation.ends){
            int area=x.zone(),hour=game(0xC82CF208C2B19199);auto tracked=a.find(a.tracked);
            int mood=(a.notoriety[area]>=34||b.tier>=2)?3:(tracked&&tracked->live()&&(tracked->town==area||!area))?2:(hour<6||hour>=19)?1:0;
            auto key="#land"+std::to_string(area*4+mood);
            if(!game(0x4859F1FC66A6278E,x.me,0))ambience.play(x.c,key.c_str(),t.field);
            landscapeAt=x.now+37000+U(((b.rng+b.diary.serial)%18)*1000);
        }
        if(quiet||!t.decay||!t.cases||!t.memory||x.now<swarmAt)return;
        swarmAt=x.now+3100;
        for(auto& f:a.files)if(f.id&&f.decay>=1&&f.decay<=2&&f.step<DORMANT&&distSq(x.v,f.site)<sq(8.f)){
            auto& v=b.victims[f.slot];
            if(v.model!=f.model||v.death!=f.death||v.when!=f.when||v.disposal||!v.bits)continue;
            if(ambience.play(x.c,"flies",t.ambience))swarmAt=x.now+46000;
            break;
        }
    }
    void memory(const Context& x,Frontier& world,bool dream){
        auto& t=x.c.mod;
        if(world.inner==Key::Total)return;
        auto k=world.inner;world.inner=Key::Total;
        if(t.safe||t.comfort==2||!x.c.psyche||(!dream&&!t.illusions))return;
        auto& b=x.book();auto& a=b.history;bool recalled=false;
        if(auto f=a.find(dream?a.sleepCase:world.echoCase)){
            auto& m=b.life.memory(a,*f);
            bool ready=t.whisper&&m.voice>=0&&(!m.echo||b.time-m.echo>45);
            if(ready&&m.echo&&world.expanded(x)&&a.burden>=40){
                int cue=world.variant(b,Frontier::sceneBase(10),f->id);
                recalled=audio.take(x.c,cue,m.voice,int(f->subject%32),t.levelVoice,-54,true,1);
                world.subtitle(x,0,cue);b.diary.remember(cue);m.echo=b.time+1;world.changed=true;
            }else if(ready&&m.echo&&world.hasLine(2088)&&a.burden>=40){
                int cue=2088+int((f->id+H(b.time/180))%8);
                recalled=audio.take(x.c,cue,m.voice,int(f->subject%32),t.levelVoice,-54,true,1);
                x.ui.message(std::string(f->name)+"   "+world.words(cue));m.echo=b.time+1;world.changed=true;
            }else if(t.whisper&&m.voice<0&&t.requesters&&world.expanded(x)&&world.hasLine(2431)&&f->step!=WAITING){
                int cue=2387+f->town;
                if(b.diary.heard(cue))cue=world.variant(b,2344,f->id);
                recalled=audio.take(x.c,cue,int(f->id%3),int(f->id%32),t.levelVoice,(f->id&1)?58:-58,true,1);
                if(recalled){
                    world.subtitle(x,0,cue);b.diary.remember(cue);m.echo=b.time+1;world.changed=true;
                    x.ui.message(world.words(cue));
                }
            }else if(ready&&m.lastKey>0&&m.lastKey<int(Key::Total)&&std::strncmp(names[m.lastKey],"Vo",2)==0){
                recalled=audio.line(x,Key(m.lastKey),m.voice==0,1);
                x.ui.message(std::string(f->name)+"   "+x.lang[Key(m.lastKey)]);m.echo=b.time+1;world.changed=true;
            }else if(ready&&world.hasLine(m.line)){
                recalled=audio.take(x.c,m.line,m.voice,int(f->subject%32),t.levelVoice,(f->id&1)?58:-58,true,1);
                x.ui.message(std::string(f->name)+"   "+world.words(m.line));m.echo=b.time+1;world.changed=true;
            }
        }
        if(!dream){
            if(auto f=x.book().history.find(world.echoCase);!recalled&&f&&f->name[0])
                x.ui.message(std::string(f->name)+"   "+x.lang[k]);
            else if(!recalled)x.ui.message(std::string(x.lang[Key::Omen])+"   "+x.lang[k]);
            next=x.now+sec(t.severe);until=x.now+5200;shadow=false;delirium=false;
        }
        if(t.ambience&&t.director)ambience.play(x.c,dream&&!x.book().history.dreamStep?"dream":"knock",t.ambience,1);
        if(!recalled&&t.whisper)audio.line(x,k,(int(k)&1)==0,1);
        screen(x,"PlayerDrugsHalluc01",dream?1900:2700);
    }
    void status(const Context& x,Frontier& world,bool busy){
        auto& b=x.book();auto& s=x.data();auto& c=x.c;auto& t=c.mod;owner=x.player;
        bool low=c.crave&&(s.dependent||(t.care&&t.normalHunger))&&s.satiety<=t.low;
        bool sick=active(b,0,t)||active(b,2,t)||active(b,1,t)||active(b,3,t);
        auto& h=b.social;bool tired=t.care&&t.signals&&(h.water<25||h.rest<20);
        if(t.safe&&sway)release();
        bool worn=t.care&&t.gut&&(b.life.energy<12||b.life.scar>0);
        bool need=worn||low||sick||tired||(t.care&&t.gut&&b.history.painUntil>b.time);
        if(!t.safe&&need){
            float rate=std::max(.28f,(low?.62f:.9f)-(sick?.065f*float(std::max(1,h.illStage)):0.f)-(tired?.16f:0.f)-(worn?.09f:0.f));
            game<void>(0xFECA17CF3343694B,x.player,rate);stamina=true;
        }else if(stamina){game<void>(0xFECA17CF3343694B,x.player,1.f);stamina=false;}
        bool enhance=t.paths&&b.path==2&&s.dependent&&c.crave&&!low&&!t.safe;
        if(enhance!=bonus){
            game<void>(0x4DE44FA389DCA565,x.player,enhance?.68f:1.f);
            game<void>(0xD15CC2D493160BE3,x.player,enhance?1.12f:1.f);bonus=enhance;
        }
        if(!t.safe&&t.lighter){
            carry=0;int p=game(0xD806CD2A4F2C2996,x.me);
            if(human(p,x.me)&&dead(p))if(auto r=x.ev.find(Body::identify(p))){
                for(int i=1;i<=4;++i)if(r->parts&(1u<<i))++carry;
            }
        }
        if(b.vomiting&&!busy){
            b.vomiting=0;
            if(c.anim&&!t.safe&&!scenario(x.me)&&!game(0x460BC76A0E10655E,x.me)&&!game(0x4859F1FC66A6278E,x.me,0))
                game<void>(0x524B54361229154F,x.me,hash("world_human_vomit_kneel"),2950,1,0,0.f,0);
        }
        if(sick&&x.now>=again&&!busy&&until<=x.now){
            again=x.now+58000;
            if(h.feverHits!=lastHits||stage(b,t)){
                x.tell(plus(Key::Symptom0,stage(b,t)?3:std::clamp(h.lastIll,0,2)));lastHits=h.feverHits;
                screen(x,active(b,2,t)?"PlayerSickDoctorsOpinion":"PlayerDrugsPoisonWell",1900);
            }
        }
        if(low&&x.now>lastAudio&&!busy&&until<=x.now&&t.comfort!=2){audio.play(c,b.fast>1?"pulse":"breath");lastAudio=x.now+38000;}
        if(!c.psyche||!t.illusions||!c.echoes||!b.tier||t.comfort==2){
            if(until){clearFilter();shadow=delirium=false;until=0;}
            next=0;return;
        }
        bool anchor=world.byFire||world.friendPed||(world.horse&&ped(world.horse)&&distSq(pos(world.horse),x.v)<sq(2.6f));
        if((anchor||s.mind>t.episodeMind)&&delirium){
            clearFilter();delirium=shadow=false;until=0;if(audio.priority==1)audio.stop();
        }
        if(!next)next=x.now+6500;
        if(busy||x.now<next||b.hourly>=t.cap||until>x.now||world.pendingLine>=0||world.toSpeak||world.talkOpen>x.now||conversation.ends>x.now)return;
        int freq=b.tier==1?t.mild:b.tier==2?t.middle:t.severe;
        if(t.stress&&(b.history.panic>50||b.life.distance>50))freq=std::max(16,freq*3/4);
        if(active(b,2,t))freq=std::max(12,freq*2/3);
        next=x.now+sec(freq);++b.hourly;
        delirium=t.episodes&&!anchor&&b.tier==3&&s.mind<=t.episodeMind&&b.today<t.episodeCap&&b.time>=b.episodeNext&&b.chance(t.chance);
        if(delirium){++b.today;b.episodeNext=b.time+60*t.restHours;b.note(CRISIS,x.zone());x.save();}
        until=x.now+sec(delirium?t.episodeSec:6);rush=x.now+6100;
        ++sequence;b.chance(50);int old=say;say=delirium?6+int(b.rng%2):int(b.rng%6);
        if(old==say&&!delirium)say=(say+1)%6;
        Key k=plus(Key::Wh0,say);if(!delirium)k=remembered(x,sequence,k);
        bool played=false;
        if(!delirium&&t.whisper&&t.comfort!=2&&!t.safe&&world.expanded(x)&&world.hasLine(2431)&&
           x.now>=world.talkOpen&&x.now>=world.captionEnd&&b.tier>=2&&b.total>0&&sequence%3!=0){
            int z=x.zone();auto& d=b.diary.pages[z];
            int cue=d.step&&sequence%3==1&&!b.diary.heard(2387+z)?2387+z:world.variant(b,2344,H(sequence));
            int speaker=d.voice>=0?d.voice:int((b.rng>>5)%3);
            played=audio.take(x.c,cue,speaker,int(b.rng%32),t.levelVoice,sequence%2?54:-54,true,1);
            if(played){world.subtitle(x,0,cue);b.diary.remember(cue);world.changed=true;x.ui.message(world.words(cue));}
        }
        if(!played){x.tell(k);if(t.whisper&&!audio.line(x,k,sequence%2==1,1))audio.play(c,"footsteps",t.levelVoice,1);}
        shadow=t.phantom&&b.tier>=2&&!t.comfort&&b.total;
        if(shadow){phantom=x.v;phantom.x+=b.chance(50)?8.f:-8.f;phantom.y+=b.chance(50)?11.f:-11.f;phantom.z+=.48f;}
        screen(x,delirium?"PlayerDrugsFussarDart":"PlayerDrugsHalluc01",delirium?std::min(10500,t.episodeSec*1000):1800+850*b.tier);
    }
    void draw(const Context& x,Frontier& world,float width,bool busy){
        using namespace gauge;
        auto& b=x.book();auto& s=x.data();auto& c=x.c;auto& t=c.mod;
        if(fx&&x.now>effectEnd)clearFilter();
        if(sway&&x.now>=shook){
            if(game(0xEA4C5F4AA0A4DBEF))game<void>(0xE0DE43D290FB65F9,1);
            sway=false;
        }
        if(x.now>=until){shadow=delirium=false;}
        bool hungry=c.crave&&s.dependent&&s.satiety<t.low;
        bool queasy=b.malaise>b.time;
        int tremor=stage(b,t);
        int shakes=int(hungry)+int(active(b,0,t))+tremor+int(t.paths&&b.path==1&&b.tolerance>5);
        if(t.stress&&c.psyche&&b.history.panic>=60)++shakes;
        if(!t.safe&&!busy&&(queasy||carry||tremor>=3||(c.crave&&b.fast>=2))&&!game(0x460BC76A0E10655E,x.me)){
            float rate=queasy?.73f:tremor>=3?.78f:c.crave&&b.fast>=2?.82f:1.f+.045f*float(carry);
            game<void>(0x085BF80FA50A39D1,x.me,rate);
        }
        if(busy)return;
        if(!t.safe&&t.camera&&!t.comfort&&shakes&&x.now>=shook+2100&&game(0x936F967D4BE1CE9D,x.player)&&!game(0xEA4C5F4AA0A4DBEF)){
            game<void>(0xD9B31B4650520529,"HAND_SHAKE",std::min(.34f,.038f*float(shakes+t.power[3]-1+b.tier)));
            sway=true;shook=x.now+640;
        }
        if(t.comfort||game(0x71B72B478F8189DC))return;
        Brush pen{width,0,0,1,x.ui.ready,x.ui.satchel.ready};
        if(t.shade&&!t.reduced&&(hungry||until>x.now||queasy||active(b,2,t))){
            int alpha=t.shade*(delirium?3:until>x.now?2:1);
            for(int i=1;i<5;++i){
                float band=17.f*float(i);
                pen.box(0,0,width,band,dark,alpha/3);pen.box(0,1080-band,width,band,dark,alpha/3);
                pen.box(0,0,band,1080,dark,alpha/3);pen.box(width-band,0,band,1080,dark,alpha/3);
            }
        }
        if(t.prey&&((t.paths&&b.path==2&&s.dependent)||(c.psyche&&b.tier==3))&&game(0x936F967D4BE1CE9D,x.player)){
            for(int i=0;i<world.marks;++i){
                int p=world.prey[i];if(!human(p,x.me)||dead(p))continue;
                Vec v=pos(p);v.z+=1.17f;float u{},w{};
                if(project(v,u,w))if(pen.useSatchel)pen.sprite(rawDictionary,"GENERIC_ANIMAL_HEART",width*u-11,1080*w-11,22,22,red,206);
            }
        }
        if(x.now<until){
            if(shadow&&!world.specter){
                float u{},v{};
                if(distSq(x.v,phantom)<sq(5.f))shadow=false;
                else if(project(phantom,u,v)){
                    if(std::abs(u-.5f)<.085f)shadow=false;
                    else if(x.ui.menuArt.ready)pen.sprite("menu_textures","menu_icon_info_warning",u*width-18,v*1080-18,36,36,red,145);
                }
            }
            if(delirium&&t.whisper&&x.now>=rush){
                rush=x.now+6100;say=say==6?7:6;auto k=plus(Key::Wh0,say);
                x.tell(k);audio.line(x,k,say==6,1);
            }
        }
    }
};
}
