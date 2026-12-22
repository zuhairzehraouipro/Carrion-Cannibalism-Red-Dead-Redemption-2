#pragma once
#include "Catalog.hpp"
#include "Balance.hpp"
struct Guid { U slot[4]{}; };
static_assert(alignof(Guid)==8&&sizeof(Guid)==32);
struct Inventory{
    bool native=false;
    int id{};
    Storage file{};
    carrion::Cut portion{};carrion::LotV origin{};int area{};
    // Preserve the last committed chronicle if a disk write fails.
    template<class Change>bool commit(State next,Change action){
        if(!file.modern)return file.save(next);
        auto before=std::make_unique<carrion::Story>(file.story);
        action(next,file.story);
        if(file.save(next))return true;
        file.story=*before;return false;
    }
    static bool valid(H item){return item&&game(0x6D5D51B188333FD1,item,0)!=0;}
    static bool fits(H item){return valid(item)&&game(0x780C5B9AE2819807,item,hash("slotid_satchel"));}
    void init(int me,const Options& c,Log& log){
        id=game(0x13D234A2A3F66E63,me);
        native=c.catalog&&id==1;
        if(native)for(H item:food)if(!fits(item)){native=false;break;}
        log.write("Player inventory=%d. Native catalog accepted=%d.",id,int(native));
    }
    int num(H item)const{
        if(id!=1||!valid(item))return 0;
        return std::clamp(game(0xE787F05DFC977BDE,id,item,0),0,100000);
    }
    Portions list()const{
        if(!native)return file.data.stock;
        Portions p{};for(int i=0;i<Parts;++i)p.qty[i]=num(food[i]);return p;
    }
    int room(Part which,const Portions& p,const Options& c)const{
        int maximum=c.limit;
        if(native){
            int engine=game(0xE80E50BEE276A54A,food[which],hash("slotid_satchel"));
            if(!engine)return 0;
            if(engine>0)maximum=std::min(maximum,engine);
        }
        return std::max(0,maximum-p.qty[which]);
    }
    H availableHerb(Act a)const{
        if(a==Act::WithMint)return num(herbMint)>0?herbMint:0;
        if(a==Act::WithRoot)for(H h:roots)if(num(h)>0)return h;
        return 0;
    }
    bool take(H item)const{
        if(num(item)<=0)return false;
        return game(0xB4158C8C9A3B5DCE,id,item,1,hash("remove_reason_default"))!=0;
    }
    bool give(H item,int n)const{
        if(id!=1||n<1||n>98||!fits(item))return false;
        constexpr H slot=hash("slotid_satchel");
        Guid zero{},parent{},guid{};
        if(!game(0x886DFD3E185C8A89,id,&zero,hash("character"),hash("slotid_none"),&parent)
            ||!game(0xB881CA836CC4B6D4,&parent))return false;
        game<void>(0x886DFD3E185C8A89,id,&parent,item,slot,&guid);
        return game(0xCB5D11F9508A928D,id,&guid,&parent,item,slot,n,hash("add_reason_default"))!=0;
    }
    void refund(H item,Log& log)const{
        if(item&&!give(item,1))log.write("Inventory rejected return of ingredient %08X.",item);
    }
    int harvest(const Options& cfg,int requested=0){
        auto stock=list();int n=std::min({requested?requested:cfg.portion,room(Raw,stock,cfg),cfg.limit-stock.sum()});
        if(n<=0)return 0;
        if(native&&!give(food[Raw],n))return -1;
        auto next=file.data;if(!native)next.stock.qty[Raw]+=n;
        if(commit(next,[&](State&,carrion::Story& b){
            auto source=origin;
            if(source.model&&!source.code)source.code=++b.five.serial;
            for(int i=0;i<n;++i)b.add(portion,source);
            if(b.five.pendingAward&&source.code&&source.code==b.five.pending.code)b.five.pendingAward=0;
            b.skill=std::min(1000,b.skill+1);b.note(carrion::SLICE,area,portion.part);
        }))return n;
        if(native)for(int i=0;i<n;++i)take(food[Raw]);
        return -1;
    }
    Key cook(Act a,const Options& cfg,Log& log){
        if(!cooking(a)||!file.ready)return Key::InventoryError;
        auto p=list();Part target=a==Act::Roast?Plain:a==Act::WithMint?Mint:Root;
        if(p.qty[Raw]<1)return Key::InventoryError;
        if(!room(target,p,cfg))return Key::Full;
        H herb=availableHerb(a);
        if(a!=Act::Roast&&!herb)return a==Act::WithMint?Key::NoMint:Key::NoRoot;
        if(herb&&!take(herb))return Key::InventoryError;
        if(native){
            if(!take(food[Raw])){refund(herb,log);return Key::InventoryError;}
            if(!give(food[target],1)){refund(food[Raw],log);refund(herb,log);return Key::InventoryError;}
        }
        auto next=file.data;if(!native){--next.stock.qty[Raw];++next.stock.qty[target];}
        if(!commit(next,[&](State&,carrion::Story& b){
            carrion::LotV lot{};auto p0=b.pop(Raw,&lot);p0.type=target;b.add(p0,lot);
        })){
            if(native&&take(food[target]))refund(food[Raw],log);
            refund(herb,log);return Key::InventoryError;
        }
        return Key::Ready;
    }
    bool eat(Part which,const Options& cfg,Log& log){
        if(!file.ready||list().qty[which]<1)return false;
        auto next=file.data;
        if(native){if(!take(food[which]))return false;}
        else --next.stock.qty[which];
        if(!file.modern){
            if(cfg.crave){next.dependent=1;next.satiety=std::min(100,next.satiety+cfg.refill);}
            next.cost(cfg,cfg.lossMeal[which],true);
        }
        if(!commit(next,[&](State& s,carrion::Story& b){auto cut=b.pop(which,&b.five.lastDish);carrion::meal(s,b,cfg,cut,false,false,area);
            carrion::specialMeal(s,b,cfg);})){
            if(native)refund(food[which],log);
            return false;
        }
        return true;
    }
    bool perform(Act a,const Options& cfg){
        auto next=file.data;
        if(file.modern&&(a==Act::Bite||a==Act::Drink))
            return commit(next,[&](State& s,carrion::Story& b){b.five.lastDish=origin;if(!b.five.lastDish.code)b.five.lastDish.code=++b.five.serial;carrion::meal(s,b,cfg,portion,a==Act::Drink,a==Act::Bite,area);});
        if(file.modern&&a==Act::Calm){
            if(!next.canCalm(cfg))return false;
            return commit(next,[&](State& s,carrion::Story& b){
                carrion::recover(s,b,cfg,cfg.calm,area);s.chain=0;s.calmLock=cfg.breakHours;
                carrion::stress(b,cfg,-12);
                if(cfg.mod.refuge&&cfg.mod.dreams)b.activity[carrion::SLEEP]=b.time+1;
                b.lastRest=b.time;b.social.rest=std::min(100,b.social.rest+35);carrion::treat(b,2,4);b.note(carrion::GOOD,area,carrion::CAMP);
            });
        }
        if(a==Act::Calm){
            if(!next.canCalm(cfg))return false;
            next.mind=std::min(100,next.mind+cfg.calm);next.chain=0;next.calmLock=cfg.breakHours;
        }else if(a==Act::Bite||a==Act::Drink){
            next.cost(cfg,a==Act::Bite?cfg.lossBite:cfg.lossDrink,true);
            if(cfg.crave){
                next.dependent=1;
                next.satiety=std::min(100,next.satiety+(a==Act::Bite?cfg.refill:cfg.refill/2));
            }
        }else if(cutting(a))next.cost(cfg,cfg.lossCut,false);
        else return false;
        return file.save(next);
    }
};
