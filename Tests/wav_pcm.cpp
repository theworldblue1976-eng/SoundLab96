#include "../DSP/WavPcm.hpp"
#include <cassert>
#include <sstream>
#include <fstream>
#include <string>
static unsigned byte(const std::string& s,size_t i) {return static_cast<unsigned char>(s.at(i));}
int main(int argc,char** argv) {
    using namespace sl96::wav;
    std::ostringstream a,b,bad;
    assert(header(a,48000,2,24));assert(frame(a,1,-1,24));assert(frame(a,0,0.5,24));
    const auto s=a.str();
    assert(s.size()==56 && s.substr(0,4)=="RIFF" && byte(s,4)==48);
    assert(byte(s,32)==6 && byte(s,34)==24 && byte(s,40)==12);
    assert(byte(s,44)==255 && byte(s,45)==255 && byte(s,46)==127);
    assert(byte(s,47)==1 && byte(s,48)==0 && byte(s,49)==128);
    assert(byte(s,50)==0 && byte(s,51)==0 && byte(s,52)==0 && byte(s,55)==64);
    assert(header(b,44100,1,16));assert(frame(b,1,-1,16));
    const auto t=b.str();
    assert(t.size()==48 && byte(t,32)==4 && byte(t,34)==16);
    assert(byte(t,44)==255 && byte(t,45)==127 && byte(t,46)==1 && byte(t,47)==128);
    std::ostringstream f32;
    assert(header(f32,48000,1,32));assert(frame(f32,1.0,-0.5,32));
    const auto u=f32.str();
    assert(u.size()==64 && byte(u,4)==56 && byte(u,20)==3 && byte(u,32)==8 && byte(u,34)==32);
    assert(u.substr(36,4)=="fact" && byte(u,44)==1 && u.substr(48,4)=="data" && byte(u,52)==8);
    assert(byte(u,58)==128 && byte(u,59)==63 && byte(u,62)==0 && byte(u,63)==191);
    assert(!header(bad,48000,100,20));assert(!header(bad,48000,UINT64_MAX,24));
    assert(!frame(bad,std::numeric_limits<double>::quiet_NaN(),0,24));
    assert(bad.str().empty());
    if(argc==2){std::ofstream f(argv[1],std::ios::binary);f.write(s.data(),s.size());}
}

