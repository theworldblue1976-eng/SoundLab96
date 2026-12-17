#pragma once
#include "Core.hpp"
#include "Drums.hpp"
#include "DrumSampleAdapter.hpp"
#include "Effects.hpp"
#include <iostream>
#include <fstream>
#include <iomanip>
#include <string>
namespace sl96 {
// Same bank, event routing and per-part chain as the offline renderer.
// Construct/load on a worker or prepareToPlay only. Asset pointers are stable.
struct ProductionEvent { uint64_t frame; int ch,type,a,b; };
struct ProductionEngine {
 std::array<std::array<soundlab96::Sample,2>,8> assets{};
 Engine e; Drums drums; drum::Kit<drum::LocalSampleVoice> kit;
 drum::SampleBank drumBank{}; std::array<soundlab96::Sample,128> drumAssets{};
 bool kitMode=false,drumMode=false,tapeActive=false,loaded=false;
 std::vector<Effects> fx;
 explicit ProductionEngine(double sr):e(sr),drums(sr),kit(sr){for(int i=0;i<8;++i)fx.emplace_back(sr);}
 ProductionEngine(const ProductionEngine&)=delete;
 ProductionEngine& operator=(const ProductionEngine&)=delete;
 bool load(std::istream& bank) {
 if(loaded)return false;
 for(auto& part:e.parts){auto& p=part.p;int mono;if(!(bank>>p.wave>>p.unison>>p.mode>>p.detune>>p.sub>>p.cut>>p.res>>p.drive>>p.attack>>p.decay>>p.sustain>>p.release>>p.env>>p.width>>p.gain>>p.pw>>mono>>p.glide))return false;p.mono=mono;if(p.wave<0||p.wave>3||p.unison<1||p.unison>7||p.width<0||p.width>1||p.mode<0||p.mode>3||p.gain<0||p.gain>1||p.cut<25||p.cut>30000||p.sustain<0||p.sustain>1||p.release<0||p.release>10||p.attack<0||p.decay<0||p.drive<0||p.drive>10||p.sub<0||p.sub>1)return false;}
std::string option;while(bank>>option){if(option=="drums")drumMode=true;else if(option=="kit"){kitMode=true;drumMode=true;}else if(option=="pad"){int note,kind,source;drum::Patch p;if(!(bank>>note>>kind>>p.hz>>p.sweep>>p.pitchDecay>>p.decay>>p.noise>>p.tone>>p.click>>p.drive>>p.gain>>p.pan>>p.blend>>p.choke>>source)||note<0||note>127||kind<0||kind>15||source<0||source>2)return false;p.kind=drum::Kind(kind);p.source=drum::Source(source);if(!kit.set(note,p))return false;}else if(option=="drumchar"){int note,model;if(!(bank>>note>>model)||note<0||note>127||!kit.mapped[note]||model<1||model>11)return false;auto p=kit.pads[note];if(p.character!=0)return false;p.character=model;if(!kit.set(note,p))return false;}else if(option=="drumcal"){int note;if(!(bank>>note)||note<0||note>127||!kit.mapped[note])return false;auto p=kit.pads[note];if(p.calibration.mode||!p.calibration.read(bank)||!kit.set(note,p))return false;}else if(option=="drumsample"){int note;std::string path;if(!(bank>>note>>std::quoted(path))||note<0||note>127)return false;try{drumAssets[note]=soundlab96::loadPCM(path,60);}catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return false;}drumBank[note]=&drumAssets[note];}else if(option=="eq"){int part,slot;EQBand b;if(!(bank>>part>>slot>>b.kind>>b.hz>>b.gain>>b.q>>b.lfoOct>>b.lfoDb>>b.stereoPhase>>b.lfoSource)||part<1||part>8||!fx[part-1].eq.set(slot-1,b))return false;}else if(option=="eqlfo"){int part;double hz,hzB;if(!(bank>>part>>hz>>hzB)||part<1||part>8||!std::isfinite(hz)||!std::isfinite(hzB)||hz<.05||hz>12||hzB<.05||hzB>12)return false;fx[part-1].eq.rate=hz;fx[part-1].eq.rateB=hzB;}else if(option=="gate"){int part,pat,offset,post;double dep,step,hold,swing,attack,release;if(!(bank>>part>>pat>>dep>>step>>hold>>swing>>attack>>release>>offset>>post)||part<1||part>8||post<0||post>1||!fx[part-1].gate.configure(pat,dep,step,hold,swing,attack,release,offset,post!=0))return false;}else if(option=="tape"){int part;double drive,tone,mix,trim;if(!(bank>>part>>drive>>tone>>mix>>trim)||part<1||part>8||!fx[part-1].tape.set(drive,tone,mix,trim,true))return false;}else if(option=="flanger"){int part;double wet;if(!(bank>>part>>wet)||part<1||part>8||!std::isfinite(wet)||wet<0||wet>1)return false;fx[part-1].flange=wet;}else if(option=="voiceext"){int part;if(!(bank>>part)||part<1||part>7||e.parts[part-1].p.extension.enabled||!e.parts[part-1].p.extension.read(bank))return false;}else if(option=="voicechar"){int part;if(!(bank>>part)||part<1||part>7||!e.parts[part-1].p.extension.enabled||e.parts[part-1].p.character.enabled||!e.parts[part-1].p.character.read(bank))return false;}else if(option=="quality"){int part,mode;if(!(bank>>part>>mode)||part<1||part>8||mode<0||mode>1)return false;e.parts[part-1].p.clean=mode!=0;}else if(option=="delaybeats"){int part;double beats;if(!(bank>>part>>beats)||part<1||part>8||!std::isfinite(beats)||beats<.0625||beats>2)return false;fx[part-1].delayBeats=beats;}else if(option=="delaytime"){int part;double seconds;if(!(bank>>part>>seconds)||part<1||part>8||!std::isfinite(seconds)||seconds<.01||seconds>.99)return false;fx[part-1].delaySeconds=seconds;}else if(option=="vintage"){int part,hpf,chorus;if(!(bank>>part>>hpf>>chorus)||part<1||part>8||hpf<0||hpf>3||chorus<0||chorus>2)return false;fx[part-1].hpf=hpf;fx[part-1].chorusMode=chorus;}else if(option=="fx"){for(auto& f:fx){if(!(bank>>f.chorus>>f.delay)||f.chorus<0||f.chorus>1||f.delay<0||f.delay>1)return false;}}else if(option=="synthgain"){int part;double gain;if(!(bank>>part>>gain)||part<1||part>8||!std::isfinite(gain)||gain<0||gain>1)return false;e.parts[part-1].p.synthGain=gain;}else if(option=="layerloop"){int part,slot;size_t start,end,fade;if(!(bank>>part>>slot>>start>>end>>fade)||part<1||part>8||slot<1||slot>2)return false;auto layer=e.parts[part-1].layers[slot-1];layer.loopStart=start;layer.loopEnd=end;layer.fade=fade;if(!e.parts[part-1].setLayer(slot-1,layer))return false;}else if(option=="layer"){int part,slot,root;SampleLayer layer;std::string path;if(!(bank>>part>>slot>>root>>layer.low>>layer.high>>layer.velLow>>layer.velHigh>>layer.gain>>layer.cents>>layer.pan>>std::quoted(path))||part<1||part>8||slot<1||slot>2)return false;try{assets[part-1][slot-1]=soundlab96::loadPCM(path,root);}catch(const std::exception& ex){std::cerr<<ex.what()<<"\n";return false;}layer.asset=&assets[part-1][slot-1];if(!e.parts[part-1].setLayer(slot-1,layer))return false;}else return false;}
 tapeActive=false;for(auto& f:fx)tapeActive|=f.tape.enabled;if(tapeActive)for(auto& f:fx)f.tape.enabled=true;
 drum::bind(kit,drumBank);loaded=bank.eof();return loaded;
 }
 bool dispatch(ProductionEvent a,uint64_t i) {
 if(!loaded||a.ch<0||a.ch>15||a.a<0||a.b<0||a.b>127||a.a>(a.type==15?16777215:127)||(a.type==15&&(a.a==0||a.ch!=0||a.b!=0)))return false;
 if(a.type==15){for(auto& f:fx)if(!f.tempo(60000000./a.a,i==0))return false;return true;}if(drumMode&&a.ch==7&&a.type==9&&a.b){if(kitMode)kit.on(a.a,a.b);else drums.on(a.a,a.b);}else if(a.ch<8&&a.type==11&&(a.a==28||a.a==29))fx[a.ch].gate.cc(a.a,a.b);else if(a.ch<8&&a.type==11&&a.a==94){auto& p=e.parts[a.ch];p.automation.cc(a.a,a.b,p.p.cut,p.p.res,p.p.release,p.p.decay,p.p.attack,p.p.wave,fx[a.ch].delay);}else if(drumMode&&a.ch==7&&a.type==11&&(a.a==74||a.a==71||a.a==91||a.a==93||a.a==80||a.a==20||a.a==21||a.a==23||a.a==24||a.a==25||a.a==27||a.a==12||a.a==13))e.parts[7].automation.cc(a.a,a.b,18000,.2);else e.event(a.ch,a.type,a.a,a.b);return true;
 }
 void samplePart(int k,double& a,double& b) {
 a=b=0;if(drumMode&&k==7){e.parts[k].automation.tick(e.parts[k].sr);if(kitMode)kit.sample(a,b);else drums.sample(a,b);}else e.parts[k].sample(a,b);fx[k].controlled(a,b,e.parts[k].automation,drumMode&&k==7);a*=.5;b*=.5;
 }
};
}
