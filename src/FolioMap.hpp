#pragma once
#include "FolioGame.hpp"
namespace carrion {
struct FolioPin {
    int handle{},z=-1; H sprite{};bool doctor{};std::string caption{};
    void release(){
        if(handle&&game(0xCD82FA174080B3B1,handle)){
            U ref=H(handle);game<void>(0xF2C3C9DA47AAA54A,&ref);
        }
        handle=0;z=-1;caption.clear();
    }
    void show(int where,const std::string& msg,H icon,bool med=false){
        if(where<=0||where>18){if(handle)release();return;}
        if(handle&&where==z&&msg==caption&&icon==sprite&&doctor==med&&game(0xCD82FA174080B3B1,handle))return;
        release();
        Vec at=volume::site(where,med);int pin=game(0x554D9D53F696D002,1664425300,at.x,at.y,at.z);
        if(!pin||!game(0xCD82FA174080B3B1,pin))return;
        handle=pin;z=where;sprite=icon;caption=msg;doctor=med;
        game<void>(0x74F74D3207ED525C,handle,sprite,1);
        game<void>(0x9CB1A1623062F402,handle,caption.c_str());
    }
};
struct FolioMap {
    FolioPin pins[3]{};
    int prior=-1,lastRegional=-1,previousTown=-1,lastMail=-1;U next{},hintAt{},arrival{},first{};
    std::string banner;int readNow=-1,caption=-1;
    void clear(){for(auto& p:pins)p.release();next=0;arrival=0;banner.clear();readNow=caption=-1;}
    static int third(const Context& x){
        auto& f=x.book().five;
        if(f.route>=0&&f.trail[f.route]<2)return f.routeEnd(f.route);
        if(f.contact>=0)return lettersV[9+f.contact].town;
        int n=f.mail>=1&&f.mail<=3?f.mail-1:f.nextMail(x.book().time,x.c.mod.vMail);
        return n>=0?lettersV[f.letterIndex(n)].town:f.supper?1:0;
    }
    void drawPins(const Context& x){
        using namespace volume;auto& b=x.book();auto& f=b.five;auto& t=x.c.mod;auto& l=x.lang;
        if(!t.folio||!t.vMap||t.safe){for(auto& p:pins)p.release();return;}
        auto i=f.stage;int lead=i<15&&f.layer&1?scenesV[i].town:0;
        int care=0;int task=medical(t)?illnessTask(f):-1;
        if(t.care&&(f.layer&2))care=task>=0?destinations[task]:offices[f.clinic<0?nearest(x.v):f.clinic];
        int other=f.layer&4?third(x):0;
        std::string name=lead?"CARRION / "+std::string(scenesV[i].title[l.english]):"";
        std::string label=care?(task>=0?illness(l,task):l.pick("Carrion / Consultation","Carrion / Clinic")):"";
        std::string letter=f.route>=0?l.pick("Piste locale","Local lead"):f.contact>=0?lettersV[f.contact+9].actor:
            f.nextMail(b.time,t.vMail)>=0?l.pick("Courrier","Mail"):l.pick("Repas de Ruth","Ruth's table");
        if(other&&other==lead){name+=" + "+letter;other=0;}
        if(other&&other==care&&(task>=0||distance(site(care),care,true)<25)){label+=" + "+letter;other=0;}
        if(lead&&lead==care&&(task>=0||distance(site(care),care,true)<8)){
            name+=l.pick(" + Soins"," + Care");care=0;
        }
        pins[0].show(lead,name,hash("blip_npc_search"));
        pins[1].show(care,label,hash("blip_shop_doctor"),task<0);
        pins[2].show(other,"Carrion / "+letter,hash("blip_scm_letter"));
    }
    void announce(const Context& x,const std::string& msg){
        caption=-1;banner=msg;arrival=x.now+9400;hintAt=x.now+11000;
        x.log.write("5.0 | %s",msg.c_str());
    }
    void pulse(const Context& x,Frontier& w,bool busy){
        using namespace volume;
        if(x.now<next)return;
        auto& b=x.book();auto& f=b.five;auto& l=x.lang;auto& t=x.c.mod;
        if(!t.folio||t.safe)return;
        next=x.now+1350;
        auto now=b.time;int z=x.zone();
        if(!f.start){
            f.start=now+1;f.lastSlip=now;f.lastCycle=now;f.lastTravel=now;
            if(b.first)f.lastSlip=std::max<Minute>(0,b.lastHuman);
            w.changed=true;
        }
        if(!first){first=x.now+3200;previousTown=z;}
        int sick=-1,well=-1;
        if(medical(t)){
            if(z&&z!=previousTown&&previousTown>=0&&b.social.rest<42&&now-f.lastTravel>=45){
                f.exposeV(1,38,now);f.lastTravel=now;w.changed=true;
            }
            for(int j=0;j<3;++j){
                if(f.phase[j]==1&&now>=f.incubate[j]){
                    f.phase[j]=2;f.layer|=2;sick=j;w.changed=true;
                }else if(f.phase[j]==4&&now>=f.until[j]){
                    f.phase[j]=0;f.history[j]++;f.cured++;well=j;w.changed=true;
                }
            }
            if(now>=f.symptom){
                f.symptom=now+120;
                if(isHot(f,0)&&x.c.crave)x.data().satiety=std::max(0,x.data().satiety-4);
                if(isHot(f,1))b.social.rest=std::max(0,b.social.rest-6);
                if(isHot(f,2)&&x.c.psyche){stress(b,x.c,3);if(!busy&&t.comfort==0&&t.illusions)w.inner=Key::VoZGhostA;}
            }
        }
        if(now-f.lastCycle>=60){
            int hours=int(std::min<Minute>(48,(now-f.lastCycle)/60));f.lastCycle=now;
            f.craving=std::max(0,f.craving-hours);
            if(f.habit>=3&&f.habitZone==z&&now/60%24==f.triggerHour&&now-f.lastSignal>600){
                f.lastSignal=now;f.craving=std::min(100,f.craving+28);
                if(!busy&&t.vSignal)announce(x,l.pick("La même heure. Le même endroit. Ouvrez Répit.","Same hour. Same place. Open Respite."));
            }
        }
        if(f.resolve&&now>f.pledgedAt){
            bool done=f.resolve==1?b.activity[FOOD]>f.pledgedAt+1:f.resolve==2?b.activity[TALK]>f.pledgedAt+1:
                b.activity[SLEEP]>f.pledgedAt+1||b.lastRest>f.pledgedAt;
            if(done&&now<=f.goal){improve(b,x.data(),x.c,z,f.resolve==1?FOOD:f.resolve==2?TALK:SLEEP);w.changed=true;
                if(t.vSignal)announce(x,l.pick("Engagement tenu. L’envie recule.","Promise kept. The urge subsides."));}
            else if(now>f.goal){f.clearGoal();w.changed=true;}
        }
        previousTown=z;
        drawPins(x);
        if(!t.vSignal||busy)return;
        if(sick>=0){announce(x,std::string(illness(l,sick))+l.pick("    /    Consultez Soins","    /    See Care"));return;}
        if(well>=0){announce(x,l.pick("Fin de convalescence.","You have recovered."));return;}
        if(x.now<first||x.now<hintAt)return;
        int i=liveStage(b,t);
        if(i>=0&&i!=prior&&present(x,scenesV[i].town)&&!game(0x4859F1FC66A6278E,x.me,0)){
            prior=i;f.notice=1;w.changed=true;
            announce(x,scenesV[i].text[l.english]);caption=readNow=i;arrival=x.now+11500;hintAt=x.now+12800;return;
        }
        if(!f.notice){f.notice=1;w.changed=true;announce(x,l.pick("Affaire 17    /    Une gamelle attend à Valentine.","Case 17    /    A tin waits for you in Valentine."));return;}
        int mail=f.nextMail(now,t.vMail);
        if(mail>=0&&mail!=lastMail){
            lastMail=mail;announce(x,std::string(l.pick("Lettre à retirer    /    ","New mail    /    "))+towns[lettersV[f.letterIndex(mail)].town].title);return;
        }
        if(z>0&&z!=lastRegional&&z!=1&&!f.trail[z]&&f.route<0&&now>=f.routine&&t.streets&&t.director){
            lastRegional=z;f.routine=now+360;
            announce(x,std::string(l.pick("Relais    /    ","Routes    /    "))+atlasV[z].title[l.english]);return;
        }
        if(f.route>=0&&f.trail[f.route]==1&&now>=f.arrive[f.route]&&present(x,f.routeEnd(f.route))&&f.followed!=f.route){
            f.followed=f.route;announce(x,atlasV[f.route].title[l.english]);return;
        }
    }
};
}
