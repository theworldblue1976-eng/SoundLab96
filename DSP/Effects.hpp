#pragma once
#include "Core.hpp"
#include "Space.hpp"
#include "CleanEQ.hpp"
#include "PhraseModulation.hpp"
#include "Flanger.hpp"
#include "Tape.hpp"
#include "TranceGate.hpp"
#include <vector>
namespace sl96 {
// Allocates in prepare/constructor only; sample() is allocation-free.
struct Effects {
 double sr,phase=0,chorus=0,delay=0,delaySeconds=.3082,delayBeats=0,previousDelaySeconds=.3082,delayFade=1;size_t pos=0;std::vector<double> l,r;Space space,macroSpace;CleanEQ eq;Tape tape;TranceGate gate;PhrasePhaser phaser;Flanger flanger;double flange=0;std::vector<double> sendL,sendR;size_t sendPos=0;bool sendActive=false;Filter busL,busR,autoHpL,autoHpR;int chorusMode=0,hpf=0;double hpfL=0,hpfR=0,hpfPrevL=0,hpfPrevR=0;
 explicit Effects(double rate):sr(rate),l(size_t(rate)+2),r(l.size()),space(rate),macroSpace(rate),flanger(rate),sendL(l.size()),sendR(l.size()){}
 bool tempo(double bpm,bool immediate=false) noexcept{
  gate.tempo(bpm);
  if(delayBeats==0)return true;
  double seconds=60.*delayBeats/bpm;
  if(!std::isfinite(seconds)||seconds<.01||seconds>.99)return false;
  if(immediate){delaySeconds=previousDelaySeconds=seconds;delayFade=1;return true;}
  if(seconds!=delaySeconds){previousDelaySeconds=previousDelaySeconds+(delaySeconds-previousDelaySeconds)*delayFade;delaySeconds=seconds;delayFade=0;}
  return true;
 }
 double tap(const std::vector<double>& b,double frames)const{double at=double(pos)-clamp(frames,1.,double(b.size()-2));if(at<0)at+=b.size();size_t i=size_t(at);double f=at-i;return b[i]*(1-f)+b[(i+1)%b.size()]*f;}
 void sample(double& a,double& b,double amount=-1,double boost=0){double wet=amount<0?delay:amount;double ch=chorusWithBoost(chorus,boost);if(ch==0&&wet==0&&amount<0)return;double depth=chorusMode==2?.0045:.003,offset=chorusMode?pi:2*pi/3;double c1=tap(l,sr*(.018+depth*std::sin(phase))),c2=tap(r,sr*(.018+depth*std::sin(phase+offset)));double d1=tap(l,sr*delaySeconds),d2=tap(r,sr*delaySeconds);if(delayFade<1){d1=tap(l,sr*previousDelaySeconds)*(1-delayFade)+d1*delayFade;d2=tap(r,sr*previousDelaySeconds)*(1-delayFade)+d2*delayFade;}l[pos]=a+d2*.30*wet;r[pos]=b+d1*.30*wet;pos=(pos+1)%l.size();phase+=2*pi*(chorusMode==2?.68:.31)/sr;if(phase>2*pi)phase-=2*pi;a=a*(1-.35*ch)+c1*ch*.45+d2*wet*.55;b=b*(1-.35*ch)+c2*ch*.45+d1*wet*.55;}
 void controlled(double& a,double& b,const Automation& cc,bool drumBus=false){
  if(drumBus&&(cc.cutoff.seen||cc.resonance.seen||cc.macro(0)!=0)){double g=std::tan(pi*clamp(cc.cut(18000),25.,sr*.42)/sr),k=2-1.85*clamp(cc.res(.2),0.,1.);a=busL.run(a,g,k,0);b=busR.run(b,g,k,0);}
  if(hpf){const double hz[]={0,55,120,240};double pole=std::exp(-2*pi*hz[std::clamp(hpf,0,3)]/sr);hpfL=a-hpfPrevL+pole*hpfL;hpfR=b-hpfPrevR+pole*hpfR;hpfPrevL=a;hpfPrevR=b;a=hpfL;b=hpfR;}
  if(cc.highpass.seen||cc.macro(4)>0){double x=std::clamp(cc.highpass.value+cc.macro(4),0.,1.),g=std::tan(pi*std::min(sr*.42,30.*std::pow(2000./30.,x))/sr),wet=std::min(1.,x*16);double l=autoHpL.run(a,g,1.414,2),r=autoHpR.run(b,g,1.414,2);a+=(l-a)*wet;b+=(r-b)*wet;}
  eq.sample(a,b,sr,cc.macro(3),cc.lfoRate.seen?std::exp(cc.lfoRate.value):eq.rate);
  tape.sample(a,b,sr);
  gate.sample(a,b,sr,false);
  double ph=std::clamp(cc.phaser.value+.55*cc.macro(7),0.,1.);
  if(cc.phaser.seen||cc.macros[7].seen)phaser.sample(a,b,sr,ph);
  if(flange>0)flanger.sample(a,b,flange);
  const double punch=cc.macro(2),sp=cc.macro(1);
  double wet=cc.delay.seen?cc.delay.value:-1;
  if(punch>0)wet=(wet<0?delay:wet)*(1-.75*punch);
  sample(a,b,wet,std::clamp(cc.chorusBoost.value+.45*cc.macro(7),0.,1.));
  if(cc.reverb.seen)space.sample(a,b,cc.reverb.value*(1-.75*punch));
  // Space macro uses independent sends: reset closes sends, not existing tails.
  if(sp>0)sendActive=true;
  if(sendActive){
   double x=a*sp*.36,y=b*sp*.36,rl=x,rr=y;macroSpace.sample(rl,rr,1.);
   auto sendTap=[&](const std::vector<double>& buf,double sec){double at=double(sendPos)-std::clamp(sr*sec,1.,double(buf.size()-2));if(at<0)at+=buf.size();size_t i=size_t(at);return buf[i]+(buf[(i+1)%buf.size()]-buf[i])*(at-i);};
   double dl=sendTap(sendL,delaySeconds),dr=sendTap(sendR,delaySeconds);
   if(delayFade<1){dl=sendTap(sendL,previousDelaySeconds)*(1-delayFade)+dl*delayFade;dr=sendTap(sendR,previousDelaySeconds)*(1-delayFade)+dr*delayFade;}
   sendL[sendPos]=x+.32*dr;sendR[sendPos]=y+.32*dl;sendPos=(sendPos+1)%sendL.size();
   a+=rl-x+dl*.55;b+=rr-y+dr*.55;
  }
  delayFade=std::min(1.,delayFade+1/(.03*sr));
  gate.sample(a,b,sr,true);
  if(cc.width.seen||cc.macro(5)!=0){double w=std::clamp((cc.width.seen?cc.width.value:1.)+cc.macro(5)*.75,0.,1.5);double mid=(a+b)*.5,side=(a-b)*.5*w;a=mid+side;b=mid-side;}
 }
};
}
