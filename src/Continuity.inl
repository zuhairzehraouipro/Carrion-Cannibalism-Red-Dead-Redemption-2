// v7 keeps the 4.0 block byte-for-byte, then adds identities and independent clocks.
enum Trait{COURAGE,KINDNESS,LOYALTY,CURIOSITY,FAITH,CAUTION,TEMPER,MEMORY};
struct Person{
    H id{},ties[6]{},loss{};
    Minute met{},lastAid=-5000,grieving{},jobAt{},revisit{};
    Vec home{};
    int lastKey{},lastTrip=-1;int town{},voice=-1,line=-1,tune{},trade{},shift{},gift{},move{},promise{};
    unsigned char traits[8]{},turns[32]{};
    int rank(const Bond& r)const{
        if(r.resent==2)return 10;
        if(r.trust< -45)return 9;
        if(r.fear>55)return 8;
        if(r.resent||r.trust<0)return 7;
        return r.trust>=82?6:r.trust>=60?5:r.trust>=42?4:r.trust>=26?3:r.trust>=12?2:r.visits||r.trust?1:0;
    }
};
struct Remnant{
    H id{},network{},contacts[6]{};
    Minute reopened{},shared{},echo{},reported{};
    int lastKey{},lastTrip=-1,spouse{},lamp{};int voice=-1,line=-1,tune{},strength{},relatives{},vigil{},keepsake{},aid{},scandal{},airPlayed{};
};
struct Continuity{
    Person locals[84]{};Remnant lost[48]{};
    int trip=-1,late{},cancel{},strain{},solitude{},trauma{},distance{},fear{},energy=70,sweat{},mud{},damp{},scar{},stages[4]{},faint{};
    Minute restUntil{},alone{},outing{},careAt{},bathing{},recentMeal{},convalescence[4]{},lastCheck{},quarantine{};
    H appointment{},song{},relapse{};
    Person& person(Social& h,Bond& r){
        auto& m=locals[&r-h.friends];
        if(m.id!=r.id){
            m={};m.id=r.id;m.met=r.seen;m.home=r.lastPlace;m.town=district(m.home);
            H q=r.id^(r.face*2654435761u)^r.model;
            for(auto& n:m.traits){q=q*1664525u+1013904223u;n=static_cast<unsigned char>((q>>16)%101);}
            m.tune=int(q%8);m.trade=int((q>>5)%6);m.shift=5+int((q>>9)%8);
        }
        return m;
    }
    Remnant& memory(Aftermath& a,FileCase& f){
        auto& m=lost[&f-a.files];if(m.id!=f.id){m={};m.id=f.id;}return m;
    }
    void rename(H from,H to){
        if(!from||from==to)return;
        for(auto& p:locals){if(p.id==from)p.id=to;for(auto& i:p.ties)if(i==from)i=to;}
        for(auto& v:lost)for(auto& id:v.contacts)if(id==from)id=to;
        if(appointment==from)appointment=to;
    }
    bool valid()const{
        if(trip< -1||trip>7||late<0||late>90||cancel<0||cancel>2)return false;
        for(auto i:{strain,solitude,trauma,distance,fear,energy,sweat,mud,damp,scar})if(i<0||i>100)return false;
        for(int i:stages)if(i<0||i>6)return false;
        for(auto& p:locals)if(p.id){
            if(p.lastKey<0||p.lastKey>=int(Key::Total)||p.lastTrip< -1||p.lastTrip>7||p.voice< -1||p.voice>2||p.line< -1||p.line>=2432||p.town<0||p.town>18||!region(p.home)||p.tune<0||p.tune>7||
                p.trade<0||p.trade>5||p.shift<0||p.shift>23||p.met<0||p.met>1000000000)return false;
            for(auto n:p.traits)if(n>100)return false;
        }
        for(auto& m:lost)if(m.id&&(m.lastKey<0||m.lastKey>=int(Key::Total)||m.lastTrip< -1||m.lastTrip>7||m.voice< -1||m.voice>2||m.line< -1||m.line>=2432||m.tune<0||m.tune>7||
            m.strength<0||m.strength>100||m.keepsake<0||m.keepsake>5||m.relatives<0||m.relatives>6))return false;
        return true;
    }
};
