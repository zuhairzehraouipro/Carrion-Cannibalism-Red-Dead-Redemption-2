#pragma once
#include "Perception.hpp"
namespace carrion {
// At most one newly created ambient adult. No town actors are adopted.
struct Apparition{
    U loading{},end{},check{},cool{};H model{};int id{};bool seen{};
    bool owns()const{return id&&ped(id)&&modelOf(id)==model&&!game(0x12534C348C6CB68B,id)&&game(0x138190F64DB4BBD1,id);}
    void clear(Frontier& w){
        if(owns()){U handle=H(id);game<void>(0xCC0EF140F99365C5,&handle);}
        if(loading)game<void>(0x4AD96EF928BD4F9A,model);
        loading=end=check=0;model=0;seen=false;id=w.specter=0;
    }
    void cue(const Context& x,H key){
        auto& t=x.c.mod;
        if(!t.apparitions||t.safe||!t.phantom||t.reduced||t.comfort||!x.c.psyche||!t.illusions||!x.c.echoes||
           id||loading||x.now<cool||!t.memory||!t.cases||game(0xB417689857646F61,x.me))return;
        auto& a=x.book().history;
        auto f=a.find(key);
        if(!f&&a.count)f=a.nth(0);
        if(!f)return;
        auto& m=x.book().life.memory(a,*f);
        // Unknown cases can leave a silhouette. Never assign a real identity or a voice to the victim.
        if(m.voice<0&&(!t.requesters||!t.director||f->step==WAITING))return;
        constexpr H generic[]={hash("a_m_m_valtownfolk_01"),hash("a_f_m_valtownfolk_01"),
           hash("a_m_m_rhdtownfolk_01"),hash("a_f_m_rhdtownfolk_01"),
           hash("a_m_m_blwtownfolk_01"),hash("a_f_m_blwtownfolk_01"),
           hash("a_m_m_sdchinatown_01"),hash("a_m_m_strtownfolk_01")};
        auto selected=generic[m.voice<0?int(f->id%8):m.voice>0?1:0];
        for(auto v:generic)if(f->model==v)selected=v;
        if(!game(0x392C8D8E07B70EFC,selected)||!game(0xC3F09DE9D6D17DDA,selected))return;
        model=selected;cool=x.now+48000;loading=x.now+2250;check=x.now+100;
        game<void>(0xFA28FE3A6246FC30,model,0);
    }
    void tick(const Context& x,Frontier& w,bool halt){
        if(!loading&&!id)return;
        auto& t=x.c.mod;
        if(halt||t.safe||t.comfort||t.reduced||!t.apparitions||!t.phantom||!x.c.psyche||
           game(0x4859F1FC66A6278E,x.me,0)||game(0x997ABD671D25CA0B,x.me,0)||game(0xB417689857646F61,x.me))return clear(w);
        if(x.now<check)return;check=x.now+115;
        if(id){
            if(x.now>=end||!owns()||dead(id)||distSq(pos(id),x.v)<sq(4.f)||distSq(pos(id),x.v)>sq(32.f))return clear(w);
            auto v=pos(id);v.z+=1.f;float u{},y{};
            if(project(v,u,y))seen=true;else if(seen)return clear(w);
            return;
        }
        if(x.now>=loading)return clear(w);
        if(!game(0x1283B8B89DD5D1B6,model))return;
        Vec from=game<Vec>(0x1899F328B0E12848,x.me,model&1?-4.f:4.f,10.f,0.f),v{};
        if(!region(from)||!game(0xB61C8E878A4199CA,from.x,from.y,from.z,1,&v,0)||!region(v)||
           std::abs(v.z-x.v.z)>2.6f||distSq(v,x.v)<sq(7.f)||distSq(v,x.v)>sq(19.f))return clear(w);
        bool intruder=false;scan(v,3.8f,[&](int p){intruder=ped(p);return intruder;});
        if(intruder)return clear(w);
        float heading=game<float>(0xC230DD956E2F5507,x.me);if(!std::isfinite(heading))return clear(w);
        id=game(0xD49F9B0955C367DE,model,v.x,v.y,v.z,heading+180.f,0,1,1,1);
        if(!owns()||!human(id,x.me))return clear(w);
        w.specter=id;end=x.now+5250;
        game<void>(0x283978A15512B2FE,id,1);game<void>(0x9F8AA94D6D97DBF4,id,1);
        game<void>(0xA5C38736C426FCB8,id,1);game<void>(0xF66F820909453B8C,id,0,0);
        game<void>(0x0DF7692B1D9E7BA7,id,151,1);game<void>(0x919BE13EED931959,id,5600);
        game<void>(0x4AD96EF928BD4F9A,model);loading=0;
    }
};
struct Nightwalk{
    int kind=-1,phase{};Vec origin{},point{};float start{};U until{},check{},still{},intro{};
    bool active()const{return kind>=0;}
    void stop(){*this={};}
    static bool turned(float a,float b){return std::isfinite(a)&&std::isfinite(b)&&std::cos((b-a)*.017453293f)<-.45f;}
    bool begin(const Context& x,Frontier& w,Perception& effects,Apparition& shadow){
        auto& a=x.book().history;auto& t=x.c.mod;
        if(!a.night||!t.trek||!t.dreams||!t.stress||!x.c.psyche||t.safe||t.comfort==2||
           game(0x460BC76A0E10655E,x.me)||scenario(x.me)||game(0x997ABD671D25CA0B,x.me,0))return false;
        start=game<float>(0xC230DD956E2F5507,x.me);if(!std::isfinite(start))return false;
        kind=int((a.sleepCase+H(a.nightCount)+H(x.zone()))%6);phase=0;point=origin=x.v;
        until=x.now+45000;still=x.now;intro=x.now+4200;x.tell(plus(Key::SleepRoad0,kind));
        w.nextScene=until;effects.next=until;
        if(t.ambience)effects.ambience.play(x.c,kind==1||kind==5?"dream":kind==3?"knock":"footsteps",t.ambience,1);
        shadow.cue(x,a.sleepCase);effects.screen(x,"PlayerDrugsHalluc01",3800);return true;
    }
    bool passed(Vec v,U now,float heading){
        float d=distSq(v,origin);
        if(kind==0)return d>sq(9.f);
        if(kind==1){if(distSq(v,point)>sq(.35f)){point=v;still=now;}return now-still>=4100;}
        if(kind==3)return turned(start,heading);
        if(kind==4){
            float along=(v.y-origin.y)*std::cos(start*.017453293f)-(v.x-origin.x)*std::sin(start*.017453293f);
            return along>11.8f;
        }
        if(!phase&&d>sq(kind==2?6.f:3.f)&&(kind==2||turned(start,heading)))phase=1;
        return phase&&d<sq(1.7f);
    }
    void tick(const Context& x,Frontier& w,Perception& effects,bool halt){
        if(!active())return;
        auto& b=x.book();auto& a=b.history;auto& t=x.c.mod;
        if(halt||!t.trek||!t.dreams||!x.c.psyche||t.comfort==2||x.now>until||!a.night||t.safe||
            game(0x4859F1FC66A6278E,x.me,0)||game(0x460BC76A0E10655E,x.me)||game(0x997ABD671D25CA0B,x.me,0)){
            stop();effects.clearFilter();if(a.night&&!halt)x.tell(Key::WakeHint);return;
        }
        if(x.now<check)return;check=x.now+120;
        if(intro&&x.now>=intro){intro=0;w.inner=plus(Key::VoZGhostA,kind);effects.memory(x,w,true);}
        int prior=phase;
        if(!passed(x.v,x.now,game<float>(0xC230DD956E2F5507,x.me))){
            if(phase!=prior)x.tell(Key::BackHome);return;
        }
        if(!a.dreamStep)dreamTurn(b,x.data(),x.c,kind%3,x.zone());
        dreamTurn(b,x.data(),x.c,kind==1?0:1,x.zone());
        b.social.rest=std::max(0,b.social.rest-6);effects.clearFilter();w.changed=true;
        x.tell(Key::Spared);stop();
    }
};
}
