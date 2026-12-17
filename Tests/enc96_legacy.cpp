#include "Core.hpp"
#include <cstdio>
int main(){for(double sr:{44100.,48000.,96000.}){sl96::Engine e(sr);for(int c=0;c<8;++c){auto &p=e.parts[c].p;p.wave=c%4;p.unison=1+c%7;p.mode=c%4;p.mono=c%2;p.clean=c%3==0;p.sub=.05*c;p.cut=300+600*c;p.width=.1*c;p.gain=.09;p.attack=.002+.003*c;p.release=.08+.01*c;}
for(int n=0;n<int(sr*.75);++n){for(int c=0;c<8;++c){if(n==0||n==int(sr*.25))e.event(c,9,36+4*c+(n>0?5:0),91);if(n==int(sr*.15))e.event(c,11,70,37+c*6);if(n==int(sr*.20))e.event(c,11,74,25+c*7);if(n==int(sr*.3))e.event(c,11,20,90);if(n==int(sr*.4))e.event(c,11,123,0);}double l,r;e.sample(l,r);std::fwrite(&l,8,1,stdout);std::fwrite(&r,8,1,stdout);}}}
