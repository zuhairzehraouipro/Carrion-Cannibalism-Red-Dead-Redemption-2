// Real packaged PCM data, production parser/priority/timing. No audio device needed.
#define TESTING
#define CARRION_WAVE_REPLAY
#include "Frontier.hpp"
#include <cassert>
namespace output {
    U clock=100000;
    int fail{},open{},writes{},closes{};
    MMRESULT start(HWAVEOUT* p,UINT,const WAVEFORMATEX* fmt,DWORD_PTR,DWORD_PTR,DWORD){
        assert(fmt->wFormatTag==1&&(fmt->nChannels==1||fmt->nChannels==2)&&fmt->nSamplesPerSec==24000&&fmt->wBitsPerSample==16);
        if(fail>0){--fail;return MMSYSERR_NODRIVER;}
        *p=reinterpret_cast<HWAVEOUT>(UINT_PTR(++open));return 0;
    }
    MMRESULT run(HWAVEOUT handle,WAVEHDR* h,UINT){
        assert(handle&&h->lpData&&h->dwBufferLength>24000&&h->dwBufferLength<=2000000);
        short peak=0;for(size_t i=0;i<h->dwBufferLength;i+=2){
            short n{};std::memcpy(&n,h->lpData+i,2);peak=std::max(n,peak);
        }
        assert(peak>50);++writes;h->dwFlags=WHDR_INQUEUE;return 0;
    }
    void close(HWAVEOUT h){assert(h);++closes;}
}
#define waveOutOpen output::start
#define waveOutPrepareHeader(...) MMRESULT(0)
#define waveOutWrite output::run
#define waveOutUnprepareHeader(...) ((void)0)
#define waveOutReset(...) ((void)0)
#define waveOutClose output::close
#define PlaySoundW(...) FALSE
#define GetTickCount64() output::clock
#include "Perception.hpp"
int main(){
    using namespace carrion;
    Options c;c.read(fs::absolute("../RDR2/Cannibalism.ini"));Lang l;Inventory bag;Evidence ev;Feed ui;Log log;
    Context x{c,l,bag,ev,ui,log,0,0,{},output::clock};
    Audio voices,words;voices.directory=words.directory=fs::absolute("../RDR2/lml/Cannibalism/sounds");
    auto at=[&](U time){x.now=output::clock=time;voices.pump(x);words.pump(x);};
    assert(voices.line(x,Key::Wh8,true,3)&&voices.stream);
    U end=voices.ends;
    assert(voices.line(x,Key::Wh2,true,1)&&voices.waiting==Key::Wh2&&voices.plays==1);
    assert(words.line(x,Key::VoZPatient,false,2)&&words.stream!=voices.stream);
    at(end+55);assert(voices.plays==2&&voices.waiting==Key::Total);
    at(voices.ends+300);assert(!voices.stream&&voices.waiting==Key::Total);
    output::fail=1;assert(voices.line(x,Key::Wh1,false,1)&&voices.waiting==Key::Wh1);
    at(x.now+600);assert(voices.waiting==Key::Total&&voices.stream);
    output::fail=3;assert(voices.line(x,Key::Wh0,false,1));at(x.now+500);at(x.now+1300);
    assert(voices.waiting==Key::Total&&!voices.stream);
    assert(!voices.play(c,"missing",70,1)&&voices.error==4);
    int count=0;
    for(auto& f:fs::directory_iterator(voices.directory))if(f.path().extension()==".wav"){
        assert(voices.play(c,f.path().stem().string().c_str(),75,1));
        assert(voices.stream&&voices.ends>x.now);++count;voices.stop();
    }
    assert(count==482);c.lang="fr";c.mod.bank=c.mod.stereo=1;
    for(int k=0;k<2432;++k)for(int v=0;v<3;++v){
        assert(voices.take(c,k,v,k%32,84,55,k%2==1));assert(voices.bytes[22]==2);voices.stop();
    }
    c.lang="en";
    for(int k=0;k<2432;++k)for(int v=0;v<3;++v){
        int slot=v==1?1:0,shade=v==2?7:4;
        assert(voices.take(c,k,slot,shade,84,-20,k%2==1));assert(voices.bytes[22]==2);voices.stop();
    }
    assert(voices.take(c,2120,2,4,84,0,false));
    auto english=voices.bytes;voices.stop();
    c.lang="fr";assert(voices.take(c,2120,2,4,84,0,false)&&voices.bytes!=english);voices.stop();
    for(int n=0;n<111;++n){
        auto name=n<76?"#land"+std::to_string(n):n<92?"#air"+std::to_string(n-76):"#sign"+std::to_string(n-92);
        assert(voices.play(c,name.c_str(),50));voices.stop();
    }
    for(int lang=0;lang<2;++lang)for(int v=0;v<3;++v)for(int n=0;n<int(std::size(voiceV));++n){
        std::string clip=std::string("@five/")+(lang?"en/":"")+"v"+std::to_string(v)+"/"+std::to_string(n);
        assert(voices.play(c,clip.c_str(),80,4,3));assert(voices.bytes[22]==2);voices.stop();
    }
    std::puts("OK 444 new bilingual Carrion V IMA files, both languages, stereo PCM, peak and timing");
    std::puts("OK 14592 IMA streams FR + EN decoded and mixed, 111 original soundscapes loaded");
    words.stop();assert(output::open==output::closes);
    std::printf("OK PCM parser, %d files. Queued test -> whisper, driver retry, voice overlap, bounded failure, %d streams released\n",count,output::closes);
}
