#pragma once
#include "Frontier.hpp"
namespace carrion {
// Ownership is limited to these two newly created handles. Never adopts ambient actors.
struct Posse{
    static constexpr H hunter=hash("g_m_m_bountyhunters_01");
    int ids[2]{};U deadline{},until{},check{},maySpawn{};int kin=-1;
    void release(){
        if(deadline)game<void>(0x4AD96EF928BD4F9A,hunter);
        deadline=0;kin=-1;
    }
    void clear(){
        for(int& id:ids){
            if(ped(id)&&modelOf(id)==hunter&&!game(0x12534C348C6CB68B,id)&&game(0x138190F64DB4BBD1,id)){
                U ref=H(id);
                if(dead(id))game<void>(0x2595DD4236549CE3,&ref);
                else game<void>(0xCC0EF140F99365C5,&ref);
            }
            id=0;
        }
        release();until=0;
    }
    void tick(const Context& x,Frontier& world,bool busy){
        auto& t=x.c.mod;auto& b=x.book();const int z=x.zone();
        if(!t.memory||!t.hunters||!t.spawn||t.safe||!t.react)return;
        if(x.now<check)return;
        check=x.now+(deadline?150:1400);
        if(until){
            bool nearbyActor=false;
            for(int p:ids)if(ped(p)&&!dead(p)&&modelOf(p)==hunter&&distSq(x.v,pos(p))<sq(130.f))nearbyActor=true;
            if(x.now>=until||!nearbyActor)clear();
            return;
        }
        if(!maySpawn){maySpawn=x.now+45000;return;}
        if(x.now<maySpawn||b.time<b.nextHunt||busy||world.byFire||world.friendPed||game(0x4859F1FC66A6278E,x.me,0)||
           game(0xDDE5C125AC446723,x.me)||game(0x997ABD671D25CA0B,x.me,0)||game(0xABC532F9098BFD9D,x.player)>0){
            if(deadline)release();
            return;
        }
        if(!deadline){
            kin=-1;maySpawn=x.now+36000;
            for(int i=0;i<96;++i){
                auto& v=b.victims[i];
                if(v.revenge!=1||!v.bits||v.origin!=z||b.time-v.when<360||b.time-v.when>=t.retention*1440)continue;
                kin=i;break;
            }
            if(kin<0&&level(b,z,t)<5)return;
            if(!game(0x392C8D8E07B70EFC,hunter)||!game(0xC3F09DE9D6D17DDA,hunter))return;
            game<void>(0xFA28FE3A6246FC30,hunter,0);deadline=x.now+2400;check=x.now+150;maySpawn=x.now;return;
        }
        if(x.now>=deadline){release();maySpawn=x.now+60000;return;}
        if(!game(0x1283B8B89DD5D1B6,hunter))return;
        int n=0;
        for(int k=0;k<(kin<0?2:1);++k){
            Vec from=game<Vec>(0x1899F328B0E12848,x.me,k==0?-9.f:9.f,-40.f,0.f),to{};
            if(!region(from)||!game(0xB61C8E878A4199CA,from.x,from.y,from.z,1,&to,0)||!region(to)||
                std::abs(to.z-x.v.z)>7||distSq(x.v,to)<sq(25.f)||distSq(x.v,to)>sq(60.f)||
                game(0x2E941B5FFA2989C6,to.x,to.y,to.z,3.f))continue;
            bool occupied=false;scan(to,5.f,[&](int p){occupied=ped(p);return occupied;});if(occupied)continue;
            int p=game(0xD49F9B0955C367DE,hunter,to.x,to.y,to.z,0.f,0,1,1,1);
            if(!ped(p)||modelOf(p)!=hunter)continue;
            ids[k]=p;
            if(!human(p,x.me)||dead(p)){clear();maySpawn=x.now+60000;return;}
            game<void>(0x283978A15512B2FE,p,1);
            game<void>(0x5E3BDDBCB83F3D84,p,hash("weapon_revolver_cattleman"),24,1,0,0,0,.5f,1.f,hash("add_reason_default"),0,0.f,0);
            game<void>(0xF166E48407BAC484,p,x.me,0,16);++n;
        }
        if(n){
            until=x.now+150000;b.nextHunt=b.time+720;
            if(kin>=0){b.victims[kin].revenge=2;b.note(AVENGE,z);x.tell(Key::Revenge);}
            else x.tell(Key::Bounty);
            x.log.write("Hunt: actors=%d family=%d",n,int(kin>=0));x.save();
        }
        release();maySpawn=x.now+75000;
    }
};
}
