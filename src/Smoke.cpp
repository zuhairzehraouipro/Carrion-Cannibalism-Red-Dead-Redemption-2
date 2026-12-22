#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cassert>
#include <cstring>
using Callback=void(*)();
struct Stats{
    HMODULE handle;
    Callback script;
    unsigned regs,unregs,natives,waits;
    LPVOID host;
};
extern "C" __declspec(dllimport) Stats* getStats();
void WINAPI runOne(void* context){
    static_cast<Stats*>(context)->script();
}
int main(){
    auto* s=getStats();
    s->host=ConvertThreadToFiber(nullptr);
    assert(s->host);
    for(unsigned i=1;i<=30;++i){
        HMODULE mod=LoadLibraryW(L".\\Cannibalism.asi");
        assert(mod&&s->handle==mod&&s->script&&s->regs==i&&!s->natives);
        auto session=GetProcAddress(mod,"CarrionSession3");
        auto events=GetProcAddress(mod,"CarrionFeed3");
        assert(session&&events);
        using Query=unsigned(*)();using Push=int(*)(unsigned,int,int,unsigned,int,unsigned,const wchar_t*);
        Query query{};Push push{};std::memcpy(&query,&session,sizeof(query));std::memcpy(&push,&events,sizeof(push));
        assert(query()==0&&!push(0,0,0,0,0,0,L""));
        auto fiber=CreateFiber(0,runOne,s);
        assert(fiber);
        for(unsigned j=0;j<20;++j)SwitchToFiber(fiber);
        assert(s->waits==20*i&&!s->natives);
        DeleteFiber(fiber);
        assert(FreeLibrary(mod));
        assert(!s->script&&!s->handle&&s->unregs==i);
    }
    assert(ConvertFiberToThread());
    std::puts("OK product DLL: 30 load/register/unregister/unload cycles, 600 startup yields, zero native calls in warmup");
}
