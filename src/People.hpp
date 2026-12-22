#pragma once
#include "MindHud.hpp"
#include <unordered_map>
#include <sstream>
namespace carrion {
inline bool companion(int p,int me){
    const int g=game(0xF162E133B4E7A675,me);
    return (g>0&&game(0x9BB01E3834671191,p,g,0))||game<H>(0x7DBDD04862D95F04,p)==hash("rel_gang_dutch")||
        game<H>(0x7DBDD04862D95F04,p)==hash("rel_gang_dutchs");
}
inline bool priest(H m){
    return m==hash("u_m_m_valpreacher_01")||m==hash("cs_reverendswanson")
        ||m==hash("u_m_m_sdm_priest_01")||m==hash("u_m_m_valpriest_01")||m==hash("s_m_m_valpreacher_01");
}
inline bool sight(int p,int me){return game(0xD71649DB0A545AA3,p,me,95.f)&&game(0xFCDFF7B72D23A1AC,p,me,17);}
inline bool editable(int p){
    return !game(0x138190F64DB4BBD1,p)&&!game(0x4859F1FC66A6278E,p,0)&&
        !game(0x460BC76A0E10655E,p)&&!game(0x997ABD671D25CA0B,p,0)&&
        !game(0x3AA24CCC0D451379,p)&&!game(0x47E4E977581C5B55,p);
}
inline bool nearby(Vec v,float r,std::initializer_list<H> types){
    for(auto h:types)if(game(0xBFA48E2FF417213F,v.x,v.y,v.z,r,h,0))return true;
    return false;
}
inline H garments(int p,bool* mask=nullptr){
    H slot[4]{};if(mask)*mask=false;
    int n=game(0xA622E66EEE92A08D,p);
    if(n<=0||n>192)return 0;
    for(int i=0;i<n;++i){
        H cat=game<H>(0xCCB97B51893C662F,p,i);
        int k=cat==hash("hats")?0:cat==hash("coats")||cat==hash("coats_closed")?1:
            cat==hash("masks")||cat==hash("masks_large")?2:cat==hash("shirts_full")?3:-1;
        if(k<0)continue;
        if(k==2&&mask)*mask=true;
        U draw{},albedo{},normal{},material{};
        if(game(0xA9C28516A6DC9D56,p,i,&draw,&albedo,&normal,&material))
            slot[k]=H(draw)^(H(albedo)*31)^H(material);
        else slot[k]=cat;
    }
    return State::checksum(slot,sizeof(slot));
}
struct Contact{H model{},kin{};int area{};std::string name;bool ambiguous{};H id{};int temper{},like{},fear{};bool deceased{};};
struct People{
    std::unordered_map<U,Contact> records;
    std::unordered_map<H,Contact> exact;
    static H stableId(const std::string& id){
        if(id.empty()||id=="null"||id.size()>64)return 0;
        H h=2166136261u;
        for(unsigned char c:id){
            if(c<33||c>126)return 0;
            h=(h^H(c>='A'&&c<='Z'?c+32:c))*16777619u;
        }
        return h?h:1;
    }
    const Contact* lookup(H id,H model,const char* label)const{
        if(!done||!id||!*label)return nullptr;
        auto it=exact.find(id);
        if(it==exact.end()||it->second.ambiguous||it->second.model!=model||it->second.name!=label)return nullptr;
        return &it->second;
    }
    struct Reader{void operator()(void* handle)const noexcept{if(handle&&handle!=INVALID_HANDLE_VALUE)CloseHandle(handle);}};
    std::unique_ptr<void,Reader> stream{};
    std::string row;bool quoted{},escape{},begun{},done{},bad{};
    int depth{};size_t bytes{};
    static std::string field(const std::string& s,const char* key){
        auto at=s.find(key);if(at==s.npos)return {};
        at=s.find_first_not_of(" :\t\r\n",at+std::strlen(key));if(at==s.npos)return {};
        if(s[at]=='"'){++at;auto stop=s.find('"',at);if(stop==s.npos||stop-at>80)return {};return s.substr(at,stop-at);}
        return s.substr(at,s.find_first_of(",}\t\r\n ",at)-at);
    }
    void add(){
        if(records.size()>=9000||exact.size()>=9000)return;
        auto area=field(row,"\"Town\""),title=field(row,"\"Name\""),code=field(row,"\"Model\""),kin=field(row,"\"FamilyId\"");
        if(code.empty()||title.empty()||title.size()>54||title.find_first_of("~%<>\\\r\n")!=title.npos)return;
        if(!MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,title.data(),int(title.size()),nullptr,0))return;
        const H h=H(std::strtoll(code.c_str(),nullptr,10));if(!h||excluded(h))return;
        int z=1;while(z<19&&area!=towns[z].title)++z;if(z==19)z=0;
        H id=stableId(field(row,"\"Id\""));
        auto mood=field(row,"\"Temper\"");
        int temp=mood=="Loyal"?1:mood=="Hothead"||mood=="Proud"?2:mood=="Coward"?3:
                 mood=="Cold"||mood=="Greedy"?4:0;
        auto rating=[&](const char* key){return int(std::clamp(std::strtol(field(row,key).c_str(),nullptr,10),-100L,100L));};
        Contact entry{h,kin=="null"||kin.empty()||kin=="0"||kin=="-1"?0:jo(kin),z,title,false,id,temp,
                      rating("\"Like\""),rating("\"Fear\""),field(row,"\"Dead\"")=="true"};
        if(id){
            auto& target=exact[id];
            if(target.model&&(target.name!=entry.name||target.model!=h))target.ambiguous=true;
            else if(!target.ambiguous)target=entry;
        }
        if(!z||field(row,"\"Met\"")!="true"||entry.deceased)return;
        const U key=(U(h)<<8)|H(z);auto& contact=records[key];
        if(contact.model&&(contact.name!=title||contact.id!=id)){contact.ambiguous=true;return;}
        if(!contact.model)contact=entry;
    }
    void consume(const char* p,size_t length){
        for(size_t i=0;i<length;++i){
            char ch=p[i];if(depth&&row.size()<32768)row+=ch;else if(depth)bad=true;
            if(quoted){if(escape)escape=false;else if(ch=='\\')escape=true;else if(ch=='"')quoted=false;continue;}
            if(ch=='"')quoted=true;
            if(ch=='{'){if(!depth){row="{";bad=false;}++depth;}
            if(ch=='}'&&depth&&!--depth){if(!bad)add();row.clear();}
        }
    }
    void open(const fs::path& path){
        HANDLE src=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,
            nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
        if(src!=INVALID_HANDLE_VALUE)stream.reset(src);
        begun=true;
    }
    void tick(const Tuning& t,Log& log){
        if(!t.compat||!t.sharing||done)return;
        if(!begun){
            begun=true;
#ifdef TESTING
            done=true;return;
#else
            auto root=directory();if(root.empty()){done=true;return;}
            open(root/L"people.json");
#endif
        }
        char buf[8192]{};DWORD n=0;
        bool ok=stream&&ReadFile(stream.get(),buf,sizeof(buf),&n,nullptr)!=0;
        if(ok){bytes+=n;consume(buf,n);}
        if(!ok||n<sizeof(buf)||bytes>=16*1024*1024){
            stream.reset();done=true;if(!ok||depth||quoted){records.clear();exact.clear();}
            log.write("Nemesis index | groups=%u identities=%u | read only",unsigned(records.size()),unsigned(exact.size()));
        }
    }
    const Contact* get(H model,int area)const{
        if(!done)return nullptr;
        auto it=records.find((U(model)<<8)|H(area));
        return it==records.end()||it->second.ambiguous?nullptr:&it->second;
    }
};
struct Witness{int p{};H model{};Minute last{};U react{};bool saw{};H id{};U speakBy{};bool reported{},maskedAt{},refused{},tested{},sick{},grave{};int site{};U keep{};};
inline void look(int p,int me){game<void>(0x69F4BE8C8CC4796C,p,me,2150,0,2,0);}
inline void flee(int p,int me,float distance){
    game<void>(0x22B0D0E37CCB840D,p,me,distance,6500,0,distance>9?2.3f:1.2f,0);
}
inline bool closeTo(Vec v,float x,float y,float radius){return sq(v.x-x)+sq(v.y-y)<sq(radius);}
inline bool doctor(Vec v){return closeTo(v,-288.f,804.f,14.f)||closeTo(v,2720.f,-1232.f,18.f);}
inline bool pay(int cents){
    return game(0x0C02DABFA3B98176)>=cents&&game(0x466BC8769CF26A7A,cents)!=0;
}
inline bool cleanKill(H weapon){
    return weapon==hash("weapon_melee_knife")||weapon==hash("weapon_bow")||weapon==hash("weapon_melee_knife_jawbone")
        ||weapon==hash("weapon_melee_knife_miner")||weapon==hash("weapon_melee_knife_civil_war");
}
inline int quality(Body b,int skill,bool fine){
    int seconds=ageSeconds(b);
    H weapon=game<H>(0x16FFE42AB2D2DC59,b.p);
    int score=2+int(cleanKill(weapon))+int(skill>=8)+int(fine)-int(seconds>300)-int(seconds>1000);
    if(weapon==hash("weapon_shotgun_doublebarrel")||weapon==hash("weapon_shotgun_pump")||
        weapon==hash("weapon_rifle_boltaction")||weapon==hash("weapon_rifle_springfield"))--score;
    if(game(0x1BD7C371CE257C3E,b.p))score=1;
    return std::clamp(score,1,3);
}
inline bool special(int me){
    U held{};game(0x3A87E44BB9A01D54,me,&held,0,0,0);
    return H(held)&&H(held)!=hash("weapon_melee_knife")&&knife(me);
}
struct LimbTable{
    struct Offset{int n{};H model{},prop{};float x{},y{},z{};};
    Offset table[48]{};int n{};
    void load(const fs::path& dir){
        std::ifstream in(dir/L"parts.dat");std::string line;
        while(n<48&&std::getline(in,line)){
            std::istringstream parser(line);std::string model,prop;Offset o{};
            if(!(parser>>o.n>>model>>prop>>o.x>>o.y>>o.z)||o.n<1||o.n>4||!std::isfinite(o.x+o.y+o.z)
                ||std::abs(o.x)+std::abs(o.y)+std::abs(o.z)>.65f)continue;
            o.model=model=="*"?0:jo(model);o.prop=jo(prop);
            if(o.prop==hash("p_bodypartarm01x")||o.prop==hash("p_bodypartarm02x")||
                o.prop==hash("s_severedleg_l")||o.prop==hash("s_severedleg_r"))table[n++]=o;
        }
    }
    Offset get(int i,H model)const{
        Offset fallback{};
        for(int k=0;k<n;++k)if(table[k].n==i){
            if(model==table[k].model)return table[k];
            if(!table[k].model)fallback=table[k];
        }
        return fallback;
    }
};
struct Rest{
    Body held{};H prop{};Vec site{};int obj{};U until{},wait{};
    void keep(Body id,const Options& c){
        if(!c.mod.pin||!id.p||game(0x138190F64DB4BBD1,id.p))return;
        game<void>(0xDC19C288082E586E,id.p,1,0);
        if(game(0x138190F64DB4BBD1,id.p)){held=id;heldByCarrion=id.p;}
    }
    void release(){
        if(held.p&&ped(held.p)&&dead(held.p)&&Body::identify(held.p)==held){
            U ref=H(held.p);game<void>(0x4971D2F8162B9674,&ref);
        }
        heldByCarrion=0;held={};
    }
    void clear(){
        if(obj&&game(0xD42BD6EB2E0F1677,obj)&&game(0x0A27A546A375FDEF,obj)&&modelOf(obj)==prop){
            U id=H(obj);game<void>(0x931914268722C263,&id);
        }
        if(prop)game<void>(0x4AD96EF928BD4F9A,prop);
        obj=0;prop=0;until=wait=0;
    }
    void request(Vec spot,LimbTable::Offset offset,U now){
        clear();if(!offset.prop||!region(spot)||!game(0x392C8D8E07B70EFC,offset.prop))return;
        prop=offset.prop;site=spot;site.x+=offset.x;site.y+=offset.y;site.z+=offset.z;
        game<void>(0xFA28FE3A6246FC30,prop,0);until=now+18000;wait=now+1600;
    }
    void tick(Vec v,U now){
        if(!prop)return;
        if(now>until||distSq(v,site)>sq(20)||(!obj&&now>wait))return clear();
        if(!obj&&game(0x1283B8B89DD5D1B6,prop)){
            obj=game(0x9A294B2138ABB884,prop,site.x,site.y,site.z,0,1,0,0);
            if(!obj||!game(0xD42BD6EB2E0F1677,obj)||!game(0x0A27A546A375FDEF,obj)||modelOf(obj)!=prop)return clear();
            game<void>(0xF66F820909453B8C,obj,0,0);
        }
    }
};
}
