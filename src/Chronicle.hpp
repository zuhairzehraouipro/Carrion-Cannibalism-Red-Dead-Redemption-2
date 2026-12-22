#pragma once
#include <memory>
#include <array>
namespace carrion {
inline fs::path directory(){
    wchar_t user[512]{};auto n=GetEnvironmentVariableW(L"USERPROFILE",user,512);
    if(!n||n>=512)return {};
    return fs::path(user)/L"Documents"/L"Rockstar Games"/L"Red Dead Redemption 2"/L"enRAGE";
}
inline H slotCode(std::string s){
    s=trim(s);
    auto at=s.find('/');
    if(at<1||at>24||s.size()<at+6||s.size()>48||s.substr(at+1,4)!="SRDR")return 0;
    for(size_t i=0;i<s.size();++i)if(i!=at&&!((s[i]>='a'&&s[i]<='z')||(s[i]>='A'&&s[i]<='Z')||
        (s[i]>='0'&&s[i]<='9')))return 0;
    return jo(s);
}
inline H slotToken(const Tuning& t){
    if(!t.binding||!t.compat)return 0;
#ifdef TESTING
    return 0;
#else
    auto d=directory();return d.empty()?0:slotCode(readLimited(d/L"slot.txt",128));
#endif
}
struct Cut{int type{},stars=2,part{};Minute born{};int sick{};};
struct Disease{Minute onset{},end{};int reported{};};
struct Victim{
    H model{},death{},faction{},cause{},outfit{},witness[4]{},kin{};
    int group{},area{},origin{},saw{},found{},disposal{},dirty{},revenge{},known{},bits{},hour{};
    Minute when{},follow{};Vec where{};char name[56]{};
};
struct Zone{int heat{};Minute last{},relay{};H outfit{};};
struct Entry{Minute date{};int what{},place{},stage{},extra{};};
enum Note{MEAL=1,BLOOD,SLICE,FEVER,CHANGE,CURED,GOOD,SEEN,DISCOVER,STEWPOT,STEWMEAL,
    AVENGE,BRIBE,TREAT,ABSTAIN,YIELD,HIDE,CRISIS,FAINT,RESTORED,TRACK,WILD,DRUNK,REJECT,PLATEAU,CHAT,WITNESS_TALK,FRIEND,MEETING,PROMISE,BETRAYED,ARM_FEVER,CARE,RESCUE,ILLNESS,REPAIR,COUNT};
enum Good{FOOD,TALK,SLEEP,PLAY,PRAY,CAMP,WASH,HELP,ACTIVITIES};
struct Bond{
    H id{},model{},face{},layer{};Minute last{},reward=-5000,witnessTime=-5000,seen{};
    int trust{},fear{},visits{},stage{},witness{},lie{},kind{},favour{},lastLine{},nameSource{},resent{},promises{};
    Vec lastPlace{};char name[56]{};
};
struct County{
    H area{};int heat{};Minute updated{};
};
struct Appointment{
    H id{},model{},appearance{};int status{},intent{},zone{},hour{},style{},minute{};
    Minute due{},expires{};Vec site{};
};
struct Social{
    int water=100,rest=100,hygiene=100,sips=3,contactCount{},lastGain{},lastIll{},lastMeal{},temperature{},
        feverHits{},illStage{},parasiteDebt{},flash{},fearCount{},events{},dirtyWater{},bonus{},effort{},weather{};
    Minute drinkTime{},hunt{},sickAt{},clean{},nextAttack{},lastSocial=-5000,previousTalk=-5000,previousMeal=-5000,lastSnack=-5000,
        sleepAt=-5000,treatment{},mealCool{},lastCare{},safeUntil{},lastWound{},lastHour{},nextStory{},nextBad{},nextThirst{},nextChat{};
    H episode{},nextId{},illContact{},lastAlly{},deadFriend{},district{},lostTrust{};
    Bond friends[84]{};County land[48]{};Appointment plan{};
    Bond* find(H id){if(id)for(auto& r:friends)if(r.id==id)return &r;return nullptr;}
    Bond& add(H id,H model){
        if(auto r=find(id))return *r;
        Bond* oldest=nullptr;
        for(auto& r:friends){
            if(!r.id){oldest=&r;break;}
            if(r.id==plan.id||r.id==lastAlly)continue;
            auto priority=[](const Bond& i){return int(i.visits>0)+int(i.witness>0||i.resent==2)+int(i.trust>=18);};
            if(!oldest||priority(r)<priority(*oldest)||(priority(r)==priority(*oldest)&&r.last<oldest->last))oldest=&r;
        }
        if(!oldest)oldest=&friends[0];
        *oldest={};oldest->id=id;oldest->model=model;contactCount=std::min(84,contactCount+1);return *oldest;
    }
    void heat(H area,int points,Minute now){
        if(!area)return;County* dest=&land[0];
        for(auto& z:land){
            if(z.area==area){dest=&z;break;}
            if(!z.area||z.updated<dest->updated)dest=&z;
        }
        dest->heat=std::clamp(points+(dest->area==area?nearby(area,now):0),0,100);
        dest->area=area;dest->updated=now;
    }
    int nearby(H area,Minute now)const{
        for(auto& z:land)if(area&&z.area==area)return std::max(0,z.heat-int(std::max<Minute>(0,now-z.updated)/180));
        return 0;
    }
    bool valid()const{
        if(effort<0||effort>60||temperature< -80||temperature>80||sips<0||sips>3||dirtyWater<0||dirtyWater>1||water<0||water>100||hygiene<0||hygiene>100||rest<0||rest>100||
            contactCount<0||contactCount>84||plan.status<0||plan.status>4||plan.zone<0||plan.zone>18||!region(plan.site))return false;
        for(auto& v:friends)if(v.name[55]||v.lastLine<0||v.lastLine>4||v.trust< -100||v.trust>100||v.fear<0||v.fear>100||v.stage<0||v.stage>20)return false;
        return true;
    }
};
#include "Records.inl"
#include "Dispatches.inl"
#include "Continuity.inl"
#include "FolioLines.inl"
#include "FolioState.inl"
struct Story{
    H rng=0x75A405F1;
    Minute time{},lastEat=-100000,lastHuman=-100000,lastFood{},lastTalk{},lastRest{},lastWash{},lastWater{},
           sickUntil{},malaise{},relief{},scent{},episodeNext{},stewUntil{},nextHunt{},nextLevel{},nextHorse{},
           homeVisit{},paid{},lastEvent{},lastHelp{},activity[ACTIVITIES]{};
    int intro{},path{},tier{},skill{},tolerance{},gain{},meals{},count{},cursor{},entries{},today{},hourly{},
        stable{},fast{},plateau{},nausea{},hostile{},grace{},trust=100,horse=100,bloody{},comfort=-1,gore=-1,
        first{},nextVictim{},total{},sickCook{},vomiting{},companions{},nextContact{},shock{},weight=100;
    H apparel{},friends[12]{},diners[8]{};Vec pot{};
    Cut stock[98]{};Disease illness[4]{};Victim victims[96]{};Zone zones[19]{};Entry notes[64]{};
    Social social{};Aftermath history{};Continuity life{};TownDiary diary{}; Folio five{};
    bool chance(int percent){
        rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;
        return int(rng%100)<percent;
    }
    void note(int what,int zone=0,int extra=0){
        notes[cursor]={time,what,zone,tier,extra};cursor=(cursor+1)%64;
        entries=std::min(entries+1,64);
    }
    void add(Cut p,LotV lot={}){if(count<98){five.origins[count]=lot;stock[count++]=p;}}
    Cut pop(int kind,LotV* out=nullptr){
        for(int i=0;i<count;++i)if(stock[i].type==kind){
            Cut v=stock[i];if(out)*out=five.origins[i];for(int j=i+1;j<count;++j){stock[j-1]=stock[j];five.origins[j-1]=five.origins[j];}
            stock[--count]={};five.origins[count]={};return v;
        }
        return {kind,2,0,time,0};
    }
    void sync(Portions p){
        int seen[4]{};int n=0;
        for(int i=0;i<count;++i){auto item=stock[i];if(seen[item.type]<p.qty[item.type]){five.origins[n]=five.origins[i];stock[n++]=item;++seen[item.type];}}
        count=n;
        for(int i=0;i<4;++i)while(seen[i]++<std::min(98,p.qty[i]))add({i,2,0,time,0});
    }
    bool valid()const{
        if(!five.valid()||!diary.valid()||!life.valid()||!history.valid()||!social.valid()||time<0||time>1000000000||count<0||count>98||tier<0||tier>3||path<0||path>2||
          nextVictim<0||nextVictim>=96||cursor<0||cursor>=64||entries<0||entries>64||
          nextContact<0||nextContact>=12||gore< -1||gore>3||comfort< -1||comfort>2)return false;
        for(auto& p:stock)if(p.type<0||p.type>=4||p.stars<1||p.stars>3||p.part<0||p.part>13)return false;
        for(auto& v:victims)if(v.area<0||v.area>18||v.origin<0||v.origin>18||v.name[55])return false;
        for(auto& e:notes)if(e.what<0||e.what>=COUNT||e.place<0||e.place>18||e.stage<0||e.stage>3)return false;
        return true;
    }
};
static_assert(offsetof(Story,social)==23520);
struct ArchiveV3{
    H magic{},version{},token{},size{};
    State data{};alignas(8) unsigned char prefix[23520]{};H sum{};
};
static_assert(sizeof(ArchiveV3)==23600);
static_assert(offsetof(Story,history)==39424);
struct ArchiveV4{
    H magic{},version{},token{},size{};
    State data{};alignas(8) unsigned char prefix[39424]{};H sum{};
};
static_assert(sizeof(ArchiveV4)==39504);
static_assert(offsetof(Story,life)==58728);
struct ArchiveV5{
    H magic{},version{},token{},size{};
    State data{};alignas(8) unsigned char prefix[58728]{};H sum{};
};
static_assert(sizeof(ArchiveV5)==58808);
static_assert(offsetof(Story,diary)==80128);
struct ArchiveV6{
    H magic{},version{},token{},size{};
    State data{};alignas(8) unsigned char prefix[80128]{};H sum{};
};
static_assert(sizeof(ArchiveV6)==80208);
static_assert(offsetof(Story,five)==82768);
struct ArchiveV7{
    H magic=0x43424137,version=7,token{},size=sizeof(ArchiveV7);
    State data{};alignas(8) unsigned char prefix[82768]{};H sum{};
};
static_assert(sizeof(ArchiveV7)==82848);
struct Archive{
    H magic=0x43424138,version=8,token{},size=sizeof(Archive);
    State data{};Story story{};H sum{};
    H check()const{return State::checksum(this,offsetof(Archive,sum));}
};
static_assert(std::is_trivially_copyable_v<Archive> && sizeof(Archive)<100000);
}
