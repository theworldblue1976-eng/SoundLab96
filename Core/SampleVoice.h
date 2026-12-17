#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <filesystem>
#include <stdexcept>
#include <vector>
#include <string>
namespace soundlab96 {
struct Sample {
    unsigned rate=0,channels=0;
    int root=60;
    std::vector<float> pcm;
    size_t frames() const noexcept {return channels?pcm.size()/channels:0;}
};
inline uint32_t le(const std::vector<unsigned char>& b,size_t at,unsigned n){
    if(at>b.size()||n>b.size()-at||n>4)throw std::runtime_error("Truncated WAV");
    uint32_t v=0;for(unsigned i=0;i<n;++i)v|=uint32_t(b[at+i])<<(8*i);return v;
}
inline Sample loadPCM(const std::string& path,int rootNote=60){
    if(rootNote<0||rootNote>127)throw std::invalid_argument("Invalid root note");
    std::ifstream in(std::filesystem::u8path(path),std::ios::binary|std::ios::ate);
    if(!in)throw std::runtime_error("WAV not found");
    auto sz=in.tellg();if(sz<44||sz>64*1024*1024)throw std::runtime_error("Invalid WAV size");
    std::vector<unsigned char> b(static_cast<size_t>(sz));
    in.seekg(0);if(!in.read(reinterpret_cast<char*>(b.data()),sz))throw std::runtime_error("WAV read failed");
    if(le(b,0,4)!=0x46464952||le(b,8,4)!=0x45564157)throw std::runtime_error("Not RIFF WAVE");
    size_t limit=8+size_t(le(b,4,4));if(limit>b.size()||limit<12)throw std::runtime_error("Invalid RIFF length");
    unsigned fmt=0,channels=0,rate=0,bits=0,align=0;size_t data=0,bytes=0;
    for(size_t p=12;p+8<=limit;){
        uint32_t id=le(b,p,4),n=le(b,p+4,4);size_t start=p+8;
        if(n>limit-start)throw std::runtime_error("Invalid WAV chunk");
        if(id==0x20746d66&&n>=16){fmt=le(b,start,2);channels=le(b,start+2,2);rate=le(b,start+4,4);align=le(b,start+12,2);bits=le(b,start+14,2);}
        if(id==0x61746164&&!data){data=start;bytes=n;}
        p=start+n+(n&1u);
    }
    if(fmt!=1||(channels!=1&&channels!=2)||rate<8000||rate>192000||
        (bits!=16&&bits!=24&&bits!=32)||align!=channels*(bits/8)||!data||bytes<align||bytes%align)
        throw std::runtime_error("Unsupported PCM WAV");
    Sample out;out.rate=rate;out.channels=channels;out.root=rootNote;
    unsigned width=bits/8;out.pcm.reserve(bytes/width);
    double scale=std::ldexp(1.0,bits-1),modulus=scale*2;
    for(size_t p=data;p<data+bytes;p+=width){
        double v=le(b,p,width);if(v>=scale)v-=modulus;
        out.pcm.push_back(static_cast<float>(v/scale));
    }
    return out;
}
struct Voice {
    // Owner must retain immutable sample until all voices using it stop.
    const Sample* sample=nullptr;
    double position=0,step=1;float gain=0,env=0,attack=1,release=1;
    bool released=false;
    void start(const Sample& s,int note,double outputRate,float velocity,bool oneShot=false){
        stop();
        if(s.frames()<2||note<0||note>127||outputRate<8000||!std::isfinite(outputRate))return;
        sample=&s;position=0;step=double(s.rate)/outputRate*std::pow(2.,(note-s.root)/12.);
        gain=std::clamp(velocity,0.f,1.f);env=0;attack=float(1/(.003*outputRate));release=float(1/(.025*outputRate));
        ignoreOff=oneShot;
    }
    void noteOff() noexcept {if(!ignoreOff)released=true;}
    void stop() noexcept {sample=nullptr;position=0;env=0;released=false;ignoreOff=false;}
    bool active() const noexcept {return sample!=nullptr;}
    void render(float& l,float& r) noexcept {
        if(!sample)return;
        size_t a=static_cast<size_t>(position);
        if(a+1>=sample->frames()){stop();return;}
        env=std::clamp(env+(released?-release:attack),0.f,1.f);
        if(released&&env<=0){stop();return;}
        float frac=float(position-a);
        auto channel=[&](unsigned c){auto i=a*sample->channels+c;return sample->pcm[i]*(1-frac)+sample->pcm[i+sample->channels]*frac;};
        l+=channel(0)*gain*env;r+=channel(sample->channels-1)*gain*env;
        position+=step;
    }
private:bool ignoreOff=false;
};
} // namespace soundlab96

