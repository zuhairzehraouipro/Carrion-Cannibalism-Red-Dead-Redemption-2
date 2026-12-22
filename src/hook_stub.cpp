#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdlib>
using U=unsigned long long;
using Callback=void(*)();
struct Stats{
    HMODULE handle;
    Callback script;
    unsigned regs,unregs,natives,waits;
    LPVOID host;
} st{};
extern "C" __declspec(dllexport) Stats* getStats(){return &st;}
__declspec(dllexport) void nativeInit(U){++st.natives;}
__declspec(dllexport) void nativePush64(U){++st.natives;}
__declspec(dllexport) U* nativeCall(){++st.natives;return nullptr;}
__declspec(dllexport) void scriptWait(unsigned long ms){
    if(ms!=150||!st.host)std::abort();
    ++st.waits;SwitchToFiber(st.host);
}
__declspec(dllexport) void scriptRegister(HMODULE h,Callback cb){
    st.handle=h;st.script=cb;++st.regs;
}
__declspec(dllexport) void scriptUnregister(HMODULE h){
    if(!h||st.handle!=h)std::abort();
    st.handle=nullptr;st.script=nullptr;++st.unregs;
}
