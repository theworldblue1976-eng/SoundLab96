#include "Effects.hpp"
#include <iostream>
#include <stdexcept>
#include <memory>
using namespace sl96;
void check(bool b){if(!b)throw std::runtime_error("automation regression");}
int main(){for(double sr:{44100.,48000.,96000.}){
 // Engine owns large inline voice arrays; avoid the default 1 MiB Windows stack.
 auto lowOwner=std::make_unique<Engine>(sr),highOwner=std::make_unique<Engine>(sr);
 auto& low=*lowOwner;auto& high=*highOwner;for(auto* e:{&low,&high}){e->parts[0].p.cut=1500;e->parts[0].p.env=0;e->parts[0].p.sub=0;e->parts[0].p.unison=1;e->parts[0].p.attack=.002;e->parts[0].p.sustain=1;e->event(0,9,72,100);}
 low.event(0,11,74,0);high.event(0,11,74,127);double el=0,eh=0,pl=0,ph=0;
 for(int i=0;i<int(sr*.35);++i){double l=0,r=0,a=0,b=0;low.parts[0].sample(l,r);high.parts[0].sample(a,b);check(std::isfinite(l)&&std::isfinite(a));if(i>sr*.2){el+=(l-pl)*(l-pl);eh+=(a-ph)*(a-ph);}pl=l;ph=a;}
 check(eh>el*10);check(!low.parts[1].automation.cutoff.seen);
 auto dryOwner=std::make_unique<Engine>(sr),resOwner=std::make_unique<Engine>(sr);
 auto& dry=*dryOwner;auto& res=*resOwner;for(auto* e:{&dry,&res}){e->parts[0].p.cut=1000;e->parts[0].p.env=0;e->parts[0].p.sub=0;e->parts[0].p.sustain=1;e->event(0,9,72,100);}
 dry.event(0,11,71,0);res.event(0,11,71,127);double diff=0;
 for(int i=0;i<int(sr*.3);++i){double l=0,r=0,a=0,b=0;dry.parts[0].sample(l,r);res.parts[0].sample(a,b);check(std::isfinite(a));diff+=(a-l)*(a-l);}
 check(diff>.01);check(res.parts[0].automation.res(.2)>.90);
 Automation c;Effects fx(sr);c.cc(91,127,1000,.2);double tail=0;
 for(int i=0;i<int(sr*.8);++i){c.tick(sr);double l=i==int(sr*.15)?1:0,r=0;fx.controlled(l,r,c);check(std::isfinite(l)&&std::isfinite(r));if(i>sr*.18)tail+=l*l+r*r;}
 check(tail>.0001);c.cc(93,0,1000,.2);for(int i=0;i<int(sr*.4);++i)c.tick(sr);double l=.25,r=-.25;fx.controlled(l,r,c);check(std::abs(l-r)<1e-6);
 Automation w;Effects f2(sr);w.cc(93,127,1000,.2);for(int i=0;i<int(sr*.4);++i)w.tick(sr);l=.25;r=-.25;f2.controlled(l,r,w);check(std::abs(l-.375)<1e-6&&std::abs(r+.375)<1e-6);
 Automation none;Effects f3(sr);l=.12;r=-.34;f3.controlled(l,r,none);check(l==.12&&r==-.34);
 Effects vintage(sr);vintage.hpf=3;double x=0,y=0;for(int i=0;i<int(sr*.1);++i){x=y=.2;vintage.controlled(x,y,none);}check(std::abs(x)<1e-6&&std::abs(y)<1e-6);
 Effects ci(sr),cii(sr);ci.chorus=cii.chorus=.6;ci.chorusMode=1;cii.chorusMode=2;double cd=0;for(int i=0;i<int(sr*.15);++i){double l=std::sin(2*pi*440*i/sr)*.1,r=l,a=l,b=l;ci.controlled(l,r,none);cii.controlled(a,b,none);cd+=(l-a)*(l-a);}check(cd>.001);
 std::cout<<sr<<" Hz: cutoff HF ratio "<<eh/el<<", resonance difference "<<diff<<", reverb tail energy "<<tail<<", width endpoints and channel isolation passed\n";
}}
