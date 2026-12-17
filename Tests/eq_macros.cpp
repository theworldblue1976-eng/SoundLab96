#include "Effects.hpp"
#include <iostream>
#include <stdexcept>
using namespace sl96;
void check(bool b,const char* why){if(!b)throw std::runtime_error(why);}
double response(double sr,int kind,double f,double hz,double db){
 CleanEQ eq;EQBand b;b.kind=kind;b.hz=hz;b.gain=db;check(eq.set(0,b),"set band");
 double in=0,out=0;
 for(int i=0;i<int(sr*.5);++i){double x=.1*std::sin(2*pi*f*i/sr),l=x,r=x;eq.sample(l,r,sr);check(std::isfinite(l)&&std::isfinite(r),"finite EQ");if(i>sr*.25){in+=x*x;out+=l*l;}}
 return 10*std::log10(out/in);
}
int main(){for(double sr:{44100.,48000.,96000.}){
 double peak=response(sr,3,1000,1000,6),cut=response(sr,3,1000,1000,-6),hp=response(sr,1,100,1000,0),lp=response(sr,5,5000,1000,0),ls=response(sr,2,60,1000,6),hs=response(sr,4,7000,1000,-6);
 check(std::abs(peak-6)<.08&&std::abs(cut+6)<.08&&hp<-35&&lp<-25&&ls>5.9&&hs<-5.9,"frequency response");
 CleanEQ clean;double l=.25,r=-.15;clean.sample(l,r,sr);check(l==.25&&r==-.15,"bypass");
 EQBand bad;bad.q=100;check(!clean.set(0,bad),"reject invalid Q");
 EQBand moving;moving.kind=3;moving.hz=1600;moving.gain=6;moving.q=3;moving.lfoOct=2;moving.lfoDb=3;moving.stereoPhase=180;check(clean.set(0,moving),"modulation setup");
 double sides=0,maxv=0;for(int i=0;i<int(sr*2);++i){l=r=.2*std::sin(2*pi*900*i/sr);clean.sample(l,r,sr,.6,3);check(std::isfinite(l)&&std::isfinite(r),"modulated finite");sides+=(l-r)*(l-r);maxv=std::max({maxv,std::abs(l),std::abs(r)});}
 check(sides>.1&&maxv<4,"stereo LFO");
 // Extreme modulation: exercise all five filters with finite input and safe bounded output.
 CleanEQ stress;for(int i=0;i<5;++i){EQBand b;b.kind=i+1;b.hz=80*std::pow(3.,i);b.gain= i%2?6:-6;b.q=3;b.lfoOct=3;b.lfoDb=5;b.stereoPhase=180;check(stress.set(i,b),"stress setup");}
 for(int i=0;i<int(sr*.5);++i){l=r=.03*std::sin(2*pi*520*i/sr);stress.sample(l,r,sr,1,12);check(std::isfinite(l)&&std::isfinite(r)&&std::abs(l)<8&&std::abs(r)<8,"stress");}
 // Each macro changes the actual rendered signal, with identical note sequence.
 for(int m=0;m<8;++m){
  Engine a(sr),b(sr);Effects x(sr),y(sr);x.chorus=y.chorus=.2;x.delay=y.delay=.2;
  for(auto* e:{&a,&b}){auto& p=e->parts[0].p;p.cut=1000;p.unison=3;p.width=.7;p.attack=.03;p.decay=.12;p.release=.18;p.env=.3;e->event(0,9,65,100);}
  b.event(0,11,20+m,127);
  double diff=0,power=0;for(int i=0;i<int(sr*.7);++i){if(i==int(sr*.25)){a.event(0,8,65,0);b.event(0,8,65,0);}double u=0,v=0,z=0,w=0;a.parts[0].sample(u,v);b.parts[0].sample(z,w);x.controlled(u,v,a.parts[0].automation);y.controlled(z,w,b.parts[0].automation);check(std::isfinite(z)&&std::isfinite(w),"macro finite");diff+=(u-z)*(u-z)+(v-w)*(v-w);power+=u*u+v*v;}
  check(diff>power*.00001,"macro audible signal delta");
  check(b.parts[1].automation.macro(m)==0&&!b.parts[1].automation.macros[m].seen,"macro channel isolation");
  b.event(0,11,20+m,(m==0||m==5||m==6)?64:0);for(int i=0;i<int(sr*.5);++i)b.parts[0].automation.tick(sr);check(b.parts[0].automation.macro(m)==0,"neutral reset");
  std::cout<<sr<<" macro "<<m+1<<" relative delta "<<diff/power<<"\n";
 }
 Automation ph,cho;Effects f(sr),g(sr);ph.cc(12,100,1000,.2);cho.cc(13,100,1000,.2);double dp=0,dc=0;
 for(int i=0;i<int(sr*.3);++i){ph.tick(sr);cho.tick(sr);double x=.1*std::sin(2*pi*440*i/sr),a=x,b=x,c=x,d=x;f.controlled(a,b,ph);g.controlled(c,d,cho);dp+=(a-x)*(a-x);dc+=(c-x)*(c-x);}check(dp>.01&&dc>.01,"independent phaser/chorus");
 Effects fx(sr);fx.flange=.8;double fd=0;Automation none;for(int i=0;i<int(sr*.2);++i){double x=.1*std::sin(2*pi*440*i/sr),a=x,b=x;fx.controlled(a,b,none);fd+=(a-x)*(a-x);}check(fd>.01,"flanger");
 Effects sync(sr);sync.delayBeats=.75;check(sync.tempo(146,true),"tempo initial");check(std::abs(sync.delaySeconds-45./146)<1e-12,"tempo time");check(sync.tempo(132),"tempo change");check(sync.delayFade==0,"tempo crossfade");for(int i=0;i<int(sr*.05);++i){l=r=.01;sync.controlled(l,r,none);check(std::isfinite(l)&&std::isfinite(r),"tempo finite");}check(sync.delayFade==1,"tempo fade completed");check(!sync.tempo(20),"unsupported delay duration");
 EQBand off;check(clean.set(0,off),"band bypass");for(int i=0;i<int(sr*.2);++i){l=.11;r=.12;clean.sample(l,r,sr);}check(l==.11&&r==.12,"smoothed bypass reset");
 // Macro space reset does not erase the existing send return.
 Automation space;Effects tail(sr);space.cc(21,127,1000,.2);double energy=0;
 for(int i=0;i<int(sr*.7);++i){if(i==int(sr*.18))space.cc(21,0,1000,.2);space.tick(sr);double a=(i>sr*.05&&i<sr*.18)?.1:0,b=a;tail.controlled(a,b,space);if(i>sr*.35)energy+=a*a+b*b;}check(energy>1e-5,"space tail");
 std::cout<<sr<<" EQ dB: bell "<<peak<<" cut "<<cut<<" HP "<<hp<<" LP "<<lp<<" LS "<<ls<<" HS "<<hs<<" stereo energy "<<sides<<" tail "<<energy<<"\n";
}}
