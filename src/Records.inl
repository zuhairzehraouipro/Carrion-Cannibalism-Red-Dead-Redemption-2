// Append-only v5 extension. No native handles, pointers or runtime timers here.
enum ReportType {MISSING, RECOVERED, TESTIMONY, WIRE, LEGEND, CORRECTION, SEARCH, VIGIL, OUTBREAK, QUIET, CLOSED, REOPENED, INQUEST, TRAIN, CARRIAGE, MAILBAG, SALOON, PASSERBY, MISTAKE, REWARDPOST, SANITARY, PAPER_COUNT};
enum Progress {WAITING, POSTED, HUNTING, QUESTIONING, DORMANT, MOURNING};
enum Visit {NONE, ENROUTE, GATHERED, HONEST, FALSEHOOD, EXPOSED};
struct FileCase{
    H id{},model{},death{},subject{},family{},caller{},outfit{},testifiers[4]{};
    int town{},source{},slot{},signal{},step{},evidence{},reports{},settled{},found{},lead{},kinship{},ink{},lie{},publicity{},searched{},decay{},met{};
    Minute when{},due{},opened{},updated{},next{},lastAsked=-4000;
    Vec site{};char name[56]{};
    bool live()const{return id&&step>=POSTED&&step<DORMANT;}
};
struct Bulletin{
    Minute issued{};H id{};int town{},source{},type{},number{};char subject[56]{};
};
struct Friendship{
    H id{},kin{};int story{},secret{},help{},fed{},temper{};
    Minute lastSecret=-5000,shared=-5000,helped=-5000;
};
struct Aftermath{
    H serial{},tracked{},memory{},meeting{},lastFriend{},sleepCase{};
    int count{},cursor{},copies{},print{},notoriety[19]{},panic{},burden{},digestion{},cramps{},stench{},
        night{},dreamStep{},dreamChoice{},nightCount{},epidemic{},aid{},dateType{},lieCount{},edition{};
    Minute nextDream{},lastSleep{},lastPanic=-5000,gutAt{},painUntil{},lastOmen=-5000,lastVisit=-5000,helpAt=-5000,
        epidemicEnd{},lastSick=-5000,mealAt=-5000;
    FileCase files[48]{};Bulletin paper[32]{};Friendship bonds[84]{};
    FileCase* find(H id){if(id)for(auto& f:files)if(f.id==id)return &f;return nullptr;}
    FileCase* nth(int n){
        if(n<0||n>=count)return nullptr;
        return &files[(cursor+47-n)%48];
    }
    Friendship& life(Social& h,Bond& r){
        auto& m=bonds[&r-h.friends];if(m.id!=r.id){m={};m.id=r.id;}return m;
    }
    void rename(H from,H to){
        for(auto& f:files)if(f.id){
            if(f.subject==from)f.subject=to;
            if(f.caller==from)f.caller=to;
            for(auto& id:f.testifiers)if(id==from)id=to;
        }
        for(auto& m:bonds)if(m.id==from)m.id=to;
        if(meeting==from)meeting=to;if(lastFriend==from)lastFriend=to;
    }
    void publish(Minute now,int kind,const FileCase* f,int z,int countHint=0){
        auto& p=paper[print];p={};p.issued=now;p.type=kind;p.town=z;p.number=countHint;
        if(f){p.id=f->id;p.source=f->town;std::memcpy(p.subject,f->name,56);}
        print=(print+1)%32;copies=std::min(32,copies+1);edition=std::min(10000000,edition+1);
    }
    bool valid()const{
        if(count<0||count>48||cursor<0||cursor>=48||(count<48&&cursor!=count)||(copies<32&&print!=copies)||copies<0||copies>32||print<0||print>=32||
           panic<0||panic>100||burden<0||burden>100||digestion<0||digestion>100||stench<0||stench>100||
           night<0||night>3||dreamStep<0||dreamStep>2||dreamChoice<0||dreamChoice>2||
           epidemic<0||epidemic>3||dateType<0||dateType>2||edition<0||edition>10000000)return false;
        for(int i=0;i<count;++i)if(!files[i].id)return false;
        for(auto n:notoriety)if(n<0||n>100)return false;
        for(auto& f:files)if(f.id&&(f.source<0||f.source>18||f.town<0||f.town>18||f.slot<0||f.slot>=96||
            f.name[55]||!region(f.site)||f.when<0||f.when>1000000000||f.step<WAITING||f.step>MOURNING||
            f.evidence<0||f.evidence>100||f.lead<NONE||f.lead>EXPOSED||f.decay<0||f.decay>3||
            f.reports<0||f.reports>4||f.settled<0||f.settled>4))return false;
        for(auto& p:paper)if(p.type<0||p.type>=PAPER_COUNT||p.subject[55]||p.town<0||p.town>18||p.source<0||p.source>18)return false;
        for(auto& m:bonds)if(m.temper<0||m.temper>4||m.story<0||m.story>3||m.secret<0||m.secret>2)return false;
        return true;
    }
};
