#include "VoiceExtension.hpp"
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <chrono>
using namespace sl96;
void check(bool x){if(!x)std::abort();}
int main(){
 VoiceExtension p;check(!p.enabled&&p.valid());
 std::istringstream bad("0 0 0 0 1 4 .001 .1 0 .025 0 .1 0 2 .08 0 .4 0 5 .15 0 1600");check(!p.read(bad)&&!p.enabled);
 std::istringstream good("0 0 7 0 .3 2 .002 .09 .25 .02 12 .1 1 2 .08 .1 .4 10 5 .15 .1 1600");check(p.read(good)&&p.enabled);
 auto wave=[](int,double ph,double,double){return std::sin(ExtensionState::tau*ph);};
 for(double sr:{44100.,48000.,96000.}){
  ExtensionState a,b;a.reset(p,1);b.reset(p,1);check(a.osc2==0&&b.osc2==0);
  double prev=0,energy=0,peak=0;int crossings=0;
  auto t=std::chrono::steady_clock::now();
  for(int n=0;n<int(sr);++n){
   a.tick(p,sr,n<sr*.5,220,1);b.tick(p,sr,n<sr*.5,220,1);
   double x=a.second(p,220,sr,.5,wave),y=b.second(p,220,sr,.5,wave);
   double u=a.texture(p,sr),v=b.texture(p,sr);
   check(x==y&&u==v&&std::isfinite(a.pmOffset)&&std::abs(a.pmOffset)<=p.pm&&std::abs(x)<=p.mix2&&std::abs(u)<=p.noise&&a.env>=0&&a.env<=1);
   if(n==0)check(std::abs(a.pitchScale-2)<1e-12);
   if(n==int(sr*.002))check(a.env>.98);
   if(n==int(sr*.4))check(std::abs(a.env-p.fs)<1e-5);
   if(n==int(sr*.53))check(a.env<.001);
   if(n&&prev<=0&&x>0)++crossings;
   prev=x;energy+=x*x;peak=std::max(peak,std::abs(x));
  }
  check(std::abs(crossings-220*std::exp2(7./12))<2&&a.env<1e-12);
  check(a.second(p,sr,sr,.5,wave)==0);
  std::cout<<sr<<" Hz crossings="<<crossings<<" rms="<<std::sqrt(energy/sr)<<" peak="<<peak<<" seconds="<<std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count()<<'\n';
 }
}
