#include "../DSP/DrumKit.hpp"
#include <iostream>
using namespace sl96::drum;
int main(){constexpr int sr=48000;Kit<> k(sr);const int notes[]={36,38,39,42,46,49,45,64,37,70,56,75};int beat=int(sr*60./146),total=12*sr+16*beat+sr;for(int i=0;i<total;++i){if(i<12*sr&&i%sr==0)k.on(notes[i/sr],115);if(i>=12*sr){int t=i-12*sr;if(t<16*beat){int q=t%beat,b=t/beat;if(q==0){k.on(36,110);if(b%2)k.on(39,93);}if(q==beat/2)k.on(46,85);if(q==3*beat/4){k.on(42,72);if(b%2)k.on(64,84);}if(q==beat/4&&b%4==3)k.on(45,95);}}double l=0,r=0;k.sample(l,r);float x=float(l),y=float(r);std::cout.write(reinterpret_cast<const char*>(&x),4);std::cout.write(reinterpret_cast<const char*>(&y),4);}}
