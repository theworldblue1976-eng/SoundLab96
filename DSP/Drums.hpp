#pragma once
#include "Core.hpp"
namespace sl96 {
// Original synthetic voices, fixed memory, MIDI note mapping 36/39/42/46.
struct Drums {
 double sr,phase=0,kick=0,hat=0,clap=0,hatDecay=.04,noisePrev=0; uint32_t rng=1234567;int kickAge=0,clapAge=0;
 explicit Drums(double rate):sr(rate){}
 void on(int n,int v){double a=v/127.;if(n==36){phase=0;kick=a;kickAge=0;}if(n==42||n==46){hat=a;hatDecay=n==42?.035:.22;}if(n==39||n==38){clap=a;clapAge=0;}}
 void sample(double& l,double& r){rng^=rng<<13;rng^=rng>>17;rng^=rng<<5;double noise=double(rng)/2147483648.-1,high=(noise-noisePrev)*.5;noisePrev=noise;double t=kickAge++/sr;phase+= (48+120*std::exp(-t*65))/sr;phase-=std::floor(phase);double k=std::sin(2*pi*phase)*kick*.38;kick*=std::exp(-1/(sr*.11));double h=high*hat*.12;hat*=std::exp(-1/(sr*hatDecay));double ct=clapAge++/sr;double burst=std::exp(-ct*180)+.65*std::exp(-std::abs(ct-.013)*180)+.45*std::exp(-std::abs(ct-.026)*180);double c=noise*clap*.16*(burst+.24);clap*=std::exp(-1/(sr*.065));l+=k+h+c;r+=k+h*.85+c;}
};
}
