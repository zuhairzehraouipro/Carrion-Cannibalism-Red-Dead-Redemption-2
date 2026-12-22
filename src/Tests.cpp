#define TESTING
#include "Session.hpp"
#include <cassert>
#include <map>
#include <set>
#include <iostream>

namespace replay {
    U op{},args[32]{},out[4]{};int nargs{},calls{};
    constexpr int hero=101,body=102,eye=103;
    int pin{},unpin{};std::set<int> mapPins;int generated{},mapNameCalls{};bool newMap=false;
    H causeTime=500,extraModel{},extraPose{},usingItem{}; int attacks{},followed{};
    H heroModel=hash("player_zero");
    int core[]={70,60,55};
    bool available=true,child{},living{},animal{},protectedNpc{},rider{},combat{},watch{},mask{},crouching{},blade{},fire{},
        held{},cycle{},mission{},online{},water{},paused{},failedAdd{},activeFx{},arriveEarly{},sleepy{};
    int hunters{},removed{},armedHunters{};bool simulateHunt{},nearSpawn{},cinematic{};
    int created{},disposed{},alerts{},registered{},deleted{},applied{},wash{},aged{},scenarios{},status{},unmasked{};
    float offset=1,npcOffset=0;
    Vec site{-289,0,791,0,1,0};
    std::map<H,int> goods{};
    std::set<int> prompt{};
    U globals[2]{};
    int shots{},limbHit{},lost{},bloodPools{},propCount{},detached{},moves{},drops{},maps{},clipLoads{};
    bool stream{},asset{},canDetach{};
    H objectModel{};
    bool satchelInMemory{},satchelOnDisk{},customInMemory{};
    int releases{},requests{},toastCount{},helpCount{},rawDraws{};
    H textureHash{},imageHash{};
    std::string toastLabel;
    U* slot(int id){return id==11170?&globals[0]:id==7898?&globals[1]:nullptr;}
}
void nativeInit(U id){replay::op=id;replay::nargs=0;++replay::calls;}
void nativePush64(U u){assert(replay::nargs<int(std::size(replay::args)));replay::args[replay::nargs++]=u;}
U* nativeCall(){
    using namespace replay;
    std::fill(std::begin(out),std::end(out),0);
    const int who=int(args[0]);
    auto answer=[](U x)->U*{out[0]=x;return out;};
    switch(op){
    case 0x554D9D53F696D002:if(newMap){assert(nargs==4&&mapPins.size()<6);int h=4000+(++generated);mapPins.insert(h);return answer(h);}assert(nargs==4&&!pin);pin=329;return answer(pin);
    case 0xCD82FA174080B3B1:return answer(mapPins.count(who)||(who&&who==pin));
    case 0x9CB1A1623062F402:if(mapPins.count(who)){assert(args[1]&&nargs==2);++mapNameCalls;}break;
    case 0x74F74D3207ED525C:if(mapPins.count(who)){assert(nargs==3&&args[1]);break;}assert(who==pin&&H(args[1])==0xf4f30880u);break;
    case 0xF2C3C9DA47AAA54A:if(mapPins.erase(int(*reinterpret_cast<U*>(args[0]))))break;assert(*reinterpret_cast<U*>(args[0])==U(pin));pin=0;++unpin;break;
    case 0xEC7E480FF8BD0BED:return answer(who==hero&&usingItem!=0);
    case 0x804425C4BBD00883:return answer(usingItem);
    case 0x57AB4A3080F85143:return answer(who==eye&&extraPose!=0);
    case 0x2D0571BB55879DA2:return answer(extraPose);
    case 0xF166E48407BAC484:++attacks;break;
    case 0x6A071245EB0D1882:if(who==eye)++followed;break;
    case 0xBF7C780731AADBF8:return answer(cinematic);
    case 0xC3F09DE9D6D17DDA:return answer(simulateHunt);
    case 0x1899F328B0E12848:{Vec spot=site;spot.y-=44;std::memcpy(out,&spot,sizeof(spot));return out;}
    case 0xB61C8E878A4199CA:{Vec spot=site;spot.y-=44;std::memcpy(reinterpret_cast<void*>(args[4]),&spot,sizeof(spot));nearSpawn=true;return answer(1);}
    case 0xD49F9B0955C367DE:assert(nargs==9&&simulateHunt&&H(args[0])==carrion::Posse::hunter);return answer(900+U(++hunters));
    case 0x5E3BDDBCB83F3D84:assert(who>=901&&who<=902&&nargs==13);++armedHunters;break;
    case 0xCC0EF140F99365C5:assert(*reinterpret_cast<U*>(args[0])>=901&&*reinterpret_cast<U*>(args[0])<=902);++removed;break;
    case 0xD83C2B94E7508980:return answer(online);
    case 0x535384D6067BA42E:return answer(paused);
    case 0xB15CD1CF58771DE1:return answer(mission);
    case 0x8660EA714834E412:
    case 0x37F9A426FBCF4AF2:case 0xBFFB35986CAAE58C:case 0x7964097FCE4C244B:
    case 0xA0BC8FAED8CFEB3C:case 0x01FEE67DB37F59B2:case 0xD30765D153EF5C76:
    case 0xFCDFF7B72D23A1AC:case 0xD71649DB0A545AA3:case 0x13D234A2A3F66E63:return answer(1);
    case 0x096275889B8E0EE0:return answer(hero);
    case 0xD42BD6EB2E0F1677:case 0xCF8176912DDA4EA5:
        return answer((who>=901&&who<=902&&simulateHunt)||who==hero||(who==body&&available)||(who==eye&&watch)||(who==770&&asset));
    case 0x7D5B1F88E7504BBA:return answer(who==body&&!living);
    case 0xDA76A9F39210D365:
        if(who==eye&&extraModel)return answer(extraModel);
        if(who==770)return answer(objectModel);
        if(who>=901&&who<=902&&simulateHunt)return answer(carrion::Posse::hunter);
        return answer(who==hero?heroModel:hash("a_m_m_valtownfolk_01"));
    case 0x17C07FC640E86B4E:{
        Vec v=site;
        if(who==body)v.x+=offset;
        if(args[1]==21030)v.y+=.61f;
        for(int i=0;i<4;i++)for(int j=0;j<2;j++)if(args[1]==U(pose::bones[i][j])){
            v.y-=.40f+float(j)*.34f;
        }
        std::memcpy(out,&v,sizeof(v));return out;
    }
    case 0x537F44CB0D7F150D:case 0x392C8D8E07B70EFC:case 0x1283B8B89DD5D1B6:
    case 0x27FF6FE8009B40CA:return answer(stream);
    case 0xEA47FE3719165B94:assert(nargs==13&&who==hero&&args[5]<4500);++moves;break;
    case 0xFA28FE3A6246FC30:++maps;break;
    case 0x4AD96EF928BD4F9A:--maps;break;
    case 0xA862A2AD321F94B4:++clipLoads;break;
    case 0x4763145053A33D46:--clipLoads;break;
    case 0x9A294B2138ABB884:
        assert(!asset&&!args[4]);asset=true;objectModel=H(who);++propCount;return answer(770);
    case 0x0A27A546A375FDEF:return answer(who==770&&asset);
    case 0x6B9BBD38AB0796DF:assert(who==770&&args[1]==hero&&nargs==17);++detached;break;
    case 0x931914268722C263:assert(*reinterpret_cast<U*>(args[0])==770&&asset);asset=false;++drops;break;
    case 0x867654CBC7606F2C:assert(nargs==14&&!args[9]&&!args[10]&&args[11]&&available&&!living);
        ++shots;if(canDetach)lost=limbHit;break;
    case 0xBA208A8D6399A3AC:return answer(lost&&int(args[1])==lost);
    case 0xDFCE8CE9F3EBE93F:assert(who==body);++bloodPools;break;
    case 0xA86D5F069399F44D:{
        Vec v=site;if(who==body)v.x+=offset;if(who==eye)v.x+=npcOffset;std::memcpy(out,&v,sizeof(v));return out;
    }
    case 0x137772000DAF42C5:return answer(child&&who==body);
    case 0x138190F64DB4BBD1:return answer((who>=901&&who<=902&&simulateHunt)||(protectedNpc&&who==body));
    case 0xB980061DA992779D:return answer(!animal||who!=body);
    case 0x4F67E8ECA7D3F667:return answer(causeTime+1000);
    case 0x1E98817B311AE98A:return answer(causeTime);
    case 0x460BC76A0E10655E:return answer(rider);
    case 0x4859F1FC66A6278E:return answer(combat);
    case 0x7C2AC9CA66575FBF:return answer(crouching);
    case 0xB655DB7582AEC805:return answer(sleepy);
    case 0x3A87E44BB9A01D54:*reinterpret_cast<U*>(args[1])=blade?hash("weapon_melee_knife"):0;return answer(1);
    case 0xBFA48E2FF417213F:return answer(fire);
    case 0xA622E66EEE92A08D:return answer(mask);
    case 0xCCB97B51893C662F:return answer(hash("masks"));
    case 0xF60386770878A98F:++alerts;unmasked=int(args[4]);assert(H(args[1])==0x4E5F23F2u);break;
    case 0xA1AF16083320065A:++created;return answer(4);
    case 0x59B57C4B06531E1E:case 0x55F2E375AC6018A9:return answer(nearSpawn?0:3);
    case 0x275A2E2C0FAB7612:return answer(U(hero+who));
    case 0x712BC69F10549B92:nearSpawn=false;++disposed;break;
    case 0xDDE5C125AC446723:return answer(water);
    case 0x674B90BE1115846D:assert(who==body);++aged;break;
    case 0x46DF918788CB093F:++applied;break;
    case 0x8FE22675A5A45817:assert(who==hero);++wash;break;
    case 0x524B54361229154F:assert(args[2]<=10000);++scenarios;break;
    case 0x36731AC041289BB1:return answer(U(core[args[1]]));
    case 0xC6258F41D86676E0:core[args[1]]=int(args[2]);break;
    case 0xFB6E111908502871:++status;break;
    case 0x3FC4C027FD0936F4:--status;break;
    case 0x4A123E85D7C4CA0B:return answer(activeFx);
    case 0x3A9A281FF71249E9:activeFx=true;break;
    case 0xB4FD7446BAB2F394:activeFx=false;break;
    case 0xFA925AC00EB830B9:return answer(args[2]);
    case 0x7332461FC59EB7EC:return answer(satchelOnDisk&&std::strcmp(reinterpret_cast<const char*>(args[0]),"satchel_textures")==0);
    case 0x54D6900929CCF162:return answer(std::strcmp(reinterpret_cast<const char*>(args[0]),"satchel_textures")==0?satchelInMemory:customInMemory);
    case 0xC1BA29DF5631B0F8:++requests;break;
    case 0x4ACA10A91F66F1E2:++releases;break;
    case 0x049D5C615BD38BAD:++helpCount;break;
    case 0x26E87218390E6729:{
        const auto info=reinterpret_cast<const U*>(args[1]);
        toastLabel=reinterpret_cast<const char*>(info[1]);
        textureHash=H(info[4]);imageHash=H(info[5]);++toastCount;break;
    }
    case 0xC9884ECADE94CB34:
        if(std::strcmp(reinterpret_cast<const char*>(args[0]),"satchel_textures")==0){
            if(std::strcmp(reinterpret_cast<const char*>(args[1]),"PROVISION_PANTHER_EYE")==0||std::strcmp(reinterpret_cast<const char*>(args[1]),"GENERIC_ANIMAL_HEART")==0)break;
            assert(std::strcmp(reinterpret_cast<const char*>(args[1]),"PROVISION_MEAT_BIG_GAME")==0);
            ++rawDraws;
        }
        break;
    case 0x04F97DE45A519419:prompt.insert(++registered);return answer(U(registered));
    case 0x347469FBDD1589A9:return answer(prompt.count(who));
    case 0x00EDE88D4D13CF59:assert(prompt.erase(who)==1);++deleted;break;
    case 0xE0F65F0640EF0617:return answer(held);
    case 0xC92AC953F0A982AE:return answer(cycle);
    case 0xF3A21BCD95725A4A:return answer(arriveEarly);
    case 0xE136DCA28C4A48BA:return answer(1899);
    case 0xDF2FD796C54480A5:return answer(1);
    case 0x6D5D51B188333FD1:case 0x780C5B9AE2819807:case 0x886DFD3E185C8A89:case 0xB881CA836CC4B6D4:return answer(1);
    case 0xE787F05DFC977BDE:return answer(U(goods[H(args[1])]));
    case 0xE80E50BEE276A54A:return answer(5);
    case 0xB4158C8C9A3B5DCE:
        if(!goods[H(args[1])])return answer(0);
        --goods[H(args[1])];return answer(1);
    case 0xCB5D11F9508A928D:
        if(failedAdd&&args[3]==food[Mint])return answer(0);
        goods[H(args[3])]+=int(args[5]);return answer(1);
    }
    return out;
}
static void verifyFiles(const fs::path& dir,Options& cfg,Log& log){
    const auto assets=fs::absolute("../RDR2/lml/Cannibalism");
    cfg.read(fs::absolute("../RDR2/Cannibalism.ini"));
    assert(cfg.enabled&&!cfg.catalog&&cfg.action==0x84543902u&&cfg.next==0xE3BF959Bu);
    assert(cfg.mod.live&&cfg.knife&&!cfg.stealth&&cfg.limit==20&&cfg.portion==2&&cfg.start==15&&!cfg.story&&cfg.openKey==VK_F3);
    Lang fr,en;
    assert(fr.load(assets/L"languages","fr",log)&&en.load(assets/L"languages","en",log));
    assert(std::string(fr[Key::Harvest])=="Prélever la chair"&&std::string(en[Key::Harvest])=="Harvest flesh");
    assert(fr.format(Key::Reserve,2,35).find("35 %")!=std::string::npos);
    fs::copy_file(assets/"languages/en.dat",dir/"en.dat");
    std::ofstream(dir/"fr.dat")<<"Harvest=Tester\nReserve=%n%d\n";
    assert(fr.load(dir,"fr",log)&&std::string(fr[Key::Harvest])=="Tester");
    assert(fr.format(Key::Reserve,1,45)==en.format(Key::Reserve,1,45));
    std::ofstream(dir/"test.ini")<<"[Harvesting]\nCarryLimit=9999\nMaxDistanceMeters=nan\n[General]\nProfileSlot=3\n";
    Options bad;bad.read(fs::absolute(dir/"test.ini"));assert(bad.limit==20&&bad.distance==2&&bad.slot==3);
    assert(Catalog::safeSource(cfg.source)&&!Catalog::safeSource(L"../catalog_sp.ymt"));
    assert(Catalog::build(dir,cfg,log)==Catalog::Status::Off);
    auto add=readLimited(assets/"catalog/items.xml",48000);
    std::string fixture="<ItemDatabaseParser><catalog><type>singleplayer</type><items>"
        "<item><key>PROVISION_BIG_GAME_MEAT</key></item><item><key>CONSUMABLE_HERB_GINSENG</key></item>"
        "<item><key>CONSUMABLE_HERB_WILD_MINT</key></item></items></catalog></ItemDatabaseParser>";
    auto invalid=fixture;
    assert(!Catalog::extend(invalid,"<items/>")&&fixture==invalid);
    assert(Catalog::extend(fixture,add)&&!Catalog::extend(fixture,add));
    auto oldTemplate=add,oldFixture=invalid;
    const std::string onDisk="<id>PROVISION_MEAT_BIG_GAME</id><dict>satchel_textures</dict>";
    auto pos=oldTemplate.find(onDisk);assert(pos!=oldTemplate.npos);
    oldTemplate.replace(pos,onDisk.size(),"<id>cba_raw</id><dict>cba_provisions</dict>");
    assert(Catalog::extend(oldFixture,oldTemplate)&&oldFixture==fixture);
    wchar_t file[512]{};
    if(GetEnvironmentVariableW(L"CBA_TEST_XML",file,512)&&*file){
        auto xml=readLimited(file,72*1024*1024);
        assert(Catalog::extend(xml,add)&&!Catalog::extend(xml,add));
        assert(writeAll("test-catalog.xml",xml.data(),xml.size(),true));
        std::puts("OK extension on external catalog copy");
    }
    Options opt=cfg;opt.catalog=true;
    fs::create_directories((dir/opt.source).parent_path());
    fs::create_directories(dir/"Cannibalism"/"catalog");
    for(auto leaf:{"extension.template","items.xml"})fs::copy_file(assets/"catalog"/leaf,dir/"Cannibalism"/"catalog"/leaf);
    assert(Catalog::build(dir,opt,log)==Catalog::Status::Missing);
    std::ofstream(dir/opt.source)<<invalid;
    assert(Catalog::build(dir,opt,log)==Catalog::Status::Created);
    assert(Catalog::build(dir,opt,log)==Catalog::Status::Exists);
    assert(readLimited(dir/opt.source,4096)==invalid&&readLimited(dir/"Cannibalism_Catalogue/catalog_sp.ymt",48000)==fixture);
    std::puts("OK UTF-8, fallback, unsafe formats rejected, bounds, catalog opt-in, no overwrite");
}
static void stock(const fs::path& dir,Options cfg,Log& log){
    using namespace replay;
    Inventory b;H m=hash("player_three");assert(b.file.open(dir,m,cfg,log));b.init(hero,cfg,log);
    assert(!b.native&&!b.file.data.dependent);
    cfg.limit=3;assert(b.harvest(cfg)==2&&b.harvest(cfg)==1&&b.harvest(cfg)==0);
    assert(b.cook(Act::WithMint,cfg,log)==Key::NoMint&&b.cook(Act::WithRoot,cfg,log)==Key::NoRoot);
    goods[herbMint]=1;goods[roots[0]]=1;
    assert(b.cook(Act::Roast,cfg,log)==Key::Ready&&b.cook(Act::WithMint,cfg,log)==Key::Ready);
    assert(b.cook(Act::WithRoot,cfg,log)==Key::Ready&&goods[herbMint]==0&&goods[roots[0]]==0);
    assert(b.list().sum()==3&&b.eat(Root,cfg,log)&&b.file.data.dependent);
    assert(!b.eat(Root,cfg,log)&&b.list().sum()==2);
    Storage copy;assert(copy.open(dir,m,cfg,log)&&copy.data.stock.sum()==2);
    std::ofstream(copy.location)<<"damaged";
    assert(copy.open(dir,m,cfg,log)&&copy.rescued&&copy.data.stock.sum()==3);
    assert(copy.save(copy.data)&&!copy.rescued);
    cfg.slot=2;assert(copy.open(dir,m,cfg,log)&&!copy.data.stock.sum());
    std::ofstream(copy.location)<<"invalid";assert(!copy.open(dir,m,cfg,log)&&!copy.ready);
    cfg.catalog=true;b.init(hero,cfg,log);assert(b.native&&b.harvest(cfg)==2);
    goods[herbMint]=1;failedAdd=true;
    assert(b.cook(Act::WithMint,cfg,log)==Key::InventoryError&&goods[herbMint]==1&&b.list().qty[Raw]==2);
    failedAdd=false;assert(b.cook(Act::WithMint,cfg,log)==Key::Ready&&goods[herbMint]==0);
    assert(b.eat(Mint,cfg,log)&&b.list().sum()==1);
    std::puts("OK capacity, 3 recipes, consumption, separate profiles, backup rescue, damaged data and rollback");
}
static void actions(const fs::path& dir,Options cfg,Log& log){
    using namespace replay;
    Session s;s.cfg=cfg;s.base=dir;
    assert(s.lang.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log));
    const auto startCalls=calls;
    s.frame(2,true);s.frame(44999,true);assert(calls==startCalls);
    online=true;s.frame(46000,true);assert(calls==startCalls+1);online=false;
    s.frame(47000,true);arriveEarly=true;s.frame(50000,true);assert(prompt.empty());arriveEarly=false;
    s.frame(50500,true);assert(s.menu.body.p==body&&prompt.size()==2&&s.menu.n==7);
    rider=true;s.frame(50600,true);assert(prompt.empty());rider=false;
    for(auto flag:{&child,&animal,&living,&protectedNpc,&combat,&watch}){
        *flag=true;s.frame(s.nextScan+52000,true);*flag=false;assert(prompt.empty());
    }
    watch=true;sleepy=true;assert(!seen(site,hero,cfg));sleepy=false;
    assert(seen(site,hero,cfg));crouching=true;
    assert(gate(true,true,false,cfg)==Key::Watched&&gate(true,false,true,cfg)==Key::Watched);
    blade=true;mask=true;s.nextScan=0;
    U now=600000;
    auto frame=[&](U ms=400){now+=ms;s.frame(now,true);};
    frame();assert(s.selected==Act::Harvest);held=true;frame();held=false;assert(prompt.empty());
    frame();offset=3;frame();offset=1;assert(!s.bag.list().sum()&&!s.evidence.dirty);
    frame(1000);held=true;frame();held=false;frame();
    mission=true;frame();mission=false;frame();frame(2500);assert(!s.bag.list().sum());
    held=true;frame();held=false;frame();frame(2300);
    assert(s.bag.list().sum()==2&&s.evidence.dirty&&applied==7&&alerts==1&&!unmasked&&scenarios==3);
    assert(s.evidence.taken(Body::identify(body))&&s.evidence.closest(hero,site,cfg).p==body);
    water=true;frame(800);frame(2400);assert(wash==1);water=false;
    s.evidence.tick(hero,s.minute+55,now+6000,cfg);assert(aged==1);
    causeTime+=1;assert(!s.evidence.taken(Body::identify(body)));available=false;watch=false;
    fire=true;s.nextScan=0;frame();assert(s.selected==Act::Roast);
    cycle=true;frame();cycle=false;frame();assert(s.selected==Act::WithMint);
    held=true;frame();held=false;assert(s.bag.list().qty[Raw]==2);
    frame(1000);held=true;frame();held=false;frame();fire=false;frame(2100);
    assert(s.bag.list().qty[Raw]==2&&!s.bag.list().qty[Plain]);
    fire=true;frame(1000);held=true;frame();held=false;frame();frame(2100);assert(s.bag.list().qty[Plain]==1);
    fire=false;frame(1000);assert(s.selected==Act::EatPlain);
    held=true;frame();held=false;frame();frame(2250);assert(s.bag.list().sum()==1&&s.bag.file.data.dependent&&s.bag.file.data.mind==95);
    assert(core[0]==100&&core[1]==100&&core[2]==100&&activeFx);
    paused=true;frame();paused=false;assert(!activeFx&&prompt.empty()&&status==0);
    assert(created==disposed&&deleted==registered);
    Menu all;all.build({{1,1,1,1}},true,true,cfg);
    assert(all.n==7&&all.entries[0].a==Act::Roast&&all.entries[6].a==Act::EatRaw);
    assert(s.needs.tick(hero,site,now,1000,s.bag.file,cfg)==Key::Total);
    s.needs.tick(hero,site,now,1060,s.bag.file,cfg);assert(s.bag.file.data.satiety==96);
    s.needs.tick(hero,{},now,1120,s.bag.file,cfg);assert(s.bag.file.data.satiety==91);
    s.needs.tick(hero,{},now,5100,s.bag.file,cfg);assert(s.bag.file.data.satiety==91);
    assert(s.needs.tick(hero,{},now,6300,s.bag.file,cfg)==Key::Dry&&core[0]==97&&core[1]==95&&status==1);
    s.needs.fx.tick(now+5000);assert(status==0&&!activeFx);
    s.needs.meal(hero,Raw,now+5100,6310,cfg);assert(core[2]==88&&status==1);s.needs.pause();
    s.react({},body,true);assert(alerts==1);mask=false;s.react(site,body,true);assert(alerts==2&&unmasked);
    Honor test;test.global=slot;assert(test.apply(15)==15);globals[0]=H(-239);assert(test.apply(15)==1);
    globals[0]=800;assert(test.apply(10)==0);globals[1]=64;globals[0]=H(-310);assert(test.apply(30)==10);
    std::puts("OK full replay: warmup, online, mounted, missions, preheld controls, harvest cancellation, NPC exclusions,");
    std::puts("witness and mask, duplicate protection, cleanup, aging, fire, switching, meals, cores, craving and FX");
}
#include "ExtraTests.hpp"
static void checkRawIcon(const Options& cfg,Log& log){
    using namespace replay;
    Feed f;Lang fr;
    assert(fr.load(fs::absolute("../RDR2/lml/Cannibalism/languages"),"fr",log));
    std::string title=fr.format(Key::Collected,fr[Key::Raw],2);
    const int baseHelp=helpCount;
    satchelInMemory=true;f.poll(100,cfg);assert(!f.ready&&f.satchel.ready);
    f.message(title,Raw);
    assert(toastCount==1&&textureHash==hash("satchel_textures")&&imageHash==hash("provision_meat_big_game"));
    assert(toastLabel.find("Chair humaine crue")!=std::string::npos&&toastLabel.find("+2")!=std::string::npos);
    gauge::Meter g;Menu menu;State st;Shortcut key{};key.open=true;Portions stock{{2,0,0,0}};
    menu.build(stock,false,true,cfg);
    assert(g.draw(200,cfg,st,fr,f,menu,Act::EatRaw,stock,key,false)&&rawDraws==1);
    f.release();assert(!releases&&!requests);
    satchelInMemory=false;satchelOnDisk=true;customInMemory=true;
    f.poll(300,cfg);f.message(title,Raw);
    assert(requests==1&&toastCount==1&&helpCount==baseHelp+1);
    f.message("Test",Plain);assert(textureHash==hash("inventory_items")&&imageHash==hash("consumable_meat_tender_pork_cooked"));
    satchelInMemory=true;f.poll(620,cfg);f.message(title,Raw);
    assert(toastCount==3&&imageHash==hash("provision_meat_big_game"));
    f.release();assert(releases==1);
    Options disabled=cfg;disabled.icons=false;f.poll(1000,disabled);f.message(title,Raw);
    assert(toastCount==3&&helpCount==baseHelp+2);
    std::puts("OK native meat icons, French quantity, pack, legacy catalog, delayed load, text fallback");
}
#include "CarrionTests.hpp"
#include "SocialTests.hpp"
#include "AftermathTests.hpp"
#include "ContinuityTests.hpp"
#include "DispatchTests.hpp"
#include "VolumeTests.hpp"
int main(int argc,char** argv){
    std::setvbuf(stdout,nullptr,_IONBF,0);
    auto dir=fs::absolute("test-"+std::to_string(GetCurrentProcessId())+"-"+std::to_string(GetTickCount64()));
    assert(fs::create_directory(dir));Options cfg;Log log{};
    verifyFiles(dir,cfg,log);auto modern=cfg;cfg.mod.live=0;cfg.breakHours=6;cfg.restore=3;cfg.calm=12;cfg.stealth=true;cfg.knife=false;cfg.start=45;cfg.openKey=VK_F9;stock(dir,cfg,log);actions(dir,cfg,log);
    importAndCamp(dir,cfg,log);bodyActions(dir,cfg,log);
    checkRawIcon(cfg,log);
    auto modern5=modern;modern.mod.vMap=0;(void)modern5;
    migrationV3(dir,modern,log);simulation(modern);playCarrion(dir,modern,log);testSocial(dir,modern,log);
    migrationV4(dir,modern,log);caseTests(modern);playCases(dir,modern,log);newFeatures(dir,modern,log);
    upgradeReplay(dir,modern,log,{});
    if(argc==2)upgradeReplay(dir,modern,log,argv[1]);
    streetReplay(dir,modern,log);streetReplay(dir,modern,log,true);
    testVolume(dir,modern5,log);
    std::printf("OK %d simulated calls | %d itemsets and %d prompts released\n",replay::calls,replay::disposed,replay::deleted);
}
