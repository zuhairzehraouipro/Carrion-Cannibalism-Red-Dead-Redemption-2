// Runtime member. Only called for a new key press inside the story-mode guide.
// Validate a complete replacement in temporary storage before changing any live strings.
bool switchLanguage(const Context& x,const fs::path& base){
    bool en=x.c.lang=="fr";
    std::string code=en?"en":"fr";
    auto nextLang=std::make_unique<Lang>();
    auto table=std::make_unique<Frontier>();
    auto fail=[&](const char* reason){
        pages.languageResult=-1;pages.languageUntil=x.now+4800;
        x.log.write("Language | rejected %s, retained %s | %s",code.c_str(),x.c.lang.c_str(),reason);
        return false;
    };
    if(!nextLang->load(lml/L"languages",code,x.log,true))return fail("incomplete or invalid menu");
    if(x.c.mod.bank){
        if(!table->loadLines(lml,en)||!table->hasLine(2431))return fail("incomplete or invalid story bank");
        if(x.c.sound&&x.c.mod.npcAudio){
            const auto directory=lml/L"dialogues"/(en?L"en":L"");
            for(int i=0;i<3;++i){
                std::error_code ec;
                auto voice=directory/("v"+std::to_string(i));
                for(const char* sample:{"0.ima","2080.ima","2120.ima","2431.ima"}){
                    auto n=fs::file_size(voice/sample,ec);
                    if(ec||n<4000||n>250000)return fail("missing speech files");
                }
            }
        }
    }
    // Never discard the diary, conversation flags, companion, cooldowns or health.
    effects.audio.stop();effects.conversation.stop();effects.tune=-1;effects.tuneAt=0;
    pages.listen=false;pages.heardId=-1;
    world.toSpeak=0;world.pendingLine=world.quote=-1;world.answerText.clear();
    world.caption=-1;world.captionEnd=world.talkOpen=0;world.inner=Key::Total;
    world.lines=std::move(table->lines);world.linesEnglish=en;
    x.lang=std::move(*nextLang);x.c.lang=std::move(code);
    // Persist only [Language] Code. No story save or profile is touched.
    auto ini=base/L"Cannibalism.ini";
    auto value=en?L"en":L"fr";std::error_code ec;
    bool ok=fs::is_regular_file(ini,ec)&&!ec&&WritePrivateProfileStringW(L"Language",L"Code",value,ini.c_str())!=0;
    wchar_t result[10]{};
    if(ok)ok=GetPrivateProfileStringW(L"Language",L"Code",L"",result,10,ini.c_str())==2&&!_wcsicmp(result,value);
    pages.languageResult=ok?1:2;pages.languageUntil=x.now+(ok?2300:5200);
    x.log.write("Language | code=%s saved=%d lines=%u",x.c.lang.c_str(),int(ok),unsigned(world.lines?world.lines->size():0));
    return true;
}
