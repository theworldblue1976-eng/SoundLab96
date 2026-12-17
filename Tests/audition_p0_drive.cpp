#include "CleanDrive.hpp"
#include "PcmGuard.hpp"
#include <iostream>
#include <limits>
#include <iomanip>
int main(){
 sl96::PcmGuard g;g.observe(1.,-1.);if(!g.ok()||g.peak!=1.)return 1;
 g.observe(1.00001,-1.1);if(g.ok()||g.clips!=2||g.peak!=1.1)return 2;
 g.observe(std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity());if(g.nonfinite!=2)return 3;
 constexpr double pi=3.14159265358979323846;
 for(int sr:{44100,48000,96000})for(int mode=0;mode<3;++mode){
  sl96::CleanDrive d;sl96::PcmGuard m;
  for(int i=0;i<sr;++i){double t=double(i)/sr;double x=.9*std::sin(2*pi*7000*t);double drive=4;
   if(mode==1){x=.9*std::sin(2*pi*7000*t+2*std::sin(2*pi*127*t));drive=2+2*std::sin(2*pi*13*t);}
   if(mode==2){x=i<sr/2?-.9:.9;drive=4;}
   double y=d.run(x,drive);m.observe(y,0);if(!std::isfinite(y))return 4;
  }
  std::cout<<sr<<","<<mode<<","<<std::setprecision(9)<<m.peak<<","<<m.clips<<"\n";
 }
}
