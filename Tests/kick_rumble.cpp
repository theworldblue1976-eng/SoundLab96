#include "KickRumble.hpp"
#include <iostream>
#include <iomanip>
#include <vector>
#include <cstdlib>
#include <limits>
using namespace sl96;
static void check(bool ok){if(!ok){std::cerr<<"rumble check failed\n";std::exit(1);}}
int main(){
 std::cout<<"rate,first_frame,peak,tail_rms,duck_ratio,late_rms,repeat_error\n";
 for(int sr:{44100,48000,96000}){
  KickRumble plain(sr,35,150,180,0,.4,.25),duck(sr),repeat(sr,35,150,180,0,.4,.25),silent(sr);
  double peak=0,early=0,atten=0,tail=0,late=0,err=0;int first=-1;
  for(int i=0;i<4*sr;++i){
   double t=double(i)/sr;
   double kick=i<sr/10?.7*std::exp(-t*40)*std::sin(6.283185307179586*55*t):0;
   double send=i<sr/10?1:0;
   double a=plain.sample(kick,0,send),b=duck.sample(kick,kick,send),c=repeat.sample(kick,0,send);
   check(std::isfinite(a)&&std::isfinite(b)&&std::isfinite(c));
   check(silent.sample(0,kick)==0);
   if(first<0&&std::abs(a)>1e-12)first=i;
   peak=std::max(peak,std::abs(a));err=std::max(err,std::abs(a-c));
   if(t<.2){early+=a*a;atten+=b*b;}
   if(t>=.1&&t<.5)tail+=a*a;
   if(t>=3)late+=a*a;
  }
  check(first>=int(.029*sr)&&first<int(.045*sr));
  check(peak>1e-5&&peak<1&&early>0&&atten<early*.7&&tail>1e-8&&late<tail*1e-6&&err==0);
  bool rejected=false;try{KickRumble bad(sr,150,35);}catch(const std::invalid_argument&){rejected=true;}check(rejected);
  check(silent.sample(std::numeric_limits<double>::quiet_NaN(),0)==0);
  std::cout<<std::setprecision(10)<<sr<<','<<first<<','<<peak<<','<<std::sqrt(tail/(.4*sr))<<','<<std::sqrt(atten/early)<<','<<std::sqrt(late/sr)<<','<<err<<'\n';
 }
}
