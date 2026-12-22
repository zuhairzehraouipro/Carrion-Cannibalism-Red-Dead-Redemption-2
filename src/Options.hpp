#pragma once
#include "Hook.hpp"
#include <cstdio>
#include <cwchar>
#include <string>
#include <fstream>
#include <filesystem>
#include <vector>
#include <cstdint>
#include <cstdlib>
#include "Keys.hpp"
namespace fs=std::filesystem;
inline U sec(int v){return U(v)*1000;}
inline H jo(const std::string& str){
    H h=0;
    for(char ch:str){if(ch>='A'&&ch<='Z')ch=char(ch+32);h+=static_cast<unsigned char>(ch);h+=h<<10;h^=h>>6;}
    h+=h<<3;h^=h>>11;return h+(h<<15);
}
struct Log{
    fs::path file;bool on{};int lines{};
    void init(fs::path p,bool enabled){file=p;on=enabled;lines=0;if(on)write("Cannibalism 4.2.1 Carrion | Story mode");}
    template<class... Args>void write(const char* fmt,Args... args){
        if(!on||lines>=1200)return;
        FILE* f=nullptr;
        if(_wfopen_s(&f,file.c_str(),lines?L"ab":L"wb")||!f)return;
        ++lines;
        if constexpr(sizeof...(args)>0)std::fprintf(f,fmt,args...);else std::fputs(fmt,f);
        std::fputs("\r\n",f);std::fclose(f);
    }
};
inline std::string trim(std::string v){
    auto start=v.find_first_not_of(" \n\r\t");
    if(start==std::string::npos)return {};
    return v.substr(start,v.find_last_not_of(" \n\r\t")-start+1);
}
#include "Tuning.hpp"
struct Options{
    Tuning mod{};
    bool enabled=true,log=true,catalog=false,whistle=true,sound=true,icons=true,knife=false,
        stealth=true,story=false,blood=true,age=true,water=true,anim=true,mint=true,ginseng=true,
        crouch=false,crave=true,fx=true,status=true,honor=false,town=true,wild=false,mask=true,murfree=true;
    bool bite=true,drink=true,cut=true,pools=true,props=true,psyche=true,meter=true,echoes=true;
    int lossBite=18,lossDrink=12,lossCut=3,lossMeal[4]={11,5,3,2},restore=3,breakHours=6,calm=12,
        overload=2,openKey=VK_F9,gore=3,echoSeconds=95;
    float left=.043f,top=.614f,scale=1.f;
    int slot=1,start=45,scan=330,hold=1800,portion=2,limit=20,minutes=45,cook=2000,eat=1200,
        drop=4,refill=45,penalty[3]={3,5,4},raw[3]={30,15,-8},done[3]={85,65,45},extra[3]={15,25,20},
        duration=4500,loss=15,wildExtra=1;
    float distance=2,camp=4.2f,sight=24;
    H action=hash("input_interact_option2"),next=hash("input_context_x"),sip=hash("input_interact_option1");
    std::string lang="fr";fs::path source{};int languageKey{};
    void read(const fs::path& ini){
        auto get=[&](const wchar_t* section,const wchar_t* key,const wchar_t* fallback=L""){
            wchar_t v[440]{};GetPrivateProfileStringW(section,key,fallback,v,440,ini.c_str());return std::wstring(v);
        };
        auto num=[&](const wchar_t* s,const wchar_t* k,double def,double lo,double hi){
            const auto v=get(s,k);wchar_t* end=nullptr;
            const double n=std::wcstod(v.c_str(),&end);
            if(end==v.c_str()||(*end&&*end!=L' '&&*end!=L';')||!std::isfinite(n)||n<lo||n>hi)return def;
            return n;
        };
        constexpr auto gen=L"General",hv=L"Harvesting",ctl=L"Controls",co=L"Cooking",su=L"Survival",wo=L"WorldReaction";
        #define NUM(a,s,k,l,h) a=static_cast<std::remove_reference_t<decltype(a)>>(num(s,L##k,a,l,h))
        #define FLAG(a,s,k) a=num(s,L##k,a?1:0,0,1)==1
        FLAG(enabled,gen,"Enabled");FLAG(log,gen,"DebugLog");FLAG(catalog,gen,"CatalogMode");
        NUM(slot,gen,"ProfileSlot",1,99);NUM(start,gen,"StartDelaySeconds",10,180);NUM(scan,gen,"ScanIntervalMs",200,900);
        source=get(L"Catalogue",L"Source");
        lang=_wcsicmp(get(L"Language",L"Code").c_str(),L"en")==0?"en":"fr";
        NUM(languageKey,L"Language","ToggleKeyVK",0,254);
        FLAG(whistle,ctl,"MuteWhistle");FLAG(icons,ctl,"ShowItemIcons");FLAG(sound,ctl,"PlaySounds");
        auto key=[&](const wchar_t* name,H fallback){
            auto v=get(ctl,name);
            if(v.size()>60||v.rfind(L"INPUT_",0)!=0)return fallback;
            std::string ascii;
            for(wchar_t x:v){if(!(x==L'_'||(x>=L'A'&&x<=L'Z')||(x>=L'0'&&x<=L'9')))return fallback;ascii+=char(x);}
            return jo(ascii);
        };
        action=key(L"Action",action);next=key(L"Next",next);sip=key(L"DrinkAction",sip);
        if(next==action){action=hash("input_interact_option2");next=hash("input_context_x");}
        NUM(distance,hv,"MaxDistanceMeters",1,3.8);NUM(hold,hv,"HoldTimeMs",500,6000);
        FLAG(knife,hv,"RequireKnifeEquipped");FLAG(stealth,hv,"RequireStealthWhenSeen");
        FLAG(story,hv,"AllowStoryNPCs");FLAG(blood,hv,"ApplyPedBloodDecals");FLAG(age,hv,"MarkCorpseDecomposed");
        NUM(minutes,hv,"DecomposeAfterMinutes",0,1440);FLAG(water,hv,"WashInWater");FLAG(anim,hv,"UseScenarios");
        NUM(portion,hv,"MaxYieldPerCorpse",1,8);NUM(limit,hv,"CarryLimit",1,98);
        NUM(camp,co,"CampRadiusMeters",1.3,5);NUM(cook,co,"CookHoldMs",600,9000);NUM(eat,co,"EatHoldMs",500,6000);
        FLAG(mint,co,"EnableMint");FLAG(ginseng,co,"EnableGinseng");FLAG(crouch,co,"RequireCrouchAtFire");
        FLAG(crave,su,"EnableCravingSystem");NUM(drop,su,"CravingDropPerGameHour",0,30);NUM(refill,su,"RefillPerMeal",1,100);
        NUM(wildExtra,su,"WildernessExtraPerHour",0,10);
        NUM(penalty[0],su,"EmptyHealthPenalty",0,25);NUM(penalty[1],su,"EmptyStaminaPenalty",0,25);
        NUM(penalty[2],su,"EmptyDeadEyePenalty",0,25);
        NUM(raw[0],su,"RawMeatHealthCore",-100,100);NUM(raw[1],su,"RawMeatStaminaCore",-100,100);
        NUM(raw[2],su,"RawMeatDeadEyeCore",-100,100);
        NUM(done[0],su,"CookedMeatHealthCore",-100,100);NUM(done[1],su,"CookedMeatStaminaCore",-100,100);
        NUM(done[2],su,"CookedMeatDeadEyeCore",-100,100);
        NUM(extra[0],su,"GinsengBonusHealth",0,100);NUM(extra[1],su,"MintBonusStamina",0,100);NUM(extra[2],su,"GinsengBonusDeadEye",0,100);
        FLAG(status,su,"EnableStatusIcon");FLAG(fx,su,"EnableAnimPostFX");NUM(duration,su,"PostFXDurationMs",300,8000);
        FLAG(honor,wo,"EnableHonorLoss");NUM(loss,wo,"HonorLossAmount",1,80);
        FLAG(town,wo,"EnableWitnessAlertInTown");FLAG(wild,wo,"EnableWitnessAlertInWilderness");
        FLAG(mask,wo,"RespectBandanaMask");NUM(sight,wo,"WitnessRadius",4,65);FLAG(murfree,wo,"IgnoreMurfree");
        constexpr auto mental=L"Sanity",body=L"Remains";
        FLAG(bite,body,"Bite");FLAG(drink,body,"Drink");FLAG(cut,body,"CutLimbs");
        FLAG(pools,body,"BloodPools");FLAG(props,body,"HandProps");NUM(gore,body,"BloodIntensity",0,3);
        FLAG(psyche,mental,"Enabled");FLAG(meter,mental,"ShowMeter");FLAG(echoes,mental,"Echoes");
        NUM(lossBite,mental,"BiteCost",0,60);NUM(lossDrink,mental,"BloodCost",0,60);NUM(lossCut,mental,"CutCost",0,40);
        NUM(lossMeal[0],mental,"RawCost",0,50);NUM(lossMeal[1],mental,"RoastCost",0,50);
        NUM(lossMeal[2],mental,"MintCost",0,50);NUM(lossMeal[3],mental,"RootCost",0,50);
        NUM(restore,mental,"RestorePerHour",0,15);NUM(breakHours,mental,"RestHours",1,24);
        NUM(calm,mental,"CalmBonus",0,40);NUM(overload,mental,"RepeatCost",0,10);
        NUM(left,mental,"Left",.005,.80);NUM(top,mental,"Top",.02,.80);
        NUM(scale,mental,"Scale",.65,1.35);NUM(echoSeconds,mental,"EchoSeconds",30,600);
        NUM(openKey,ctl,"ReserveKeyVK",0,254);
        #undef FLAG
        #undef NUM
        mod.load(num);
        if(mod.live){
            log=log&&mod.verbosity>0;
            if(mod.safe){catalog=honor=town=wild=age=false;mod.pin=mod.visual=mod.parts=mod.react=mod.camera=mod.hunters=mod.animals=0;}
            if(mod.reduced){fx=false;mod.shade=std::min(mod.shade,12);}
            if(mod.safe){mod.animals=mod.stew=0;}
        }
    }
};
struct Lang{
    bool english{};
    const char* pick(const char* fr,const char* en)const{return english?en:fr;}
    std::string values[std::size(names)]{};
    const char* operator[](Key key)const{return values[size_t(key)].c_str();}
    bool load(const fs::path& root,const std::string& lang,Log& log,bool strict=false){
        english=lang=="en";
        if(!english&&lang!="fr")return false;
        for(auto& text:values)text.clear();
        for(const auto& code:{std::string("en"),lang}){
            bool supplied[std::size(names)]{};
            std::ifstream in(root/(code+".dat"),std::ios::binary);
            if(!in)log.write("Language absent: %s",code.c_str());
            std::string line;
            while(std::getline(in,line)){
                if(line.rfind("\xef\xbb\xbf",0)==0)line.erase(0,3);
                auto eq=line.find('=');if(eq==std::string::npos)continue;
                auto k=trim(line.substr(0,eq)),v=trim(line.substr(eq+1));
                auto it=std::find(std::begin(names),std::end(names),k);
                if(it==std::end(names))continue;
                size_t i=size_t(it-names);
                std::string markers;
                for(size_t p=0;p<v.size();++p)if(v[p]=='%'){
                    markers+=v[p];if(++p<v.size())markers+=v[p];
                }
                if(v.empty()||v.size()>170||markers!=formats[i]||v.find('\0')!=std::string::npos||
                   !MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,v.c_str(),int(v.size()),nullptr,0))continue;
                supplied[i]=true;values[i]=v;
            }
            for(size_t i=0;i<std::size(values);++i)if(!supplied[i]){
                log.write("%s: check %s",code.c_str(),names[i]);
                if(strict&&lang==code)return false;
            }
            if(lang=="en")break;
        }
        for(const auto& s:values)if(s.empty())return false;
        return true;
    }
    template<class...Args>std::string format(Key k,Args...args)const{
        char b[384]{};std::snprintf(b,sizeof(b),(*this)[k],args...);return b;
    }
};
enum Part:int {Raw,Plain,Mint,Root,Parts};
enum class Act{None,Harvest,Roast,WithMint,WithRoot,EatRaw,EatPlain,EatMint,EatRoot,
    Bite,Drink,ArmL,ArmR,LegL,LegR,Calm,Ordinary,Sip,Fill,Purify};
inline bool canteen(Act a){return a>=Act::Sip&&a<=Act::Purify;}
inline Part edible(Act act){return Part(int(act)-int(Act::EatRaw));}
inline bool eating(Act a){return a>=Act::EatRaw&&a<=Act::EatRoot;}
inline bool cutting(Act a){return a>=Act::ArmL&&a<=Act::LegR;}
inline bool remains(Act a){return a==Act::Harvest||(a>=Act::Bite&&a<=Act::LegR);}
inline int limbIndex(Act a){return int(a)-int(Act::ArmL);}
inline H actionBit(Act a){return H(1)<<int(a);}
inline bool cooking(Act a){return a>=Act::Roast&&a<=Act::WithRoot;}
constexpr H food[]={hash("cba_human_raw"),hash("cba_human_roast"),hash("cba_human_mint"),hash("cba_human_root")};
constexpr Key caption[]={Key::Raw,Key::Plain,Key::Minted,Key::Rooted};
// Game texture of PROVISION_BIG_GAME_MEAT. The actual provision ID stays CBA_HUMAN_RAW.
constexpr const char* rawDictionary="satchel_textures";
inline const char* cutName(const Lang& l,int i){
    const char* extra[]={l.pick("Joue","Cheek"),l.pick("Épaule","Shoulder"),l.pick("Côtes","Ribs"),l.pick("Jarret","Shank"),l.pick("Moelle","Marrow")};
    return i>=9&&i<=13?extra[i-9]:l[plus(Key::Cut0,std::clamp(i,0,8))];
}
constexpr const char* symbols[]={"PROVISION_MEAT_BIG_GAME","CONSUMABLE_MEAT_TENDER_PORK_COOKED","CONSUMABLE_HERB_WILD_MINT","CONSUMABLE_HERB_GINSENG"};
constexpr H herbMint=hash("consumable_herb_wild_mint"),roots[]={hash("consumable_herb_ginseng"),
    hash("consumable_herb_american_ginseng"),hash("consumable_herb_alaskan_ginseng")};
static_assert(food[0]==0xc1ca24ec&&food[3]==0x7d39007d);
inline bool region(Vec p){return finiteVec(p)&&std::abs(p.x)<20000&&std::abs(p.y)<20000&&std::abs(p.z)<4000;}
using Minute=long long;
inline Minute clockMinute(){
    const int year=game(0xE136DCA28C4A48BA),month=game(0x2D44E8FC79EAB1AC),day=game(0xDF2FD796C54480A5),
        hr=game(0xC82CF208C2B19199),mm=game(0x4E162231B823DBBF);
    if(year<1||year>9999||month<0||month>11||day<1||day>31||hr<0||hr>23||mm<0||mm>59)return 0;
    constexpr int start[]={0,31,59,90,120,151,181,212,243,273,304,334};
    const Minute y=year-1;const bool leap=year%4==0&&(year%100!=0||year%400==0);
    return ((y*365+y/4-y/100+y/400+start[month]+(month>1&&leap?1:0)+day-1)*24+hr)*60+mm;
}
