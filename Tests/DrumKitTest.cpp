#include "../DSP/DrumKit.hpp"
#include <iostream>
#include <stdexcept>
#include <fstream>
using namespace sl96::drum;
void check(bool b){if(!b)throw std::runtime_error("test failure");}
struct FixtureSample { int remaining=0;bool start(int,int,double,float) noexcept{remaining=300;return true;}void render(float& l,float& r)noexcept{if(remaining){--remaining;l+=.1f;r+=.1f;}}void stop()noexcept{remaining=0;}bool active()const noexcept{return remaining>0;} };
int main(){
 for(double sr:{44100.,48000.,96000.}){
  Kit<> a(sr),b(sr);const int notes[]={36,38,39,42,46,49,45,64,37,70,56,75};
  for(int note:notes){a.on(note,100);b.on(note,100);double power=0,peak=0;for(int i=0;i<int(sr*2);++i){double l=0,r=0,x=0,y=0;a.sample(l,r);b.sample(x,y);check(l==x&&r==y&&std::isfinite(l)&&std::isfinite(r));power+=l*l+r*r;peak=std::max({peak,std::abs(l),std::abs(r)});}check(power>1e-6&&peak<1);for(auto& v:a.voices)check(!v.active);}
  a.on(46,100);for(int i=0;i<100;++i){double l=0,r=0;a.sample(l,r);}a.on(42,100);for(int i=0;i<int(sr*.004);++i){double l=0,r=0;a.sample(l,r);}for(auto& v:a.voices)check(!v.active||v.pad!=46);
  auto p=factory(Kind::Kick);p.source=Source::Sample;check(a.set(36,p));a.on(36,100);check(a.missingSamples==1);double l=0,r=0;a.sample(l,r);check(std::isfinite(l));p.source=Source::Hybrid;a.set(36,p);a.on(36,100);check(a.missingSamples==2);
  Kit<FixtureSample> h(sr);h.set(36,p);h.on(36,100);double energy=0;for(int i=0;i<1000;++i){double x=0,y=0;h.sample(x,y);energy+=x*x+y*y;}check(energy>0);
  Kit<> full(sr);for(int i=0;i<33;++i)full.on(36,100);check(full.dropped==1);
  p.gain=std::nan("");check(!full.set(36,p));std::cout<<sr<<" Hz: 12 voices, deterministic, choke, missing assets, hybrid fixture, overload passed\n";
 }
}
