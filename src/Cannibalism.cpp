#include "Session.hpp"
namespace {
HMODULE self{};
Session session{};
void run(){
    try{
        wchar_t module[MAX_PATH]{};
        DWORD len=GetModuleFileNameW(self,module,MAX_PATH);
        if(len&&len<MAX_PATH)session.init(fs::path(module).parent_path());
        else session.cfg.enabled=false;
    }catch(...){session.cfg.enabled=false;}
    for(;;){
        DWORD id{};auto window=GetForegroundWindow();if(window)GetWindowThreadProcessId(window,&id);
        const bool front=id==GetCurrentProcessId();
        try{session.frame(GetTickCount64(),front,front?Controls::read(session.cfg,session.keys.open||session.system.pages.mode!=carrion::Pages::Closed):Controls{});}
        catch(...){
            session.cfg.enabled=false;session.pause();
            session.log.write("Unexpected C++ error. Script suspended until restart.");
        }
        scriptWait(DWORD(session.delay));
    }
}
}
BOOL WINAPI DllMain(HMODULE h,DWORD reason,LPVOID){
    if(reason==DLL_PROCESS_ATTACH){self=h;scriptRegister(h,run);}
    if(reason==DLL_PROCESS_DETACH)scriptUnregister(h);
    return TRUE;
}
