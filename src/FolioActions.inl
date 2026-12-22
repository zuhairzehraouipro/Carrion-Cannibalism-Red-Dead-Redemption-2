// All persistent changes use the same transaction as the satchel.
    void decide(const Context& x,Frontier& w,const Page& page,Minute when,bool fire){
        using namespace volume;auto& b=x.book();auto& f=b.five;auto& c=x.c;auto& t=c.mod;auto& l=x.lang;
        auto now=b.time;int z=x.zone();
        auto fail=[&](const char* fr,const char* en){flash(x,l.pick(fr,en),true);};
        auto commit=[&](auto fn){
            bool ok=x.bag.commit(x.data(),[&](State& state,Story& book){fn(state,book);});
            if(!ok){x.tell(Key::Blocked);flash(x,l[Key::Blocked],true);return false;}
            x.log.write("5.0 | tab=%d row=%d choice=%d chapter step=%d minutes=%lld",tab,row,pick,f.stage,now);
            line=-1;pick=0;detail=false;signal=x.now+600;
            flash(x,l.pick("Consigné dans le carnet.","Entry saved."));return true;
        };
        auto track=[&](int layer,int office,int route,int person){
            if(!commit([&](State&,Story&){
                f.layer|=layer;
                if(layer==2)f.clinic=office;
                if(layer==4){f.route=route;f.contact=person;f.followed=-1;}
            }))return;
            flash(x,!t.vMap?l.pick("Repères désactivés dans le fichier INI.","Map markers are off in the INI."):
                route==0&&f.trail[0]==0?l.pick("Rejoignez un feu hors des villes.","Find a campfire outside town."):l.pick("Piste sélectionnée. Ouvrez la carte.","Lead tracked. Open the map."));
        };
        if(!page.n||pick<0||pick>=page.n)return;
        if(!tab){
            if(f.stage==15){enter(6);return;}
            int i=liveStage(b,t);
            if(i<0||!present(x,scenesV[f.stage].town)){
                if(pick==1)enter(5);else track(1,-1,-1,-1);return;
            }
            int answer=pick;
            if(commit([&](State& s,Story& book){advanceCase(book,s,c,answer);})){
                flash(x,i==4&&answer==2?l.pick("Cal est accusé. Son nom part pour Annesburg.","Cal is accused. His name travels to Annesburg."):effect(i,answer==0,l));
                if(i==4)w.accent=1;
            }return;
        }
        if(tab==1){
            if(!t.care)return;
            int ill=medical(t)?illnessTask(f):-1;
            if(!pick){
                if(ill<0){track(2,row,-1,-1);return;}
                if(!present(x,destinations[ill])){track(2,-1,-1,-1);return;}
                if(commit([&](State&,Story&){f.phase[ill]=3;f.clinic=-1;f.layer|=2;}))
                    flash(x,l.pick("Dossier reçu. Rapportez-le à une permanence.","Referral collected. Visit a clinic."));return;
            }
            if(!present(x,offices[row],true)){fail("Approchez du relais sélectionné.","Move closer to the selected clinic.");return;}
            if(pick==2){
                if(f.lastShift>now||f.vouchers>=10){fail("Garde indisponible. Une par jour, dix bons au plus.","One shift per day. Keep up to ten vouchers.");return;}
                if(commit([&](State& s,Story& book){
                    f.lastShift=now+1440;++f.vouchers;++f.shifts;markTruth(f,4,4);
                    positive(s,book,c,HELP,z);
                }))flash(x,l.pick("Service assuré. Un bon de consultation reçu.","Shift covered. You earned a clinic voucher."));return;
            }
            if(f.nextExam>now){fail("Le contrôle suivant est dans six heures au maximum.","Wait until your next checkup is due.");return;}
            if(!clinicOpen(row,when)&&!f.vouchers){fail("Fermé. Assurez la garde pour un bon d’urgence.","Closed. Cover a shift for an emergency voucher.");return;}
            bool ticket=f.vouchers>0;
            if(!ticket){
                if(!x.save())return;
                if(!pay(500)){fail("Fonds insuffisants. Assurez la garde.","Insufficient funds. Cover the shift instead.");return;}
            }
            if(commit([&](State& s,Story& book){if(ticket)--f.vouchers;examine(book,s,c,z);})){
                flash(x,l.pick("Examen terminé. Repos et eau récupérés.","Checkup complete. Rest and water restored."));
            }else if(!ticket){
                // Native currency cannot be atomically coupled to the external file.
                f.vouchers=std::min(10,f.vouchers+1);w.changed=true;
                fail("Écriture refusée. Bon de remplacement en attente.","Write refused. A replacement voucher is pending.");
            }return;
        }
        if(tab==2){
            auto& rel=f.kin[row];int area=lettersV[9+row].town;
            if(!pick){track(4,-1,-1,row);return;}
            if(!present(x,area)){fail("Rejoignez la personne sur sa piste.","Visit the person at their marker.");return;}
            if(rel.visit>now){fail("Laissez-lui le temps de revenir. Délai de six heures.","Come back later. Visits are six hours apart.");return;}
            bool help=pick==2;
            if(help&&(rel.affection<10||rel.fear>=35||f.vouchers>=10)){
                fail("Il faut 10 en affection, moins de 35 en peur et de la place.","Need 10 affection, under 35 fear and voucher space.");return;
            }
            if(commit([&](State& s,Story& book){
                rel.visit=now+360;++rel.visits;
                if(help){++f.vouchers;rel.move(-8,0,-6,0);}
                else{
                    rel.move(6,-4,1,3);
                    constexpr int nextKin[]={1,0,3,4,0,2};
                    f.kin[nextKin[row]].move(row==5?-1:1,0,0,1);
                    positive(s,book,c,TALK,z);f.craving=std::max(0,f.craving-5);
                }
                book.note(CHAT,z,row);f.contact=-1;
            }))flash(x,help?l.pick("Un bon reçu. Cette personne vous a fait confiance.","Voucher received. They trusted you."):l.pick("Une confidence. La famille s’en souviendra.","A confidence. The family will remember."));return;
        }
        if(tab==3){
            if(f.trail[row]==2){line=-1;return;}
            if(!pick){track(4,-1,row,-1);return;}
            if(!present(x,f.routeEnd(row))||(!row&&!f.trail[0]&&!fire)){fail("Rejoignez la piste. En pleine nature, trouvez un feu.","Visit the lead. In the wilderness, find a fire.");return;}
            if(now<f.arrive[row]){fail("Le pli est encore en chemin.","Mail is still on the way.");return;}
            if(commit([&](State& s,Story& book){f.layer|=4;f.contact=-1;f.route=row;applyRoute(book,s,c,row);}))
                flash(x,f.trail[row]==1?l.pick("Le pli est parti. Le repère a changé.","Mail dispatched. The marker moved."):l.pick("Dossier clos. L’entourage a réagi.","Lead completed. Your circle reacted."));return;
        }
        if(tab==4){
            if(f.pendingAward){
                auto previous=x.bag.portion;auto origin=x.bag.origin;
                x.bag.portion=f.pendingCut;x.bag.origin=f.pending;
                int n=x.bag.harvest(c,1);x.bag.portion=previous;x.bag.origin=origin;
                if(n!=1){fail("Plus de place ou réserve inaccessible.","Full or inaccessible reserve.");return;}
                flash(x,l.pick("Retrait validé.","Pickup complete."));detail=false;pick=0;return;
            }
            if(x.bag.native||row>=b.count||!b.count)return;
            const auto part=b.stock[row];
            if(x.data().stock.qty[part.type]<1){fail("La réserve a changé.","Reserve changed.");return;}
            bool prepare=pick==0&&part.type==Raw,discard=pick==page.n-1;
            if(prepare&&!fire){fail("Trouvez un feu de camp.","Find a campfire.");return;}
            if(commit([&](State& s,Story& book){
                --s.stock.qty[part.type];
                if(prepare){
                    ++s.stock.qty[Plain];book.stock[row].type=Plain;
                    auto& m=f.origins[row];m.dish=part.part>=9?part.part-8:0;
                    if(m.dish==2&&book.time-part.born<=60*t.fresh)book.stock[row].born+=t.fresh*30;
                }else{
                    auto source=f.origins[row];
                    for(int j=row+1;j<book.count;++j){book.stock[j-1]=book.stock[j];f.origins[j-1]=f.origins[j];}
                    book.stock[--book.count]={};f.origins[book.count]={};
                    if(!discard){f.lastDish=source;meal(s,book,c,part,false,false,z);specialMeal(s,book,c);}
                }
            })){
                if(!discard&&!prepare){w.paidMeal=x.now+900;flash(x,l.pick("Repas consigné. L’habitude s’installe.","Meal recorded. A habit forms."));}
                else flash(x,prepare?l.pick("Préparation terminée. Origine conservée.","Prepared. Origin preserved."):l.pick("Portion abandonnée.","Portion discarded."));
                row=std::clamp(row,0,count(x,tab)-1);
            }return;
        }
        if(tab==5){
            if(!row){
                if(!f.stage||!present(x,1)){fail("Rencontrez Ruth et rejoignez sa table à Valentine.","Meet Ruth and visit her table in Valentine.");return;}
                if(f.lastTable>now){flash(x,waitFor(f.lastTable-now,l),true);return;}
                if(commit([&](State& s,Story& book){
                    f.lastTable=now+7*1440;ordinary(s,book,c,Regular,z);
                    if(c.crave)s.satiety=std::min(100,s.satiety+15);
                    ++f.quiet;f.kin[0].move(f.supper?11:5,-5,0,6);f.craving=std::max(0,f.craving-20);
                    if(f.supper)markTruth(f,2,7);
                    if(f.quiet>=3)f.habit=0;
                })){flash(x,l.pick("Une place vous attend jeudi prochain.","A seat is yours next Thursday."));if(f.quiet==3)queued=35;}
            }else commit([&](State&,Story&){if(f.resolve==row)f.clearGoal();else{f.resolve=row;f.pledgedAt=now;f.goal=now+1440;}});
            return;
        }
        if(tab==6){
            int n=f.letterIndex(row);
            if(!f.ready(now,row,t.vMail))return;
            if(f.readMail&(1<<row)){line=-1;return;}
            if(!pick){commit([&](State&,Story&){f.layer|=4;f.contact=f.route=-1;f.mail=row+1;});return;}
            if(!present(x,lettersV[n].town)){fail("Rejoignez le lieu de dépôt.","Go to the delivery point.");return;}
            if(commit([&](State&,Story&){
                f.readMail|=1<<row;f.mail=0;markTruth(f,f.picks[4]==2?2:0,5);
                if(f.picks[4]==2&&row==1)f.news=1;
            })){queued=15+n;line=15+n;}
            return;
        }
        if(!row&&pick==2&&t.vMap&&t.memory&&t.cases){
            for(int j=0;j<b.history.count;++j){
                auto a=b.history.nth(j);if(!a||!a->live()||a->found)continue;
                if(commit([&](State&,Story&){b.history.tracked=b.history.tracked==a->id?0:a->id;})){
                    w.clearCasePin();w.updateCasePin(x);
                    flash(x,b.history.tracked?l.pick("Dernière trace suivie.","Following last sighting."):l.pick("Suivi retiré.","Tracking off."));
                }return;
            }
        }
        commit([&](State&,Story&){if(!pick)f.layer^=1<<row;else{f.route=f.contact=f.clinic=-1;f.layer=7;f.mail=0;}});
    }
    void frame(const Context& x,Frontier& w,const gauge::Brush& p,Minute when,int h,int v,bool accept,bool back){
        using namespace gauge;
        auto& l=x.lang;
        if(x.now<signal){accept=false;h=v=0;}
        if(h&&!detail){enter((tab+8+h)%8);if(tab==1)row=volume::nearest(x.v);if(tab==3)row=x.zone();}
        if(back||(h&&detail)){detail=false;pick=0;until=0;accept=false;v=0;}
        int total=count(x,tab);
        if(!detail&&v&&total>1){row=(row+v+total)%total;line=-1;pick=0;until=0;}
        row=std::clamp(row,0,total-1);
        Page d;describe(d,x,when,w.byFire);
        if(line!=d.voice){line=d.voice;queued=line;}
        if(!d.n)detail=false;
        if(detail&&d.n>0)pick=(pick+v+d.n)%d.n;
        if(accept&&d.n){
            if(!detail){detail=true;pick=0;until=0;}
            else{bool fire=w.byFire;
                if((tab==4&&x.book().count&&x.book().stock[row].type==Raw&&pick==0)||(tab==3&&!row&&pick==1))
                    fire=campSeat(x.me)||campFire(x.v,x.c.camp);
                decide(x,w,d,when,fire);return;}
        }
        p.card(d.head.c_str(),720,777);
        p.text((std::to_string(tab+1)+" / 8").c_str(),614,23,.31f,ochre);
        p.text(d.top.c_str(),24,94,.291f,ochre);
        p.text(d.location.c_str(),24,140,.305f,cream);
        p.rule(184,720);p.paragraph(d.paragraph,24,202,56,cream,.276f);
        p.paragraph(d.detail,24,306,61,ochre,.257f);
        p.paragraph(d.extra,24,397,62,pale,.251f);
        if(detail){
            for(int i=0;i<d.n;++i){float y=490+float(i)*49;if(pick==i)p.select(y,720);p.text(d.choice[i].c_str(),26,y+7,.293f,cream);}
        }else{
            p.rule(506,720);p.text(d.foot.c_str(),25,524,.296f,pale);
            if(total>1)p.text(l.pick("Haut / Bas    Changer de fiche","Up / Down    Browse entries"),25,573,.282f,ochre);
            if(d.n)p.text(Controls::usingPad?l.pick("A    Voir les choix","A    Show choices"):l.pick("Entrée    Voir les choix","Enter    Show choices"),25,622,.319f,cream);
        }
        if(x.now<until)p.paragraph(info,25,651,64,warning?red:ochre,.244f);
        p.rule(717,720);
        const char* nav=Controls::usingPad?(detail?l.pick("Haut / Bas    Choix     A    Valider     B    Retour","Up / Down    Choose     A    Confirm     B    Back"):l.pick("Gauche / Droite    Rubrique      B    Fermer","Left / Right    Section     B    Close")):
            detail?l.pick("Haut / Bas    Choix     Entrée    Valider     Retour","Up / Down    Choose     Enter    Confirm     Back"):l.pick("Gauche / Droite    Rubrique     Retour    Fermer","Left / Right    Section     Back    Close");
        p.text(nav,25,730,.261f,pale);
    }
