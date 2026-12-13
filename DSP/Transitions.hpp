#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace sl96::drum {
// Stateless signal: reversing the frame index reverses the complete waveform.
// Original synthetic source; no third-party sample or audio-thread allocation.
inline double fxNoise(uint64_t frame,uint32_t seed) noexcept {
 uint32_t x=uint32_t(frame)^seed;x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
 return double(x)/2147483648.-1.;
}
inline double transitionSignal(int kind,uint64_t frame,uint64_t count,double sr,uint32_t seed,double hz,double tone,double noise,double drive,double click) noexcept {
 if(count<2||frame>=count)return 0;
 bool reverse=kind!=12;uint64_t j=reverse?count-1-frame:frame;
 double t=j/sr,u=double(j)/double(count-1),tau=6.283185307179586;
 double raw=fxNoise(j,seed),prev=fxNoise(j-1,seed),slow=(raw+prev+fxNoise(j-2,seed)+fxNoise(j-3,seed))*.25;
 double bright=(raw-slow)*.75,texture=slow*(1-tone)+bright*tone;
 double metal=0;
 const double ratios[]={3.17,4.71,6.23,8.93,11.31,13.77};
 for(double r:ratios){double f=hz*r;if(f<sr*.43)metal+=std::sin(tau*f*t+double(seed%251)*.031*r)/6;}
 double body=metal;
 if(kind==14){body=0;noise=1;}
 if(kind==15){body=.6*std::sin(tau*hz*t)+.4*std::sin(tau*hz*1.48*t);}
 double env=std::exp(-5*u)*std::min(1.,t/.0015)*std::min(1.,(count-1-j)/(sr*.008));
 return std::tanh(drive*((1-noise)*body+noise*texture+click*raw*std::exp(-t*180)))*env;
}
}
