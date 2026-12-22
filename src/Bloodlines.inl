// Life of a case. Never persist an entity handle, only stable identities.
inline void holdMemory(Story& b,FileCase& f,const Options& c){
    auto& h=b.social;auto& a=b.history;auto& l=b.life;auto& loss=l.memory(a,f);
    loss.tune=int(f.id%8);loss.keepsake=int((f.model^f.id)%6);
    auto who=h.find(f.subject);if(!who)return;
    auto& p=l.person(h,*who);
    loss.lastKey=p.lastKey;loss.lastTrip=p.lastTrip;loss.spouse=int(!who->nameSource&&p.ties[0]!=0);
    loss.voice=p.voice;loss.line=p.line;loss.tune=p.tune;
    loss.shared=std::max<Minute>(0,b.time-p.met);
    loss.strength=std::clamp(std::max(0,who->trust)/2+std::min(42,int(loss.shared/1440)*2)+std::min(who->visits,8),0,100);
    if(c.psyche&&c.mod.stress){
        l.trauma=std::min(100,l.trauma+loss.strength/3+5);
        a.burden=std::min(100,a.burden+loss.strength/5);
    }
    if(!c.mod.families)return;
    for(int k=0;k<6;++k)loss.contacts[k]=p.ties[k];
    for(auto& q:h.friends){
        if(!q.id||q.id==f.subject||q.resent==2)continue;
        if(!f.family||a.life(h,q).kin!=f.family)continue;
        bool included=false;for(auto id:loss.contacts)if(id==q.id)included=true;
        if(!included)for(int k=0;k<3;++k)if(!loss.contacts[k]){loss.contacts[k]=q.id;break;}
    }
    for(H id:loss.contacts)if(h.find(id))++loss.relatives;
}
inline void informFamily(Story& b,FileCase& f,Remnant& loss){
    auto& h=b.social;
    for(int j=0;j<6;++j)if(auto p=h.find(loss.contacts[j])){
        if(p->resent==2)continue;
        auto& m=b.life.person(h,*p);
        Minute delay=j<3?0:j==5?600:180;
        if(b.time<f.opened+delay||(loss.vigil&(1<<j)))continue;
        loss.vigil|=1<<j;m.loss=f.id;
        m.grieving=b.time+1440*(j==5?1:2+m.traits[LOYALTY]/12);
        p->fear=std::min(100,p->fear+(j==5?3:12+m.traits[KINDNESS]/8));
        if(m.traits[COURAGE]<19&&m.traits[CAUTION]>60)m.move=nearestPost(m.home,true,m.town);
        if(m.traits[CURIOSITY]>65&&!f.caller&&j!=5){
            f.caller=p->id;f.kinship=int(j<3);
        }
    }
}
inline int storyRoute(int origin,int dest){
    if(origin==dest)return SALOON;
    if(!towns[dest].wired||!towns[origin].wired)return (dest+origin)%2?PASSERBY:MAILBAG;
    if(dest==1||dest==3||dest==4||dest==7||dest==10||dest==15||dest==16||dest==17||dest==18)return TRAIN;
    return (origin+dest)%2?CARRIAGE:MAILBAG;
}
inline int routeMinutes(int origin,int dest){
    int mode=storyRoute(origin,dest);
    auto& s=towns[origin];auto& d=towns[dest];
    int meters=int(std::sqrt(sq(d.x-s.x)+sq(d.y-s.y)));
    switch(mode){
        case TRAIN:return 840+meters/5;
        case CARRIAGE:return 1200+meters/3;
        case MAILBAG:return 1740+meters/2;
        case PASSERBY:return 2590+meters;
        default:return 720;
    }
}
inline bool circulate(Story& b,const Tuning& t,FileCase& f,Remnant& loss){
    if(!t.network||!t.press)return false;
    bool changed=false;auto& a=b.history;
    int first=0,arrive=99999;
    for(int z=1;z<=18;++z){
        if(loss.network&(1u<<z))continue;
        int delay=routeMinutes(f.town,z);
        if(b.time-f.opened<delay+t.edition*60)continue;
        if(z!=f.town&&!f.found&&!f.reports&&a.notoriety[f.town]<15&&delay>2500)continue;
        loss.network|=1u<<z;changed=true;
        if(z==f.publicity)continue;
        a.notoriety[z]=std::min(100,a.notoriety[z]+(z==f.town?5:3));
        if(delay<arrive){arrive=delay;first=z;}
    }
    if(first){
        int kind=storyRoute(f.town,first);
        if(!(f.ink&(1<<(kind-TRAIN+10)))){
            f.ink|=1<<(kind-TRAIN+10);issue(b,t,f,kind,first);
        }
    }
    return changed;
}
inline int legendOf(int town){
    switch(town){
        case 1:case 10:return 0;case 3:case 4:case 14:return 1;case 5:case 12:case 17:return 2;
        case 15:case 16:return 4;case 8:case 9:case 11:case 18:return 5;default:return 3;
    }
}
