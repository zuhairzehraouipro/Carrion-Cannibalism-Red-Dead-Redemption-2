// Production tool for original regional soundscapes and a set of recurring tunes.
#include <cstdint>
#include <cstdio>
#include <cmath>
#include <random>
#include <algorithm>
#include <filesystem>
#include <vector>
#include <string>
namespace fs=std::filesystem;
constexpr int rate=24000;
constexpr double tau=6.28318530718;
struct Field {
    std::vector<double> data;
    std::mt19937 rng;
    Field(int seconds,unsigned seed):data(size_t(seconds)*rate),rng(seed){}
    double noise(){return 2.*rng()/rng.max()-1.;}
    void chime(double at,double frequency,double time,double amp,double flutter=0.){
        double phase=0;
        for(int i=0;i<int(time*rate)&&i+int(at*rate)<int(data.size());++i){
            double t=double(i)/rate,progress=t/time;
            phase+=tau*frequency*(1.+flutter*std::sin(12*t))/rate;
            double env=std::min(1.,t*85)*std::exp(-5.3*progress);
            data[int(at*rate)+i]+=amp*env*(std::sin(phase)+.41*std::sin(2.013*phase)+.09*std::sin(4.12*phase));
        }
    }
    void air(int town,int phase){
        const bool station=town>=15||town==7||town==10;
        const bool marsh=town==14||town==13||town==12||town==3;
        const bool dry=town==8||town==9||town==11||town==18;
        double bass=0.,drift=0.,breeze=0.,insect=0.,throat=0.;
        double f=43.+double((town*17)%40),scale=phase==3?.6:.36;
        for(size_t i=0;i<data.size();++i){
            double t=double(i)/rate,w=noise();
            bass=.988*bass+.012*w;breeze=.843*breeze+.157*w;drift=.997*drift+.003*bass;
            double gust=.61+.21*std::sin(.67*t+town)+.18*std::cos(t*1.52+phase);
            double y=gust*(.8*bass+.68*drift+.041*breeze);
            if(marsh||phase==1){
                double pulse=std::max(0.,std::sin(22*t+5*std::sin(.43*t)));
                insect+=tau*(3040+23*town+45*std::sin(3*t))/rate;
                y+=.016*std::sin(insect)*pulse*pulse*std::max(.0,std::cos(2.93*t+town));
            }
            if(dry)y+=.045*(breeze-bass)*std::pow(gust,3.);
            if(station)y+=.062*breeze*std::pow(.5+.5*std::cos(9*t+2*std::sin(.43*t)),6.);
            if(phase>=2||station){
                throat+=tau*(f+.65*std::sin(t*.72))/rate;
                y+=scale*(.052*std::sin(throat)+.046*std::sin(throat*1.493)+.032*std::sin(throat*2.013))*(.8+.2*std::sin(.46*t));
            }
            data[i]=y;
        }
        double offset=2.+.74*noise();
        if(phase==0){
            for(int j=0;j<3;++j)chime(offset+j*4.1,f*(station?5.:9.),station?2.1:1.04,.061,.006);
        }else if(phase==1){
            chime(offset+2.6,323+town*4.,1.35,.067,.017);
            chime(offset+3.1,296+town*4.,1.2,.045,.02);
            chime(offset+9.1,308+town*4.,1.6,.044,.014);
        }else if(phase==2){
            for(int j=0;j<17;++j){
                double p=offset+.62*j+noise()*.037;
                chime(p,85+f*.42,.23,.095+.02*noise());chime(p+.047,170+noise()*32,.18,.048);
            }
        }else{
            for(int j=0;j<3;++j){double p=offset+4.96*j;
                chime(p,f*2.1,4.23,.103);chime(p,f*3.13,3.8,.046);chime(p,f*4.24,2.4,.039);}
        }
    }
    void melody(int k,int timbre){
        // Eight hand-written motifs. A formant hum that returns with the same identity.
        constexpr int seq[][9]={{0,3,7,5,3,2,0,-2,0},{5,3,2,0,3,7,5,2,0},{0,7,5,2,3,0,-2,-5,0},
          {0,-2,3,5,7,8,7,3,2},{7,3,5,0,2,3,5,2,0},{3,0,-2,-5,0,2,0,3,0},{5,7,10,7,8,5,0,-2,0},{0,0,2,3,-2,0,5,3,0}};
        constexpr double span[]={.8,.45,.83,.49,1.12,.44,.74,.46,1.39};
        double phase=0.,last=0.,p=.3;
        for(int j=0;j<9;++j){
            double f=(timbre?202.:132.)*std::pow(2.,(seq[k][j]+k%3)/12.),len=span[j];
            if(!last)last=f;
            for(int i=0;i<int(len*rate);++i){
                double t=double(i)/rate;
                double hz=f+(last-f)*std::exp(-t*27)+1.5*std::sin(tau*5.35*t)+.47*noise();
                phase+=tau*hz/rate;
                double env=(1.-std::exp(-t*30))*std::min(1.,(len-t)*13)*(.86+.1*std::sin(8*t));
                data[int(p*rate)+i]+=env*(.53*std::sin(phase)+.28*std::sin(phase*2)+.133*std::sin(phase*3)+
                    .049*std::sin(phase*4)+.036*std::sin(phase*6)+.012*noise());
            }
            last=f;p+=len+(j==4?.31:.03);
        }
    }
    void save(fs::path p,double ceiling){
        double max=0.;for(size_t i=0;i<data.size();++i){
            if(i>1693)data[i]+=.087*data[i-1693];
            if(i>4481)data[i]+=.054*data[i-4481];
            max=std::max(max,std::abs(data[i]));
        }
        FILE* file{};if(fopen_s(&file,p.string().c_str(),"wb")||!file||max<.01)std::exit(2);
        auto put=[&](uint32_t val,size_t size=4){std::fwrite(&val,size,1,file);};
        auto label=[&](const char* text){std::fwrite(text,1,4,file);};
        label("RIFF");put(36+uint32_t(data.size()*2));label("WAVE");label("fmt ");put(16);put(1,2);put(1,2);
        put(rate);put(rate*2);put(2,2);put(16,2);label("data");put(uint32_t(data.size()*2));
        for(size_t i=0;i<data.size();++i){
            double window=std::min(1.,double(std::min(i,data.size()-1-i))/(.65*rate));
            auto v=int16_t(data[i]/max*ceiling*window);
            std::fwrite(&v,2,1,file);
        }
        std::fclose(file);
    }
};
int main(){
    fs::path out="../RDR2/lml/Cannibalism/field";fs::create_directories(out);
    for(int i=0;i<76;++i){Field a(17,24837u+unsigned(i));a.air(i/4,i%4);a.save(out/("land"+std::to_string(i)+".wav"),14700.);}
    for(int i=0;i<16;++i){Field a(8,6542u+unsigned(i));a.melody(i%8,i/8);a.save(out/("air"+std::to_string(i)+".wav"),19300.);}
    std::puts("76 soundscapes and 16 original hums");
}
