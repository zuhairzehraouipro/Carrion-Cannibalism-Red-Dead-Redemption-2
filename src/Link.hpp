#pragma once
#include "Hook.hpp"
#include <atomic>
namespace link3 {
struct Notice{int type{},ped{},delta{};H model{},id{};char name[56]{};};
constexpr int capacity=128;
struct Queue{
    SRWLOCK lock=SRWLOCK_INIT;
    Notice data[capacity]{};int begin{},n{};H epoch{},generation{};
    std::atomic<U> heartbeat{};
    H active(){
        AcquireSRWLockShared(&lock);H id=epoch;ReleaseSRWLockShared(&lock);return id;
    }
    void enable(bool b){
        AcquireSRWLockExclusive(&lock);
        if(!b){begin=n=0;epoch=0;}
        else if(!epoch){if(!++generation)++generation;epoch=generation;}
        ReleaseSRWLockExclusive(&lock);
    }
    bool take(Notice& out){
        AcquireSRWLockExclusive(&lock);bool ok=n!=0;
        if(ok){out=data[begin];begin=(begin+1)%capacity;--n;}ReleaseSRWLockExclusive(&lock);return ok;
    }
    int pass(H session,const Notice& info){
        AcquireSRWLockExclusive(&lock);
        bool ok=epoch&&epoch==session;
        if(ok&&info.type){
            if(n<capacity){data[(begin+n)%capacity]=info;++n;}else ok=false;
        }
        if(ok)heartbeat=GetTickCount64();
        ReleaseSRWLockExclusive(&lock);return ok?1:0;
    }
};
inline Queue queue;
inline bool validText(const wchar_t* v){
    if(!v)return false;
    size_t i=0;
    while(i<55&&v[i]){
        if(v[i]<32||v[i]==L'<'||v[i]==L'>'||v[i]==L'~'||v[i]==L'%'||v[i]==L'&')return false;
        ++i;
    }
    return i>0&&i<55;
}
}
#ifndef TESTING
extern "C" __declspec(dllexport) unsigned CarrionSession3(){return link3::queue.active();}
extern "C" __declspec(dllexport) int CarrionFeed3(H session,int type,int pedHandle,H model,int delta,H id,const wchar_t* name){
    if(type<0||type>6)return 0;
    link3::Notice m{type,pedHandle,std::clamp(delta,-100,100),model,id};
    if(type){
        if(!link3::validText(name)||!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,name,-1,m.name,56,nullptr,nullptr))return 0;
    }
    return link3::queue.pass(session,m);
}
#endif
