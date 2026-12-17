#include "Effects.hpp"
#include <iostream>
#include <stdexcept>
#include <memory>
using namespace sl96;
void check(bool b){if(!b)throw std::runtime_error("expression assertion");}
double difference(int cc,double sr){auto aOwner=std::make_unique<Engine>(sr),bOwner=std::make_unique<Engine>(sr);auto& a=*aOwner;auto& b=*bOwner;for(auto* e:{&a,&b}){auto& p=e->parts[2].p;p.wave=0;p.cut=1600;p.env=1.2;p.sustain=.25;p.release=.15;p.decay=.1;p.attack=.01;e->event(2,9,65,100);}
 a.event(2,11,cc,0);b.event(2,11,cc,127);double diff=0;for(int i=0;i<int(sr*.8);++i){if(i==int(sr*.25)){a.event(2,8,65,0);b.event(2,8,65,0);}double l=0,r=0,x=0,y=0;a.parts[2].sample(l,r);b.parts[2].sample(x,y);check(std::isfinite(l)&&std::isfinite(x));diff+=(l-x)*(l-x);check(!a.parts[0].automation.release.seen);}return diff;
}
int main(){for(double sr:{44100.,48000.,96000.}){
 for(int cc:{70,72,73,75,77}){double d=difference(cc,sr);check(d>.001);std::cout<<sr<<" CC"<<cc<<" difference="<<d<<"\n";}
 auto aOwner=std::make_unique<Engine>(sr),bOwner=std::make_unique<Engine>(sr);auto& a=*aOwner;auto& b=*bOwner;for(auto* e:{&a,&b}){e->parts[2].p.cut=1600;e->event(2,9,65,100);e->event(2,11,77,100);}a.event(2,11,76,0);b.event(2,11,76,127);double diff=0;for(int i=0;i<int(sr*.6);++i){double l=0,r=0,x=0,y=0;a.parts[2].sample(l,r);b.parts[2].sample(x,y);diff+=(l-x)*(l-x);}check(diff>.001);
 Effects f(sr);f.delaySeconds=.2;Automation c;c.cc(94,127,1000,.2);double tail=0;for(int i=0;i<int(sr*.7);++i){c.tick(sr);double l=i==int(sr*.15)?1:0,r=0;f.controlled(l,r,c);check(std::isfinite(l)&&std::isfinite(r));if(i>sr*.3)tail+=l*l+r*r;}check(tail>.01);
 Effects h(sr);Automation hp;hp.cc(80,127,1000,.2);double low=0,high=0;for(int i=0;i<int(sr*.3);++i){hp.tick(sr);double l=std::sin(2*pi*80*i/sr)*.1,r=std::sin(2*pi*6000*i/sr)*.1;h.controlled(l,r,hp);if(i>sr*.2){low+=l*l;high+=r*r;}}check(high>low*100);
 std::cout<<sr<<" delay tail="<<tail<<" HP ratio="<<high/low<<" LFO rate difference="<<diff<<"\n";
}}
