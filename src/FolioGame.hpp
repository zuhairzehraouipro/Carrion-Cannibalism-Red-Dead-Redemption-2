#pragma once
#include "Perception.hpp"
namespace carrion {
namespace volume {
constexpr int offices[]={1,3,2,15,10,8,9,11};
constexpr int destinations[]={4,16,6};
constexpr int weights[]={550,750,750,960,960,380,260,125,300,155,660,730,480,210};
inline const char* illness(const Lang& l,int i){
    const char* name[]={l.pick("Bouche de cendre","Ash mouth"),l.pick("Fièvre des haltes","Wayfarer's fever"),l.pick("Mal des cloches","Bell sickness")};
    return name[std::clamp(i,0,2)];
}
inline const char* recipe(const Lang& l,int i){
    const char* name[]={l.pick("Soupe de Ruth","Ruth's soup"),l.pick("Tourte du dernier train","Last train pie"),l.pick("Terrine du dimanche","Sunday terrine"),
        l.pick("Plat des hommes de nuit","Night shift supper"),l.pick("Marmite du retour","Homecoming stew"),l.pick("Bouillon des absents","Broth of the missing")};
    return name[std::clamp(i,0,5)];
}
inline Vec site(int z,bool medical=false){
    if(medical&&z==1)return {-288,0,804,0,120,0};
    if(medical&&z==3)return {2720,0,-1232,0,50,0};
    if(z==1)return {-275.6f,0,804.3f,0,119.7f,0};
    if(z==3)return {2509.4f,0,-1307.8f,0,49.5f,0};
    if(z==4)return {1360.2f,0,-1301.6f,0,78.4f,0};
    if(z==5)return {-757.1f,0,-1269.7f,0,44.5f,0};
    if(z==7)return {2905,0,1311,0,45,0};
    if(z==9)return {-5530,0,-2931,0,1,0};
    return {towns[z].x,0,towns[z].y,0,0,0};
}
inline float distance(Vec v,int z,bool medical=false){
    auto p=site(z,medical);return std::sqrt(sq(v.x-p.x)+sq(v.y-p.y));
}
inline int nearest(Vec v){
    int best=0;
    for(int i=1;i<8;++i)if(distance(v,offices[i],true)<distance(v,offices[best],true))best=i;
    return best;
}
inline bool present(const Context& x,int z,bool care=false){
    if(!z)return x.zone()==0;
    return distance(x.v,z,care)<(care?(z==1||z==3?24.f:62.f):z==1?42.f:72.f);
}
inline bool medical(const Tuning& t){return t.folio&&t.vCare&&t.care&&t.disease&&!t.safe;}
inline int illnessTask(const Folio& f){for(int i=0;i<3;++i)if(f.phase[i]==2)return i;return -1;}
inline bool clinicOpen(int i,Minute when){
    // 1 Jan 1 is Monday. Allow an unknown game clock at start-up.
    if(!when||i==1||i==5)return true;
    int h=int(when/60%24),day=int(when/1440%7);
    constexpr int weekdays[]={-1,-1,0,2,4,-1,1,3};
    constexpr int starts[]={8,0,6,10,14,0,16,6},ends[]={18,24,12,16,21,24,23,12};
    return (weekdays[i]<0||day==weekdays[i])&&h>=starts[i]&&h<ends[i];
}
inline bool isHot(const Folio& f,int i){return f.phase[i]==2||f.phase[i]==3;}
inline int liveStage(const Story& b,const Tuning& t){
    auto& f=b.five;
    if(f.stage>=15||f.due>b.time)return -1;
    if(f.stage==11&&f.dayGoal(b.time)<t.vWeek)return -1;
    return f.stage;
}
inline void markTruth(Folio& f,int who,int impact){
    f.kin[who].move(impact,impact<0?4:0,0,impact>=0?4:-3);
}
inline void advanceCase(Story& b,State& s,const Options& c,int answer){
    auto& f=b.five;
    int i=liveStage(b,c.mod);
    if(i<0||answer<0||answer>(i==4?2:1))return;
    if(!i){f.opened=b.time;f.witness=answer==0;}
    if(f.oldCase&&i<=3){
        if(auto r=b.history.find(f.oldCase);r&&!r->subject&&!r->name[0]&&!r->family){
            if(i==3||b.time>=f.remembered+4320){
                f.identified=1;
                // Keep the identification within the narrative and the player's matching lots.
                for(int j=0;j<b.count;++j)if(f.origins[j].fileId==r->id&&!f.origins[j].label[0])
                    strcpy_s(f.origins[j].label,"Eli Voss");
            }
        }
    }
    f.picks[i]=answer;f.stage=i+1;f.due=0;f.layer|=1;
    bool a=answer==0;int trust=a?5:-4;
    switch(i){
    case 0:markTruth(f,0,trust);if(a)b.history.notoriety[1]=std::min(100,b.history.notoriety[1]+3);break;
    case 1:markTruth(f,1,-trust);markTruth(f,0,trust);break;
    case 2:f.kin[2].move(a?10:4,a?7:-5,a?10:0,5);if(a)f.kin[3].move(3,0,0,8);break;
    case 3:f.pledge=a?1:2;markTruth(f,a?4:3,8);f.due=b.time+1440;break;
    case 4:
        f.verdict=b.time;f.pledgedAt=b.time;f.admitted=a;
        if(f.identified)if(auto r=b.history.find(f.oldCase)){
            r->lead=a?HONEST:answer==2?FALSEHOOD:r->lead;r->updated=b.time;
            if(a)r->evidence=std::min(100,r->evidence+1);
            if(c.mod.press)b.history.publish(b.time,a?TESTIMONY:answer==2?MISTAKE:WIRE,r,1);
        }
        if(a){f.kin[0].move(-18,20,-5,22);f.kin[2].move(12,-5,10,8);
            b.trust=std::max(0,b.trust-4);stress(b,c,-7);}
        else if(answer==1){f.kin[0].move(15,0,4,0);f.kin[2].move(13,0,10,6);f.supper=1;}
        else{f.kin[2].move(-35,30,-12,-25);f.kin[5].move(10,0,10,2);b.history.lieCount++;stress(b,c,8);}
        f.due=b.time+180;break;
    case 5:markTruth(f,5,-trust);f.kin[2].move(-trust,0,a?0:4,0);break;
    case 6:markTruth(f,5,-trust);if(a&&f.picks[5]){f.vouchers=std::min(10,f.vouchers+1);b.trust=std::min(100,b.trust+6);}break;
    case 7:markTruth(f,4,trust*2);if(a){f.shifts++;f.vouchers=std::min(10,f.vouchers+1);}break;
    case 8:markTruth(f,3,a?2:7);b.history.aid+=int(f.picks[7]==0);break;
    case 9:
        markTruth(f,2,trust*2);markTruth(f,1,trust);
        if(a){f.news=1;if(c.mod.press&&f.identified)if(auto r=b.history.find(f.oldCase))b.history.publish(b.time,CORRECTION,r,5);b.history.notoriety[5]=std::max(0,b.history.notoriety[5]-8);}
        else{++b.history.lieCount;stress(b,c,6);}break;
    case 10:markTruth(f,1,trust);if(a&&f.news)markTruth(f,0,8);break;
    case 11:markTruth(f,3,trust);if(a&&f.checkups)f.kin[0].move(4,-8,0,8);break;
    case 12:f.kin[0].move(5,0,0,a?8:3);f.kin[4].move(a?2:9,0,2,0);positive(s,b,c,HELP,10);break;
    case 13:
        if(a&&b.social.find(b.social.lastAlly))f.ally=b.social.lastAlly;
        if(a&&!f.ally)markTruth(f,4,3);
        if(auto r=b.social.find(f.ally)){r->trust=std::clamp(r->trust+5,-100,100);r->promises++;}
        else markTruth(f,3,5);
        break;
    case 14:{
        bool welcome=f.kin[0].credibility>=12&&(f.picks[4]!=2||f.news);
        f.ending=!a?3:welcome?1:2;f.supper=int(f.ending==1);
        if(f.ending==1){recover(s,b,c,10,1);b.trust=std::min(100,b.trust+9);}
        else if(f.ending==2)stress(b,c,4);
        break;}
    }
    b.note(a?CHAT:PROMISE,scenesV[i].town,answer);
}
inline bool applyRoute(Story& b,State& s,const Options& c,int z){
    auto& f=b.five;
    int& step=f.trail[z];
    if(!step){
        step=1;f.arrive[z]=b.time+(towns[z].wired?90:360);
        b.note(TRACK,z,atlasV[z].end);return true;
    }
    if(step!=1||b.time<f.arrive[z])return false;
    step=2;++f.letters;f.route=-1;positive(s,b,c,HELP,atlasV[z].end);
    switch(z){
    case 2:case 5:case 12:case 18:f.news=1;markTruth(f,1,6);break;
    case 4:case 8:case 11:case 14:case 16:f.vouchers=std::min(10,f.vouchers+1);markTruth(f,4,6);break;
    case 6:case 7:case 15:markTruth(f,2,6);break;
    default:markTruth(f,0,5);break;
    }
    b.note(GOOD,atlasV[z].end,HELP);return true;
}
inline void improve(Story& b,State& s,const Options& c,int z,int kind){
    auto& f=b.five;
    ++f.success;f.craving=std::max(0,f.craving-18);++f.resisted;
    positive(s,b,c,kind,z);stress(b,c,-8);
    if(c.psyche&&s.mind<35)s.mind=std::min(35,s.mind+5);
    f.clearGoal();
}
inline void examine(Story& b,State& s,const Options& c,int z){
    auto& f=b.five;
    f.nextExam=b.time+360;++f.checkups;markTruth(f,3,4);
    b.social.water=std::min(100,b.social.water+30);b.social.rest=std::min(100,b.social.rest+20);
    b.life.energy=std::min(100,b.life.energy+10);++b.social.flash;
    if(c.psyche)s.mind=std::min(100,s.mind+(s.mind<35?10:4));
    for(int i=0;i<4;++i)if(active(b,i,c.mod)){if(i==1)b.illness[i]={};else treat(b,i,12);}
    for(int i=0;i<3;++i)if(f.phase[i]==3){f.phase[i]=4;f.until[i]=b.time+360;}
    b.note(TREAT,z);f.craving=std::max(0,f.craving-9);
}
inline const char* effect(int index,bool a,const Lang& l){
    const char* fr[][2]={
      {"Le palefrenier peut dater votre première promesse.","Ruth seule a vu le fil bleu dans la poignée."},
      {"La correction est partie. Alma a fait retenir Cal.","Le sifflet couvre vos pas. Cal ne vous attendait pas."},
      {"Cal confirme la date. Inez inscrit son nom.","Il manque un témoin. Inez entoure un blanc."},
      {"June attend dehors. Ruth a mis trois assiettes.","Le dispensaire garde un lit pour ce soir."},
      {"Ruth a porté votre déposition au shérif.","Le nom de Cal est inscrit à la cantine."},
      {"Vous avez les noms. Trois loyers restent impayés.","Un garant accepte de couvrir trois foyers."},
      {"Les familles savent ce qu’Otis a signé.","Otis ferme le registre avant que Rose ne le voie."},
      {"June a trouvé un bracelet sous le douzième lit.","Le convoi laisse une place vide."},
      {"La famille reçoit un nom à donner au juge.","Un nom manque au registre. L’adresse est protégée."},
      {"La correction part. Six cents copies circulent déjà.","La fausse histoire arrive ici avant vous."},
      {"On se rappelle votre visite. Un témoin vous défend.","Le cousin refuse de déposer une seconde fois."},
      {"Le carnet donne une date. La piste mène au ranch.","Aucun alibi écrit. Une jument est revenue seule."},
      {"Deux voisins ont vu Rae rentrer en vie.","Vous seul savez où Rae a recommencé sa vie."},
      {"Votre garant sera invité à la table.","Vous avez signé seul. Ruth tourne la clef."},
      {"Vous avez demandé la clef.","Vous avez laissé la clef sur le seuil."}};
    const char* en[][2]={
      {"The stable hand can date your first promise.","Only Ruth saw the blue thread on the handle."},
      {"The correction went out. Alma had Cal wait.","The whistle hides your steps. Cal wasn’t expecting you."},
      {"Cal confirms the date. Inez writes his name.","One witness is missing. Inez circles a blank."},
      {"June waits outside. Ruth set three places.","The clinic keeps a bed for you tonight."},
      {"Ruth took your statement to the sheriff.","Cal’s name is on the kitchen register."},
      {"You have the names. Three rents are unpaid.","Someone agreed to stand surety for three families."},
      {"The families know what Otis signed.","Otis shuts the ledger before Rose can see it."},
      {"June found a band under the twelfth bed.","The wagon left one place empty."},
      {"The family has a name to give to the judge.","A name is missing. The address stays private."},
      {"The correction left. Six hundred copies are out.","The false story made it here before you."},
      {"Someone remembers your visit and defends you.","The cousin refuses to testify twice."},
      {"Your journal gives a date. The trail leads to a ranch.","No written alibi. A mare came home alone."},
      {"Two neighbors saw Rae come home alive.","Only you know where Rae started over."},
      {"Your guarantor will be invited to dinner.","You signed alone. Ruth turns the key."},
      {"You asked for the key.","You left the key on the porch."}};
    return l.english?en[index][!a]:fr[index][!a];
}
}
}
