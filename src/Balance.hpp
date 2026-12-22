#pragma once
#include "Food.hpp"
namespace carrion {
enum class Signal {Eat,Drink,Observe,Restore,Human,Harvest,Hour};
struct Message{Signal id{};int value{},where{};};
struct Bus{
    Message events[16]{};int count{};
    void emit(Signal id,int v=0,int z=0){if(count<16)events[count++]={id,v,z};}
    template<class F>void flush(F f){int n=count;count=0;for(int i=0;i<n;++i)f(events[i]);}
};
inline int level(const Story& b,int town,const Tuning& t){
    if(!t.memory||town<0||town>=19)return 0;
    if(!town&&b.social.district)return std::min(t.levels,(b.social.nearby(b.social.district,b.time)+19)/20);
    int peak=0;for(auto& z:b.zones)peak=std::max(peak,z.heat);
    return std::min(t.levels,(std::max(b.zones[town].heat,peak/5)+19)/20);
}
inline void rumor(Story& b,int town,H outfit,int n){
    if(!town&&b.social.district){b.social.heat(b.social.district,n,b.time);return;}
    Zone& z=b.zones[town];z.heat=std::min(100,z.heat+n);z.outfit=outfit;
    z.last=b.time;z.relay=b.time+1;
}
inline void spread(Story& b,int area,const Tuning& t,bool disguised){
    constexpr int roads[][2]={{0,1},{0,10},{1,15},{1,10},{1,16},{1,17},{2,15},{2,17},{3,14},{3,4},{3,6},
        {4,10},{4,14},{5,17},{5,11},{5,12},{6,7},{6,13},{7,16},{8,9},{8,11},{8,18},{9,18},{10,13},{11,12},{13,14}};
    int mail[19]{};H outfits[19]{};
    for(int i=0;i<19;++i){
        auto& z=b.zones[i];if(!z.heat)continue;
        if(b.time-z.last>=1440*t.retention){z={};continue;}
        if(b.time-z.relay>=60*t.rumor){
            for(auto& road:roads){
                int j=road[0]==i?road[1]:road[1]==i?road[0]:-1;
                if(j>=0&&z.heat*2/3>std::max(mail[j],b.zones[j].heat)){
                    mail[j]=z.heat*2/3;outfits[j]=z.outfit;
                }
            }
            z.relay=b.time;
        }
        if(b.time/60%6==0)z.heat=std::max(0,z.heat-1-int(area!=i)-int(disguised));
    }
    for(int i=0;i<19;++i)if(mail[i]){auto& z=b.zones[i];z.heat=mail[i];z.last=z.relay=b.time;z.outfit=outfits[i];}
}
inline int tier(int mind,int old,const Tuning& t){
    const int boundary[]={101,t.uneasy,t.haunt,t.lost};
    int i=old;
    while(i&&mind>=std::min(100,boundary[i]+t.margin))--i;
    while(i<3&&mind<boundary[i+1])++i;
    return i;
}
inline bool active(const Story& b,int i,const Tuning& t){
    auto d=b.illness[i];return t.disease&&t.on[i]&&d.onset&&d.onset<=b.time&&(!d.end||d.end>b.time);
}
inline int stage(const Story& b,const Tuning& t){
    if(!active(b,3,t))return 0;
    int n=int((b.time-b.illness[3].onset)/(60*t.length[3]));
    return std::max(1,std::min(3,n+1)-int(b.time-b.lastRest<360&&b.time-b.lastHuman>1440));
}
inline void expose(Story& b,int i,int factor,const Tuning& t){
    if(!t.disease||!t.on[i]||!t.risk[i]||b.illness[i].onset||factor<=0)return;
    int n=0;for(int j=0;j<4;++j)n+=t.on[j]&&b.illness[j].onset;
    if(n>=t.maxIll||!b.chance(t.risk[i]*factor/100))return;
    Minute start=std::max<Minute>(1,b.time+60*t.delay[i]);
    b.life.stages[i]=1;b.life.convalescence[i]=0;
    b.illness[i]={start,i==3?0:start+60*t.length[i],0};
}
inline void treat(Story& b,int i,int hours){
    auto& d=b.illness[i];if(!d.onset||!d.end||d.onset>b.time)return;
    d.end=std::max<Minute>(1,std::max(b.time,d.end-hours*60));
}
inline int severity(const Story& b,int i,const Tuning& t){
    if(!active(b,i,t))return 0;
    if(i==3)return stage(b,t);
    auto& d=b.illness[i];
    int hours=int((b.time-d.onset)/60);
    int onset=i==1?18:i==2?6:3;
    int peak=1+int(hours>=onset)+int(hours>=2*onset);
    if(d.end&&d.end-b.time<=120)peak=1;
    if(i==1&&b.social.treatment>b.time)peak=std::max(1,peak-1);
    return peak;
}
inline int recover(State& s,Story& b,const Options& c,int points,int place){
    const auto& t=c.mod;
    if(!c.psyche||points<=0||s.mind>=100||b.gain>=t.daily)return 0;
    int n=level(b,place,t);
    if(n>=4&&s.mind>=25)points=std::max(1,points*2/3);
    int ceiling=t.days&&b.time-b.lastHuman<t.days*1440?(s.mind<t.haunt?t.haunt-1:s.mind<t.uneasy?t.uneasy-1:95):100;
    int amount=std::max(0,std::min({ceiling-s.mind,t.daily-b.gain,points}));
    if(!amount&&!b.plateau){b.note(PLATEAU,place);b.plateau=1;}
    s.mind+=amount;b.gain+=amount;if(amount){b.social.lastGain=amount;++b.social.flash;}return amount;
}
#include "Condition.inl"
#include "Aftermath.inl"
inline int positive(State& s,Story& b,const Options& c,int kind,int area,H contact=0){
    const auto& t=c.mod;
    if(!t.society&&kind!=FOOD&&kind!=WASH)return 0;
    const int gains[]={t.foodGain,t.talkGain,t.restGain,t.musicGain,t.prayGain,t.campGain,t.washGain,t.aidGain};
    const int intervals[]={t.dailyFood,t.socialDelay,240,120,240,120,80,180};
    auto& h=b.social;
    int amount=gains[kind];
    if(kind==FOOD){h.lastMeal=1;h.water=std::min(100,h.water+7);b.lastFood=b.time;treat(b,0,1);treat(b,2,1);}
    if(kind==WASH){h.hygiene=100;b.lastWash=b.time;b.bloody=0;b.history.stench=0;}
    if(kind==SLEEP){h.rest=100;h.sleepAt=b.time;b.lastRest=b.time;treat(b,2,6);treat(b,0,4);}
    if(kind==TALK)b.lastTalk=b.time;
    if(b.activity[kind]&&b.time+1-b.activity[kind]<intervals[kind])return 0;
    b.activity[kind]=b.time+1;
    auto& l=b.life;
    if(t.care&&t.gut&&kind==FOOD){
        if(l.energy>=90&&l.recentMeal&&b.time-l.recentMeal<25){
            b.malaise=b.time+40;b.history.digestion=std::min(100,b.history.digestion+30);
        }
        l.energy=std::min(100,l.energy+25);l.recentMeal=b.time;
    }
    if(kind==WASH){l.sweat=l.mud=0;l.bathing=b.time;}
    if(c.psyche&&t.stress){
        if(kind==TALK||kind==CAMP||kind==HELP)l.solitude=std::max(0,l.solitude-18);
        if(kind==SLEEP||kind==PRAY||kind==PLAY){l.fear=std::max(0,l.fear-14);l.distance=std::max(0,l.distance-12);}
        if(kind==TALK||kind==FOOD||kind==HELP||kind==SLEEP)l.trauma=std::max(0,l.trauma-3);
    }
    if(kind==TALK||kind==HELP||kind==CAMP||kind==PLAY||kind==PRAY)stress(b,c,-6);
    if(kind==SLEEP)stress(b,c,-14);
    if(kind==FOOD&&t.gut&&t.care)b.history.digestion=std::max(0,b.history.digestion-9);
    if(contact){
        for(H p:b.friends)if(contact==p&&s.mind>=25){amount=(amount+1)/2;break;}
        b.friends[b.nextContact]=contact;b.nextContact=(b.nextContact+1)%12;
    }
    if(!c.psyche||(!t.society&&kind!=FOOD&&kind!=WASH))return 0;
    if(kind==TALK){h.lastSocial=b.time;h.previousTalk=b.time;}
    if(kind==FOOD)h.previousMeal=b.time;
    if(s.mind<25&&amount>0&&(kind==FOOD||kind==TALK||kind==HELP))amount+=t.emergency;
    if(s.mind>=25&&kind==TALK&&level(b,area,t)>=3)amount=std::max(0,amount-1);
    if(s.mind>=25&&b.time-b.lastHuman<60*c.breakHours&&kind!=FOOD&&kind!=TALK)amount=(amount+1)/2;
    if(kind==CAMP||kind==HELP)b.trust=std::min(100,b.trust+3);
    int got=recover(s,b,c,amount,area);
    if(!got&&amount&&s.mind<20&&t.daily&&t.emergency&&b.gain>=t.daily&&b.social.bonus<20&&(kind==FOOD||kind==TALK)){
        got=std::min({amount,20-s.mind,20-h.bonus});h.bonus+=got;s.mind+=got;
        h.lastGain=got;++h.flash;b.note(RESCUE,area,got);
    }
    // Keep recovery possible on an imported day that already hit MaxPerDay.
    // Requires an eligible positive activity. Never grant points just for loading.
    if(!got&&amount>0&&t.emergencyLimit>0&&!t.safe&&!t.days&&b.gain>=t.daily&&s.mind<t.emergencyLimit&&
       b.diary.afterCare<t.emergencyLimit&&b.time>=b.diary.nextCare&&
       (kind==FOOD||kind==TALK||kind==SLEEP||kind==HELP)){
        got=std::min({amount,t.emergencyLimit-s.mind,t.emergencyLimit-b.diary.afterCare});
        if(got){
            h.lastGain=got;s.mind+=got;++h.flash;b.diary.afterCare+=got;
            b.diary.nextCare=b.time+5;b.note(RESCUE,area,got);
        }
    }
    if(got)b.note(GOOD,area,kind);
    return got;
}
inline void ordinary(State& s,Story& b,const Options& c,Item type,int z){
    auto& h=b.social;
    if(type==Coffee){
        h.water=std::min(100,h.water+45);h.rest=std::min(100,h.rest+18);h.drinkTime=b.time;
        b.note(CARE,z,1);++h.flash;treat(b,2,2);
    }else if(type==Regular){
        if(c.crave&&(!c.mod.paths||b.path!=2)){
            int bump=c.refill*c.mod.normal/100;
            if(!s.dependent&&c.mod.care&&c.mod.normalHunger)bump=std::max(bump,c.refill*2/3);
            if(active(b,1,c.mod))bump/=2;
            s.satiety=std::min(100,s.satiety+bump);
        }
        positive(s,b,c,FOOD,z);
    }else if(type==Tonic){
        h.water=std::min(100,h.water+18);++h.flash;
        treat(b,0,12);treat(b,2,12);if(active(b,1,c.mod)&&h.treatment<=b.time){
            treat(b,1,12);h.treatment=b.time+360;
        }b.note(TREAT,z);
    }else if(type==Liquor&&c.psyche&&!b.relief){
        b.relief=b.time+120;b.grace=std::min(5,100-s.mind);s.mind+=b.grace;b.note(DRUNK,z);
    }
}
// Only tie the Thursday story to an actual consumed lot with a unique, unnamed local case.
// No legacy reconstruction from appearance, proximity or hearsay. Never rename enRAGE actors.
inline void rememberLot(Story& b,const Options& c){
    auto& f=b.five;const auto& m=f.lastDish;
    if(f.oldCase||f.stage>3||!c.mod.folio||c.mod.safe||!m.fileId||!m.male||!m.death||m.origin!=1||m.label[0])return;
    auto r=b.history.find(m.fileId);
    if(!r||r->subject||r->name[0]||r->family||r->death!=m.death||r->model!=m.model||r->source!=1||r->when>m.when)return;
    f.oldCase=r->id;f.remembered=b.time;
}
inline void specialMeal(State& s,Story& b,const Options& c){
    rememberLot(b,c);int recipe=b.five.lastDish.dish;
    if(!c.mod.folio||c.mod.safe||recipe<1||recipe>5)return;
    constexpr int gain[]={0,9,6,18,14,4};
    if(c.crave)s.satiety=std::min(100,s.satiety+gain[recipe]);
    if(recipe==3&&c.mod.gut)b.history.digestion=std::min(100,b.history.digestion+12);
    if(recipe==4&&c.mod.care)b.social.rest=std::min(100,b.social.rest+12);
    if(recipe==5&&c.psyche){stress(b,c,-10);b.five.craving=std::max(0,b.five.craving-9);}
    if(recipe==1)b.five.habit=std::min(5,b.five.habit+1);
}
inline void meal(State& s,Story& b,const Options& c,Cut foodItem,bool drink,bool bite,int z){
    const auto& t=c.mod;
    const bool raw=foodItem.type==Raw;
    const int stars=std::clamp(foodItem.stars,1,3);
    bool old=b.time-foodItem.born>t.fresh*60;
    if(c.psyche){
        int loss=drink?c.lossDrink:bite?c.lossBite:c.lossMeal[foodItem.type];
        s.cost(c,loss+(!b.first?t.shock:0)+(t.paths&&b.path==2?4:0),true);
    }
    if(c.crave){
        int bump=c.refill*t.quality[stars]/100;
        bump=bump*(drink?42:raw?90:133)/100;
        if(old)bump=bump*2/3;
        if(active(b,1,t))bump/=2;
        bump=std::max(1,bump*(100-b.tolerance)/100);
        bool excess=t.excess&&b.time-b.lastEat<t.excess&&s.satiety>75;
        s.dependent=1;s.satiety=std::min(100,s.satiety+bump);
        if(excess){
            b.malaise=b.time+90;
            if(b.chance(t.vomit)){s.satiety=std::max(0,s.satiety-bump);b.vomiting=1;b.note(FAINT,z);}
        }
        b.tolerance=std::min(50,b.tolerance+t.tolerance);
    }
    if(t.care&&t.gut){
        b.life.energy=std::min(100,b.life.energy+std::max(1,(drink?5:raw?9:14)*stars-(old?8:0)));
        b.life.recentMeal=b.time;
        int dose=(drink?15:raw?29:12)+(old?28:0)+int(foodItem.sick!=0)*14+int(b.social.hygiene<25)*7;
        b.history.digestion=std::min(100,b.history.digestion+dose);
    }
    stress(b,c,drink?7:bite?16:10);
    if(t.stress&&c.psyche)b.history.burden=std::min(100,b.history.burden+(bite?17:10));
    if(t.folio&&!t.safe){
        auto& f=b.five;const bool risks=t.vCare&&t.care&&t.disease;
        f.slip(b.time,z,risks&&(old||foodItem.sick),risks&&(b.tier>1||s.mind<32),risks);
    }
    b.lastHuman=b.lastEat=b.time;b.first=1;b.meals=std::min(10000000,b.meals+1);b.stable=0;b.plateau=0;
    b.note(drink?BLOOD:MEAL,z,foodItem.part);
    if(drink)expose(b,2,100+90*int(old||stars==1)+90*foodItem.sick,t);
    else{
        int risk=(raw?85:12)+(raw?45:9)*(3-stars)+int(old)*90;
        expose(b,0,risk,t);expose(b,1,raw?100:14,t);
        if(foodItem.part==8)expose(b,3,100,t);
    }
}
inline void conditions(Social& h,float temperature,bool sprinting,bool nearFire,int minutes){
    if(std::isfinite(temperature)&&temperature>=-80.f&&temperature<=80.f)h.temperature=int(std::round(temperature));
    h.weather=nearFire?0:h.temperature>=30?1:h.temperature<0?-1:0;
    if(sprinting&&minutes<=4)h.effort=std::min(60,h.effort+std::max(0,minutes));
}
inline void hour(State& s,Story& b,const Options& c,int z,bool maskedNow){
    const auto& t=c.mod;
    b.hourly=0;advanceBody(b,c);physiology(b,c);
    if(b.time%1440==0){
        b.today=b.gain=b.plateau=b.social.bonus=b.diary.afterCare=0;
        if(b.time-b.lastHuman>=1440)b.stable=std::min(999,b.stable+1);
        if(c.psyche&&(b.time-b.lastFood>1440||b.time-b.lastTalk>2880||b.time-b.lastRest>1800||b.time-b.lastWash>4320))s.cost(c,2,false);
        if(t.camp&&b.time-b.homeVisit>2880)b.trust=std::max(0,b.trust-1);
        if(t.animals)b.horse=std::min(100,b.horse+3);
    }
    auto& h=b.social;
    int worms=severity(b,1,t),fever=severity(b,2,t),stomach=severity(b,0,t);
    if(t.care){
        auto water=h.water,rest=h.rest,clean=h.hygiene;
        int extra=t.climate?h.effort/12:0;
        int hot=t.climate&&h.weather==1?2:0,cold=t.climate&&h.weather==-1?2:0;
        h.water=std::max(0,h.water-t.waterLoss-fever*2-stomach-hot-extra);
        h.rest=std::max(0,h.rest-t.sleepLoss-worms-fever-extra-cold);
        if(c.crave&&c.drop){
            int hunger=(!s.dependent&&t.normalHunger)?std::max(1,c.drop-1):0;
            if(s.dependent||t.normalHunger)s.satiety=std::max(0,s.satiety-hunger-cold-extra);
        }
        h.effort=0;
        h.hygiene=std::max(0,h.hygiene-t.dirtLoss-3*int(b.bloody));
        if((water>=25&&h.water<25)||(rest>=25&&h.rest<25)||(clean>=25&&h.hygiene<25)){
            ++h.flash;b.note(CARE,z);
        }
    }
    if(worms||fever||stomach){
        int score=worms+fever+stomach;
        if(h.illStage!=score){h.illStage=score;b.note(ILLNESS,z,score);++h.flash;}
        if(worms&&(s.dependent||(t.care&&t.normalHunger))&&c.crave){int bite=std::min(s.satiety,worms*t.power[1]);
            h.parasiteDebt=std::min(9999,h.parasiteDebt+bite);s.satiety-=bite;}
        if(b.time>=h.sickAt){
            h.sickAt=b.time+std::max(60,300-score*45);h.lastIll=worms?1:fever?2:0;
            ++h.feverHits;b.malaise=b.time+8;
        }
    }else h.illStage=0;
    if(s.calmLock)--s.calmLock;
    if(s.quiet<48)++s.quiet;
    if(s.quiet>=c.breakHours)s.chain=0;
    if(t.memory)spread(b,z,t,maskedNow);
    if(c.crave&&s.dependent){
        int drain=c.drop+(z?0:c.wildExtra)+(c.psyche?b.tier:0);
        if(!c.drop)drain=0;
        s.satiety=std::max(0,s.satiety-drain);
        if(!s.satiety){if(++b.fast==2)b.note(CRISIS,z);}
        else b.fast=0;
        if(b.time-b.lastHuman>=6*60&&b.time%240==0)b.tolerance=std::max(0,b.tolerance-1);
        if(t.paths&&b.path==1&&b.time-b.lastHuman>=std::max(3,t.days)*1440&&!b.tolerance&&b.time-b.lastFood<360){
            s.dependent=0;b.fast=0;b.note(RESTORED,z);
        }
    }
    if(c.psyche&&b.time-b.lastHuman>=t.days*1440&&b.activity[FOOD]&&b.time-b.lastFood<720&&b.time%240==0)
        recover(s,b,c,c.restore+int(b.time-b.lastTalk<360),z);
    if(t.stainHours&&b.bloody&&b.time-b.scent>=60*t.stainHours)b.bloody=0;
    if(active(b,1,t)&&b.time%720==0)b.weight=std::max(55,b.weight-t.power[1]);
    else if(!active(b,1,t)&&b.time%720==0)b.weight=std::min(100,b.weight+2);
    if(active(b,0,t)&&b.chance(7*t.power[0]+b.tier*2)){
        b.vomiting=1;s.satiety=std::max(0,s.satiety-12);b.note(FAINT,z);
    }
}
inline void advance(State& s,Story& b,const Options& c,int z,int elapsed,bool hidden,Bus& bus){
    if(elapsed<1||elapsed>1440)return;
    auto& t=c.mod;
    Minute end=b.time+elapsed;
    int hours=0;
    for(Minute next=(b.time/60+1)*60;next<=end;next+=60){
        b.time=next;hour(s,b,c,z,hidden);++hours;
    }
    b.time=end;
    if(b.relief&&b.time>=b.relief){if(c.psyche)s.cost(c,b.grace+3,false);b.relief=b.grace=0;}
    if(hours>=4&&elapsed>=240&&t.care&&b.time-b.social.sleepAt>180){
        positive(s,b,c,SLEEP,z);b.social.rest=100;
    }
    if(hours)bus.emit(Signal::Hour,hours,z);
    if(!t.disease)return;
    for(int i=0;i<4;++i){
        auto& d=b.illness[i];if(!t.on[i]||!d.onset)continue;
        if(d.end&&d.end<=b.time){b.life.convalescence[i]=b.time+(i==1?1440:720);d={};b.note(CURED,z,i);bus.emit(Signal::Restore,i,z);}
        else if(!d.reported&&b.time>=d.onset){d.reported=1;b.note(FEVER,z,i);bus.emit(Signal::Observe,i,z);}
    }
    symptoms(b,t);
}
}
