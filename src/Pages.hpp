#pragma once
#include "FolioPanel.hpp"
namespace carrion {
using gauge::Brush;
inline std::string numberKey(int key){
    if(key>=65&&key<=90)return std::string(1,char(key));
    if(key>=VK_F1&&key<=VK_F24)return "F"+std::to_string(key-VK_F1+1);
    return "VK "+std::to_string(key);
}
inline std::string place(const Lang& l,int z){return z>0&&z<19?towns[z].title:l[Key::Wild];}
constexpr const char* diseaseIcons[]={"CONSUMABLE_MEDICINE","UPGRADE_FSH_BAIT_WORM_CAN","CONSUMABLE_TONIC","CONSUMABLE_SNAKE_OIL"};
struct Pages{
    enum Mode{Closed,Intro,Journal,Wheel,Chat,Dream,Letters,Volume};
    FolioPanel folio{};Minute currentClock{};bool detach{};
    Mode mode{};Controls was{};U languageUntil{};int languageResult{};
    int tab{},selected{},index{},option{},part{},go=-1;U start{},lock{},hold{},sizeAt{},lastFrame{};Body body{};
    float width=1920,full=-1;bool debug{},read{},latched{},automatic{};
    void close(){mode=Closed;body={};tab=option=selected=index=0;hold=0;latched=true;}
    void open(Mode m,U now,int skip=0){close();mode=m;start=now;lock=now+sec(skip);part=0;}
    void wheel(Body target,U now){open(Wheel,now);body=target;detach=false;}
    void layout(U now){
        if(now<sizeAt)return;
        sizeAt=now+2500;U w{},h{};game<void>(0x66773C92835D0909,&w,&h);
        if(w>=500&&w<=32768&&h>=400&&h<=16384)width=std::clamp(1080.f*float(w)/float(h),920.f,5400.f);
    }
    int board=-1;U shownBoard{};
    static int posted(Story& b,int town,Minute now){
        auto& a=b.history;int visible=0;int choices[48]{};
        if(!town)return -1;
        for(int i=0;i<a.count;++i){
            auto& f=*a.nth(i);
            if(f.live()&&f.town==town&&!f.found&&f.lead!=HONEST)choices[visible++]=i;
        }
        return visible?choices[(now/12)%visible]:-1;
    }
    int wasMind=-1,wasFood=-1,wasFlash=-1;U shownUntil{};
    void HUD(const Context& x){
        using namespace gauge;
        auto& b=x.book();auto& s=x.data();auto& t=x.c.mod;
        if(game(0x71B72B478F8189DC)||was.book)return;
        if(s.mind!=wasMind||s.satiety!=wasFood||wasFlash!=b.social.flash){
            shownUntil=x.now+sec(t.showTime);wasFood=s.satiety;wasMind=s.mind;wasFlash=b.social.flash;
        }
        bool show=(!t.adaptive||was.hud||x.now<shownUntil||debug);
        float px=width*float(t.ringX)*.001f,py=1080*float(t.ringY)*.001f;
        Brush r{width,std::clamp(px,55.f,width-226),std::clamp(py,60.f,998.f),x.c.scale,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready,x.ui.menuArt.ready};
        if(show){
            float step=100.f*float(std::min<U>(x.now-lastFrame,100))/float(t.fill);
            float target=float(s.satiety);
            full=full<0?target:full+std::clamp(target-full,-step,step);lastFrame=x.now;
            for(int i=0;i<2;++i){
                if(i==0?!(x.c.crave&&t.ring):!(x.c.psyche&&x.c.meter))continue;
                int value=i?s.mind:int(full);float dx=i?86.f:0.f;
                Ink col=value<=(i?t.haunt:t.low)?red:cream;
                if(r.nav)r.sprite("menu_textures","menu_icon_circle",dx-37,-37,74,74,dark,229);
                if(r.useSatchel)r.sprite(rawDictionary,i?"PROVISION_PANTHER_EYE":symbols[0],dx-22,-22,44,44,col);
                if(r.art)for(int j=0;j<32;++j){
                    float a=float(j)*.19634954f;
                    bool filled=100*j<value*32;
                    r.sprite("generic_textures","filter_dot",dx+32*std::sin(a)-4,-32*std::cos(a)-4,8,8,filled?col:line,filled?248:130);
                }
                if(was.hud||!r.useSatchel||!r.art)r.number(value,dx-13,36,.29f,cream);
            }
            int nth=0;if(x.c.status)for(int i=0;i<4;++i)if(active(b,i,t)){
                r.icon(diseaseIcons[i],132+float(nth++)*40,-19,38,38,red);
            }
        }
        if(debug&&t.debug){
            Brush d{width,36,68,1,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready,x.ui.menuArt.ready};
            char buf[192]{};std::snprintf(buf,sizeof(buf),"CARRION    T %lld    SAT %d    LUC %d    FX %d    HEAT %d    LOG %d    SLOT %08X",
                b.time,s.satiety,s.mind,t.comfort,level(b,x.zone(),t),b.entries,x.bag.file.token);
            d.plate(0,796,45);d.text(buf,12,8,.296f,cream);
        }
        board=-1;
        if(t.memory&&t.poster&&x.zone()>0){
            struct Location{float x,y,z;};
            constexpr Location signs[]={{-275.6f,804.3f,119.7f},{-1807.1f,-346.1f,165.4f},{2509.4f,-1307.8f,49.5f},
                {1360.2f,-1301.6f,78.4f},{-757.1f,-1269.7f,44.5f},{-5530.f,-2931.f,1.f},{2905.f,1311.f,45.6f}};
            for(auto& loc:signs)if(closeTo(x.v,loc.x,loc.y,9)){
                float a{},y{};if(!project({loc.x,0,loc.y,0,loc.z,0},a,y))continue;
                if(t.cases)board=posted(b,x.zone(),b.time);
                if(board>=0){
                    auto f=b.history.nth(board);shownBoard=x.now;
                    Brush pin{width,std::clamp(a*width-190,22.f,width-469),std::clamp(y*1080-78,55.f,824.f),1,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready};
                    pin.plate(0,440,204);pin.text(x.lang[Key::BoardNotice],21,8,.343f,ochre);
                    pin.text(f->name[0]?f->name:x.lang[Key::Nameless],21,54,.299f,cream);
                    pin.text(x.lang.format(Key::BoardInfo,towns[f->town].title,int(f->when/1440)+1).c_str(),21,93,.267f,pale);
                    if(f->ink&64)pin.text(x.lang[Key::BoardWater],21,125,.245f,ochre);
                    auto openKey=Controls::usingPad?std::string("LB + RB + BAS"):numberKey(t.journal);
                    pin.text(x.lang.format(Key::BoardOpen,openKey.c_str()).c_str(),21,160,.269f,cream);break;
                }
                if(level(b,x.zone(),t)<3)break;
                Brush p{width,std::clamp(a*width-125,20.f,width-285),std::clamp(y*1080-70,55.f,910.f),1,x.ui.ready,x.ui.satchel.ready};
                p.art=x.ui.generic.ready;p.plate(0,292,126);p.text(x.lang[Key::Wanted],20,6,.45f,red);
                p.text(x.lang[Key::Poster],20,59,.26f,cream);p.text(towns[x.zone()].title,20,90,.28f,pale);break;
            }
        }
    }
    static void pageLabel(const Brush& p,int current,int maximum){
        using namespace gauge;
        std::string label=std::to_string(current+1)+" / "+std::to_string(maximum);
        p.text(label.c_str(),605,26,.29f,pale);
        if(p.art){p.sprite("generic_textures","selection_arrow_left",560,28,30,30,cream);
            p.sprite("generic_textures","selection_arrow_right",674,28,30,30,cream);}
    }
    void guide(const Context& x,const Brush& p,Frontier& world){
        using namespace gauge;auto& l=x.lang;auto& t=x.c.mod;
        p.card(l[plus(Key::Intro0,tab)],720,659);pageLabel(p,tab,6);
        if(!tab&&x.book().intro){
            const auto& b=x.book();
            std::string state=l.pick("Récits    ","Stories    ");
            state+=!world.expanded(x)?l.pick("indisponibles","unavailable"):!t.serials?l.pick("désactivés","disabled"):heading(x.zone(),l);
            if(t.folio&&!t.safe)state=numberKey(t.journal)+l.pick(" puis Haut   /   La part du pauvre"," then Up   /   The Spare Plate");
            p.text(state.c_str(),29,103,.332f,cream);
            std::string lines=l.pick("Textes FR    ","Lines EN    ")+std::to_string(world.lines?world.lines->size():0)+
                l.pick("     /     Voix lues    ","     /     Played    ")+std::to_string(world.playedLines)+
                l.pick("     /     Échecs    ","     /     Failed    ")+std::to_string(world.failedLines);
            p.text(lines.c_str(),29,157,.288f,world.failedLines?red:pale);
            auto count=l.pick("Affaires    ","Cases    ")+std::to_string(b.history.count)+l.pick("     /     Retrouvées    ","     /     Restored    ")+
                std::to_string(b.diary.backfilled)+"     /     Contacts    "+std::to_string(b.social.contactCount);
            p.text(count.c_str(),29,205,.287f,pale);
            std::string key=Controls::usingPad?"LB + RB + Y":numberKey(t.talkKey);
            std::string bookKey=Controls::usingPad?l.pick("LB + RB + BAS puis A","LB + RB + DOWN then A"):numberKey(t.journal)+l.pick(" puis Entrée"," then Enter");
            p.text(("["+key+l.pick("]    Parler     /     Gauche depuis Rencontre    Récit","]    Talk     /     Left from Meeting    Local story")).c_str(),29,267,.278f,ochre);
            p.text((bookKey+l.pick("    /    Ouvrir les lettres","    /    Open letters")).c_str(),29,323,.30f,cream);
            if(t.comfort==1)p.text(l.pick("Les visions sont coupées. Haut pour les réactiver.","Visions are off. Press Up to restore them."),29,368,.256f,ochre);
        }else for(int i=0;i<4;++i)p.paragraph(l[plus(Key::Line0,4*tab+i)],30,106+float(i)*75,49,i?pale:cream,.317f);
        p.rule(409,720);
        if(tab==0&&x.book().intro){
            p.text(x.c.lang=="fr"?"Haut / Bas    Effets":"Up / Down    Effects",28,437,.311f,pale);
        }else if(tab==5){
            p.text(l[Key::GoreLevel],32,437,.36f,cream);
            p.number(x.c.gore,210,437,.36f,red);
        }else{
            p.icon(tab==2?symbols[1]:"PROVISION_POCKET_WATCH_GOLD",23,424,54,54,cream);
            p.text(place(l,x.zone()).c_str(),87,437,.31f,cream);
        }
        p.text(l[plus(Key::Comfort0,t.comfort)],318,437,.33f,t.comfort==2?red:ochre);
        if(tab==0){
            std::string toggle=l.pick("Gauche","Left");
            if(x.c.languageKey&&!Controls::usingPad)toggle+=" / "+numberKey(x.c.languageKey);
            const auto label="["+toggle+"]    "+l.pick("Langue     Français   >   English","Language     English   >   Français");
            p.text(label.c_str(),30,476,.301f,ochre);
        }
        p.text(((Controls::usingPad?"LB + RB + X":numberKey(t.voiceKey))+"    "+l[Key::AudioTest]).c_str(),30,514,.283f,pale);
        if(t.bank)p.text(((Controls::usingPad?"LB + RB + A":numberKey(t.lampKey))+"    "+l[Key::ChapterSample]).c_str(),341,514,.275f,ochre);
        p.rule(576,720);
        if(x.now<languageUntil){
            auto message=languageResult<0?l.pick("Fichiers manquants ou invalides. Langue inchangée.","Missing or invalid files. Language unchanged."):
                languageResult==2?l.pick("Français actif. Impossible d’enregistrer le réglage.","English active. Could not save the setting."):
                l.pick("Français enregistré. Menus, textes et voix.","English saved. Menus, subtitles and voices.");
            p.text(message,26,598,.28f,languageResult==1?cream:ochre);
        }else p.text(l[x.now<lock?Key::Wait:tab==5?Key::Settings:Key::Nav],26,598,.28f,cream);
    }
    static std::string alias(const Bond& who,const Lang& l){
        if(who.name[0])return who.name;
        return std::string(l[Key::Someone])+" "+std::to_string(who.id%1000);
    }
    #include "DispatchBox.inl"
    void floating(const Context& x,Frontier& world){
        using namespace gauge;
        int target=world.direct&&Frontier::citizen(world.direct,x.me)?world.direct:world.candidate;
        if(!Frontier::citizen(target,x.me))return;
        auto& watch=world.face(target,modelOf(target));Vec v=pos(target);v.z+=1.02f;
        float a{},y{};if(!project(v,a,y))return;
        auto tip=watch.speakBy?Key::ToWitness:world.request(x,target)?(target==world.patient?Key::HelpPatient:Key::AskRelative):Key::Ask;
        std::string key="["+(Controls::usingPad?std::string("LB + RB + Y"):numberKey(x.c.mod.talkKey))+"]   "+x.lang[tip];
        float w=width;
        Brush p{w,std::clamp(w*a+30,30.f,w-360),std::clamp(y*1080,26.f,980.f),1,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready};
        if(!watch.speakBy&&world.offered(x,target)&&!world.request(x,target)&&world.townReady(x,x.zone())){
            const auto& d=x.book().diary.pages[x.zone()];
            key="["+(Controls::usingPad?std::string("LB + RB + Y"):numberKey(x.c.mod.talkKey))+"]    "+(d.step?x.lang.pick("Reprendre le récit","Continue story"):x.lang.pick("Écouter le récit","Listen to story"));
        }
        p.plate(0,324,watch.speakBy?92.f:52.f);p.text(key.c_str(),16,6,.30f,cream);
        if(watch.speakBy>x.now)p.text(x.lang.format(Key::Notify,int((watch.speakBy-x.now+999)/1000)).c_str(),16,46,.28f,ochre);
    }
    void conversation(const Context& x,Frontier& world,const Brush& p){
        using namespace gauge;auto& l=x.lang;auto& h=x.book().social;auto& t=x.c.mod;
        auto r=h.find(world.partner);if(!r||!world.speaking)return;
        auto& w=world.face(world.speaking,r->model);bool asking=w.speakBy>0;
        if(!asking&&world.subjectTab==7&&world.stories(x)){localPage(x,world,p,*r);return;}
        if(!t.safe&&t.react&&world.taskAt<=x.now&&!(world.speaking==world.gesturing&&x.now<world.gestureEnd)){
            world.taskAt=x.now+1750;game<void>(0x919BE13EED931959,world.speaking,2100);look(world.speaking,x.me);
        }
        auto& m=x.book().life.person(h,*r);
        if(world.planning){
            p.card(l[Key::Crossroads],720,640);
            for(int i=1;i<=4;++i){
                float y=35.f+float(i)*90;
                if(world.planning==i)p.select(y,720);
                std::string choice=i==1?l[plus(Key::Excursion0,world.outing)]:i==2?l[plus(Key::Destination0,world.venue)]:
                    i==3?l.format(Key::TripClock,world.atHour):std::string(l[Key::TripGo]);
                p.text(choice.c_str(),31,y+6,.36f,i==world.planning?cream:pale);
            }
            p.rule(531,720);p.paragraph(l[Controls::usingPad?Key::PadTalk:Key::TripNav],25,553,58,pale,.28f);
            return;
        }
        if(world.card){
            p.card(alias(*r,l).c_str(),720,490);
            p.paragraph(l.format(Key::CardAsk,world.card),27,118,46,cream,.36f);
            p.select(233+float(world.cardPick)*66,720);
            p.text(l[Key::LowerHand],35,241,.37f,cream);p.text(l[Key::UpperHand],35,307,.37f,cream);
            p.text(l[Controls::usingPad?Key::PadTalk:Key::SpeakControls],28,421,.28f,pale);return;
        }
        p.card(alias(*r,l).c_str(),720,725);
        p.text(l.format(Key::Relationship,r->trust,r->fear,r->visits).c_str(),27,94,.29f,pale);
        if(world.subjectTab==2&&!asking){
            auto f=world.activeInquiry(x,*r);
            if(f){
                std::string target=f->name[0]?f->name:l[Key::Nameless];
                auto title=l.format(Key::InquestActive,target.c_str());
                p.text(title.c_str(),27,131,.255f,ochre);
            }
        }
        if(world.subjectTab>=3&&!asking){
            auto metLine=l.format(Key::MeetTime,l[plus(Key::LevelName0,m.rank(*r))],l[plus(Key::Occupation0,m.trade)],int(std::max<Minute>(0,x.book().time-m.met)/1440));
            p.text(metLine.c_str(),28,124,.259f,ochre);
        }
        std::string textLine=world.hasLine(world.quote)?world.words(world.quote):!world.answerText.empty()?world.answerText:
            world.answer!=Key::Total?l[world.answer]:"";
        if(!textLine.empty())p.paragraph(textLine,26,world.subjectTab>=2&&!asking?159.f:136.f,55,cream,.293f);
        p.rule(243,720);
        int topic=asking||!t.intimacy||t.safe?0:world.subjectTab;
        int n=asking?5:7;
        for(int i=0;i<n;++i){
            float y=253+float(i)*48;
            Key k=plus(asking?Key::Hush0:topic==1?Key::Social0:topic==2?Key::Inquest0:Key::Talk0,i);
            if(topic>=3)k=plus(Key::ExtraChoice0,(topic-3)*7+i);
            if(topic==1&&i==4&&Frontier::supper(x,*r))k=Key::InviteSupper;
            if(!asking&&!topic&&i==3&&world.follower==world.speaking)k=Key::Release;
            if(!asking&&!topic&&i==4&&h.plan.status==1&&h.plan.id==r->id)k=Key::Cancel;
            bool shut=!asking&&!topic&&((i==1&&r->trust<6&&r->witness!=2&&x.book().path!=1)||
                (i==3&&(!t.allowFollowers||r->trust<t.rapport)&&k!=Key::Release)||
                (i==4&&(!t.allowMeeting||r->trust<t.meeting)&&k!=Key::Cancel)||
                (i==5&&(!t.allowFollowers||r->trust<t.meeting)));
            if(topic==1)shut=((i==2||i==3)&&(!t.allowMeeting||r->trust<t.meeting||h.plan.status==1))||
                (i==1&&r->trust<t.rapport)||(i==5&&(!t.allies||r->trust<t.confide))||
                (i==6&&(!t.outbreak||world.patient!=world.speaking||!h.sips||h.dirtyWater));
            if(i==world.contactRow)p.select(y,720);
            if(shut&&p.nav)p.sprite("menu_textures","menu_icon_lock",638,y+5,35,35,pale);
            p.text(l[k],30,y+6,.323f,shut&&i!=world.contactRow?pale:cream);
        }
        if(asking)p.text(l[Key::WitnessWait],30,601,.29f,ochre);
        else if(t.intimacy&&!t.safe){
            p.text(l.format(Key::TalkTopic,l[topic>=3?plus(Key::ChatSection0,topic-3):plus(Key::TalkSet0,topic)]).c_str(),30,601,.273f,ochre);
            if(topic==1&&world.contactRow==5&&r->trust<t.confide)
                p.text(l.format(Key::NeedTrust,t.confide).c_str(),260,601,.279f,pale);
            else if(topic==0)p.text(l.format(Key::Unlocked,t.rapport,t.meeting).c_str(),260,601,.27f,pale);
            else{
                p.text(l[plus(Key::Temper0,Frontier::nature(x.book(),*r))],264,601,.287f,pale);
                p.text(l[plus(Key::Tie0,relationship(*r,t))],479,601,.287f,pale);
            }
        }else p.text(l.format(Key::Unlocked,t.rapport,t.meeting).c_str(),30,601,.28f,ochre);
        p.rule(654,720);p.text(l[Controls::usingPad?Key::PadTalk:!asking&&t.intimacy&&!t.safe?Key::TalkMore:Key::SpeakControls],24,670,.275f,cream);
    }
    #include "Journal.inl"
    void journal(const Context& x,const Brush& p){
        using namespace gauge;auto& b=x.book();auto& s=x.data();auto& l=x.lang;auto& t=x.c.mod;auto& h=b.social;
        if(tab>=6){laterPages(x,p);return;}
        p.card(l[tab<4?plus(Key::Report,tab):tab==4?Key::CareTab:Key::Contacts],720,777);pageLabel(p,tab,9);
        if(tab==0){
            int stats[]={s.mind,100-s.satiety,level(b,x.zone(),t),b.trust,b.horse,b.tolerance,b.first?int(std::min<Minute>(999,(b.time-b.lastHuman)/1440)):0};
            Key labels[]={Key::Spirit,Key::Dark,Key::Heat,Key::Trust,Key::Bond,Key::Tolerance,Key::CleanDays};
            for(int i=0;i<7;++i){
                float y=104+float(i)*52;
                p.text(l[labels[i]],82,y,.326f,cream);p.number(stats[i],532,y,.355f,i<2?ochre:cream);
                if(i<2&&p.useSatchel)p.sprite(rawDictionary,i?symbols[Raw]:"PROVISION_PANTHER_EYE",22,y-3,42,42,cream);
            }
            p.rule(476,720);
            p.text(l[plus(Key::Path0,b.path)],29,489,.327f,cream);
            p.text(l[plus(Key::Stable,b.tier)],457,489,.326f,ochre);
            p.text(l.format(Key::Recovery,b.gain,t.daily).c_str(),29,544,.30f,cream);
            p.text(l.format(Key::Daily,24-int(b.time%1440/60)).c_str(),29,587,.29f,pale);
            if(t.folio&&!t.safe)p.text(l.pick("Haut    /    CARRION V     La part du pauvre","Up    /    CARRION V     The Spare Plate"),28,676,.283f,ochre);
            if(t.serials&&t.bank&&!t.safe&&t.intimacy&&t.enabledTalk){
                p.text(Controls::usingPad?l.pick("[A]    Correspondance    •    Les Absents","[A]    Letters    •    The Missing"):l.pick("[Entrée]    Correspondance    •    Les Absents","[Enter]    Letters    •    The Missing"),28,646,.321f,ochre);
                if(b.gain>=t.daily&&s.mind<t.emergencyLimit&&t.emergencyLimit&&!t.days)
                    p.text((l.pick("Soutien après plafond    +","Extra support    +")+std::to_string(b.diary.afterCare)+l.pick("    |    Limite ","    |    Limit ")+std::to_string(t.emergencyLimit)).c_str(),28,608,.244f,ochre);
            }else p.paragraph(l[Key::RecoveryHelp],29,639,57,pale,.28f);
        }else if(tab==3){
            for(int i=0;i<10;++i){
                float y=94+float(i)*48;if(i==option)p.select(y,720);
                p.text(l[plus(Key::Option0,i)],28,y+7,.31f,cream);
            }
            p.rule(593,720);p.paragraph(l[plus(Key::How0,option)],28,605,53,pale);
            if(hold)p.text(l.format(Key::HoldProgress,int(std::min<U>(100,(x.now-hold)/10))).c_str(),28,667,.29f,ochre);
        }else if(tab==4){
            int stat[]={h.water,h.rest,h.hygiene};
            const char* pics[]={"CONSUMABLE_COFFEE","PROVISION_POCKET_WATCH_GOLD","CONSUMABLE_TONIC"};
            for(int i=0;i<3&&t.care;++i){
                float y=96+float(i)*45;p.icon(pics[i],24,y,40,40,cream);p.text(l[plus(Key::Water,i)],80,y,.32f,cream);
                p.number(stat[i],534,y,.34f,stat[i]<25?red:cream);
            }
            p.rule(238,720);int rows=0;
            for(int i=0;i<4&&t.disease;++i){
                auto d=b.illness[i];int phase=b.life.stages[i];if(!t.on[i]||(!d.onset&&phase<5))continue;
                float y=250+98*float(rows++);
                int n=severity(b,i,t);
                p.icon(diseaseIcons[i],16,y,51,51,n?red:cream);
                p.text(l[plus(Key::Fever0,i)],78,y,.312f,cream);
                auto state=!d.onset?std::string(l[plus(Key::PhaseName0,phase-1)]):!n?l.format(Key::Incubation,int((d.onset-b.time+59)/60)):
                    d.end?l.format(Key::Severe,n,int((d.end-b.time+59)/60)):l.format(Key::Permanent,n);
                if(d.onset&&phase)state=std::string(l[plus(Key::PhaseName0,phase-1)])+"    "+state;
                p.text(state.c_str(),297,y,.238f,ochre);p.paragraph(l[plus(Key::Care0,i)],78,y+37,54,pale,.276f);
            }
            if(rows<3){
                auto& v=b.life;p.text(l.format(Key::Vitals,v.energy,v.sweat,v.mud,v.damp).c_str(),28,545,.27f,pale);
            }
            if(!rows)p.text(l[Key::NoIll],28,282,.324f,cream);
            if(h.parasiteDebt)p.text(l.format(Key::Loss,h.parasiteDebt).c_str(),29,653,.29f,pale);
            if(t.care&&t.climate)p.text(l.format(Key::Climate,h.temperature,h.effort).c_str(),441,653,.27f,ochre);
        }else if(tab==5){
            std::array<Bond*,84> recent{};int n=0;
            for(auto& contact:h.friends)if(contact.id)recent[n++]=&contact;
            std::sort(recent.begin(),recent.begin()+n,[](auto a,auto z){return a->last==z->last?a->id<z->id:a->last>z->last;});
            if(option&&n&&index<n){
                auto& r=*recent[index];auto& u=b.life.person(h,r);
                p.text(alias(r,l).c_str(),28,99,.352f,cream);
                p.text(l[plus(Key::LevelName0,u.rank(r))],425,99,.302f,ochre);
                p.text(l.format(Key::DailyHours,place(l,u.town).c_str(),l[plus(Key::Occupation0,u.trade)],u.shift).c_str(),27,152,.306f,pale);
                for(int i=0;i<8;++i){
                    float px=28.f+321.f*float(i/4),py=212.f+float(i%4)*44.f;
                    p.text(l[plus(Key::Character0,i)],px,py,.293f,cream);p.number(u.traits[i],px+221,py,.31f,ochre);
                }
                p.rule(398,720);
                for(int j=0;j<6;++j)if(auto peer=h.find(u.ties[j])){
                    auto name=std::string(l[j==0&&!peer->nameSource&&!r.nameSource?Key::Spouse:plus(Key::Folk0,j)])+"    "+alias(*peer,l);
                    p.text(name.c_str(),27.f+333.f*float(j/3),421.f+float(j%3)*49.f,.259f,peer->resent==2?red:cream);
                }
                if(u.grieving>b.time)p.text(l.format(Key::Farewell,int((u.grieving-b.time+59)/60)).c_str(),28,586,.285f,ochre);
                if(u.move>0&&u.move<19)p.text(l.format(Key::MovingAway,place(l,u.move).c_str()).c_str(),28,630,.285f,pale);
                p.rule(707,720);p.text(l[Key::DetailsNav],24,728,.27f,cream);return;
            }
            U last=link3::queue.heartbeat.load();bool connected=t.bridge&&t.compat&&last&&GetTickCount64()-last<8500;
            p.text((connected?l.format(Key::BridgeOn,h.events):std::string(l[Key::BridgeOff])).c_str(),26,98,.286f,connected?ochre:pale);
            auto& m=h.plan;auto who=h.find(m.id);
            if(m.status==1&&who){
                auto str=alias(*who,l)+"    "+place(l,m.zone);
                if(b.life.appointment==who->id&&b.life.trip>=0)str+="    "+std::string(l[plus(Key::Excursion0,b.life.trip)]);
                p.text(str.c_str(),26,142,.31f,cream);
                p.text(l.format(Key::Schedule,"",m.hour,m.minute,int(std::sqrt(distSq(x.v,m.site)))).c_str(),26,177,.28f,cream);
                p.text((m.due>b.time?l.format(Key::Remaining,int(m.due-b.time)):std::string(l[Key::Here])).c_str(),294,177,.26f,ochre);
            }else p.text(l[Key::NoMeet],26,150,.29f,pale);
            p.rule(227,720);
            if(index<n)p.select(242,720);
            for(int i=index;i<n&&i<index+5;++i){
                auto& r=*recent[i];float y=242+float(i-index)*91;
                p.text(alias(r,l).c_str(),29,y,.325f,cream);
                if(r.resent==2||r.witness)p.text(l[r.resent==2?Key::LostContact:Key::Observe],490,y,.286f,red);
                p.text(l.format(Key::Relationship,r.trust,r.fear,r.visits).c_str(),29,y+36,.286f,pale);
            }
        }else{
            int n=tab==1?b.entries:std::min(96,b.total);
            if(!n)p.text(l[Key::EmptyLog],32,195,.34f,cream);
            for(int i=index;i<n&&i<index+5;++i){
                float y=101+float(i-index)*117;
                std::string title,desc;
                if(tab==1){
                    auto& e=b.notes[(b.cursor+63-i)%64];
                    title=std::string(l[Key::Day])+" "+std::to_string(1+e.date/1440)+"    /    "+place(l,e.place);
                    desc=l[e.what<=25?plus(Key::Note0,e.what):plus(Key::Note26,e.what-26)];
                    if((e.what==FEVER||e.what==CURED)&&e.extra>=0&&e.extra<4)desc+="    "+std::string(l[plus(Key::Fever0,e.extra)]);
                }else{
                    auto& r=b.victims[(b.nextVictim+95-i)%96];title=r.name[0]?r.name:l[Key::Nameless];
                    desc=place(l,r.area)+"    /    "+std::to_string(r.saw)+" "+l[Key::Witnesses];
                }
                p.text(title.c_str(),28,y,.321f,ochre);p.paragraph(desc,28,y+36,54,cream,.29f);p.rule(y+103,720);
            }
        }
        p.rule(707,720);p.text(l[tab==3?Key::Choose:tab==5?Key::DetailsNav:Key::Pages],24,728,.273f,cream);
    }
    static int wheelSize(const Context& x){
        if(!x.c.mod.folio)return 9;
        if(x.c.mod.visual&&x.c.cut&&x.c.gore&&!x.c.mod.safe)return 18;
        return x.c.mod.vCuts?14:9;
    }
    static int pieceAt(int i){return i>=14?i-13:i;}
    void radial(const Context& x,const Brush& p){
        using namespace gauge;auto& l=x.lang;
        p.card(l[Key::Wheel],630,660);
        int base=selected/9*9;int limit=std::min(base+9,wheelSize(x));
        for(int i=base;i<limit;++i){
            int partId=pieceAt(i);float y=95+float(i-base)*53;bool ok=x.ev.part(body,partId,x.c);
            if(i==selected)p.select(y,630);
            p.icon(symbols[Raw],24,y,44,44,ok?cream:line);std::string title=cutName(l,partId);
            if(i>=14)title=l.pick("Séparer    /    ","Separate    /    ")+title;
            else if(i>=1&&i<=4)title=l.pick("Portion    /    ","Portion    /    ")+title;
            p.text(title.c_str(),87,y+6,.328f,ok?cream:pale);
            if(!ok&&p.nav)p.sprite("menu_textures","menu_icon_lock",554,y+6,30,30,pale);
        }
        if(wheelSize(x)>9)p.text(base?"2 / 2":"1 / 2",531,25,.282f,ochre);
        p.rule(587,630);p.text(selected>=14?l.pick("Séparation visible requise    /    Entrée pour tenter","Requires visible separation    /    Enter to try"):l[Key::WheelNav],22,608,.269f,pale);
    }
    bool frame(const Context& x,Frontier& world,Controls in,bool busy){
        layout(x.now);
        Controls w=was;was=in;go=-1;
        if(busy)return false;
        auto& t=x.c.mod;auto& b=x.book();
        int horizontal=(in.next&&!w.next)-(in.prev&&!w.prev),vertical=(in.down&&!w.down)-(in.up&&!w.up);
        bool enter=in.enter&&!w.enter;bool back=in.back&&!w.back;
        bool help=in.guide&&!w.guide;bool book=in.journal&&!w.journal;
        if(t.debug&&in.debug&&!w.debug)debug=!debug;
        if(!read){
            read=true;
            if(t.intro==2||(t.intro==1&&!b.intro)){open(Intro,x.now,t.warning);automatic=true;}
        }
        bool launch=t.folio&&!t.safe&&in.folio&&!w.folio;
        if(mode==Closed){
            if(launch){open(Volume,x.now);folio.enter();enter=back=false;horizontal=vertical=0;}
            else if(help)open(Intro,x.now,b.intro?0:t.warning);
            else if(book){
                open(Journal,x.now);
                bool response=t.folio&&!t.safe&&volume::liveStage(b,t)>=0&&volume::present(x,scenesV[b.five.stage].town);
                if(!response&&board>=0&&x.now-shownBoard<420&&t.cases&&t.poster&&b.history.nth(board)&&b.history.nth(board)->town==x.zone()){
                    tab=6;index=board;board=-1;
                }
            }
            else if(in.talk&&!w.talk&&t.enabledTalk){
                if(!world.beginTalk(x)){x.tell(Key::NoOne);return false;}
                world.talkOpen=x.now+1500;
                open(Chat,x.now);
            }else{
                if(t.enabledTalk&&world.candidate&&((t.autoHint&&!t.safe)||in.hud||Controls::held(VK_RBUTTON)||world.direct||world.request(x,world.candidate))){
                    floating(x,world);
                }
                return false;
            }
        }else if(x.now>=lock){
            if(mode==Volume&&(launch||book||(back&&!folio.detail))){close();return true;}
            if(mode==Volume&&back&&folio.detail){folio.detail=false;folio.pick=0;folio.until=0;return true;}
            if(mode==Letters&&back){open(Journal,x.now);return true;}
            if(mode==Chat&&back&&(world.planning||world.card)){world.planning=world.card=0;return true;}
            if(back||(in.book&&!w.book)||(mode==Chat&&in.talk&&!w.talk)||(mode==Intro&&help)||(mode==Journal&&book)){
                if(mode==Intro){b.intro=1;x.save();}close();return true;
            }
            if(mode==Chat){
                int who=world.speaking;
                if(!world.partner||!Frontier::citizen(who,x.me)||modelOf(who)!=world.actorModel||distSq(pos(who),x.v)>sq(9.f)||
                   x.now>world.deadline||!b.social.find(world.partner)){close();return true;}
                int n=world.face(who,world.actorModel).speakBy?5:7;
                if(n!=7)world.planning=world.card=0;
                if(world.planning){
                    if(world.choosePlan(x,*b.social.find(world.partner),vertical,horizontal,enter)){close();return true;}
                }else if(world.card){
                    if(vertical||horizontal)world.cardPick^=1;
                    if(enter)world.cards(x,*b.social.find(world.partner));
                }else{
                auto& current=*b.social.find(world.partner);
                const bool local=world.stories(x)&&!current.resent&&!current.witness&&current.fear<=55;
                if(world.subjectTab==7&&!local){world.subjectTab=0;world.contactRow=0;}
                if(horizontal&&n==7&&t.intimacy&&!t.safe){
                    int sections=local?8:7;
                    world.subjectTab=(world.subjectTab+sections+horizontal)%sections;world.contactRow=0;
                    if(world.subjectTab==7){if(!world.openLocal(x,current))world.subjectTab=0;}
                }else if(vertical||horizontal){
                    if(world.subjectTab==7&&world.storyArea>=0)n=b.diary.pages[world.storyArea].step<3?3:2;
                    world.contactRow=(world.contactRow+n+(vertical?vertical:horizontal))%n;
                }
                if(enter&&world.respond(x,*b.social.find(world.partner),world.contactRow)){close();return true;}
                }
            }else if(mode==Dream){
                if(!canDream(x)){close();return true;}
                selected=(selected+3+vertical)%3;
                if(enter){
                    int out=selected;selected=0;world.changed=true;
                    if(dreamTurn(b,x.data(),x.c,out,x.zone())){
                        x.tell(plus(Key::DreamWake0,out));world.inner=Key::Total;close();return true;
                    }
                    world.inner=out==0?Key::VoZGhostA:out==1?Key::VoZGhostB:Key::VoZGhostH;
                }
            }else if(mode==Intro){
                if(tab==0&&vertical&&b.intro){
                    b.comfort=t.comfort=(t.comfort+3+vertical)%3;x.save();
                    x.tell(plus(Key::Comfort0,t.comfort));
                    x.log.write("Guide | comfort=%d",t.comfort);
                }else if(tab==5){
                    if(vertical){b.gore=x.c.gore=(x.c.gore+4-vertical)%4;x.save();}
                    if(horizontal){b.comfort=t.comfort=(t.comfort+3+horizontal)%3;x.save();}
                    if(enter){b.intro=1;x.save();close();return true;}
                }else tab=std::clamp(tab+horizontal+int(enter),0,5);
            }else if(mode==Letters){
                if(!world.stories(x)){open(Journal,x.now);return true;}
                if(horizontal){letterArea=(letterArea+19+horizontal)%19;letterBeat=std::max(0,b.diary.pages[letterArea].step-1);}
                const auto& d=b.diary.pages[letterArea];
                letterBeat=std::clamp(letterBeat+vertical,0,std::max(0,d.step-1));
                if(enter&&d.step){
                    listen=true;heardId=lineAt(letterArea,d,letterBeat);heardVoice=std::max(0,d.voice);heardColor=d.variant;b.diary.lastRead=letterArea;
                }
            }else if(mode==Journal){
                if(horizontal){tab=(tab+9+horizontal)%9;index=option=0;hold=0;latched=true;}
                if(tab==0&&vertical<0&&t.folio&&!t.safe){open(Volume,x.now);folio.enter();vertical=0;enter=false;}
                else if(tab==0&&enter&&world.stories(x)){
                    open(Letters,x.now);letterArea=b.diary.latest<0?x.zone():b.diary.latest;
                    letterBeat=std::max(0,b.diary.pages[letterArea].step-1);
                }else if(tab>=6){
                    auto& a=b.history;
                    index=std::clamp(index+vertical,0,std::max(0,(tab==6?a.count:a.copies)-1));
                    if(enter&&tab==6)toggleTracking(x,world);
                    if(vertical&&tab==8&&t.trek&&canDream(x)){
                        world.startWalk=true;close();return true;
                    }
                    if(enter&&tab==8&&canDream(x)){
                        open(Dream,x.now);
                        world.inner=a.night==3?Key::VoZGhostC:a.night==2?Key::VoZGhostK:Key::VoZGhostA;
                    }
                }else if(tab==3){
                    if(vertical){option=(option+10+vertical)%10;hold=0;latched=true;}
                    if(!in.enter){hold=0;latched=false;}
                    if(in.enter&&!latched){
                        if(!hold)hold=x.now;
                        if(x.now-hold>=1000){
                            hold=0;latched=true;
                            if(option==2)open(Intro,x.now,b.intro?0:t.warning);
                            else if(world.choose(option,x)){x.tell(Key::Done);close();return true;}
                            else x.tell(Key::NoAction);
                        }
                    }
                }else{
                    int n=tab==1?b.entries:tab==5?b.social.contactCount:std::min(96,b.total);
                    if(tab==5&&enter)option^=1;
                    index=std::clamp(index+vertical,0,std::max(0,n-(tab==5?1:5)));
                }
            }else if(mode==Wheel){
                if(!body.close(x.me,x.v,x.c)||!x.ev.offers(body,Act::Harvest,x.c)){close();return true;}
                int dir=horizontal?horizontal:vertical;
                int n=wheelSize(x);
                selected=(selected+n+dir)%n;
                for(int i=0;i<n&&!x.ev.part(body,pieceAt(selected),x.c);++i)selected=(selected+n+(dir<0?-1:1))%n;
                if(enter&&x.ev.part(body,pieceAt(selected),x.c)){go=pieceAt(selected);detach=selected>=14;mode=Closed;return true;}
            }
        }
        for(H id:{hash("input_attack"),hash("input_aim"),hash("input_frontend_accept"),hash("input_frontend_cancel"),
            hash("input_frontend_up"),hash("input_frontend_down"),hash("input_frontend_left"),hash("input_frontend_right")})
            game<void>(0xFE99B66D079CF6BC,0,id,1);
        Brush p{width,std::clamp(58.f+float(t.offsetX),12.f,width-745),std::clamp(139.f+float(t.offsetY),16.f,261.f),1,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready,x.ui.menuArt.ready};
        if(mode==Volume)folio.frame(x,world,p,currentClock,horizontal,vertical,enter,back);
        else if(mode==Letters)dispatchBox(x,world,p);else if(mode==Dream)nightmare(x,p);else if(mode==Intro)guide(x,p,world);else if(mode==Journal)journal(x,p);else if(mode==Chat)conversation(x,world,p);else radial(x,p);
        return true;
    }
};
}
