// Fictional survival rules, computed per in-game hour, also during time skips.
inline void stress(Story&,const Options&,int);
inline void symptoms(Story& b,const Tuning& t){
    auto& l=b.life;
    l.scar=0;
    for(int i=0;i<4;++i){
        auto& d=b.illness[i];auto& n=l.stages[i];n=0;
        if(!t.disease||!t.on[i])continue;
        if(!d.onset){
            auto left=l.convalescence[i]-b.time;
            if(left>0){n=left>360?5:6;l.scar=std::min(100,l.scar+(n==5?13:6));}
        }else if(d.onset>b.time)n=(d.onset-b.time>=60*t.delay[i])?1:2;
        else if(d.end&&d.end-b.time<=120)n=5;
        else n=severity(b,i,t)>=2?4:3;
    }
}
inline void physiology(Story& b,const Options& c){
    auto& h=b.social;auto& a=b.history;auto& l=b.life;auto& t=c.mod;
    auto clip=[](int v){return std::clamp(v,0,100);};
    symptoms(b,t);
    if(c.psyche&&t.stress){
        l.solitude=clip(l.solitude+(b.time-h.lastSocial>720?3:-9));
        l.fear=clip(l.fear+(a.panic>50?8:b.time-a.lastPanic<90?2:-4));
        if(b.time%360==0&&b.time-b.lastHuman>720)l.trauma=clip(l.trauma-(h.rest>60?4:1));
        l.strain=clip((a.panic+l.solitude+l.trauma+(100-h.rest)+l.fear)/4);
        l.distance=clip(l.distance+(l.strain>61?6:-(h.rest>35?6:2)));
        if(l.strain>60&&b.time%180==0)stress(b,c,3);
    }
    if(t.care){
        if(t.gut){
            l.energy=clip(l.energy-(h.effort>23?6:3)-(active(b,1,t)?2:0));
            if(b.time%360==0&&l.energy<=10)b.weight=std::max(55,b.weight-3);
            if(l.scar>0)h.rest=clip(h.rest-1);
        }
        if(t.decay){
            l.sweat=clip(l.sweat+h.effort/4+int(h.weather==1)*6-2-l.damp/18);
            l.mud=clip(l.mud+(l.damp>45&&h.effort>6?8:-2));
            if(l.sweat>64||l.mud>57)h.hygiene=clip(h.hygiene-4);
            a.stench=clip(a.stench+l.sweat/23+l.mud/30);
        }
    }
    if(t.intimacy&&t.enabledTalk&&!t.safe){
        for(auto& q:l.locals)if(q.id&&q.promise){
            if(auto r=h.find(q.id);r&&r->resent!=2){
                if(b.activity[CAMP]>q.jobAt-720){
                    r->trust=std::min(100,r->trust+9);r->promises=std::min(9999,r->promises+1);q.promise=0;b.note(REPAIR,q.town);
                }else if(b.time>q.jobAt){q.promise=0;r->trust=std::max(-100,r->trust-5);r->promises=-1;}
            }
        }
    }
}
