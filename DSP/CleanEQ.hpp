#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace sl96 {
// Original double-precision RBJ minimum-phase sections. No nonlinear stage,
// allocation or file I/O. Fixed shelf slope S=1. Modulation updated at 16 frames.
struct EQBand {
 int kind=0; // 0 off, 1 HP, 2 low shelf, 3 bell, 4 high shelf, 5 LP
 int lfoSource=0;
 double hz=1000,gain=0,q=.70710678118,lfoOct=0,lfoDb=0,stereoPhase=0;
 bool valid()const noexcept {
  auto in=[](double x,double lo,double hi){return std::isfinite(x)&&x>=lo&&x<=hi;};
  return kind>=0&&kind<=5&&lfoSource>=0&&lfoSource<=1&&in(hz,20,20000)&&in(gain,-18,18)&&in(q,.3,12)&&in(lfoOct,-3,3)&&in(lfoDb,-12,12)&&in(stereoPhase,0,180);
 }
};
struct EQSection {
 std::array<double,5> c{1,0,0,0,0},target{1,0,0,0,0};
 double z1=0,z2=0;
 void configure(int kind,double hz,double db,double q,double sr,bool immediate=false) noexcept {
  constexpr double tau=6.283185307179586;
  const double w=tau*std::clamp(hz,20.,sr*.45)/sr, co=std::cos(w), si=std::sin(w);
  const double A=std::pow(10.,db/40.),alpha=si/(2*q),sa=si*std::sqrt(2*A);
  double b0=1,b1=0,b2=0,a0=1,a1=0,a2=0;
  switch(kind){
   case 1:b0=(1+co)/2;b1=-(1+co);b2=b0;a0=1+alpha;a1=-2*co;a2=1-alpha;break;
   case 2:b0=A*((A+1)-(A-1)*co+sa);b1=2*A*((A-1)-(A+1)*co);b2=A*((A+1)-(A-1)*co-sa);a0=(A+1)+(A-1)*co+sa;a1=-2*((A-1)+(A+1)*co);a2=(A+1)+(A-1)*co-sa;break;
   case 3:b0=1+alpha*A;b1=-2*co;b2=1-alpha*A;a0=1+alpha/A;a1=-2*co;a2=1-alpha/A;break;
   case 4:b0=A*((A+1)+(A-1)*co+sa);b1=-2*A*((A-1)+(A+1)*co);b2=A*((A+1)+(A-1)*co-sa);a0=(A+1)-(A-1)*co+sa;a1=2*((A-1)-(A+1)*co);a2=(A+1)-(A-1)*co-sa;break;
   case 5:b0=(1-co)/2;b1=1-co;b2=b0;a0=1+alpha;a1=-2*co;a2=1-alpha;break;
   default:break;
  }
  target={b0/a0,b1/a0,b2/a0,a1/a0,a2/a0};if(immediate)c=target;
 }
 double run(double x) noexcept {
  for(size_t i=0;i<5;++i)c[i]+=(target[i]-c[i])*.0625;
  double y=c[0]*x+z1;z1=c[1]*x-c[3]*y+z2;z2=c[2]*x-c[4]*y;
  if(std::abs(z1)<1e-25)z1=0;if(std::abs(z2)<1e-25)z2=0;
  return y;
 }
};
struct CleanEQ {
 std::array<EQBand,5> bands{};
 std::array<std::array<EQSection,2>,5> filters{};
 std::array<EQSection,2> motionFilters{};
 std::array<double,5> wet{};std::array<bool,5> dirty{},initialized{};
 unsigned counter=0;double phase=0,phaseB=0,rate=.4,rateB=.13;bool configured=false,motionConfigured=false;
 bool set(int i,EQBand b) noexcept {if(i<0||i>=5||!b.valid())return false;bands[i]=b;dirty[i]=true;return true;}
 void sample(double& l,double& r,double sr,double motion=0,double speed=.4) noexcept {
  bool active=motion>0;for(size_t i=0;i<bands.size();++i)active|=bands[i].kind!=0||wet[i]>0;if(!active)return;
  constexpr double tau=6.283185307179586;
  phase+=tau*std::clamp(speed,.05,12.)/sr;if(phase>=tau)phase-=tau;phaseB+=tau*std::clamp(rateB,.05,12.)/sr;if(phaseB>=tau)phaseB-=tau;
  bool update=!configured||(counter++%16==0);
  for(size_t i=0;i<bands.size();++i){auto& b=bands[i];
   if(!b.kind&&wet[i]==0)continue;
   if(b.kind&&(dirty[i]||!initialized[i]||(update&&(b.lfoOct!=0||b.lfoDb!=0)))){
    for(int ch=0;ch<2;++ch){double v=std::sin((b.lfoSource?phaseB:phase)+ch*b.stereoPhase*tau/360.);
     filters[i][ch].configure(b.kind,b.hz*std::exp2(b.lfoOct*v),std::clamp(b.gain+b.lfoDb*v,-18.,18.),b.q,sr,!initialized[i]);}
    dirty[i]=false;initialized[i]=true;
   }
   wet[i]+=(double(b.kind!=0)-wet[i])*(1-std::exp(-1/(.005*sr)));
   if(wet[i]<1e-8){wet[i]=0;initialized[i]=false;filters[i]={};continue;}
   if(wet[i]>1-1e-8)wet[i]=1;
   double a=filters[i][0].run(l),c=filters[i][1].run(r);l+=(a-l)*wet[i];r+=(c-r)*wet[i];
  }
  // Dedicated stereo moving bell; its wet path is exactly bypassed at zero.
  if(motion>0){if(update||!motionConfigured)for(int ch=0;ch<2;++ch)motionFilters[ch].configure(3,1100*std::exp2(1.6*std::sin(phase+ch*tau*.5)),5.,1.4,sr,!motionConfigured);motionConfigured=true;
   double a=motionFilters[0].run(l),b=motionFilters[1].run(r);l+=(a-l)*motion*.65;r+=(b-r)*motion*.65;}
  configured=true;
 }
};
}
