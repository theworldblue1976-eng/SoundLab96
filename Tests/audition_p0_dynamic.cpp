#include "BandlimitedWave.hpp"
#include "VoiceExtension.hpp"
#include "CleanDrive.hpp"
#include <fstream>
#include <string>
#include <iostream>
// Component diagnostic, not Part/Engine/SMF rendering. Reference uses the target
// table selection and PM guard to separate intended bandwidth reduction from
// the comparison. Dynamic nonlinear reference still has a different filter response.
int main(int argc,char** argv){
 if(argc!=6)return 1;
 std::string mode=argv[1];const int sr=std::stoi(argv[2]),target=std::stoi(argv[3]);const double f=std::stod(argv[4]);
 if(sr<target||target<44100||f<=0||f>=target*.4)return 2;
 std::ofstream out(argv[5],std::ios::binary);if(!out)return 3;
 constexpr double tau=6.2831853071795864769;
 sl96::VoiceExtension p;p.enabled=true;p.phase=0;p.pwm=.4;p.pwmHz=20;p.pm=4;p.ratio=2;p.md=8;
 sl96::ExtensionState e;e.reset(p,96);sl96::CleanDrive drive;
 if(mode=="pwm")sl96::prepareBandlimitedWaves();
 double phase=0;
 auto sine=[tau](int,double ph,double,double){return std::sin(tau*ph);};
 for(int n=0;n<sr*2;++n){
  const double t=double(n)/sr;double y=0;
  if(mode=="pwm"){
   e.tick(p,sr,true,f,1.);double pw=std::clamp(.5+e.pwOffset,.1,.9);
   y=sl96::bandlimitedWave(1,phase,f/target,pw,sine)*sl96::ExtensionState::guard(f/target);
  }else if(mode=="pm"){
   if(sr==target){e.tick(p,sr,true,f,1.);y=std::sin(tau*phase+e.pmOffset);}
   else{const double depth=p.pm*std::exp(-5*t/p.md);const double guard=sl96::ExtensionState::guard(f*(1+(depth+4)*p.ratio)/target);y=std::sin(tau*phase+depth*guard*std::sin(tau*p.ratio*f*t));}
   y*=sl96::ExtensionState::guard(f/target);
  }else if(mode=="drive"||mode=="naive"){
   const double x=.9*std::sin(tau*f*t);y=mode=="drive"?drive.run(x,4.):std::tanh(x*4.);
  }else if(mode=="dynamic-drive"){
   const double x=.9*std::sin(tau*f*t+2*std::sin(tau*127*t));y=drive.run(x,2+2*std::sin(tau*13*t));
  }else return 4;
  if(!std::isfinite(y))return 5;
  out.write(reinterpret_cast<const char*>(&y),sizeof(y));
  phase+=f/sr;phase-=std::floor(phase);
 }
 return out?0:6;
}
