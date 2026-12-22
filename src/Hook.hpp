#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iterator>
#include <type_traits>
using U=unsigned long long;
using H=unsigned;
static_assert(sizeof(void*)==8 && sizeof(int)==4 && sizeof(U)==8);
#ifndef TESTING
__declspec(dllimport) void nativeInit(U);
__declspec(dllimport) void nativePush64(U);
__declspec(dllimport) U* nativeCall();
__declspec(dllimport) void scriptWait(unsigned long);
__declspec(dllimport) void scriptRegister(HMODULE,void(*)());
__declspec(dllimport) void scriptUnregister(HMODULE);
#else
void nativeInit(U);
void nativePush64(U);
U* nativeCall();
#endif
template<class T> U pack(T x) {
    static_assert(sizeof(T)<=8 && std::is_trivially_copyable_v<T>);
    U u{}; std::memcpy(&u,&x,sizeof(x)); return u;
}
template<class T=int,class... A> T game(U id,A... args) {
    nativeInit(id);
    (nativePush64(pack(args)),...);
    auto p=nativeCall();
    if constexpr (!std::is_void_v<T>){
        static_assert(std::is_trivially_copyable_v<T> && sizeof(T)<=24);
        T value{};
        if(p)std::memcpy(&value,p,sizeof(T));
        return value;
    }
}
// ScriptHook pads each float component to one 64-bit slot.
struct Vec {float x;int a;float y;int b;float z;int c;};
static_assert(sizeof(Vec)==24);
constexpr float sq(float x){return x*x;}
constexpr H hash(const char* s) {
    H v=0;
    while(*s){v+=*s++;v+=v<<10;v^=v>>6;}
    v+=v<<3;v^=v>>11;return v+(v<<15);
}
static_assert(hash("hats")==0x9925C067);
inline bool ped(int p){return p>0 && game(0xD42BD6EB2E0F1677,p)&&game(0xCF8176912DDA4EA5,p);}
inline bool rendered(int p){return game(0xA0BC8FAED8CFEB3C,p)!=0;}
inline H modelOf(int p){return game<H>(0xDA76A9F39210D365,p);}
inline Vec pos(int p){return game<Vec>(0xA86D5F069399F44D,p,0,1);}
inline float distSq(Vec a,Vec b){return sq(a.x-b.x)+sq(a.y-b.y)+sq(a.z-b.z);}
inline bool finiteVec(Vec v){
    return std::isfinite(v.x)&&std::isfinite(v.y)&&std::isfinite(v.z);
}
