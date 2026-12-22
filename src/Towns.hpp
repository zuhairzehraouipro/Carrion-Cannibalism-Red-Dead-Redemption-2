#pragma once
#include "Options.hpp"
struct Town{const char* title;float x,y,r;bool wired;};
constexpr Town towns[]={
    {"",0,0,0,false},{"Valentine",-289,791,233,true},{"Strawberry",-1792,-393,170,true},
    {"Saint Denis",2600,-1240,458,true},{"Rhodes",1332,-1250,220,true},{"Blackwater",-842,-1321,265,true},
    {"Van Horn",2961,504,166,true},{"Annesburg",2912,1328,245,true},{"Armadillo",-3680,-2603,203,true},
    {"Tumbleweed",-5519,-2944,180,true},{"Emerald Ranch",1433,319,140,true},
    {"MacFarlane's Ranch",-2366,-2382,160,true},{"Thieves' Landing",-1410,-2310,144,false},
    {"Butcher Creek",2552,777,135,false},{"Lagras",2118,-630,161,false},
    {"Wallace Station",-1298,401,100,true},{"Bacchus Station",573,1702,115,true},
    {"Riggs Station",-1096,-575,105,true},{"Benedict Point",-5230,-3471,95,true}};
inline int district(Vec p){
    for(int i=1;i<int(std::size(towns));++i){
        const auto& t=towns[i];if(sq(p.x-t.x)+sq(p.y-t.y)<sq(t.r))return i;
    }
    return 0;
}
