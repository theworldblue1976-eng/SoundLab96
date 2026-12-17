#include "Core.hpp"
#include "DrumKit.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <stdexcept>
using namespace sl96;
static void check(bool b,const char* s){if(!b)throw std::runtime_error(s);}
int main(int argc,char** argv){
 if(argc!=3)return 1;
 std::ifstream drums(argv[1]),bass(argv[2]);check(bool(drums)&&bool(bass),"missing bank");
 Preset base;int mono;check(bool(bass>>base.wave>>base.unison>>base.mode>>base.detune>>base.sub>>base.cut>>base.res>>base.drive>>base.attack>>base.decay>>base.sustain>>base.release>>base.env>>base.width>>base.gain>>base.pw>>mono>>base.glide),"bad bass patch");
 base.mono=mono;check(base.extension.read(bass),"bad bass extension");prepareBandlimitedWaves();
 std::cout<<std::setprecision(10)<<"id,rate,bpm,note,bass_phase,offset_ms,kick_overlap_rms,bass_overlap_rms,correlation,mix_peak\n";
 std::string id;int kind,note;drum::Patch p;
 while(drums>>id>>kind>>note>>p.hz>>p.sweep>>p.pitchDecay>>p.decay>>p.noise>>p.tone>>p.click>>p.drive>>p.gain>>p.pan>>p.blend>>p.choke){
  p.kind=drum::Kind(kind);check(p.calibration.read(drums),"bad drum patch");if(p.kind!=drum::Kind::Kick)continue;
  for(int rate:{44100,48000,96000})for(int bpm:{146,160})for(int n:{33,36,40,43})for(double phase:{0.,.25,.5}){
   drum::Kit<> kit(rate);check(kit.set(36,p),"bad kick");Part part;part.sr=rate;part.p=base;part.p.extension.phase=phase;
   const int offset=int(std::round(15.*rate/bpm)),end=offset+int(.10*rate);
   double kk=0,bb=0,kb=0,peak=0;kit.on(36,110);
   for(int i=0;i<end;++i){if(i==offset)part.on(n,100);double a=0,b=0,c=0,d=0;kit.sample(a,b);part.sample(c,d);
    check(std::isfinite(a+b+c+d),"nonfinite");peak=std::max({peak,std::abs(a+c),std::abs(b+d)});
    if(i>=offset){double k=(a+b)*.5,j=(c+d)*.5;kk+=k*k;bb+=j*j;kb+=k*j;}
   }
   check(peak<1&&kk>0&&bb>0,"invalid overlap");std::cout<<id<<","<<rate<<","<<bpm<<","<<n<<","<<phase<<","<<offset*1000./rate<<","<<std::sqrt(kk/(end-offset))<<","<<std::sqrt(bb/(end-offset))<<","<<kb/std::sqrt(kk*bb)<<","<<peak<<"\n";
  }
 }
 check(drums.eof(),"invalid drum bank");
}
