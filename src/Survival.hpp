#pragma once
#include "Prompts.hpp"
#include <winver.h>
#pragma comment(lib,"Version.lib")

// Honor is an optional story-script value. Never try another offset on an unknown build.
struct Honor{
    using Access=U*(*)(int);
    Access global{};
    static bool supported(){
        wchar_t exe[MAX_PATH]{};DWORD len=GetModuleFileNameW(nullptr,exe,MAX_PATH);
        if(!len||len>=MAX_PATH)return false;
        DWORD ignored{},size=GetFileVersionInfoSizeW(exe,&ignored);
        if(!size||size>1024*1024)return false;
        std::vector<unsigned char> data(size);
        void* value{};UINT length{};
        if(!GetFileVersionInfoW(exe,0,size,data.data())||
           !VerQueryValueW(data.data(),L"\\",&value,&length)||!value||length<sizeof(VS_FIXEDFILEINFO))return false;
        const auto info=static_cast<VS_FIXEDFILEINFO*>(value);
        return info->dwSignature==0xFEEF04BDu&&info->dwFileVersionMS==0x10000&&
            info->dwFileVersionLS==MAKELONG(50,1491);
    }
    void init(const Options& cfg,Log& log){
        if(!cfg.honor)return;
        HMODULE hook=GetModuleHandleW(L"ScriptHookRDR2.dll");
        if(hook&&supported()){
            auto proc=GetProcAddress(hook,"?getGlobalPtr@@YAPEA_KH@Z");
            static_assert(sizeof(proc)==sizeof(global));std::memcpy(&global,&proc,sizeof(proc));
        }
        log.write("Optional honor enabled on 1491.50: %d",int(global!=nullptr));
    }
    int apply(int amount)const{
        if(!global||amount<=0)return 0;
        U* cell=global(40+11095+35);U* flags=global(40+7858);if(!cell||!flags)return 0;
        int n{};std::memcpy(&n,cell,sizeof(n));
        if(n< -320||n>320)return 0;
        const int low=(*flags&64u)?-320:-240;
        const int next=std::max(low,n-amount);
        if(next>=n)return 0;
        std::memcpy(cell,&next,sizeof(next));return n-next;
    }
};
struct Effects{
    U until{};bool sick{};const char* effect{};
    void stop(){
        if(effect&&game(0x4A123E85D7C4CA0B,effect))game<void>(0xB4FD7446BAB2F394,effect);
        if(sick)game<void>(0x3FC4C027FD0936F4,13);
        *this={};
    }
    void tick(U now){if(until&&now>=until)stop();}
    void start(U now,bool raw,const Options& c){
        stop();
        if(c.sound)game<void>(0x67C540AA08E4A6F5,"SELECT","HUD_SHOP_SOUNDSET",1,0);
        const char* fx=raw?"PlayerDrugsPoisonWell":"PlayerHonorChoiceBad";
        if(c.fx&&!game(0x4A123E85D7C4CA0B,fx)){
            effect=fx;game<void>(0x3A9A281FF71249E9,fx,c.duration);
        }
        if(raw&&c.status){game<void>(0xFB6E111908502871,13);sick=true;}
        until=now+U(c.duration);
    }
};
inline void changeCore(int me,int i,int delta){
    if(!delta)return;
    const int amount=game(0x36731AC041289BB1,me,i);
    if(amount<0||amount>100)return;
    const int next=std::clamp(amount+delta,0,100);
    if(next!=amount)game<void>(0xC6258F41D86676E0,me,i,next);
}
struct Survival{
    Effects fx{};Minute last{};int partial{};
    void meal(int me,Part type,U now,Minute time,const Options& c){
        for(int i=0;i<3;++i){
            int delta=type==Raw?c.raw[i]:c.done[i];
            if((type==Root&&i!=1)||(type==Mint&&i==1))delta+=c.extra[i];
            changeCore(me,i,delta);
        }
        last=time;partial=0;fx.start(now,type==Raw,c);
    }
    void pause(){last=0;fx.stop();}
    Key tick(int me,Vec v,U now,Minute minute,Storage& storage,const Options& c){
        fx.tick(now);
        bool hungry=c.crave&&c.drop&&storage.data.dependent;
        bool unwell=c.psyche&&(storage.data.mind<100||storage.data.chain||storage.data.calmLock);
        if(!storage.ready||(!hungry&&!unwell)){last=0;partial=0;return Key::Total;}
        if(!minute||!last||minute<last||minute-last>1440){last=minute;return Key::Total;}
        partial+=int(minute-last);last=minute;
        if(partial<60)return Key::Total;
        const int hours=partial/60;partial%=60;
        auto next=storage.data;
        const int previous=next.satiety;
        if(unwell)next.recover(hours,c);
        const int pressure=c.psyche?(next.mind<=15?4:next.mind<=35?2:next.mind<=65?1:0):0;
        const int rate=hungry?c.drop+(district(v)?0:c.wildExtra)+pressure:0;
        next.satiety=std::max(0,previous-hours*rate);
        if((next.satiety!=previous||unwell)&&!storage.save(next))return Key::Blocked;
        if(!hungry)return Key::Total;
        if(!next.satiety){
            // A fast-travel jump can never cause multiple stacked core penalties.
            for(int i=0;i<3;++i)changeCore(me,i,-c.penalty[i]);
            fx.start(now,true,c);
            return Key::Dry;
        }
        if(previous>20&&next.satiety<=20)return Key::Low;
        return Key::Total;
    }
};
