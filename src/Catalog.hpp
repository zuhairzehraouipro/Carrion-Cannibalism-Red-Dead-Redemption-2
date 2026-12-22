#pragma once
#include "Options.hpp"
inline bool writeAll(const fs::path& dest,const void* bytes,size_t length,bool replace){
    HANDLE file=CreateFileW(dest.c_str(),GENERIC_WRITE,0,nullptr,replace?CREATE_ALWAYS:CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD n=0;
    bool ok=length<=MAXDWORD&&WriteFile(file,bytes,DWORD(length),&n,nullptr)&&n==length&&FlushFileBuffers(file);
    CloseHandle(file);return ok;
}
inline std::string readLimited(const fs::path& p,size_t limit){
    std::ifstream in(p,std::ios::binary|std::ios::ate);if(!in)return {};
    auto bytes=in.tellg();if(bytes<=0||size_t(bytes)>limit)return {};
    std::string s(size_t(bytes),'\0');in.seekg(0);
    if(!in.read(s.data(),std::streamsize(s.size())))return {};
    return s;
}
namespace Catalog {
enum class Status{Off,Exists,Created,Missing};
constexpr char start[]="<catalog>",end[]="</catalog>";
inline bool safeSource(const fs::path& file){
    if(file.empty()||file.has_root_path()||file.filename()!=L"catalog_sp.ymt"||
       file.native().find(L':')!=std::wstring::npos)return false;
    for(const auto& part:file)if(part==L"."||part==L".."||part==L"Cannibalism_Catalogue")return false;
    return true;
}
inline bool extend(std::string& base,const std::string& add){
    if(base.find("<ItemDatabaseParser>")==base.npos||base.find("<!DOCTYPE")!=base.npos||
       base.find("CBA_HUMAN_")!=base.npos||base.find('\0')!=base.npos)return false;
    const auto a=base.find(start),b=base.find(end),c=base.rfind("</items>",b);
    if(a==base.npos||b==base.npos||c==base.npos||a>=c||c>=b||base.find(start,a+1)!=base.npos||
       base.find("<type>singleplayer</type>",a)>c||base.find("<key>PROVISION_BIG_GAME_MEAT</key>",a)>c||
       base.find("<key>CONSUMABLE_HERB_WILD_MINT</key>",a)>c||base.find("<key>CONSUMABLE_HERB_GINSENG</key>",a)>c||
       base.find("</ItemDatabaseParser>",b)==base.npos)return false;
    const auto i=add.find("<items>"),j=add.rfind("</items>");
    if(i==add.npos||j==add.npos||i+7>=j||add.find("<!DOCTYPE")!=add.npos||add.find("</catalog")!=add.npos)return false;
    for(H id:food){
        char marker[32]{};std::snprintf(marker,sizeof(marker),"<item key=\"0x%08X\">",id);
        if(base.find(marker)!=base.npos||add.find(marker)==add.npos)return false;
    }
    // Support a one-file update over the 1.1.0 LML template. Only the local extension changes.
    auto content=add.substr(i+7,j-i-7);
    constexpr char legacyIcon[]="<id>cba_raw</id><dict>cba_provisions</dict>";
    auto icon=content.find(legacyIcon);
    if(icon!=content.npos)content.replace(icon,sizeof(legacyIcon)-1,
        std::string("<id>")+symbols[Raw]+"</id><dict>"+rawDictionary+"</dict>");
    base.insert(c,content);return true;
}
inline Status build(const fs::path& lml,const Options& c,Log& log){
    const bool safe=safeSource(c.source);
    std::error_code ec;
    const bool found=safe&&fs::is_regular_file(lml/c.source,ec);
    log.write("CatalogMode=%d | XML source present=%d",int(c.catalog),int(found));
    if(!c.catalog)return Status::Off;
    auto target=lml/L"Cannibalism_Catalogue";
    if(fs::exists(target,ec)){
        log.write("Existing extension left intact.");
        return Status::Exists;
    }
    if(!found)return Status::Missing;
    auto meta=lml/L"Cannibalism"/L"catalog";
    std::string base=readLimited(lml/c.source,72*1024*1024);
    std::string add=readLimited(meta/L"items.xml",48000),manifest=readLimited(meta/L"extension.template",10000);
    if(manifest.find("platform:/data/itemdatabase/catalog_sp.ymt")==manifest.npos||
       !extend(base,add)){log.write("Unsupported or duplicate XML. Source untouched.");return Status::Missing;}
    // Publish the manifest last. Never replace the user's catalog or mods.xml.
    if(!fs::create_directory(target,ec)||!writeAll(target/L"catalog_sp.ymt",base.data(),base.size(),false)
       ||!writeAll(target/L"install.xml",manifest.data(),manifest.size(),false)){
        log.write("Could not stage local extension.");return Status::Missing;
    }
    log.write("Local 4-item extension created. Activate below source, then restart.");return Status::Created;
}
}
struct Portions{
    int qty[Parts]{};
    int sum()const{return qty[0]+qty[1]+qty[2]+qty[3];}
};
struct State{
    H magic=0x43424132u,owner{},profile{};
    Portions stock{};
    int satiety=100,dependent=0;
    int mind=100,chain=0,quiet=0,calmLock=0;
    H sum{};
    static H checksum(const void* ptr,size_t n){
        H h=2166136261u;auto p=static_cast<const unsigned char*>(ptr);
        for(size_t i=0;i<n;++i)h=(h^p[i])*16777619u;
        return h;
    }
    H check()const{return checksum(this,offsetof(State,sum));}
    bool valid(H model,int slot)const{
        if(magic!=0x43424132u||owner!=model||profile!=H(slot)||sum!=check()||
           mind<0||mind>100||chain<0||chain>4||quiet<0||quiet>48||calmLock<0||calmLock>24||
           (dependent!=0&&dependent!=1)||satiety<0||satiety>100)return false;
        for(int x:stock.qty)if(x<0||x>98)return false;
        return stock.sum()<=98;
    }
    void cost(const Options& cfg,int amount,bool meal){
        if(!cfg.psyche||amount<=0)return;
        mind=std::max(0,mind-amount-(meal?chain*cfg.overload:0));
        if(meal)chain=std::min(4,chain+1);
        quiet=0;
    }
    void recover(int hours,const Options& c){
        if(!c.psyche||hours<=0)return;
        int rested=std::max(0,hours-std::max(0,c.breakHours-quiet));
        quiet=std::min(48,quiet+hours);calmLock=std::max(0,calmLock-hours);
        if(quiet>=c.breakHours)chain=0;
        mind=std::min(100,mind+rested*c.restore);
    }
    bool canCalm(const Options& c)const{return c.psyche&&c.calm>0&&mind<100&&!calmLock;}
};
static_assert(sizeof(State)==56&&offsetof(State,mind)==36&&std::is_trivially_copyable_v<State>);
#include "Chronicle.hpp"
struct Storage{
    carrion::Story story{};bool modern{};H token{};
    bool loadFull(const fs::path& path){
        using carrion::Archive;
        auto raw=readLimited(path,sizeof(Archive));if(raw.size()!=sizeof(Archive))return false;
        auto copy=std::make_unique<Archive>();std::memcpy(copy.get(),raw.data(),raw.size());
        if(copy->magic!=0x43424138||copy->version!=8||copy->token!=token||copy->size!=sizeof(Archive)||
           copy->sum!=copy->check()||!copy->data.valid(data.owner,int(data.profile))||!copy->story.valid())return false;
        story=copy->story;data=copy->data;return true;
    }
    bool fromV7(const fs::path& path){
        using carrion::ArchiveV7;
        auto raw=readLimited(path,sizeof(ArchiveV7));if(raw.size()!=sizeof(ArchiveV7))return false;
        auto v=std::make_unique<ArchiveV7>();std::memcpy(v.get(),raw.data(),raw.size());
        if(v->magic!=0x43424137||v->version!=7||v->token!=token||v->size!=sizeof(ArchiveV7)||
           v->sum!=State::checksum(raw.data(),offsetof(ArchiveV7,sum))||!v->data.valid(data.owner,int(data.profile)))return false;
        auto b=std::make_unique<carrion::Story>();std::memcpy(b.get(),v->prefix,sizeof(v->prefix));
        if(!b->valid())return false;
        data=v->data;story=*b;return true;
    }
    bool fromV6(const fs::path& path){
        using carrion::ArchiveV6;
        auto raw=readLimited(path,sizeof(ArchiveV6));if(raw.size()!=sizeof(ArchiveV6))return false;
        auto v=std::make_unique<ArchiveV6>();std::memcpy(v.get(),raw.data(),raw.size());
        if(v->magic!=0x43424136||v->version!=6||v->token!=token||v->size!=sizeof(ArchiveV6)||
           v->sum!=State::checksum(raw.data(),offsetof(ArchiveV6,sum))||!v->data.valid(data.owner,int(data.profile)))return false;
        auto b=std::make_unique<carrion::Story>();std::memcpy(b.get(),v->prefix,sizeof(v->prefix));
        if(!b->valid())return false;
        data=v->data;story=*b;return true;
    }
    bool fromV5(const fs::path& path){
        using carrion::ArchiveV5;
        auto raw=readLimited(path,sizeof(ArchiveV5));if(raw.size()!=sizeof(ArchiveV5))return false;
        auto v=std::make_unique<ArchiveV5>();std::memcpy(v.get(),raw.data(),raw.size());
        if(v->magic!=0x43424135||v->version!=5||v->token!=token||v->size!=sizeof(ArchiveV5)||
            v->sum!=State::checksum(raw.data(),offsetof(ArchiveV5,sum))||!v->data.valid(data.owner,int(data.profile)))return false;
        auto b=std::make_unique<carrion::Story>();std::memcpy(b.get(),v->prefix,sizeof(v->prefix));
        if(!b->valid())return false;

        data=v->data;story=*b;return true;
    }
    bool fromV4(const fs::path& path){
        using carrion::ArchiveV4;
        auto raw=readLimited(path,sizeof(ArchiveV4));if(raw.size()!=sizeof(ArchiveV4))return false;
        auto v=std::make_unique<ArchiveV4>();std::memcpy(v.get(),raw.data(),raw.size());
        if(v->magic!=0x43424134||v->version!=4||v->token!=token||v->size!=sizeof(ArchiveV4)||
            v->sum!=State::checksum(raw.data(),offsetof(ArchiveV4,sum))||!v->data.valid(data.owner,int(data.profile)))return false;
        auto b=std::make_unique<carrion::Story>();std::memcpy(b.get(),v->prefix,sizeof(v->prefix));
        if(!b->valid())return false;
        b->history.lastSleep=b->activity[carrion::SLEEP];
        data=v->data;story=*b;return true;
    }
    bool fromV3(const fs::path& path,const Options& c){
        using carrion::ArchiveV3;
        auto raw=readLimited(path,sizeof(ArchiveV3));if(raw.size()!=sizeof(ArchiveV3))return false;
        auto v=std::make_unique<ArchiveV3>();std::memcpy(v.get(),raw.data(),raw.size());
        if(v->magic!=0x43424133||v->version!=3||v->token!=token||v->size!=sizeof(ArchiveV3)||
            v->sum!=State::checksum(raw.data(),offsetof(ArchiveV3,sum))||!v->data.valid(data.owner,int(data.profile)))return false;
        auto b=std::make_unique<carrion::Story>();std::memcpy(b.get(),v->prefix,sizeof(v->prefix));
        if(!b->valid())return false;
        if(!c.mod.migrateComfort)b->comfort=-1;
        b->intro=0;b->hourly=0;b->gain=0;b->plateau=0;
        b->social.lastHour=b->time/60;
        data=v->data;story=*b;return true;
    }
    bool openFull(const fs::path& folder,H model,const Options& c,Log& log,H id){
        modern=true;token=id;wchar_t file[92]{};
        swprintf_s(file,L"Cannibalism_%02d_%08X_%08X.v8.dat",c.slot,model,id);
        std::error_code ec;
        auto profiles=folder/L"CarrionProfiles";fs::create_directories(profiles,ec);if(ec)return false;
        location=profiles/file;auto bak=location;bak+=L".bak";
        if(loadFull(location))return ready=true;
        bool damaged=fs::exists(location,ec);if(ec)return false;
        for(auto extra:{L"",L".2",L".3"}){
            auto path=bak;path+=extra;
            if(loadFull(path)){rescued=true;log.write("v8 recovered from a rotating backup.");return ready=true;}
            if(fs::exists(path,ec))damaged=true;if(ec)return false;
        }
        if(damaged){log.write("Unreadable v8. All files preserved.");return false;}
        swprintf_s(file,L"Cannibalism_%02d_%08X_%08X.v7.dat",c.slot,model,id);
        for(auto extra:{L"",L".bak",L".bak.2",L".bak.3"}){
            auto path=profiles/file;path+=extra;
            if(fromV7(path)){
                log.write("v7 -> v8 | contacts=%d cases=%d mind=%d. Original untouched.",story.social.contactCount,story.history.count,data.mind);
                ready=true;ready=save(data);return ready;
            }
            if(fs::exists(path,ec))damaged=true;if(ec)return false;
        }
        if(damaged){log.write("v7 invalid. Profiles preserved. No fallback to a stale slot.");return false;}
        swprintf_s(file,L"Cannibalism_%02d_%08X_%08X.v6.dat",c.slot,model,id);
        for(auto extra:{L"",L".bak",L".bak.2",L".bak.3"}){
            auto path=profiles/file;path+=extra;
            if(fromV6(path)){
                log.write("v6 -> v8 | contacts=%d cases=%d mind=%d. Original untouched.",story.social.contactCount,story.history.count,data.mind);
                ready=true;ready=save(data);return ready;
            }
            if(fs::exists(path,ec))damaged=true;if(ec)return false;
        }
        if(damaged){log.write("v6 invalid. Profiles preserved. No fallback to a stale slot.");return false;}
        swprintf_s(file,L"Cannibalism_%02d_%08X_%08X.v5.dat",c.slot,model,id);
        auto old5=folder/file;auto copy5=old5;copy5+=L".bak";
        if(fs::exists(old5,ec)||fs::exists(copy5,ec)){
            if(!fromV5(old5)&&!fromV5(copy5)){log.write("v5 import refused. Originals intact.");return false;}
            log.write("v5 -> v8 | %d cases",story.history.count);ready=true;ready=save(data);return ready;
        }
        if(ec)return false;
        swprintf_s(file,L"Cannibalism_%02d_%08X_%08X.v4.dat",c.slot,model,id);
        auto old4=folder/file;auto copy4=old4;copy4+=L".bak";
        if(fs::exists(old4,ec)||fs::exists(copy4,ec)){
            if(!fromV4(old4)&&!fromV4(copy4)){log.write("v4 import refused. Originals intact.");return false;}
            log.write("v4 -> v8 | mind %d | stock %d | contacts %d",data.mind,data.stock.sum(),story.social.contactCount);
            ready=true;ready=save(data);return ready;
        }
        if(ec)return false;
        swprintf_s(file,L"Cannibalism_%02d_%08X_%08X.v3.dat",c.slot,model,id);
        auto prev=folder/file;auto prevBak=prev;prevBak+=L".bak";
        if(fs::exists(prev,ec)||fs::exists(prevBak,ec)){
            if(!fromV3(prev,c)&&!fromV3(prevBak,c)){log.write("v3 import refused. Leaving files unchanged.");return false;}
            log.write("v3 -> v8 | Mind=%d | portions=%d | t=%lld | comfort=%d",data.mind,data.stock.sum(),story.time,story.comfort);
            ready=true;ready=save(data);return ready;
        }
        swprintf_s(file,L"Cannibalism_%02d_%08X",c.slot,model);
        auto old=folder/file;old+=L".dat";auto v2=folder/file;v2+=L".v2.dat";
        auto legacyBak=old;legacyBak+=L".bak";auto second=v2;second+=L".bak";
        auto marker=folder/file;marker+=L".import";
        bool import=false;
        if(fs::exists(v2,ec)||fs::exists(second,ec)||fs::exists(old,ec)||fs::exists(legacyBak,ec)){
            auto mark=readLimited(marker,sizeof(H));H selected=0;
            if(mark.size()==sizeof(H))std::memcpy(&selected,mark.data(),sizeof(H));
            if(!fs::exists(marker,ec)||(mark.size()==sizeof(H)&&selected==id)){
                if(fs::exists(v2,ec)||fs::exists(second,ec)){if(!readOne(v2)&&!readOne(second))return false;}
                else if(!legacy(old)&&!legacy(legacyBak))return false;
                import=true;story.sync(data.stock);story.first=data.dependent;
                if(data.dependent)story.lastHuman=0;
                if(!fs::exists(marker,ec)&&!writeAll(marker,&id,sizeof(H),false))return false;
            }
        }
        if(ec)return false;
        story.rng^=model^id^H(GetTickCount64());if(!story.rng)story.rng=1;
        log.write("Carrion v8 slot=%08X | imported=%d | mind=%d | portions=%d",id,int(import),data.mind,data.stock.sum());
        ready=true;ready=save(data);return ready;
    }
    State data{};fs::path location;
    bool ready=false,rescued=false;
    bool legacy(const fs::path& path){
        const auto src=readLimited(path,40);if(src.size()!=40)return false;
        H head{},sum{};std::memcpy(&head,src.data(),4);std::memcpy(&sum,src.data()+36,4);
        if(head!=0x43424131u||sum!=State::checksum(src.data(),36))return false;
        State trial{};std::memcpy(&trial.owner,src.data()+4,4);
        std::memcpy(&trial.profile,src.data()+8,4);
        std::memcpy(&trial.stock,src.data()+12,sizeof(Portions));
        std::memcpy(&trial.satiety,src.data()+28,4);std::memcpy(&trial.dependent,src.data()+32,4);
        trial.sum=trial.check();
        if(!trial.valid(data.owner,int(data.profile)))return false;
        data=trial;return true;
    }
    bool readOne(const fs::path& file){
        std::string s=readLimited(file,sizeof(State));
        if(s.size()!=sizeof(State))return false;
        State trial{};std::memcpy(&trial,s.data(),s.size());
        if(!trial.valid(data.owner,int(data.profile)))return false;
        data=trial;return true;
    }
    bool save(State next){
        if(!ready)return false;
        next.sum=next.check();if(!next.valid(data.owner,int(data.profile)))return false;
        auto temp=location;temp+=L".tmp";auto backup=location;backup+=L".bak";
        if(modern){
            if(!story.valid())return false;
            auto batch=std::make_unique<carrion::Archive>();
            batch->data=next;batch->story=story;batch->token=token;batch->sum=batch->check();
            if(!writeAll(temp,batch.get(),sizeof(*batch),true))return false;
        }else if(!writeAll(temp,&next,sizeof(next),true))return false;
        if(!rescued&&GetFileAttributesW(location.c_str())!=INVALID_FILE_ATTRIBUTES){
            if(modern){
                auto prev=backup;prev+=L".2";auto oldest=backup;oldest+=L".3";
                if(GetFileAttributesW(prev.c_str())!=INVALID_FILE_ATTRIBUTES&&!CopyFileW(prev.c_str(),oldest.c_str(),FALSE))return false;
                if(GetFileAttributesW(backup.c_str())!=INVALID_FILE_ATTRIBUTES&&!CopyFileW(backup.c_str(),prev.c_str(),FALSE))return false;
            }
            if(!CopyFileW(location.c_str(),backup.c_str(),FALSE))return false;
        }
        if(!MoveFileExW(temp.c_str(),location.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))return false;
        data=next;rescued=false;return true;
    }
    bool open(const fs::path& folder,H model,const Options& cfg,Log& log){
        *this={};
        data.owner=model;data.profile=H(cfg.slot);
        if(cfg.mod.live)return openFull(folder,model,cfg,log,carrion::slotToken(cfg.mod));
        wchar_t key[80]{};swprintf_s(key,L"Cannibalism_%02d_%08X.dat",cfg.slot,model);
        const auto old=folder/key;auto oldBak=old;oldBak+=L".bak";
        location=old;location.replace_extension(L".v2.dat");auto bak=location;bak+=L".bak";
        std::error_code ec;
        const bool current=fs::exists(location,ec);if(ec)return false;
        if(current&&readOne(location))return ready=true;
        if(readOne(bak)){rescued=true;log.write("Recovered stock from backup.");return ready=true;}
        if(current||fs::exists(bak,ec)||ec){log.write("Invalid state. Preserving files.");return false;}
        if(fs::exists(old,ec)||fs::exists(oldBak,ec)){
            if(!legacy(old)&&!legacy(oldBak)){log.write("Legacy reserve unreadable. Both files preserved.");return false;}
            log.write("Imported 1.0 reserve once. Original untouched. Portions=%d",data.stock.sum());
        }
        if(ec)return false;
        ready=true;ready=save(data);return ready;
    }
};
