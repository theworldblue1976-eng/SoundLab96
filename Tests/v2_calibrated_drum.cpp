#include "DrumKit.hpp"
#include <iostream>
#include <iomanip>
#include <sstream>
#include <fstream>
#include <stdexcept>
#include <chrono>
#include <vector>
#include <cstdlib>
#include <new>
using namespace sl96::drum;
static bool watch=false;
static unsigned allocs=0;
void* operator new(std::size_t n){if(watch)++allocs;if(void* p=std::malloc(n))return p;throw std::bad_alloc();}
void operator delete(void* p) noexcept {std::free(p);}
void operator delete(void* p,std::size_t) noexcept {std::free(p);}
static void require(bool b,const char* s){if(!b)throw std::runtime_error(s);}
static void setup(Kit<>& k,int note,Patch p){require(k.set(note,p),"invalid patch");}
int main(int argc,char** argv){
 if(argc!=3)return 1;
 std::ifstream in(argv[1]);require(bool(in),"cannot open bank");
 std::string id;int kind,note;Patch p;
 std::cout<<std::setprecision(12);
 std::cout<<"id,rate,velocity,peak,rms,tail_peak,seconds,allocations\n";
 while(in>>id>>kind>>note>>p.hz>>p.sweep>>p.pitchDecay>>p.decay>>p.noise>>p.tone>>p.click>>p.drive>>p.gain>>p.pan>>p.blend>>p.choke){
  p.kind=Kind(kind);p.source=Source::Synth;require(p.calibration.read(in),"bad calibration");
  require(valid(p),"invalid calibration patch");
  for(int rate:{44100,48000,96000}){
   require(std::abs(CalibratedDrum::env(p.decay,p.decay)-.001)<1e-14,"T60 error");
   double ph=0;const int n=int(.04*rate);
   for(int i=0;i<n;++i)CalibratedDrum::step(ph,CalibratedDrum::freq((i+.5)/rate,p.hz,p.sweep,p.pitchDecay),rate);
   double t=n/double(rate),exact=p.hz*t+p.sweep*p.pitchDecay*(1-std::exp(-t/p.pitchDecay));
   require(std::abs(std::remainder(ph-exact,1.))<1e-4,"phase integration error");
   double previous=0;
   for(int velocity:{64,96,120}){
    Kit<> k(rate);setup(k,note,p);
    allocs=0;watch=true;k.on(note,velocity);
    auto start=std::chrono::steady_clock::now();double peak=0,sum=0,tail=0;int frames=2*rate;
    for(int i=0;i<frames;++i){double l=0,r=0;k.sample(l,r);require(std::isfinite(l)&&std::isfinite(r),"nonfinite");peak=std::max({peak,std::abs(l),std::abs(r)});sum+=l*l+r*r;if(i>frames-rate/10)tail=std::max({tail,std::abs(l),std::abs(r)});}
    double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-start).count();
    watch=false;
    require(allocs==0&&peak>1e-4&&peak<1&&tail<1e-7&&k.dropped==0&&k.missingSamples==0,"render invariant");
    double rms=std::sqrt(sum/(frames*2.));require(rms>previous,"velocity monotonic");previous=rms;
    std::cout<<id<<","<<rate<<","<<velocity<<","<<peak<<","<<rms<<","<<tail<<","<<seconds<<","<<allocs<<"\n";
   }
   if(p.choke){
    Kit<> k(rate);setup(k,note,p);setup(k,100,p);k.on(note,120);
    for(int i=0;i<int(.02*rate);++i){double l=0,r=0;k.sample(l,r);}
    k.on(100,96);const int fadeFrames=int(std::ceil(p.calibration.chokeSeconds*rate))+2;
    for(int i=0;i<fadeFrames;++i){double l=0,r=0;k.sample(l,r);}
    for(const auto& v:k.voices)require(!v.active||v.pad!=note,"choke tail exceeded");
   }
   // High-rate reference: deterministic, noise-free; the output difference
   // includes rate-dependent filters and decimation, not just alias energy.
   if(p.calibration.mode==1||p.calibration.mode==3){
    for(int sr:{rate,192000}){
     Patch q=p;q.noise=0;Kit<> k(sr);setup(k,note,q);k.on(note,120);
     std::ofstream out(std::string(argv[2])+"/"+id+"-"+std::to_string(rate)+"-"+std::to_string(sr)+".f32",std::ios::binary);
     for(int i=0;i<sr;++i){double l=0,r=0;k.sample(l,r);float x=float(l);out.write(reinterpret_cast<const char*>(&x),sizeof(x));}
    }
   }
  }
  Patch bad=p;bad.calibration.attack=0;require(!valid(bad),"invalid attack accepted");
  bad=p;bad.character=1;require(!valid(bad),"duplicate model accepted");
  bad=p;bad.source=Source::Hybrid;require(!valid(bad),"sample mix accepted");
 }
 require(in.eof(),"invalid trailing bank");
}
