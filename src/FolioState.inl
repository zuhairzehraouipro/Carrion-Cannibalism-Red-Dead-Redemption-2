// Append-only v8 state. Do not store world handles, localised strings or clock ticks.
struct LotV {
    H model{},death{},code{};
    int origin{},dish{};
    Minute when{}; H fileId{}; int male{};
    char label[56]{};
    bool valid()const{return male>=0&&male<=1&&origin>=0&&origin<=18&&dish>=0&&dish<=5&&!label[55]&&when>=0&&when<=1000000000;}
};
struct KinV {
    int affection{},fear{},debt{},credibility{},visits{};
    Minute visit{};
    void move(int a,int f,int d,int c){
        affection=std::clamp(affection+a,-100,100);fear=std::clamp(fear+f,0,100);
        debt=std::clamp(debt+d,-100,100);credibility=std::clamp(credibility+c,-100,100);
    }
};
struct Folio {
    int stage{},picks[15]{},mail{},readMail{},ending{},pledge{},witness{},admitted{};
    int route=-1,clinic=-1,contact=-1,layer=7,notice{},supper{},vouchers{},shifts{},letters{},quiet{},resisted{};
    int trail[19]{},followed=-1,news{},craving{},habit{},habitZone=-1,triggerHour=-1,resolve{},success{};
    int phase[3]{},exposure[3]{},history[3]{},cured{},checkups{},party{},bad{},hints{};
    Minute opened{},verdict{},due{},lastTable{},lastShift{},nextExam{},goal{},lastMeal{},lastCycle{},lastSignal{},
        incubate[3]{},until[3]{},arrive[19]{},lastTravel{},routine{},symptom{},lastSlip{},start{},pledgedAt{},companionAt{};
    H ally{},serial{},oldCase{};Minute remembered{};int identified{};
    KinV kin[6]{};LotV origins[98]{},lastDish{};
    // Survives a failed award after an irreversible native change.
    LotV pending{}; Cut pendingCut{}; int pendingAward{};
    int days(Minute now,int unit=1440)const{return int(std::max<Minute>(0,now-verdict)/unit);}
    int dayGoal(Minute now)const{return int(std::min<Minute>(7,std::max<Minute>(0,now-lastSlip)/1440));}
    int routeEnd(int i)const{return trail[i]?atlasV[i].end:i;}
    int letterIndex(int n)const{return picks[4]*3+n;}
    int numSick()const{return int(phase[0]>0)+int(phase[1]>0)+int(phase[2]>0);}
    static int dayAt(int n){return n==0?1:n==1?7:30;}
    bool ready(Minute now,int n,int unit=1440)const{return stage>=5&&days(now,unit)>=dayAt(n);}
    int nextMail(Minute now,int unit=1440)const{for(int j=0;j<3;++j)if(ready(now,j,unit)&&!(readMail&(1<<j)))return j;return -1;}
    void clearGoal(){goal=0;resolve=0;}
    void exposeV(int type,int dose,Minute now){
        if(phase[type]||numSick()>=2)return;
        exposure[type]=std::clamp(exposure[type]+dose,0,200);
        if(exposure[type]<100)return;
        exposure[type]=0;phase[type]=1;incubate[type]=now+120+type*90;
    }
    void slip(Minute now,int zone,bool risky,bool stress,bool enabled){
        if(habitZone==zone&&now-lastSlip<=2880)habit=std::min(5,habit+1);else habit=1;
        habitZone=zone;triggerHour=int(now/60%24);lastSlip=now;clearGoal();
        craving=std::min(100,craving+13+habit*3);resisted=0;
        if(risky)exposeV(0,55,now);
        if(enabled&&(stress||habit>=3))exposeV(2,50,now);
    }
    bool valid()const{
        auto timeOK=[](Minute n){return n>=0&&n<=1000100000;};
        if(!timeOK(remembered)||identified<0||identified>1||mail<0||mail>3||stage<0||stage>15||route< -1||route>18||clinic< -1||clinic>=8||contact< -1||contact>5||
           layer<0||layer>7||readMail<0||readMail>7||craving<0||craving>100||ending<0||ending>3||
           resolve<0||resolve>3||vouchers<0||vouchers>10||pendingAward<0||pendingAward>1||
           habitZone< -1||habitZone>18||triggerHour< -1||triggerHour>23||habit<0||habit>5||
           !lastDish.valid()||!pending.valid()||pendingCut.part<0||pendingCut.part>13||
           pendingCut.stars<1||pendingCut.stars>3||pendingCut.type!=0||numSick()>2)return false;
        for(auto n:{opened,verdict,due,lastTable,lastShift,nextExam,goal,lastMeal,lastCycle,lastSignal,lastTravel,routine,symptom,lastSlip,start,pledgedAt,companionAt})
            if(!timeOK(n))return false;
        for(int i=0;i<15;++i)if(picks[i]<0||picks[i]>(i==4?2:1))return false;
        for(int i=0;i<3;++i)if(phase[i]<0||phase[i]>4||exposure[i]<0||exposure[i]>200||!timeOK(until[i])||!timeOK(incubate[i]))return false;
        for(int i=0;i<19;++i)if(trail[i]<0||trail[i]>2||!timeOK(arrive[i]))return false;
        for(auto& k:kin)if(!timeOK(k.visit)||k.affection< -100||k.affection>100||k.fear<0||k.fear>100||k.debt< -100||k.debt>100||k.credibility< -100||k.credibility>100)return false;
        for(auto& l:origins)if(!l.valid())return false;
        return true;
    }
};
