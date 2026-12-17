#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace sl96 {
// Original tape-inspired color: 4x FIR interpolation and decimation,
// level-dependent soft compression, mild pre-emphasis and HF damping.
// Not a calibrated magnetic hysteresis model. Fixed 16 sample FIR latency.
struct Tape {
 static constexpr int latency=16;
 static constexpr std::array<double,65> fir={8.114696185959608e-20, 7.013152573487196e-07, 2.639420748197093e-05, 8.806434577830581e-05, 0.0001345522377553113, 6.463907280697792e-05, -0.000193879356566189, -0.0005776407534295718, -0.0008382068844135943, -0.0006305765286972066, 0.0002526143880087445, 0.00161209517607298, 0.002739102604137779, 0.002654288231620578, 0.0006876182058583131, -0.002862120002258151, -0.006433518803559297, -0.007657364404578021, -0.004579601072921851, 0.002850355731908577, 0.01190625461344587, 0.01763480260150077, 0.01501775842811486, 0.002002507993594328, -0.01809265521338715, -0.03635364960281778, -0.04095491866864723, -0.02205954037725983, 0.02308042540938053, 0.08730711568433334, 0.1547398088738911, 0.2059259753294933, 0.2250171944361897, 0.2059259753294933, 0.1547398088738911, 0.08730711568433334, 0.02308042540938053, -0.02205954037725983, -0.04095491866864723, -0.03635364960281778, -0.01809265521338715, 0.002002507993594328, 0.01501775842811486, 0.01763480260150077, 0.01190625461344587, 0.002850355731908577, -0.004579601072921851, -0.007657364404578021, -0.006433518803559297, -0.002862120002258151, 0.0006876182058583131, 0.002654288231620578, 0.002739102604137779, 0.00161209517607298, 0.0002526143880087445, -0.0006305765286972066, -0.0008382068844135943, -0.0005776407534295718, -0.000193879356566189, 6.463907280697792e-05, 0.0001345522377553113, 8.806434577830581e-05, 2.639420748197093e-05, 7.013152573487196e-07, 8.114696185959608e-20};
 struct Channel {
  std::array<double,17> input{};
  std::array<double,65> filtered{};
  std::array<double,latency> dry{};
  unsigned ip=0,fp=0,dp=0;
  double pre=0,post=0;
  double process(double x,double drive,double tone,double mix,double trim,double sr) noexcept {
   double delayed=dry[dp];dry[dp]=x;dp=(dp+1)%dry.size();
   input[ip]=x;ip=(ip+1)%input.size();
   // 4 phases; keep the phase-zero decimation output for integral delay.
   double y=0;
   const double p=1-std::exp(-6.283185307179586*2400/(4*sr));
   const double q=1-std::exp(-6.283185307179586*(18000-10000*tone)/(4*sr));
   for(unsigned phase=0;phase<4;++phase){
    double u=0;
    for(unsigned k=phase;k<fir.size();k+=4)u+=4*fir[k]*input[(ip+input.size()-1-k/4)%input.size()];
    pre+=p*(u-pre);
    double v=u+.18*tone*(u-pre);
    double z=std::tanh(drive*v)/drive;
    post+=q*(z-post);
    filtered[fp]=(1-.7*tone)*z+.7*tone*post;
    fp=(fp+1)%filtered.size();
    if(phase==0)for(unsigned k=0;k<fir.size();++k)y+=fir[k]*filtered[(fp+filtered.size()-1-k)%filtered.size()];
   }
   return mix==0?delayed:delayed+(trim*y-delayed)*mix;
  }
  double delay(double x) noexcept{double y=dry[dp];dry[dp]=x;dp=(dp+1)%dry.size();return y;}
 };
 bool enabled=false,configured=false;
 double targetDrive=6,targetTone=.35,targetMix=0,targetTrim=0;
 double driveDb=6,tone=.35,mix=0,trimDb=0;
 Channel l,r;
 bool set(double d,double t,double m,double o,bool immediate=false) noexcept{
  if(!std::isfinite(d)||!std::isfinite(t)||!std::isfinite(m)||!std::isfinite(o)||d<0||d>18||t<0||t>1||m<0||m>1||o< -12||o>6)return false;
  configured=true;enabled=true;targetDrive=d;targetTone=t;targetMix=m;targetTrim=o;
  if(immediate){driveDb=d;tone=t;mix=m;trimDb=o;}
  return true;
 }
 void sample(double& a,double& b,double sr) noexcept{
  if(!enabled)return;
  if(!configured){a=l.delay(a);b=r.delay(b);return;}
  double alpha=1-std::exp(-1/(.015*sr));
  auto step=[&](double& x,double target){x+=(target-x)*alpha;if(std::abs(x-target)<1e-8)x=target;};
  step(driveDb,targetDrive);step(tone,targetTone);step(mix,targetMix);step(trimDb,targetTrim);
  double d=std::pow(10.,driveDb/20),g=std::pow(10.,trimDb/20);
  a=l.process(a,d,tone,mix,g,sr);b=r.process(b,d,tone,mix,g,sr);
 }
};
}
