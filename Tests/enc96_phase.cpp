// Kick/bass diagnostic against the unmodified synthetic kit, not owner sample references.
#include "Core.hpp"
#include "DrumKit.hpp"
#include <iostream>
#include <fstream>
#include <sstream>
#include <vector>
using namespace sl96;
int main(int argc,char** argv){if(argc!=2)return 1;std::ifstream in(argv[1]);std::string line,id,role;Preset base;bool found=false;while(std::getline(in,line)){std::istringstream s(line);s>>id>>role;if(id!="ENC96-B04")continue;int mono;auto& p=base;if(!(s>>p.wave>>p.unison>>p.mode>>p.detune>>p.sub>>p.cut>>p.res>>p.drive>>p.attack>>p.decay>>p.sustain>>p.release>>p.env>>p.width>>p.gain>>p.pw>>mono>>p.glide)||!p.extension.read(s))return 2;p.mono=mono;found=true;break;}if(!found)return 3;prepareBandlimitedWaves();std::cout<<"rate,note,phase_turns,offset_ms,overlap_correlation,mix_peak,kick_rms,bass_rms,mix_rms\n";
 for(int rate:{44100,48000,96000})for(int note:{33,36,40,45})for(double phase:{0.,.25,.5,.75})for(int offset:{-10,0,10}){Part bass;bass.sr=rate;bass.p=base;bass.p.extension.phase=phase;drum::Kit<> kit(rate);double kk=0,bb=0,kb=0,peak=0;int start=int(rate*.025);int bo=start+int(rate*offset*.001),end=int(rate*.13);for(int i=0;i<end;++i){if(i==start)kit.on(36,108);if(i==bo)bass.on(note,96);if(i==bo+int(rate*.074))bass.off(note);double l=0,r=0,L=0,R=0;kit.sample(l,r);bass.sample(L,R);double k=(l+r)*.25,b=(L+R)*.25;kk+=k*k;bb+=b*b;kb+=k*b;peak=std::max(peak,std::abs(k+b));}if(!std::isfinite(peak)||peak>=1||kk<=0||bb<=0)return 4;std::cout<<rate<<','<<note<<','<<phase<<','<<offset<<','<<kb/std::sqrt(kk*bb)<<','<<peak<<','<<std::sqrt(kk/end)<<','<<std::sqrt(bb/end)<<','<<std::sqrt((kk+bb+2*kb)/end)<<'\n';}
}
