#include "Effects.hpp"
#include <iostream>
#include <stdexcept>
using namespace sl96;
void check(bool b){if(!b)throw std::runtime_error("phrase modulation regression");}
int main(){
    for(double sr:{44100.,48000.,96000.}){
        Automation dry,wet,cho;
        Effects a(sr),b(sr),c(sr);
        wet.cc(12,64,1000,.2);cho.cc(13,64,1000,.2);
        double ph=0,ch=0;
        for(int i=0;i<int(sr*.5);++i){
            wet.tick(sr);cho.tick(sr);
            double x=.1*std::sin(2*pi*440*i/sr)+.06*std::sin(2*pi*1300*i/sr);
            double l=x,r=x,u=x,v=x,y=x,z=x;
            a.controlled(l,r,dry);b.controlled(u,v,wet);c.controlled(y,z,cho);
            check(l==x&&r==x);check(std::isfinite(u)&&std::isfinite(v)&&std::isfinite(y)&&std::isfinite(z));
            ph+=(u-x)*(u-x)+(v-x)*(v-x);ch+=(y-x)*(y-x)+(z-x)*(z-x);
        }
        check(ph>.01&&ch>.01);
        wet.cc(12,0,1000,.2);cho.cc(13,0,1000,.2);
        for(int i=0;i<int(sr*.5);++i){wet.tick(sr);cho.tick(sr);}
        double l=.1,r=.2,u=l,v=r;
        b.controlled(l,r,wet);c.controlled(u,v,cho);
        check(std::abs(l-.1)<1e-8&&std::abs(r-.2)<1e-8&&std::abs(u-.1)<1e-8&&std::abs(v-.2)<1e-8);
        check(chorusWithBoost(.4,0)==.4&&std::abs(chorusWithBoost(.4,.5)-.7)<1e-12);
        check(!wet.width.seen&&!cho.width.seen);
        std::cout<<sr<<" Hz: phaser difference "<<ph<<", chorus difference "<<ch<<"\n";
    }
}
