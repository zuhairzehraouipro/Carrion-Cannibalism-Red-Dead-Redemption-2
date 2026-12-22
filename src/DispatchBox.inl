// Letters use the existing journal ink, separators, native icons and current viewport.
    int letterArea{},letterBeat{};bool listen{};int heardId=-1,heardVoice{},heardColor{};
    static const char* heading(int z,const Lang& lang){
        constexpr const char* english[]={"Under the Pine","Letters in the Coat","The River Ring",
            "The Last Streetcar","The White Dress","The Man in the Paper",
            "A Room by the Docks","One Last Strike","The Jack of Hearts",
            "The Open Door","The Riderless Mare","The Milk Pail",
            "The Ferryman's Hat","The Lullaby","Tickets Under Water",
            "A Suitcase of Earth","Tracks on the Bridge","A Lamp in the Window",
            "One Coffin Too Many"};
        constexpr const char* list[]={"Sous le pin","Les lettres du manteau","L’alliance de la rivière",
            "Le dernier tram","La robe blanche","L’homme du journal","Une chambre au port",
            "Le dernier coup de pioche","Le valet de cœur","La porte ouverte","La jument sans cavalier",
            "Le seau de lait","Le feutre du passeur","La berceuse","Les billets sous l’eau",
            "La valise de terre","Les pas sur le pont","La lampe à la fenêtre","Le cercueil de trop"};
        static_assert(std::size(english)==std::size(list));
        return (lang.english?english:list)[std::clamp(z,0,18)];
    }
    static const char* probe(int z,const Lang& lang){
        constexpr const char* english[]={"What did they leave behind?","What was in the lining?","Can you read the engraving?",
            "Who is he keeping the light for?","Who will turn it over tomorrow?","Did anyone keep a copy?",
            "Who pays for him?","Which tunnel?","What does he write on now?",
            "Who sentenced him?","Who ties that knot?","What did you find?",
            "Why is he afraid of his hat?","Who lived there before?","What can you still read?",
            "Who is supposed to come back?","Where did the tracks come from?","What is the question?",
            "Who is it addressed to?"};
        constexpr const char* questions[]={"Qu’est-ce qu’ils ont laissé ?","Qu’y avait-il dans la doublure ?",
            "Peut-on lire la gravure ?","Pour qui garde-t-il la lumière ?","Qui la retournera demain ?",
            "Quelqu’un a gardé un exemplaire ?","Qui paie pour lui ?","Dans quelle galerie ?",
            "Sur quoi écrit-il maintenant ?","Qui l’a condamné ?","Qui fait ce nœud ?",
            "Qu’avez-vous trouvé ?","Pourquoi craint-il son chapeau ?","Qui vivait là avant ?",
            "Que peut-on encore lire ?","Quelle personne doit revenir ?","D’où venaient ces pas ?",
            "Quelle est la question ?","À qui est-il adressé ?"};
        static_assert(std::size(english)==std::size(questions));
        return (lang.english?english:questions)[std::clamp(z,0,18)];
    }
    static const char* believe(int z,const Lang& lang){
        constexpr const char* english[]={"Leave supplies for their return","Say I believe the seamstress","Offer to find the family",
            "Ask after the driver","Suggest visiting the washerwoman","Return the notice to the family",
            "Leave the light on in the room","Stand by the miners","Call on the families",
            "Tell his sister","Keep watch with his father","Leave a note by the pail",
            "Stay with the ferryman","Write to the mother","Take a ticket to the box office",
            "Offer a seat by the stove","Search downstream","Say the lamp is still burning",
            "Write to his daughters"};
        constexpr const char* decisions[]={"Laisser une provision pour leur retour","Dire que je crois la couturière",
            "Proposer de chercher la famille","Demander des nouvelles du conducteur","Suggérer de visiter la lessiveuse",
            "Rendre l’avis à la famille","Garder la chambre éclairée","Soutenir les mineurs",
            "Passer voir les familles","Prévenir sa sœur","Veiller avec son père",
            "Laisser un mot près du seau","Rester avec le passeur","Écrire à la mère",
            "Porter un billet au guichet","Offrir une place près du poêle","Chercher en aval",
            "Répondre que la lampe brûle encore","Écrire à ses filles"};
        static_assert(std::size(english)==std::size(decisions));
        return (lang.english?english:decisions)[std::clamp(z,0,18)];
    }
    static std::string delayText(const Story& b,const Dispatch& d,const Lang& lang){
        if(!d.step)return lang.pick("Interrogez un habitant dans cette région.","Ask someone in this area.");
        if(d.step<3)return lang.pick("La conversation est en cours. Un autre habitant peut la reprendre.","Story in progress. Another local can pick up where you left off.");
        if(d.step==4)return lang.pick("Réponse reçue au jour ","Reply received on day ")+std::to_string(d.finished/1440+1)+".";
        if(b.time>=d.due)return lang.pick("La suite est arrivée. Demandez-la dans la région.","News has arrived. Ask around here.");
        return lang.pick("Des nouvelles dans ","More news in ")+std::to_string(d.due-b.time)+lang.pick(" min de jeu."," in-game minutes.");
    }
    static int lineAt(int z,const Dispatch& d,int n){
        if(n==3)return Frontier::areaBase(z)+5+d.choice;
        if(n==2)return Frontier::areaBase(z)+3+d.choice;
        if(n==1)return Frontier::areaBase(z)+1+d.stance;
        return Frontier::areaBase(z);
    }
    void localPage(const Context& x,Frontier& w,const Brush& p,Bond& r){
        using namespace gauge;
        int z=w.storyArea;if(z<0||z>18)return;
        auto& b=x.book();auto& d=b.diary.pages[z];
        p.card(heading(z,x.lang),720,713);
        std::string sourceText=place(x.lang,z)+"    /    "+alias(r,x.lang);
        p.text(sourceText.c_str(),27,106,.322f,ochre);
        p.paragraph(w.words(Frontier::scriptLine(z,d)),28,165,48,cream,.347f);
        p.rule(275,720);
        const char* choices[3]={d.step==1?probe(z,x.lang):d.step==2?believe(z,x.lang):d.step==3&&d.due<=b.time?x.lang.pick("Demander la suite","Ask what happened next"):x.lang.pick("Réécouter","Listen again"),
            d.step==1?x.lang.pick("Comment le savez-vous ?","How do you know?"):d.step==2?x.lang.pick("Mettre sa parole en doute","Doubt their story"):x.lang.pick("Changer de sujet","Change the subject"),
            x.lang.pick("Revenir aux autres sujets","Back to other topics")};
        int count=d.step<3?3:2;
        for(int i=0;i<count;++i){
            float y=297.f+float(i)*60;if(w.contactRow==i)p.select(y,720);
            p.text(choices[i],30,y+6,.329f,cream);
        }
        p.paragraph(delayText(b,d,x.lang),28,496,53,ochre,.291f);
        p.text(x.lang.format(Key::Relationship,r.trust,r.fear,r.visits).c_str(),28,576,.286f,pale);
        p.rule(618,720);
        p.text(Controls::usingPad?x.lang.pick("Croix    Sujet ou réponse       A    Choisir       B    Quitter","D-pad    Topic or reply       A    Choose       B    Leave"):
            x.lang.pick("Gauche / Droite    Sujet       Haut / Bas    Choix       Entrée","Left / Right    Topic       Up / Down    Reply       Enter"),26,641,.277f,cream);
    }
    void dispatchBox(const Context& x,Frontier& w,const Brush& p){
        using namespace gauge;
        auto& b=x.book();auto& d=b.diary.pages[letterArea];
        p.card(x.lang.pick("LES ABSENTS    /    CORRESPONDANCE","THE MISSING    /    LETTERS"),720,777);
        p.text(place(x.lang,letterArea).c_str(),28,104,.322f,pale);
        std::string indexText=std::to_string(letterArea+1)+"   /   19";p.text(indexText.c_str(),531,104,.308f,ochre);
        p.text(heading(letterArea,x.lang),28,156,.41f,cream);
        p.rule(225,720);
        if(d.step){
            auto r=b.social.find(d.narrator);
            auto by=r?alias(*r,x.lang):d.signature[0]?std::string(d.signature):x.lang.pick("Un habitant","A local");
            p.text((by+x.lang.pick("    /    Jour ","    /    Day ")+std::to_string(d.opened/1440+1)).c_str(),28,248,.31f,ochre);
            p.paragraph(w.words(lineAt(letterArea,d,letterBeat)),28,307,47,cream,.345f);
            if(letterBeat>0)p.paragraph(letterBeat==1?(d.stance?x.lang.pick("J’ai demandé une preuve.","I asked for proof."):probe(letterArea,x.lang)):
                d.choice?x.lang.pick("J’ai mis sa parole en doute.","I doubted the story."):believe(letterArea,x.lang),28,437,53,pale,.28f);
            auto count=std::to_string(letterBeat+1)+"   /   "+std::to_string(d.step);
            p.text(count.c_str(),570,522,.281f,pale);
        }else p.paragraph(x.lang.pick("Aucun témoignage recueilli. Adressez-vous à un adulte disponible dans cette région pour ouvrir le récit.","No account recorded. Talk to an available adult in this area to begin the story."),28,296,49,cream,.334f);
        p.rule(562,720);p.paragraph(delayText(b,d,x.lang),28,587,55,ochre,.293f);
        p.text(Controls::usingPad?x.lang.pick("Croix    Lieu et pages       A    Écouter       B    Retour","D-pad    Place and pages       A    Listen       B    Back"):
            x.lang.pick("Gauche / Droite    Lieu      Haut / Bas    Pages      Entrée    Écouter","Left / Right    Place       Up / Down    Pages       Enter    Listen"),27,701,.263f,cream);
    }
    void streetHUD(const Context& x,Frontier& w){
        using namespace gauge;
        auto& b=x.book();auto& t=x.c.mod;
        if(!w.expanded(x))return;
        if(w.banner>=0&&w.bannerEnd>x.now&&t.tips&&w.stories(x)){
            int a=w.banner;auto& d=b.diary.pages[a];
            float size=std::min(1.f,(width-60.f)/690.f);
            Brush p{width,(width-670*size)*.5f,76,size,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready};
            p.plate(0,670,156);
            if(p.art)p.sprite("generic_textures","title_divider",12,96,646,9,cream,238);
            std::string loc=x.lang.pick("LES ABSENTS    /    ","THE MISSING    /    ")+place(x.lang,a);
            p.text(loc.c_str(),25,12,.276f,ochre);p.text(heading(a,x.lang),25,48,.396f,cream);
            auto k=Controls::usingPad?std::string("LB + RB + Y"):numberKey(t.talkKey);
            std::string hint=d.step==4?x.lang.pick("Lettre archivée dans le carnet","Letter saved in your journal"):d.step==3?delayText(b,d,x.lang):
                "["+k+x.lang.pick("]    Écouter un habitant     •     Récit local","]    Listen to a resident     •     Local story");
            p.text(hint.c_str(),26,112,.263f,pale);
        }
        if(w.noticeUntil>x.now&&w.bannerEnd<=x.now&&w.paperType>=0&&w.paperType<PAPER_COUNT){
            Brush p{width,std::max(16.f,width-582),105,.86f,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready};
            p.plate(0,632,200);
            p.text(("GAZETTE    /    "+place(x.lang,w.noticeArea)).c_str(),22,9,.315f,ochre);
            auto headline=w.paperType>=REOPENED?plus(Key::Headline0,w.paperType-REOPENED):
                w.paperType==LEGEND?plus(Key::LegendOf0,legendOf(w.noticeArea)):plus(Key::Issue0,w.paperType);
            p.paragraph(x.lang[headline],23,54,47,cream,.33f);
            auto story=b.history.find(w.lastPress);
            std::string number=story?(x.lang.pick("Affaire ","Case ")+std::to_string(story->id)+"   /   "):"";
            p.text((number+x.lang.pick("Carnet    •    Gazette","Journal    •    Gazette")).c_str(),24,154,.287f,pale);
        }
        if(t.subtitle&&w.captionEnd>x.now&&w.hasLine(w.caption)){
            float size=std::min(1.f,(width-58.f)/950.f);
            Brush p{width,(width-934*size)*.5f,827,size,x.ui.ready,x.ui.satchel.ready,x.ui.generic.ready};
            p.plate(0,934,159);
            const auto r=w.captionPed&&ped(w.captionPed)&&modelOf(w.captionPed)==w.captionModel?
                b.social.find(w.face(w.captionPed,w.captionModel).id):nullptr;
            const auto from=r&&r->name[0]?std::string(r->name):place(x.lang,x.zone());
            auto note=((w.caption>=2344&&w.caption<2352)||(w.caption>=2387&&w.caption<2406))?std::string(x.lang.pick("ÉCHO","ECHO")):from;
            p.text(note.c_str(),23,11,.283f,ochre);
            p.paragraph(w.words(w.caption),23,49,68,cream,.349f);
        }
    }
