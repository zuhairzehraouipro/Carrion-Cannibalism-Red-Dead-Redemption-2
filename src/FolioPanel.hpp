#pragma once
#include "FolioMap.hpp"
namespace carrion {
struct FolioPanel{
    int tab{},row{},pick{},line=-1,queued=-1;bool detail{},warning{};U until{},lastPress{},signal{};
    std::string info;
    void enter(int view=0){tab=view;row=pick=0;detail=false;line=queued=-1;until=0;warning=false;info.clear();}
    void flash(const Context& x,const std::string& msg,bool bad=false){info=msg;until=x.now+4200;warning=bad;}
    static const char* name(const Lang& l,int i){
        const char* a[]={l.pick("L’affaire","The case"),l.pick("Soins","Care"),l.pick("Liens","People"),l.pick("Relais","Routes"),
            l.pick("Sacoche","Satchel"),l.pick("Répit","Respite"),l.pick("Courrier","Mail"),l.pick("Carte","Map")};return a[i];
    }
    static int count(const Context& x,int view){
        int sizes[]={1,8,6,19,std::max(1,x.book().count),4,3,3};return sizes[view];
    }
    static std::string waitFor(Minute delta,const Lang& l){
        if(delta<=0)return l.pick("Disponible","Available");
        std::string out;if(delta>=1440)out=std::to_string(delta/1440)+l.pick(" j "," d ");
        return out+std::to_string(delta/60%24)+" h "+std::to_string(delta%60);
    }
    static const char* hours(int i,const Lang& l){
        const char* a[]={l.pick("Cabinet   /   Tous les jours  8–18 h","Surgery   /   Daily  08–18"),l.pick("Dispensaire   /   Jour et nuit","Clinic   /   Day and night"),
            l.pick("June   /   Lundi  6–12 h","June   /   Mon  06–12"),l.pick("June   /   Mercredi  10–16 h","June   /   Wed  10–16"),
            l.pick("June   /   Vendredi  14–21 h","June   /   Fri  14–21"),l.pick("Secours   /   Jour et nuit","Relief station   /   Day and night"),
            l.pick("Voiture   /   Mardi  16–23 h","Wagon   /   Tue  16–23"),l.pick("Relais   /   Jeudi  6–12 h","Relay   /   Thu  06–12")};return a[i];
    }
    static const char* role(int i,const Lang& l){
        const char* a[]={l.pick("Épouse d’Eli, cousine de June","Eli’s wife, June’s cousin"),l.pick("Sœur d’Eli, télégraphiste","Eli’s sister, telegraphist"),
        l.pick("Collègue d’Eli, ancien employé d’Otis","Eli’s colleague, once on Otis’s payroll"),l.pick("Médecin de la famille Voss","The Voss family physician"),
        l.pick("Cousine de Ruth, infirmière de tournée","Ruth’s cousin, traveling nurse"),l.pick("Employeur et créancier d’Eli","Eli’s employer and creditor")};return a[i];
    }
    static int mass(const Story& b){int n=0;for(int i=0;i<b.count;++i)n+=volume::weights[b.stock[i].part];return n;}
    static std::string lotLabel(const Context& x,int i){
        auto& b=x.book();auto& m=b.five.origins[i];auto& l=x.lang;
        if(!b.count)return l.pick("Réserve vide","Empty satchel");
        std::string label=m.dish?volume::recipe(l,m.dish):cutName(l,b.stock[i].part);
        if(!m.dish)label+=b.stock[i].type==Raw?l.pick("   /   cru","   /   raw"):l.pick("   /   cuit","   /   cooked");
        return label;
    }
    static std::string regionName(const Context& x,int z){return z?towns[z].title:x.lang.pick("Pleine nature","Wilderness");}
    struct Page {
        std::string top,head,location,paragraph,detail,extra,foot,choice[4];
        int n{},voice=-1;void add(std::string text){if(n<4)choice[n++]=std::move(text);}
    };
    void describe(Page& out,const Context& x,Minute when,bool fire){
        using namespace volume;auto& b=x.book();auto& f=b.five;auto& t=x.c.mod;auto& l=x.lang;const int k=l.english;
        auto say=[&](const char* fr,const char* en){return std::string(l.pick(fr,en));};
        auto where=[&](int z,bool care=false){
            return regionName(x,z)+(z?"    /    "+std::to_string(int(distance(x.v,z,care)))+" m":"")+
                (present(x,z,care)?say("    /    Sur place","    /    Here"):"");};
        auto num=[](int n){return std::to_string(n);};
        auto now=b.time;
        out.top=say("CARRION V     /     ","CARRION V     /     ")+name(l,tab);
        out.foot=regionName(x,x.zone())+"    /    "+num(int(when/60%24))+" h "+(when%60<10?"0":"")+num(int(when%60));
        if(!tab){
            int i=f.stage;
            if(i==15){
                out.head=f.ending==1?say("La clef de Ruth","Ruth’s key"):f.ending==2?say("Le seuil","The doorstep"):say("La route","The road");
                out.location=say("Six chapitres terminés","Six chapters complete");
                out.paragraph=f.ending==1?say("Ruth vous laisse fermer la cantine. Chaque semaine, revenez à Valentine partager la soupe.","Ruth lets you lock the kitchen. Return to Valentine each week to share the soup."):
                    f.ending==2?say("Ruth referme votre main vide. La porte reste ouverte pour les malades.","Ruth closes your empty hand. The door stays open for the sick."):
                    say("La clef pend au clou. Votre place reste mise. Personne ne vous demande de revenir.","The key hangs on its nail. Your place is still set. Nobody asks you to return.");
                out.detail=say("Courrier lu    ","Read mail    ")+num(int(!!(f.readMail&1))+int(!!(f.readMail&2))+int(!!(f.readMail&4)))+" / 3";
                out.add(l.pick("Consulter le courrier","Read mail"));out.voice=35;return;
            }
            auto& e=scenesV[i];bool local=present(x,e.town);bool ready=liveStage(b,t)>=0;
            out.head=e.title[k];out.location=num(e.chapter)+" / 6     "+where(e.town);
            out.extra=i==0?say("Le reçu est coincé sous la poignée de la gamelle.","A receipt is stuck under the handle of the tin."):
                i==5&&f.picks[4]==2?say("La Gazette imprime le nom de Cal. Il a besoin de vous.","Cal’s name is in the paper. He needs you."):effect(i-1,!f.picks[i-1],l);
            if(!ready||!local){
                out.paragraph=i==0?say("Un disparu a signé pour son repas. Ouvrez la carte et rejoignez Ruth Voss devant le bureau du shérif de Valentine.","A missing man signed for his meal. Open the map and find Ruth Voss outside the Valentine sheriff’s office."):
                    say("Prochain témoignage de ","Next statement from ")+e.actor+say(". Approchez du repère et rouvrez ce carnet.",". Approach the marker and reopen this journal.");
                out.detail=!ready?(i==11?say("Abstinence    ","Clean days    ")+num(f.dayGoal(now))+" / "+num(t.vWeek):
                    say("Revenez dans    ","Return in    ")+waitFor(f.due-now,l)):say("Dans un rayon de ","Within ")+(e.town==1?"42 m":"72 m");
                out.add(l.pick("Afficher la piste sur la carte","Show the lead on the map"));
                if(i==11&&!ready)out.add(l.pick("Préparer une soirée de répit","Plan an evening of respite"));
                return;
            }
            out.voice=i;out.paragraph=std::string(e.actor)+"    /    "+e.text[k];out.detail=out.extra;out.extra.clear();
            if(!i&&f.oldCase&&now-f.remembered>=4320)
                out.detail=say("Un repas à Valentine. Trois jours. Le fil bleu est le même.","A meal in Valentine. Three days. The same blue thread.");
            if(i==13){
                auto ally=b.social.find(b.social.lastAlly);out.extra=ally&&ally->name[0]?say("Garant    /    ","Guarantor    /    ")+ally->name:say("June peut répondre de vous.","June can speak for you.");
            }
            if(i==4&&f.identified)out.extra=say("Votre lot était lié au dossier d’Eli Voss.","Your meal was linked to Eli Voss’s file.");
            if(i==3){
                int matches=0;for(auto& file:b.history.files)if(file.id&&f.lastDish.death&&file.model==f.lastDish.model&&file.death==f.lastDish.death&&file.town==f.lastDish.origin)++matches;
                out.extra=say("Repas    ","Meals    ")+num(b.meals)+say("     Dossiers    ","     Cases    ")+num(b.history.count)+
                    (matches==1?say("     Une concordance possible","     One possible match"):say("     Aucun lien certain","     No confirmed link"));
            }
            out.add(i==13&&!b.social.find(b.social.lastAlly)?l.pick("Proposer June comme garante","Ask June to stand surety"):i==4&&f.identified?l.pick("Avouer le repas à Ruth","Confess the meal to Ruth"):e.a[k]);out.add(e.b[k]);
            if(i==4)out.add(l.pick("Laisser accuser Cal","Let Cal take the blame"));return;
        }
        out.top+="    /    "+num(row+1)+" – "+num(count(x,tab));
        if(tab==1){
            int z=offices[row],ill=medical(t)?illnessTask(f):-1;bool open=clinicOpen(row,when);
            out.head=regionName(x,z);out.location=where(z,true);out.paragraph=hours(row,l);
            out.paragraph+=open?say(". Consultation disponible.",". Taking patients."):say(". Fermé. Le relais assure les urgences.",". Closed. Relief desk on duty.");
            out.detail=say("Bons   ","Vouchers   ")+num(f.vouchers)+say("    /    Visites   ","    /    Visits   ")+num(f.checkups)+"    /    "+waitFor(f.nextExam-now,l);
            if(ill>=0){
                out.paragraph=lettersV[15+ill].text[k];out.voice=30+ill;
                out.extra=std::string(illness(l,ill))+"    /    "+where(destinations[ill]);
            }else{
                for(int j=0;j<3;++j)if(medical(t)&&f.phase[j]){
                    out.extra=std::string(illness(l,j))+"   /   "+(f.phase[j]==1?say("Incubation","Incubating"):f.phase[j]==3?say("Retour au relais","Return for a checkup"):waitFor(f.until[j]-now,l));if(f.phase[j]==3)break;
                }
                if(out.extra.empty())out.extra=say("Examen général, même sans parasites.","General checkup, even without parasites.");
            }
            if(!t.care){out.paragraph=say("Soins désactivés dans le fichier INI.","Care is disabled in the INI file.");return;}
            out.add(ill>=0?l.pick("Retirer le dossier sur la piste","Collect the referral on site"):l.pick("Suivre cette permanence","Track this clinic"));
            out.add(l.pick("Examen avec un bon ou 5 $","Checkup with voucher or $5"));
            out.add(l.pick("Assurer la garde  /  gagner un bon","Cover the shift  /  earn a voucher"));return;
        }
        if(tab==2){
            auto& person=lettersV[9+row];auto& r=f.kin[row];int z=person.town;bool here=present(x,z);
            out.head=person.actor;out.location=where(z);out.paragraph=role(row,l);
            if(here){out.voice=24+row;out.paragraph+=".  ";out.paragraph+=person.text[k];}
            out.detail=say("Affection  ","Affection  ")+num(r.affection)+say("     Peur  ","     Fear  ")+num(r.fear)+say("     Dette  ","     Debt  ")+num(r.debt);
            out.extra=say("Crédibilité  ","Credibility  ")+num(r.credibility)+say("     Visites  ","     Visits  ")+num(r.visits);
            out.add(l.pick("Suivre cette personne","Track this person"));out.add(l.pick("Parler de la famille","Talk about the family"));
            out.add(l.pick("Demander un bon de consultation","Ask for a clinic voucher"));return;
        }
        if(tab==3){
            auto& a=atlasV[row];int step=f.trail[row],z=f.routeEnd(row);
            out.head=a.title[k];out.location=where(z);bool arrived=now>=f.arrive[row];
            out.paragraph=step?(arrived?a.echo[k]:a.setting[k]):a.ask[k];
            if(present(x,z)&&arrived)out.voice=36+2*row+int(step>0);
            out.detail=step==2?say("Témoignage consigné.","Statement filed."):step&&!arrived?say("Arrivée du pli dans   ","Mail arrives in   ")+waitFor(f.arrive[row]-now,l):a.setting[k];
            out.extra=say("Relais achevés    ","Routes complete    ")+num(f.letters)+" / 19";
            if(step!=2){out.add(l.pick("Suivre cette piste","Track this lead"));out.add(step?l.pick("Recueillir la réponse","Collect the reply"):l.pick("Recueillir et transmettre l’indice","Record and forward the clue"));}
            else out.add(l.pick("Relire le témoignage","Read again"));return;
        }
        if(tab==4){
            if(f.pendingAward){out.head=say("Retrait en attente","Pending pickup");out.paragraph=say("Une séparation a été confirmée. Libérez une place dans la réserve.","A separation was confirmed. Make space in the reserve.");out.add(l.pick("Récupérer la portion","Collect portion"));return;}
            if(!b.count){out.head=say("Réserve vide","Empty reserve");out.paragraph=say("La roue de prélèvement conserve l’origine de vos nouveaux lots. Les repas ordinaires restent disponibles dans le jeu.","Harvesting records the source of each new lot. Ordinary meals remain available in the game.");return;}
            auto& m=f.origins[row];auto& p=b.stock[row];
            out.head=lotLabel(x,row);out.location=(m.code?say("Lot ","Lot ")+num(int(m.code)):say("Ancienne réserve","Old stock"))+"    /    "+num(weights[p.part])+" g    /    "+num(mass(b))+" g";
            out.paragraph=m.code?regionName(x,m.origin)+say("   /   jour ","   /   day ")+num(int(m.when/1440)+1):say("Aucune provenance consignée.","No origin on file.");
            out.paragraph+="    /    ";out.paragraph+=m.label[0]?m.label:l.pick("Identité inconnue","Unknown identity");
            Minute life=60*t.fresh-(b.time-p.born);
            out.detail=say("Qualité  ","Quality  ")+num(p.stars)+" / 3     "+(life>=0?say("Fraîcheur   ","Fresh for   ")+waitFor(life,l):say("Altéré","Stale"));
            bool newCut=p.part>=9&&p.type==Raw;
            out.extra=newCut?say("Au feu    /    ","By a fire    /    ")+recipe(l,p.part-8):fire?say("Feu à portée.","Within reach of a fire."):say("Préparation au feu de camp.","Prepare beside a campfire.");
            if(x.bag.native){out.extra=say("Catalogue natif   /   Utilisez la réserve F3.","Native catalog   /   Use the F3 reserve.");return;}
            if(p.type==Raw)out.add(newCut?l.pick("Préparer la spécialité au feu","Make the specialty at a fire"):l.pick("Faire rôtir au feu","Roast over a fire"));
            out.add(l.pick("Consommer cette portion","Eat this portion"));out.add(l.pick("Abandonner ce lot","Discard this portion"));return;
        }
        if(tab==5){
            out.head=row?l.pick("Le repas d’après","The next meal"):recipe(l,0);
            out.location=say("Envie   ","Urge   ")+num(f.craving)+" / 100     "+say("Jours sans rechute   ","Clean days   ")+num(int((now-f.lastSlip)/1440));
            const char* prompts[]={l.pick("Retournez à Valentine pour un repas ordinaire avec Ruth. Un service par semaine.","Visit Valentine for a regular meal with Ruth. One serving a week."),
                l.pick("Prenez un repas ordinaire avant demain.","Have an ordinary meal before tomorrow."),l.pick("Parlez à une personne de confiance avant demain.","Talk to someone you trust before tomorrow."),l.pick("Dormez ou reposez-vous au feu avant demain.","Sleep or rest at a campfire before tomorrow.")};
            out.paragraph=prompts[row];out.detail=f.resolve?say("Engagement    /    ","Promise    /    ")+waitFor(f.goal-now,l):say("Engagements tenus    ","Promises kept    ")+num(f.success);
            out.extra=f.habitZone<0?say("Aucune habitude consignée.","No pattern recorded."):say("Dernière tentation    ","Last trigger    ")+regionName(x,f.habitZone)+"   /   "+num(f.triggerHour)+" h";
            if(!row){out.add(l.pick("Partager la soupe de Ruth","Share Ruth’s soup"));if(present(x,1)&&f.stage)out.voice=33;}
            else out.add(f.resolve==row?l.pick("Renoncer à cet engagement","Cancel this promise"):l.pick("Prendre cet engagement","Make this promise"));return;
        }
        if(tab==6){
            int n=f.letterIndex(row);auto& letter=lettersV[n];
            out.head=say("Jour + ","Day + ")+num(f.dayAt(row));bool ready=f.ready(now,row,t.vMail),read=(f.readMail&(1<<row))!=0;
            out.location=f.stage<5?say("Après l’affaire 17","After case 17"):ready?where(letter.town):waitFor(f.verdict+t.vMail*f.dayAt(row)-now,l);
            if(read){out.paragraph=letter.text[k];out.detail=letter.actor;out.voice=15+n;out.add(l.pick("Réécouter","Play again"));}
            else if(ready){out.paragraph=std::string(letter.actor)+say(" a déposé une lettre à votre attention."," has left a letter for you.");out.add(l.pick("Suivre le courrier","Track mail"));out.add(l.pick("Décacheter sur place","Open it on site"));}
            else out.paragraph=say("Le courrier circule en temps de jeu. Revenez après la décision de Ruth.","Mail travels in game time. Return after Ruth’s decision.");return;
        }
        const char* label[]={l.pick("Affaire 17 et chapitres","Case 17 and chapters"),l.pick("Soins et traitements","Clinics and treatment"),l.pick("Liens et courrier","People and mail")};
        out.head=label[row];out.location=(f.layer&(1<<row))?say("Visible","Visible"):say("Masqué","Hidden");
        out.paragraph=say("Trois repères au maximum pour ce carnet. Les dossiers de disparus de la version précédente restent accessibles dans le journal.","Up to three pins for this journal. Earlier missing person cases can still be tracked in the original journal.");
        out.detail=t.vMap?say("Un lieu commun regroupe les objectifs.","Shared stops combine objectives."):say("Repères désactivés dans le fichier INI.","Markers disabled in the INI.");
        if(row==0&&t.memory&&t.cases){
            FileCase* latest=nullptr;
            for(int j=0;j<b.history.count;++j){auto a=b.history.nth(j);if(a&&a->live()&&!a->found){latest=a;break;}}
            if(latest)out.extra=say("Disparition    /    ","Missing    /    ")+regionName(x,latest->town)+"    /    "+(latest->name[0]?latest->name:l.pick("Sans nom","Unnamed"));
        }
        out.add(l.pick("Changer la visibilité","Toggle visibility"));out.add(l.pick("Réinitialiser les suivis secondaires","Reset secondary tracking"));
        if(!row&&!out.extra.empty()&&t.vMap)out.add(l.pick("Suivre le dernier disparu signalé","Track the latest missing person"));
    }
    #include "FolioActions.inl"
};
}
