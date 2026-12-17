#pragma once
#include <array>
#include <algorithm>
#include <cmath>
namespace sl96 {
// Immutable mipmapped saw source for opt-in patches. Build once outside sample().
// Pulse is a difference of two phase-shifted saws, including its DC correction.
struct BandlimitedWaveBank {
 static constexpr int size=8192, levels=11, mask=size-1;
 static constexpr double tau=6.2831853071795864769;
 std::array<std::array<float,size>,levels> saw{};
 BandlimitedWaveBank() noexcept {
  std::array<double,size> acc{};
  int level=0;
  for(int h=1;h<=1024;++h){
   double step=tau*h/size,cs=std::cos(step),sn=std::sin(step),x=1,y=0;
   double gain=-2/(3.14159265358979323846*h);
   for(int i=0;i<size;++i){acc[i]+=gain*y;double nx=x*cs-y*sn;y=x*sn+y*cs;x=nx;}
   if(h==(1<<level)){for(int i=0;i<size;++i)saw[level][i]=float(acc[i]);++level;}
  }
 }
 double read(int level,double phase)const noexcept {
  double at=phase*size;int i=int(at);double t=at-i;
  const auto& b=saw[level];double a=b[(i-1)&mask],c=b[i&mask],d=b[(i+1)&mask],e=b[(i+2)&mask];
  // Catmull-Rom interpolation; periodic endpoints.
  return c+.5*t*(d-a+t*(2*a-5*c+4*d-e+t*(3*(c-d)+e-a)));
 }
 double sample(double phase,double dt)const noexcept {
  // The lower table is fully active at each octave boundary; crossfade toward
  // the next already-safe table as Nyquist headroom increases. No table above
  // floor(0.43 / dt) is ever read.
  double allowed=.43/std::max(dt,1e-8);
  if(allowed<=2)return read(0,phase);
  if(allowed>=2048)return read(levels-1,phase);
  double octave=std::log2(allowed);int hi=std::clamp(int(octave),1,levels-1);
  double t=std::clamp(octave-hi,0.,1.);
  return read(hi-1,phase)*(1-t)+read(hi,phase)*t;
 }
};
inline const BandlimitedWaveBank& bandlimitedWaveBank() noexcept {static const BandlimitedWaveBank bank;return bank;}
inline void prepareBandlimitedWaves() noexcept {(void)bandlimitedWaveBank();}
template<class LegacyWave> inline double bandlimitedWave(int w,double phase,double dt,double pw,LegacyWave fallback) noexcept {
 const auto& bank=bandlimitedWaveBank();
 if(w==0)return bank.sample(phase,dt);
 if(w==1){double q=phase-pw;if(q<0)q+=1;return bank.sample(q,dt)-bank.sample(phase,dt);}
 return fallback(w,phase,dt,pw);
}
}
