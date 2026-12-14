#include "Core.hpp"
#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <vector>
using namespace sl96;
struct Event{double beat;int note,vel;};
struct Patch{std::string id,role;Preset p;std::vector<Event> ev;};
void verify(bool ok,const char* why){if(!ok)throw std::runtime_error(why);}
std::vector<Patch> load(const char* path){std::ifstream in(path);std::vector<Patch> out;std::string line;while(std::getline(in,line)){std::istringstream s(line);Patch c;auto& p=c.p;int mono,n;verify(bool(s>>c.id>>c.role>>p.wave>>p.unison>>p.mode>>p.detune>>p.sub>>p.cut>>p.res>>p.drive>>p.attack>>p.decay>>p.sustain>>p.release>>p.env>>p.width>>p.gain>>p.pw>>mono>>p.glide),"preset parse");p.mono=mono;verify(p.extension.read(s)&&p.character.read(s),"extension parse");verify(bool(s>>n)&&n>0&&n<=64,"event count");for(int i=0;i<n;++i){double b,d;int note,vel;verify(bool(s>>b>>note>>vel>>d)&&b>=0&&d>0&&note>=0&&note<128&&vel>0&&vel<=127,"event");c.ev.push_back({b,note,vel});c.ev.push_back({b+d,note,0});}std::stable_sort(c.ev.begin(),c.ev.end(),[](auto a,auto b){return a.beat==b.beat?a.vel<b.vel:a.beat<b.beat;});out.push_back(c);}verify(out.size()==15,"candidate count");return out;}
void raw(std::ostream& f,double l,double r){float pair[]={float(l),float(r)};f.write(reinterpret_cast<const char*>(pair),sizeof(pair));}
int main(int argc,char** argv){if(argc!=3)return 1;prepareBandlimitedWaves();auto bank=load(argv[1]);std::string dest=argv[2];std::cout<<"id,rate,frames,peak,rms,mono_ratio,dc,tail_peak,seconds,expressive_diff_rms,expressive_peak\n";
 for(auto& c:bank)for(int rate:{44100,48000,96000}){
  Engine a(rate),b(rate),wet(rate);a.parts[0].p=b.parts[0].p=wet.parts[0].p=c.p;const double beat=60./146.;int end=int(std::llround(c.ev.back().beat*beat*rate))+int(rate*(2*c.p.release+.45));std::ofstream f;if(rate==48000)f.open(dest+"/"+c.id+".f32",std::ios::binary);
  double peak=0,energy=0,mono=0,dc=0,tail=0,diff=0,wp=0;size_t j=0;auto t=std::chrono::steady_clock::now();
  for(int n=0;n<end;++n){while(j<c.ev.size()&&std::llround(c.ev[j].beat*beat*rate)<=n){auto x=c.ev[j++];for(auto* e:{&a,&b,&wet})e->event(0,x.vel?9:8,x.note,x.vel);}if(n==rate/4){wet.event(0,11,20,86);wet.event(0,11,23,48);}if(n==rate){wet.event(0,11,20,64);wet.event(0,11,23,0);}double l,r,L,R,x,y;a.sample(l,r);b.sample(L,R);wet.sample(x,y);verify(l==L&&r==R,"nondeterministic recall");l*=.5;r*=.5;x*=.5;y*=.5;verify(std::isfinite(l)&&std::isfinite(r)&&std::isfinite(x)&&std::isfinite(y),"nonfinite");peak=std::max({peak,std::abs(l),std::abs(r)});energy+=l*l+r*r;mono+=(l+r)*(l+r)*.25;dc+=(l+r)*.5;diff+=(l-x)*(l-x)+(r-y)*(r-y);wp=std::max({wp,std::abs(x),std::abs(y)});if(n>=end-rate/10)tail=std::max({tail,std::abs(l),std::abs(r)});if(f.is_open())raw(f,l,r);}
  verify(peak>1e-4&&peak<1&&wp<1,"silence or clipping");verify(tail<1e-4,"tail not silent");verify(mono>energy*.1,"mono cancellation");verify(diff>1e-8,"macro not audible");double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-t).count();std::cout<<c.id<<','<<rate<<','<<end<<','<<peak<<','<<std::sqrt(energy/(2*end))<<','<<std::sqrt(2*mono/energy)<<','<<dc/end<<','<<tail<<','<<seconds<<','<<std::sqrt(diff/(2*end))<<','<<wp<<'\n';
 }
 // Verify actual voice legato state, accent envelope (separate from velocity),
 // normal retrigger and bounded input rejection at every rate.
 for(int rate:{44100,48000,96000}){Part a;a.sr=rate;a.p=bank[0].p;a.on(45,90);for(int n=0;n<rate/50;++n){double l=0,r=0;a.sample(l,r);}verify(a.voices[0].accent==0,"ordinary note accent");double f=a.voices[0].f,elapsed=a.voices[0].ext.elapsed;a.on(52,120);verify(a.voices[0].f==f&&a.voices[0].ext.elapsed==elapsed,"slide reset");a.off(45);for(int n=0;n<rate/100;++n){double l=0,r=0;a.sample(l,r);}auto& v=a.voices[0];verify(v.f>f&&v.f<v.target&&v.accent>.95,"glide or accent absent");a.off(52);for(int n=0;n<rate/5;++n){double l=0,r=0;a.sample(l,r);}a.on(45,90);verify(a.voices[0].ext.elapsed==0&&a.voices[0].accent==0,"retrigger failed");std::istringstream bad("110 .2 1 1 9 0 700 1800 3 0 0 2.71");VoiceCharacter ch;verify(!ch.read(bad)&&!ch.enabled,"invalid drive accepted");}
 return 0;
}
