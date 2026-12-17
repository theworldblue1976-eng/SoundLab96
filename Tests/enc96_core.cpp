#include "Core.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
using namespace sl96;
struct Candidate{std::string id,role;Preset p;std::array<int,4> notes;double gate;};
struct Event{int frame,note,vel;};
void verify(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::vector<Candidate> load(const char* path){std::ifstream in(path);std::vector<Candidate> out;std::string line;while(std::getline(in,line)){std::istringstream s(line);Candidate c;auto& p=c.p;int mono;verify(bool(s>>c.id>>c.role>>p.wave>>p.unison>>p.mode>>p.detune>>p.sub>>p.cut>>p.res>>p.drive>>p.attack>>p.decay>>p.sustain>>p.release>>p.env>>p.width>>p.gain>>p.pw>>mono>>p.glide),"preset parse");p.mono=mono;verify(p.extension.read(s),"extension parse");for(auto& n:c.notes)verify(bool(s>>n),"note parse");verify(bool(s>>c.gate),"gate parse");out.push_back(c);}verify(out.size()==20,"candidate count");return out;}
void raw(std::ostream& f,double l,double r){float pair[]={float(l),float(r)};f.write(reinterpret_cast<const char*>(pair),sizeof(pair));}
int main(int argc,char** argv){if(argc!=3)return 1;prepareBandlimitedWaves();auto bank=load(argv[1]);std::string dest=argv[2];std::cout<<"id,rate,frames,peak,rms,mono_ratio,dc,tail_peak,seconds\n";
 for(const auto& c:bank)for(int rate:{44100,48000,96000}){
  Part a,b;a.sr=b.sr=rate;a.p=b.p=c.p;double beat=60./146.;double spacing=c.role=="pad"?2.:c.role=="bass"?.5:1.;double gate=c.gate;
  if(c.id=="ENC96-B04"||c.id=="ENC96-B05"){spacing=.25;gate=.18;}else if(c.id=="ENC96-B06")gate=.21;else if(c.id=="ENC96-B03")gate=.32;else if(c.id=="ENC96-L05"||c.id=="ENC96-L06"||c.id=="ENC96-L12")gate=.85;
  std::vector<Event> ev;for(int j=0;j<8;++j){int n=c.notes[j%4];int on=int(std::llround(j*spacing*beat*rate));int off=int(std::llround((j*spacing+gate)*beat*rate));ev.push_back({on,n,96});ev.push_back({off,n,0});}std::stable_sort(ev.begin(),ev.end(),[](auto x,auto y){return x.frame==y.frame?x.vel<y.vel:x.frame<y.frame;});
  int end=ev.back().frame+int(rate*(2*c.p.release+.35));std::ofstream f;if(rate==48000)f.open(dest+"/"+c.id+".f32",std::ios::binary);
  double peak=0,energy=0,mono=0,dc=0,tail=0;size_t j=0;auto t=std::chrono::steady_clock::now();
  for(int n=0;n<end;++n){while(j<ev.size()&&ev[j].frame==n){auto x=ev[j++];if(x.vel){a.on(x.note,x.vel);b.on(x.note,x.vel);}else{a.off(x.note);b.off(x.note);}}double l=0,r=0,L=0,R=0;a.sample(l,r);b.sample(L,R);verify(l==L&&r==R,"nondeterministic recall");l*=.5;r*=.5;verify(std::isfinite(l)&&std::isfinite(r),"nonfinite");peak=std::max({peak,std::abs(l),std::abs(r)});energy+=l*l+r*r;mono+=(l+r)*(l+r)*.25;dc+=(l+r)*.5;if(n>=end-rate/10)tail=std::max({tail,std::abs(l),std::abs(r)});if(f.is_open())raw(f,l,r);}
  verify(peak>1e-4&&peak<1,"silence or clipping");verify(tail<1e-4,"tail not silent");verify(mono>energy*.1,"mono cancellation");double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();std::cout<<c.id<<','<<rate<<','<<end<<','<<peak<<','<<std::sqrt(energy/(2*end))<<','<<std::sqrt(2*mono/energy)<<','<<dc/end<<','<<tail<<','<<seconds<<'\n';
 }
 // Coherent stationary saw/pulse probes; raw float frames for spectral analysis.
 for(int rate:{44100,48000,96000})for(int w:{0,1,2})for(int k:{261,869,4097,8193,12801}){
  Part p;p.sr=rate;p.p.wave=w;p.p.extension.enabled=true;p.p.extension.phase=0;p.p.sub=0;p.p.env=0;p.p.cut=rate*.4;p.p.res=0;p.p.sustain=1;p.p.gain=.2;p.p.attack=.001;p.on(69,127);double hz=double(k)*rate/65536.;p.voices[0].f=p.voices[0].target=hz;std::ofstream f(dest+"/alias-"+std::to_string(rate)+"-"+std::to_string(w)+"-"+std::to_string(k)+".f32",std::ios::binary);for(int n=0;n<131072;++n){double l=0,r=0;p.sample(l,r);if(n>=65536)raw(f,l,r);}
 }
 return 0;
}
