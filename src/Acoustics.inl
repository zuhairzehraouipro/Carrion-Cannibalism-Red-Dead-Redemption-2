// Independent IMA streams reset the predictor for random access. Mono 16k -> 24k.
    static std::string expand(const std::string& input,int timbre){
        static constexpr int steps[]={7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767};
        static constexpr int delta[]={-1,-1,-1,-1,2,4,6,8};
        if(input.size()<3000||input.size()>140000)return {};
        std::vector<short> pcm;pcm.reserve(input.size()*2+1);int state=0,ix=0;
        for(unsigned char pair:input){
            for(int n:{int(pair&15),int(pair>>4)}){
                int s=steps[ix];int diff=(s>>3)+((n&1)?s>>2:0)+((n&2)?s>>1:0)+((n&4)?s:0);
                state=std::clamp(state+((n&8)?-diff:diff),-32768,32767);
                ix=std::clamp(ix+delta[n&7],0,88);pcm.push_back(short(state));
            }
        }
        pcm.push_back(pcm.back());
        int step=2000+((timbre&7)-3)*25;
        int n=int(input.size())*6000/step;
        std::string out(44+2*size_t(n),0);
        std::memcpy(out.data(),"RIFF",4);std::memcpy(out.data()+8,"WAVEfmt ",8);std::memcpy(out.data()+36,"data",4);
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM,1,24000,48000,2,16,0};std::memcpy(out.data()+20,&fmt,16);
        int size=2*n+36;std::memcpy(out.data()+4,&size,4);size-=36;std::memcpy(out.data()+40,&size,4);
        size=16;std::memcpy(out.data()+16,&size,4);
        int last=0,mix=(timbre>>3)&3;
        for(int i=0;i<n;++i){
            int k=i*step/3000,r=(i*step)%3000;
            int v=(pcm[k]*(3000-r)+pcm[k+1]*r)/3000;
            last=(v*(10-mix)+last*mix)/10;
            short sample=short(last*std::min({96,i,n-i})/96);std::memcpy(out.data()+44+i*2,&sample,2);
        }
        return out;
    }
    static void spatial(std::string& data,WAVEFORMATEX& fmt,int side,bool inside){
        auto count=(data.size()-44)/2;
        std::string out(44+count*4,0);std::memcpy(out.data(),data.data(),44);
        auto at=[&](size_t k){short s{};std::memcpy(&s,data.data()+44+k*2,2);return int(s);};
        side=std::clamp(side,-90,90);
        for(int i=0;i<2;++i){
            int offset=std::max(0,i?-side:side);auto delay=size_t(offset/7);
            size_t echo=i?1261:997;
            for(size_t j=delay;j<count;++j){
                int v=at(j-delay)*(100-offset)/100;
                if(inside&&j>=echo)v+=(at(j-echo)*16)/100;
                short sample=short(std::clamp(v,-32768,32767));std::memcpy(out.data()+44+4*j+2*i,&sample,2);
            }
        }
        fmt.nChannels=2;fmt.nBlockAlign=4;fmt.nAvgBytesPerSec=96000;
        std::memcpy(out.data()+20,&fmt,16);DWORD len=DWORD(count)*4+36;
        std::memcpy(out.data()+4,&len,4);len-=36;std::memcpy(out.data()+40,&len,4);
        data.swap(out);
    }
    bool take(const Options& c,int lineId,int voiceId,int timbre,int vol,int side,bool indoor,int level=2){
        if(!c.mod.bank||voiceId<0||voiceId>=3||lineId<0||lineId>=2432)return false;
        // Keep the stored identity (0 male, 1 or 2 female) independent of the selected language.
        // English has two male voices and one female voice. Family and journal use the same timbre seed.
        bool english=c.lang=="en";
        int takeId=english?(voiceId==0?((timbre&1)?2:0):1):voiceId;
        char key[36]{};std::snprintf(key,sizeof(key),english?"@en/v%d/%d":"@v%d/%d",takeId,lineId);
        return play(c,key,vol,level,timbre,side,indoor);
    }
