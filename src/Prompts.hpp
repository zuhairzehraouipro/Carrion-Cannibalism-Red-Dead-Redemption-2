#pragma once
#include "World.hpp"
inline U literal(const char* x){return game<U>(0xFA925AC00EB830B9,10,"LITERAL_STRING",x);}
inline bool pressed(H key){return game(0xF3A21BCD95725A4A,0,key)!=0;}
struct TextureSet{
    bool requested{},ready{};U check{},timeout{};
    void release(const char* dict){
        if(requested)game<void>(0x4ACA10A91F66F1E2,dict);
        *this={};
    }
    void poll(U now,const char* dict){
        if(now<check)return;
        // A shared dictionary can already be resident through RDR2. Only release our own requests.
        if(!requested&&game(0x54D6900929CCF162,dict)){ready=true;check=now+750;return;}
        ready=false;
        if(!requested){
            if(!game(0x7332461FC59EB7EC,dict)){check=now+3500;return;}
            game<void>(0xC1BA29DF5631B0F8,dict,0);requested=true;timeout=now+5000;
        }
        ready=game(0x54D6900929CCF162,dict)!=0;
        if(!ready&&now>timeout){release(dict);check=now+12000;}
        else check=now+(ready?3500:300);
    }
};
struct Feed{
    static constexpr auto dict="inventory_items";
    TextureSet custom{},satchel{},portraits{},menuArt{},generic{};
    bool ready{};
    void release(){custom.release(dict);satchel.release(rawDictionary);ready=false;
        portraits.release("minigames_hud");menuArt.release("menu_textures");generic.release("generic_textures");
    }
    void poll(U now,const Options& c){
        if(!c.icons)return;
        custom.poll(now,dict);satchel.poll(now,rawDictionary);ready=custom.ready;
        if(c.mod.live){generic.poll(now,"generic_textures");menuArt.poll(now,"menu_textures");}
    }
    void message(const std::string& msg,Part kind=Parts)const{
        U setup[16]{},data[16]{};
        setup[0]=3000;data[1]=literal(msg.c_str());if(!data[1])return;
        const char* textureSet=kind==Raw?rawDictionary:dict;
        if(kind>=Raw&&kind<Parts&&(kind==Raw?satchel.ready:custom.ready)&&game(0x54D6900929CCF162,textureSet)){
            data[4]=hash(textureSet);data[5]=jo(symbols[kind]);
            data[6]=hash("color_white");data[7]=1;
            game<void>(0x26E87218390E6729,setup,data,1,1);
        }else game<void>(0x049D5C615BD38BAD,setup,data,1);
    }
};
struct Choice{
    Act a{Act::None};Key label{Key::Pack};int count{};
    bool operator==(Choice b)const{return a==b.a&&label==b.label&&count==b.count;}
};
struct Menu{
    Choice entries[14]{};int n{};Body body{};bool atFire=false;
    int find(Act a)const{for(int i=0;i<n;++i)if(entries[i].a==a)return i;return -1;}
    void build(Portions p,bool camp,bool canEat,const Options& c,bool relax=false){
        *this={};atFire=camp;
        if(camp&&p.qty[Raw]>0){
            entries[n++]={Act::Roast,Key::Roast,p.qty[Raw]};
            if(c.mint)entries[n++]={Act::WithMint,Key::Mint,p.qty[Raw]};
            if(c.ginseng)entries[n++]={Act::WithRoot,Key::Root,p.qty[Raw]};
        }
        // Prefer a cooked meal. The raw option is always last at the fire.
        if(canEat)for(Part i:{Plain,Mint,Root,Raw})if(p.qty[i]>0)
            entries[n++]={Act(int(Act::EatRaw)+i),Key(int(Key::EatRaw)+i),p.qty[i]};
        if(camp&&relax)entries[n++]={Act::Calm,Key::Calm,0};
    }
    void actions(Body b,const Evidence& ev,const Options& c){
        *this={};body=b;
        if(ev.offers(b,Act::Harvest,c))entries[n++]={Act::Harvest,c.mod.live&&c.mod.wheel?Key::Wheel:Key::Harvest,0};
        for(Act a:{Act::Bite,Act::Drink,Act::ArmL,Act::ArmR,Act::LegL,Act::LegR})
            if(!(c.mod.live&&c.mod.wheel&&cutting(a))&&ev.offers(b,a,c))entries[n++]={a,Key(int(Key::Bite)+int(a)-int(Act::Bite)),0};
    }
};
inline int holdFor(Act a,const Options& c){
    if(cutting(a))return std::max(c.hold,2200);
    if(remains(a))return c.hold;
    return cooking(a)||a==Act::Calm?c.cook:c.eat;
}
inline std::string choiceName(Choice choice,const Lang& lang){
    return (eating(choice.a)||choice.a==Act::Sip)?lang.format(choice.label,choice.count):std::string(lang[choice.label]);
}
enum class Event{Idle,Next,Held,Retry,Drink};
struct Prompts{
    static constexpr H group=hash("cba_corpse_action");
    int primary{},cycle{},sip{};Choice current{};Body body{};bool many{},blockR{},drinking{},blockSip{};
    static bool valid(int id){return id&&game(0x347469FBDD1589A9,id);}
    static void remove(int& id){
        if(valid(id)){game<void>(0x71215ACCFDE075EE,id,0);game<void>(0x00EDE88D4D13CF59,id);}
        id=0;
    }
    void hide(){remove(primary);remove(cycle);remove(sip);current={};body={};many=drinking=false;}
    static int make(H binding,const char* text,int hold,bool grouped){
        const U captionVar=literal(text);if(!captionVar)return 0;
        int id=game(0x04F97DE45A519419);if(!id)return 0;
        game<void>(0xB5352B7494A08258,id,binding);
        game<void>(0x5DD02A8318420DD7,id,captionVar);
        if(hold)game<void>(0x94073D5CA3F16B7B,id,hold);
        else game<void>(0xCC6656799977741B,id,1);
        if(grouped)game<void>(0x2F11D3A254169EA4,id,group,0);
        game<void>(0xF7AA2696A22AD8B9,id);
        game<void>(0x8A0FB4D03A630D21,id,1);game<void>(0x71215ACCFDE075EE,id,1);
        return id;
    }
    Event draw(const Options& c,const Lang& lang,const Menu& menu,int i){
        const auto choice=menu.entries[i];
        bool fresh=c.mod.live&&menu.body.p&&choice.a!=Act::Drink&&menu.find(Act::Drink)>=0&&c.sip!=c.action&&c.sip!=c.next;
        if(fresh!=drinking||!(choice==current)||!(body==menu.body)||many!=(menu.n>1)||!valid(primary)||(many&&!valid(cycle))){
            hide();
            if(pressed(c.action))return Event::Idle;
            current=choice;body=menu.body;many=menu.n>1;
            const auto title=choiceName(choice,lang);
            int duration=holdFor(choice.a,c);
            primary=make(c.action,title.c_str(),duration,body.p!=0);
            if(many)cycle=make(c.next,lang[Key::Next],0,body.p!=0);
            drinking=fresh;
            if(fresh){blockSip=pressed(c.sip);sip=make(c.sip,lang[Key::Drink],c.hold,true);}
            if(!valid(primary)||(many&&!valid(cycle))){hide();return Event::Retry;}
        }
        if(body.p)game<void>(0x315C81D760609108,body.p,c.distance,2,1,group,literal(lang[Key::Body]),2);
        if(c.whistle&&c.action==hash("input_interact_option2")&&game(0xA571D46727E2B718,0))
            game<void>(0xFE99B66D079CF6BC,0,0x24978A28u,1);
        if(game(0xE0F65F0640EF0617,primary))return Event::Held;
        if(sip&&valid(sip)){
            if(!pressed(c.sip))blockSip=false;
            if(!blockSip&&!pressed(c.action)&&game(0xE0F65F0640EF0617,sip)){blockSip=true;return Event::Drink;}
        }
        if(!pressed(c.next))blockR=false;
        if(cycle&&!blockR&&!pressed(c.action)&&game(0xC92AC953F0A982AE,cycle,0)){
            blockR=true;return Event::Next;
        }
        return Event::Idle;
    }
};
