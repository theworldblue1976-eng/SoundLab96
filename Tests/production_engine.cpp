#include "ProductionEngine.hpp"
#include "WavPcm.hpp"
#include <cassert>
#include <sstream>
#include <iostream>
#include <cmath>
int main() {
 std::ostringstream wav(std::ios::binary);
 assert(sl96::wav::header(wav,48000,1,32));
 assert(sl96::wav::frame(wav,1.25,-.5,32));
 auto bytes=wav.str(); assert(bytes.size()==64 && bytes.substr(36,4)=="fact" && bytes.substr(48,4)=="data");
 assert(static_cast<unsigned char>(bytes[58])==0xa0 && static_cast<unsigned char>(bytes[59])==0x3f);
 for(int sr:{44100,48000,96000}) {
  sl96::ProductionEngine engine(sr);
  std::ostringstream bank;
  for(int i=0;i<8;++i)bank<<"0 1 0 8 .1 1800 .2 1 .01 .2 .6 .15 1 .7 .06 .5 0 .04\n";
  bank<<"delaybeats 1 .5\n";
  std::istringstream input(bank.str());
  assert(engine.load(input));
  assert(engine.dispatch({0,0,15,500000,0},0));
  assert(engine.dispatch({0,6,9,69,100},0));
  double energy=0,other=0;
  for(int i=0;i<sr/10;++i)for(int c=0;c<8;++c){
   double l,r;engine.samplePart(c,l,r); assert(std::isfinite(l)&&std::isfinite(r));
   (c==6?energy:other)+=l*l+r*r;
  }
  assert(energy>0&&other==0);
  assert(engine.dispatch({0,6,8,69,0},sr/10));
  assert(!engine.dispatch({0,0,9,128,100},0));
  std::cout<<sr<<" Hz: role 7 renders, other roles silent, energy="<<energy<<"\n";
 }
}
