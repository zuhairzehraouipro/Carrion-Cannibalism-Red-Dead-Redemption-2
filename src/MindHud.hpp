#pragma once
#include "Motion.hpp"
#include <mmsystem.h>
#include <Xinput.h>
#pragma comment(lib,"xinput9_1_0.lib")
#pragma comment(lib,"winmm.lib")

inline Key condition(int n){
    return n<=15?Key::Broken:n<=35?Key::Paranoid:n<=65?Key::Uneasy:Key::Stable;
}
struct Controls{
    bool book{},prev{},next{},enter{},up{},down{},back{},guide{},journal{},debug{},talk{},test{},hud{},sample{},language{},folio{};
    static bool held(int key){
#ifdef TESTING
        (void)key;return false;
#else
        return key>0&&(GetAsyncKeyState(key)&0x8000)!=0;
#endif
    }
    inline static bool usingPad=false;
    static Controls combine(Controls k,WORD mask,bool modal){
        if((mask&0x300)==0x300){
            k.book|=(mask&1)!=0;k.journal|=(mask&2)!=0;k.guide|=(mask&4)!=0;k.hud|=(mask&8)!=0;
            k.folio|=(mask&0x80)!=0;k.talk|=(mask&0x8000)!=0;k.test|=(mask&0x4000)!=0;k.sample|=(mask&0x1000)!=0;k.debug|=(mask&0x2000)!=0;
        }else if(modal){
            k.prev|=(mask&4)!=0;k.next|=(mask&8)!=0;k.up|=(mask&1)!=0;k.down|=(mask&2)!=0;
            k.enter|=(mask&0x1000)!=0;k.back|=(mask&0x2000)!=0;
        }
        return k;
    }
    static Controls read(const Options& c,bool modal=false){
        Controls k{held(c.openKey),held(VK_LEFT),held(VK_RIGHT),held(VK_RETURN),held(VK_UP),held(VK_DOWN),held(VK_BACK)||held(VK_ESCAPE),held(c.mod.guide),held(c.mod.journal),held(c.mod.inspect),held(c.mod.talkKey),held(c.mod.voiceKey),held(c.mod.hudKey),held(c.mod.lampKey),held(c.languageKey),held(c.mod.folioKey)};
        if(k.enter||k.back||k.guide||k.journal||k.talk||k.prev||k.next||k.down||k.up||k.book||k.language||k.folio)usingPad=false;
        if(!c.mod.pad)return k;
        static U resume{};auto now=GetTickCount64();if(now<resume)return k;
        XINPUT_STATE state{};
        for(DWORD i=0;i<4;++i)if(XInputGetState(i,&state)==ERROR_SUCCESS){
            auto mask=state.Gamepad.wButtons;if((mask&0x300)==0x300||(modal&&mask))usingPad=true;
            return combine(k,mask,modal);
        }
        resume=now+3000;return k;
    }
};

struct Shortcut {
    Controls last{};bool open{},locked{};int direction{};U since{};float progress{};
    Choice holding{};Body body{};
    void release(){since=0;progress=0;holding={};body={};}
    void close(){open=false;release();locked=true;}
    void sample(Controls k){
        if(k.book&&!last.book){open=!open;release();locked=true;}
        direction=(k.next&&!last.next)||(open&&k.down&&!last.down)?1:(k.prev&&!last.prev)||(open&&k.up&&!last.up)?-1:0;
        if(!k.enter){release();locked=false;}
        last=k;
    }
    bool done(const Menu& m,Choice current,U now,const Options& c){
        if(!open||!last.enter||locked||m.body.p)return false;
        if(since&&!(holding==current)){locked=true;release();return false;}
        if(!since){since=now;holding=current;}
        progress=std::min(1.f,float(now-since)/float(holdFor(current.a,c)));
        if(progress<1.f)return false;
        locked=true;release();return true;
    }
};
namespace gauge {
struct Ink{int r,g,b;};
constexpr Ink cream{244,240,229},pale{192,188,183},ochre{222,184,110},red{203,42,38},
          dark{13,11,10},line{92,88,84};
struct Brush{
    float w{},x{},y{},s{};bool use{},useSatchel{},art{},nav{};
    float X(float n)const{return (x+n*s)/w;}
    float Y(float n)const{return (y+n*s)/1080.f;}
    void box(float l,float t,float width,float height,Ink color,int alpha=255)const{
        if(width<=0||height<=0)return;
        game<void>(0x405224591DF02025,X(l+width*.5f),Y(t+height*.5f),s*width/w,s*height/1080.f,
                   color.r,color.g,color.b,alpha,0,0);
    }
    void icon(const char* sym,float l,float t,float width,float height,Ink color,int alpha=255)const{
        bool raw=std::strcmp(sym,symbols[Raw])==0;
        if(raw?!useSatchel:!use)return;
        game<void>(0xC9884ECADE94CB34,raw?rawDictionary:Feed::dict,sym,X(l+width*.5f),Y(t+height*.5f),s*width/w,
            s*height/1080.f,0.f,color.r,color.g,color.b,alpha,0);
    }
    void sprite(const char* set,const char* symbol,float l,float t,float width,float height,Ink color,int alpha=255)const{
        game<void>(0xC9884ECADE94CB34,set,symbol,X(l+width*.5f),Y(t+height*.5f),s*width/w,
            s*height/1080.f,0.f,color.r,color.g,color.b,alpha,0);
    }
    void plate(float top,float width,float height)const{
        if(art)sprite("generic_textures","inkroller_1a",-12,top-5,width+24,height+10,dark,247);
        else box(0,top,width,height,dark,225);
    }
    void text(const char* value,float l,float t,float size,Ink color,int alpha=255)const{
        const char* font=size>=.403f?"$title":"$body1";
        std::string decorated=std::string("<FONT FACE='")+font+"'>"+value+"</FONT>";
        U v=literal(decorated.c_str());if(!v)return;
        U rich=game<U>(0xFA925AC00EB830B9,42,"COLOR_STRING",0,v);
        if(rich)v=rich;
        auto h=size*s;
        game<void>(0xA1253A3C870B6843,h,h);
        game<void>(0x16FA5CE47F184F1E,color.r,color.g,color.b,alpha);
        game<void>(0x16794E044C9EFB58,v,X(l),Y(t));
    }
    void rule(float top,float width)const{
        if(art)sprite("generic_textures","list_item_h_line_narrow",16,top,width-32,3,pale,200);
    }
    void select(float top,float width)const{
        if(art)sprite("generic_textures","selection_box_bg_1a",7,top,width-14,49,red,227);
        else box(9,top,width-18,46,red,210);
    }
    void card(const char* label,float width,float height)const{
        plate(0,width,height);
        if(art)sprite("generic_textures","menu_header_1a",0,0,width,87,dark,255);
        text(label,26,12,.51f,cream);
        if(art)sprite("generic_textures","title_divider",9,74,width-18,9,cream,235);
    }
    void paragraph(const std::string& msg,float l,float top,int col,Ink color,float size=.303f)const{
        size_t off=0;
        for(int i=0;off<msg.size()&&i<3;++i){
            size_t end=off;int chars=0;
            while(end<msg.size()&&chars<col){
                if((unsigned(msg[end])&192)!=128)++chars;++end;
            }
            if(end<msg.size()){auto sep=msg.rfind(' ',end);if(sep!=msg.npos&&sep>off)end=sep;}
            text(msg.substr(off,end-off).c_str(),l,top+float(i)*31,size,color);
            off=end;while(off<msg.size()&&msg[off]==' ')++off;
        }
    }
    void number(int n,float l,float t,float size,Ink color)const{
        char v[14]{};std::snprintf(v,sizeof(v),"%d",n);text(v,l,t,size,color);
    }
};
struct Meter{
    float width=1920;U layout{},next{},until{},changed{};int delta{},phrase{};
    fs::path pulsePath{};
    void stop(){next=until=changed=0;}
    void change(int before,int n,U now){
        if(before==n)return;
        delta=n-before;changed=now+3800;
        if(n<=35&&before>35)next=now+7000;
    }
    void echo(U now,const State& v,const Options& c,bool quiet){
        if(!c.psyche||!c.echoes||v.mind>35){next=until=0;return;}
        if(!next)next=now+sec(c.echoSeconds)/2;
        if(quiet||now<next)return;
        phrase=(phrase+1+int((now/13)%3))%5;
        until=now+3700;next=now+sec(c.echoSeconds)/(v.mind<=15?2:1);
#ifndef TESTING
        if(c.sound&&!pulsePath.empty())PlaySoundW(pulsePath.c_str(),nullptr,SND_FILENAME|SND_ASYNC|SND_NOSTOP|SND_NODEFAULT);
#endif
    }
    bool draw(U now,const Options& c,const State& state,const Lang& lang,const Feed& ui,
              const Menu& menu,Act selected,Portions stock,const Shortcut& keys,bool busy,int stage=-1,const carrion::Story* memory=nullptr){
        const int chosen=menu.find(selected);
        bool show=chosen>=0&&!busy;
        if(!c.mod.live)echo(now,state,c,show||busy);
        bool alert=now<until&&!show&&!busy;
        bool mind=c.psyche&&(c.meter||keys.open||now<changed);
        if((!mind&&!show&&!alert)||game(0x71B72B478F8189DC))return false;
        if(now>=layout){
            U x{},y{};game<void>(0x66773C92835D0909,&x,&y);
            if(x>=500&&x<=32768&&y>=400&&y<=16384)width=std::clamp(1080.f*float(x)/float(y),920.f,5400.f);
            layout=now+3000;
        }
        Brush b{width,58,162,std::min(c.scale,1.15f),ui.ready,ui.satchel.ready,ui.generic.ready,ui.menuArt.ready};
        if(!c.mod.live&&mind){
            b.plate(0,360,61);b.text(lang[Key::Spirit],18,8,.35f,cream);b.number(state.mind,278,8,.35f,cream);
            if(alert)b.text(lang[plus(Key::Echo1,phrase)],14,67,.29f,cream);
        }
        if(!show||!keys.open)return !c.mod.live&&mind;
        const float total=192+float(menu.n)*49;
        b.card(lang[menu.atFire?Key::Fire:Key::Pack],604,total);
        for(int i=0;i<menu.n;++i){
            Choice row=menu.entries[i];float y=91+float(i)*49;
            if(chosen==i)b.select(y,604);
            int kind=eating(row.a)?edible(row.a):cooking(row.a)?int(row.a)-int(Act::Roast)+1:0;
            const char* iconName=canteen(row.a)?"CONSUMABLE_TONIC":row.a==Act::Calm?"CONSUMABLE_COFFEE":row.a==Act::Ordinary?
                (row.label==Key::Apple?"CONSUMABLE_APPLE":row.label==Key::Bread?"CONSUMABLE_BREAD_ROLL":"CONSUMABLE_BAKED_BEANS_CAN"):symbols[kind];
            b.icon(iconName,21,y+2,45,45,cream);
            b.text(choiceName(row,lang).c_str(),78,y+7,.32f,cream);
        }
        b.rule(total-94,604);b.text(lang[Key::Quick],21,total-77,.28f,pale);
        auto detail=lang.format(Key::FoodStatus,stock.qty[0],stock.sum()-stock.qty[0],state.mind);
        if(keys.progress>0)detail=lang.format(Key::HoldProgress,int(100*keys.progress));
        else if(memory&&stage>=0&&selected==Act::Ordinary)detail=lang[Key::ComfortFood];
        else if(memory&&canteen(selected))detail=memory->social.dirtyWater?lang[Key::UnsafeWater]:lang.format(Key::WaterLevel,memory->social.water,memory->social.sips);
        else if(memory&&keys.progress<=0&&(cooking(selected)||eating(selected))){
            int kind=cooking(selected)?int(Raw):int(edible(selected));
            for(int i=0;i<memory->count;++i)if(memory->stock[i].type==kind){
                auto cut=memory->stock[i];auto age=std::max<Minute>(0,memory->time-cut.born);
                detail=lang.format(Key::NextFood,cutName(lang,cut.part),cut.stars,int(age/60),
                   lang[age>60*c.mod.fresh?Key::Old:Key::Fresh]);break;
            }
        }
        b.text(detail.c_str(),21,total-44,.27f,ochre);
        for(H id:{hash("input_attack"),hash("input_frontend_accept"),hash("input_frontend_up"),hash("input_frontend_down")})
            game<void>(0xFE99B66D079CF6BC,0,id,1);
        return true;
    }
};
}
