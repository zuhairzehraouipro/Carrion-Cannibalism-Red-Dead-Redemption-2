    static bool canDream(const Context& x){
        auto& t=x.c.mod;
        return x.c.psyche&&t.dreams&&t.stress&&!t.safe&&t.comfort!=2&&x.book().history.night;
    }
    void laterPages(const Context& x,const Brush& p){
        using namespace gauge;
        auto& b=x.book();auto& a=b.history;auto& l=x.lang;auto& t=x.c.mod;
        p.card(l[plus(Key::Absentees,tab-6)],720,777);pageLabel(p,tab,9);
        if(tab==6){
            auto f=a.nth(index);
            if(!f){p.paragraph(l[Key::CaseEmpty],29,182,48,pale);}
            else{
                p.text(l.format(Key::PageNumber,index+1,a.count).c_str(),28,102,.29f,pale);
                p.text(place(l,f->town).c_str(),220,102,.315f,ochre);
                if(f->id==a.tracked)p.text(l[Key::Tracked],443,102,.279f,ochre);
                p.paragraph(f->name[0]?std::string(f->name):std::string(l[Key::Nameless])+"   /   "+std::to_string(f->id),29,153,36,cream,.394f);
                p.rule(233,720);
                p.text(l[plus(Key::CaseState0,f->step)],28,252,.36f,cream);
                p.text(l.format(Key::DetailAge,int((b.time-f->when)/60),int(std::sqrt(distSq(f->site,x.v)))).c_str(),28,306,.31f,pale);
                p.text(l.format(Key::DetailInfo,f->evidence,f->reports,f->settled).c_str(),28,357,.294f,cream);
                p.text(l.format(Key::DetailTrail,l[plus(Key::Decay0,f->decay)],l[f->found?Key::TraceKnown:Key::TraceUnknown]).c_str(),28,408,.288f,pale);
                auto r=b.social.find(f->caller);
                auto who=r?alias(*r,l):std::string(l[f->kinship?Key::KinName:Key::LocalName]);
                if(f->caller)p.paragraph(l.format(b.life.memory(a,*f).spouse?Key::NextEncounter:Key::KnownAs,who.c_str()),28,465,46,ochre,.29f);
                auto& m=b.life.memory(a,*f);
                if(f->subject)p.text(l.format(Key::Keepsake,m.relatives,l[plus(Key::Relic0,m.keepsake)],m.strength).c_str(),28,512,.26f,pale);
                p.rule(550,720);
                auto k=f->step==DORMANT?Key::ClosedCase:f->step==WAITING?Key::CaseWait:plus(Key::Lead0,f->lead);
                p.paragraph(l[k],30,576,46,cream,.32f);
            }
        }else if(tab==7){
            if(!a.copies)p.paragraph(l[Key::PressEmpty],28,180,48,pale);
            else{
                auto& n=a.paper[(a.print+31-index)%32];
                p.text(l.format(Key::IssueLine,a.edition-index,int(n.issued/1440)+1,place(l,n.town).c_str()).c_str(),28,106,.30f,pale);
                p.rule(157,720);
                p.paragraph(l[n.type>=REOPENED?plus(Key::Headline0,n.type-REOPENED):n.type==LEGEND?plus(Key::LegendOf0,legendOf(n.source)):plus(Key::Issue0,n.type)],28,183,36,ochre,.39f);
                if(n.id)p.paragraph(n.subject[0]?n.subject:l[Key::Nameless],29,278,44,cream,.322f);
                p.paragraph(l[n.type>=REOPENED?plus(Key::DispatchText0,n.type-REOPENED):plus(Key::Column0,n.type)],29,376,47,cream,.32f);
                p.rule(539,720);
                if(n.source)p.text(l.format(Key::Dispatch,place(l,n.source).c_str()).c_str(),29,556,.301f,pale);
                p.text(l.format(Key::TownTalk,a.notoriety[n.town]).c_str(),29,608,.29f,ochre);
                p.text(l.format(Key::PageNumber,index+1,a.copies).c_str(),531,608,.29f,pale);
            }
        }else{
            if(p.useSatchel)p.sprite(rawDictionary,"PROVISION_PANTHER_EYE",28,115,53,53,cream);
            p.text(l.format(Key::PulseLine,a.panic,a.burden).c_str(),102,123,.341f,cream);
            p.icon("CONSUMABLE_MEDICINE",28,188,51,51,cream);
            p.text(l.format(Key::BodyLine,a.digestion,a.stench).c_str(),102,199,.327f,pale);
            p.text(l.format(Key::DreamLine,a.nightCount,a.lieCount).c_str(),29,287,.31f,cream);
            if(t.arm&&t.outbreak)p.text(l.format(Key::IllCity,a.epidemic,a.aid).c_str(),29,345,.31f,pale);
            p.rule(412,720);
            auto& m=b.life;
            p.text(l.format(Key::MindMore,m.solitude,m.fear,m.trauma).c_str(),29,440,.30f,pale);
            p.text(l.format(Key::MindDeep,m.strain,m.distance,100-b.social.rest).c_str(),29,492,.30f,pale);
            if(!canDream(x))p.paragraph(l[Key::DreamTip],29,540,54,pale,.252f);
            if(canDream(x))p.select(586,720);
            p.paragraph(l[canDream(x)?(t.trek?Key::DreamChoice:Key::DreamPlay):Key::DreamNone],29,614,48,cream,.303f);
        }
        p.rule(707,720);p.text(l[tab==6?Key::CaseControls:Key::Pages],24,728,.27f,cream);
    }
    void nightmare(const Context& x,const Brush& p){
        using namespace gauge;auto& a=x.book().history;auto& l=x.lang;
        if(!canDream(x))return;
        p.card(l[Key::DreamTitle],720,700);
        if(auto f=a.find(a.sleepCase)){
            p.text(place(l,f->town).c_str(),28,105,.32f,ochre);
            if(f->name[0])p.paragraph(f->name,28,155,44,cream);
        }else p.text(l[Key::Wild],28,115,.32f,ochre);
        p.paragraph(l[plus(Key::Dream0,a.dreamStep?3+a.dreamChoice:a.night-1)],28,252,44,cream,.34f);
        p.rule(379,720);
        for(int i=0;i<3;++i){
            float y=407+float(i)*59;
            if(selected==i)p.select(y,720);
            p.text(l[plus(Key::DreamAct0,i+3*a.dreamStep)],29,y+7,.324f,cream);
        }
        p.rule(621,720);p.text(l[Key::DreamControls],25,641,.274f,pale);
    }
    void toggleTracking(const Context& x,Frontier& world){
        auto& a=x.book().history;auto f=a.nth(index);auto& t=x.c.mod;
        if(!f||f->step>=DORMANT||!t.cases||!t.memory||t.safe){x.tell(Key::NoAction);return;}
        a.tracked=a.tracked==f->id?0:f->id;world.clearCasePin();world.updateCasePin(x);
        world.changed=true;
        x.tell(!a.tracked?Key::MarkerOff:world.casePin?Key::MarkerOn:Key::Tracked);
    }
