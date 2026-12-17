#include "PackageImport.h"
// Optional JUCE 8 adapter. Not compiled in the current environment.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Core.hpp"
#include "Effects.hpp"
#include "ProductionEngine.hpp"
#include <filesystem>
#include <cstdlib>
#include "BankEdit.hpp"
#include "ProductionLatency.hpp"
#include <mutex>
#include <memory>
class SoundLabProcessor final : public juce::AudioProcessor {
public:
 SoundLabProcessor(): AudioProcessor(BusesProperties().withOutput("Stereo",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"SoundLab96",layout()) {
  for(size_t i=0;i<ids.size();++i)values[i]=state.getRawParameterValue(ids[i]);
  for(int ch=0;ch<8;++ch)for(int k=0;k<2;++k)gateValues[ch][k]=state.getRawParameterValue(gateId(ch,k));
  for(int ch=0;ch<8;++ch)for(int k=0;k<4;++k)tapeValues[ch][k]=state.getRawParameterValue(tapeId(ch,k));
  for(int ch=0;ch<8;++ch){for(int k=0;k<2;++k)eqRateValues[ch][k]=state.getRawParameterValue(eqRateId(ch,k));for(int m=0;m<8;++m)phraseValues[ch][m]=state.getRawParameterValue(phraseId(ch,m));for(int b=0;b<5;++b)for(int k=0;k<8;++k)eqValues[ch][b][k]=state.getRawParameterValue(eqId(ch,b,k));}
 }
 ~SoundLabProcessor()override{++editSerial;bankJobs.removeAllJobs(true,-1);}
 static std::string bankEnvironment(){const auto* p=std::getenv("LAB96_SOUND_PRESET_BANK");return p?p:"";}
 const juce::String getName()const override{return "Sound Lab 96";}
 bool acceptsMidi()const override{return true;} bool producesMidi()const override{return false;} bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 12.0;}
 int getNumPrograms()override{return 1;} int getCurrentProgram()override{return 0;} void setCurrentProgram(int)override{} const juce::String getProgramName(int)override{return "Default";} void changeProgramName(int,const juce::String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void prepareToPlay(double rate,int)override{
  ++editSerial;editStage=0;currentRate=rate;production.reset();productionReady=false;productionFrame=0;lastTempo=0;
  if(exact.load()){
   engine.reset();fx.clear();
   try{
    auto next=std::make_unique<sl96::ProductionEngine>(rate);
    auto text=bankCopy();
    if(text.empty()){
     std::ifstream source(std::filesystem::u8path(productionBank));
     std::ostringstream data;data<<source.rdbuf();text=data.str();
    }
    std::istringstream input(text);
    if(!input||!next->load(input)||next->drumMode)throw std::runtime_error("Invalid melodic bank");
    setLatencySamples(sl96::Tape::latency);productionDelay={};
    {std::lock_guard lock(bankMutex);bankText=text;}
    production=std::move(next);productionReady=true;
   }catch(const std::exception& e){juce::Logger::writeToLog("SoundLab production bank: "+juce::String(e.what()));setLatencySamples(sl96::Tape::latency);}
   return;
  }
  engine=std::make_unique<sl96::Engine>(rate);fx.clear();for(int i=0;i<8;++i){fx.emplace_back(rate);auto& t=fx.back().tape;t.set(tapeValues[i][0]->load(),tapeValues[i][1]->load(),tapeValues[i][2]->load(),tapeValues[i][3]->load(),true);}setLatencySamples(sl96::Tape::latency);for(auto& x:lastGate)x.fill(-1.f);for(size_t i=0;i<smooth.size();++i){smooth[i].reset(rate,.025);smooth[i].setCurrentAndTargetValue(values[i]->load());}for(auto& channel:lastPhrase)channel.fill(-1.f);for(auto& channel:lastEQ)for(auto& band:channel)band.fill(-999.f);activeMulti=false;}
 void releaseResources()override{++editSerial;currentRate=0;production.reset();productionReady=false;engine.reset();fx.clear();}
 void processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi)override{
  juce::ScopedNoDenormals noDenormals;audio.clear();
  if(exact.load()){processProduction(audio,midi);return;}
  if(!engine||audio.getNumChannels()<2)return;
  bool multi=values[7]->load()>.5f;
  if(multi!=activeMulti){for(int ch=0;ch<8;++ch)engine->event(ch,11,123,0);activeMulti=multi;}
  for(size_t i=0;i<smooth.size();++i)smooth[i].setTargetValue(values[i]->load());
  // Stable per-part host automation IDs. Update only on host value change;
  // incoming MIDI can otherwise control the same macro.
  for(int ch=0;ch<8;++ch)for(int m=0;m<8;++m){float x=phraseValues[ch][m]->load();if(x!=lastPhrase[ch][m]){engine->parts[ch].automation.setMacro(m,x);lastPhrase[ch][m]=x;}}
  if(auto* ph=getPlayHead())if(auto pos=ph->getPosition()){
   if(auto bpm=pos->getBpm())for(auto& f:fx)f.gate.tempo(*bpm);
   if(pos->getIsPlaying())if(auto ppq=pos->getPpqPosition())for(auto& f:fx)f.gate.position(*ppq);
  }
  for(int ch=0;ch<8;++ch){
   float d=gateValues[ch][0]->load(),p=gateValues[ch][1]->load();
   if(p!=lastGate[ch][1]){fx[ch].gate.select(int(p));lastGate[ch][1]=p;}
   if(d!=lastGate[ch][0]){fx[ch].gate.targetDepth=d;lastGate[ch][0]=d;}
  }
  for(int ch=0;ch<8;++ch)fx[ch].tape.set(tapeValues[ch][0]->load(),tapeValues[ch][1]->load(),tapeValues[ch][2]->load(),tapeValues[ch][3]->load());
  for(int ch=0;ch<8;++ch){fx[ch].eq.rate=eqRateValues[ch][0]->load();fx[ch].eq.rateB=eqRateValues[ch][1]->load();}
  for(int ch=0;ch<8;++ch)for(int b=0;b<5;++b){auto& prev=lastEQ[ch][b];std::array<float,8> v{};for(int k=0;k<8;++k)v[k]=eqValues[ch][b][k]->load();if(v!=prev){sl96::EQBand q;q.kind=int(v[0]);q.hz=v[1];q.gain=v[2];q.q=v[3];q.lfoOct=v[4];q.lfoDb=v[5];q.stereoPhase=v[6];q.lfoSource=int(v[7]);if(fx[ch].eq.set(b,q))prev=v;}}
  auto it=midi.begin();auto end=midi.end();auto* l=audio.getWritePointer(0);auto* r=audio.getWritePointer(1);
  for(int n=0;n<audio.getNumSamples();++n){
   while(it!=end&&(*it).samplePosition<=n){auto m=*it;++it;if(m.numBytes<3)continue;int status=m.data[0],type=status>>4,ch=multi?status&15:0;if(ch<8&&type==11&&(m.data[1]==28||m.data[1]==29))fx[ch].gate.cc(m.data[1],m.data[2]);else if(type==8||type==9||type==11||type==14)engine->event(ch,type,m.data[1],m.data[2]);}
   std::array<float,7> macro{};for(size_t i=0;i<smooth.size();++i)macro[i]=smooth[i].getNextValue();
   for(int c=0;c<(multi?8:1);++c){auto& p=engine->parts[c].p;p.cut=300*std::exp2(4.8*macro[0]);p.sub=.5*macro[1];p.width=macro[2];p.attack=.004*std::exp2(7*macro[3]);p.drive=.8+1.4*macro[4];p.release=.05*std::exp2(5*macro[5]);p.gain=.18*macro[6];p.unison=3;}
   double a=0,b=0;for(int c=0;c<(multi?8:1);++c){double x=0,y=0;engine->parts[c].sample(x,y);fx[c].controlled(x,y,engine->parts[c].automation);a+=x;b+=y;}l[n]=float(sl96::clamp(a*.5,-1.,1.));r[n]=float(sl96::clamp(b*.5,-1.,1.));
  }midi.clear();
 }
 bool hasEditor()const override{return true;}
 juce::AudioProcessorEditor* createEditor()override{
  class HostEditor final:public juce::AudioProcessorEditor,private juce::Timer{
   public:
    HostEditor(SoundLabProcessor& p):AudioProcessorEditor(p),processor(p){
     addAndMakeVisible(open);open.setButtonText("Open LAB96");
     open.onClick=[this]{
      chooser=std::make_unique<juce::FileChooser>("Open LAB96",juce::File{},"*.lab96");
      juce::Component::SafePointer<HostEditor> safe(this);
      chooser->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,
        [safe](const juce::FileChooser& f){
         if(safe!=nullptr&&f.getResult().existsAsFile())safe->processor.importPackage(f.getResult());
        });
     };
     rebuild();startTimerHz(5);
    }
    void paint(juce::Graphics& g)override{g.fillAll(juce::Colour(0xff12180d));g.setColour(juce::Colour(0xffdaff00));
     g.drawText("SOUND LAB 96",18,0,180,40,juce::Justification::centredLeft);}
    void resized()override{open.setBounds(getWidth()-185,4,175,32);if(body)body->setBounds(getLocalBounds().withTrimmedTop(40));}
   private:
    void rebuild(){
     generation=processor.imported.load();body.reset(processor.createBody());
     addAndMakeVisible(*body);setSize(juce::jmax(400,body->getWidth()),body->getHeight()+40);resized();
    }
    void timerCallback()override{
     if(generation!=processor.imported.load())rebuild();
     const auto stage=processor.editStage.load();open.setEnabled(stage!=1);
     open.setButtonText(stage==1?"Working...":stage==2?"Retry LAB96":"Open LAB96");
    }
    SoundLabProcessor& processor;juce::TextButton open;int generation=-1;
    std::unique_ptr<juce::AudioProcessorEditor> body;std::unique_ptr<juce::FileChooser> chooser;
  };
  return new HostEditor(*this);
 }
 void importPackage(juce::File f){
  const auto serial=++editSerial;editStage=1;
  bankJobs.addJob([this,f,serial]{
   try{
    auto file=lab96::exchange::open(f,true,[this,serial]{return editSerial.load()!=serial;});
    auto text=file.loadFileAsString().toStdString();
    sl96::BankEdit check(text);
    if(editSerial.load()==serial)submit(std::move(text),true);
   }catch(const std::exception&){if(editSerial.load()==serial)editStage=2;}
  });
 }
 juce::AudioProcessorEditor* createBody(){
  if(!exact.load())return new juce::GenericAudioProcessorEditor(*this);
  class BankEditor final:public juce::AudioProcessorEditor,private juce::Timer{
   public:
    BankEditor(SoundLabProcessor& p):AudioProcessorEditor(p),processor(p){
     addAndMakeVisible(info);addAndMakeVisible(role);addAndMakeVisible(revert);addAndMakeVisible(apply);
     info.setColour(juce::Label::textColourId,juce::Colour(0xffdaff00));
     role.addItemList(juce::StringArray{"1 Bass","2 Chords","3 Lead","4 Arpeggio","5 Pad","6 Acid","7 Details","8 Aux"},1);
     role.setSelectedId(1,juce::dontSendNotification);
     for(size_t i=0;i<42;++i){
      auto& f=fields[i];auto& l=labels[i];
      addAndMakeVisible(f);addAndMakeVisible(l);
      l.setText(sl96::BankEdit::labels[i],juce::dontSendNotification);
      l.setColour(juce::Label::textColourId,juce::Colours::white);
      f.setInputRestrictions(32,"0123456789.-+eE");
     }
     revert.setButtonText("Revert");apply.setButtonText("Apply bank");
     role.onChange=[this]{if(!store()){role.setSelectedId(part+1,juce::dontSendNotification);return;}
        part=role.getSelectedId()-1;showPart();};
     revert.onClick=[this]{reload();};
     apply.onClick=[this]{if(store())processor.submit(model->text());};
     setSize(870,600);reload();startTimerHz(6);
    }
    void paint(juce::Graphics& g)override{g.fillAll(juce::Colour(0xff12180d));g.setColour(juce::Colour(0xffdaff00));g.fillRect(18,57,getWidth()-36,2);}
    void resized()override{
     auto box=getLocalBounds().reduced(18);auto top=box.removeFromTop(34);
     role.setBounds(top.removeFromLeft(155));apply.setBounds(top.removeFromRight(125));revert.setBounds(top.removeFromRight(98));info.setBounds(top);
     box.removeFromTop(20);const int w=box.getWidth()/3,h=box.getHeight()/14;
     for(int i=0;i<42;++i){
      auto row=juce::Rectangle<int>(box.getX()+w*(i/14),box.getY()+h*(i%14),w,h).reduced(3);
      labels[size_t(i)].setBounds(row.removeFromLeft(113));fields[size_t(i)].setBounds(row);
     }
    }
   private:
    void reload(){
     try{model=std::make_unique<sl96::BankEdit>(processor.bankCopy());showPart();}
     catch(const std::exception&){model.reset();info.setText("Waiting for valid bank",juce::dontSendNotification);}
    }
    void showPart(){
     if(!model)return;
     for(size_t i=0;i<42;++i){
      auto value=model->fields.at(size_t(part))[i].value;
      fields[i].setText(juce::String(value),false);fields[i].setEnabled(!value.empty());
     }
     invalid=false;
    }
    bool store(){
     if(!model)return false;
     auto copy=*model;
     for(size_t i=0;i<42;++i)if(fields[i].isEnabled()){
      auto v=fields[i].getText().toStdString();
      if(v!=copy.fields[size_t(part)][i].value)try{copy.set(size_t(part),i,v);}
      catch(const std::exception&){invalid=true;info.setText("Invalid "+labels[i].getText(),juce::dontSendNotification);return false;}
     }
     *model=std::move(copy);invalid=false;return true;
    }
    void timerCallback()override{
     if(!model&&processor.productionReady.load())reload();
     int stage=processor.editStage.load();apply.setEnabled(model!=nullptr&&stage!=1);
     if(!invalid&&model)info.setText(stage==1?"Loading...":stage==2?"Bank rejected. Previous sound retained.":"SOUND LAB 96   /   Effective bank",juce::dontSendNotification);
    }
    SoundLabProcessor& processor;juce::Label info;juce::ComboBox role;juce::TextButton apply,revert;
    std::array<juce::TextEditor,42> fields;std::array<juce::Label,42> labels;
    std::unique_ptr<sl96::BankEdit> model;int part=0;bool invalid=false;
  };
  return new BankEditor(*this);
 }
 std::string bankCopy(){std::lock_guard lock(bankMutex);return bankText;}
 void submit(std::string text,bool refresh=false){
  const auto serial=++editSerial;
  const auto rate=currentRate.load();
  if(rate<=0){std::lock_guard lock(bankMutex);bankText=std::move(text);exact=true;editStage=0;if(refresh)++imported;return;}
  editStage=1;
  bankJobs.addJob([this,serial,rate,refresh,text=std::move(text)]{
   try{
    if(serial!=editSerial.load())return;
    std::istringstream input(text);auto next=std::make_unique<sl96::ProductionEngine>(rate);
    if(!next->load(input)||next->drumMode)throw std::runtime_error("Invalid bank");
    {
     const juce::CriticalSection::ScopedTryLockType guard(getCallbackLock());
     if(!guard.isLocked())throw std::runtime_error("Audio device busy");
     if(serial!=editSerial.load()||rate!=currentRate.load())return;
     productionDelay={};
     production.swap(next);productionFrame=0;lastTempo=0;exact=true;productionReady=true;
    }
    std::lock_guard lock(bankMutex);
    if(serial==editSerial.load()){bankText=text;editStage=0;if(refresh)++imported;}
   }catch(const std::exception&){if(serial==editSerial.load())editStage=2;}
  });
 }
 void getStateInformation(juce::MemoryBlock& dst)override{
  if(auto xml=state.copyState().createXml()){
   const auto text=bankCopy();
   if(!text.empty())xml->setAttribute("lab96BankV1",juce::Base64::toBase64(text.data(),text.size()));
   copyXmlToBinary(*xml,dst);
  }
 }
 void setStateInformation(const void* data,int size)override{
  if(auto xml=getXmlFromBinary(data,size))if(xml->hasTagName(state.state.getType())){
   if(xml->hasAttribute("lab96BankV1")){
    auto encoded=xml->getStringAttribute("lab96BankV1");juce::MemoryOutputStream out;
    if(encoded.length()>1400000||!juce::Base64::convertFromBase64(out,encoded))return;
    std::string text(static_cast<const char*>(out.getData()),out.getDataSize());
    try{sl96::BankEdit check(text);}catch(const std::exception&){return;}
    xml->removeAttribute("lab96BankV1");submit(std::move(text),true);
   }
   state.replaceState(juce::ValueTree::fromXml(*xml));
  }
 }
private:
 const std::string productionBank=bankEnvironment();
 std::atomic<bool> exact{!productionBank.empty()};
 std::atomic<double> currentRate{0};std::atomic<int> editStage{0},imported{0};
 std::atomic<uint64_t> editSerial{0};std::mutex bankMutex;std::string bankText;
 sl96::ProductionLatency productionDelay;
 std::unique_ptr<sl96::ProductionEngine> production;
 std::atomic<bool> productionReady{false};
 juce::ThreadPool bankJobs{1};
 uint64_t productionFrame=0;int lastTempo=0;
 void processProduction(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi){
  if(!production||audio.getNumChannels()<2){midi.clear();return;}
  double bpm=120;
  if(auto* h=getPlayHead())if(auto p=h->getPosition())if(auto t=p->getBpm())if(std::isfinite(*t)&&*t>=30&&*t<=300)bpm=*t;
  const int tempo=int(std::llround(60000000./bpm));
  if(tempo!=lastTempo){if(!production->dispatch({productionFrame,0,15,tempo,0},productionFrame)){midi.clear();return;}lastTempo=tempo;}
  auto it=midi.begin();const auto end=midi.end();
  auto* l=audio.getWritePointer(0);auto* r=audio.getWritePointer(1);
  for(int n=0;n<audio.getNumSamples();++n,++productionFrame){
   while(it!=end&&(*it).samplePosition<=n){auto m=*it;++it;if(m.numBytes<3)continue;
    int status=m.data[0],ch=status&15,type=status>>4;
    if(ch<8&&(type==8||type==9||type==11||type==14))production->dispatch({productionFrame,ch,type,m.data[1],m.data[2]},productionFrame);
   }
   double a=0,b=0;for(int ch=0;ch<8;++ch){double x,y;production->samplePart(ch,x,y);a+=x;b+=y;}
   productionDelay.process(a,b,production->tapeActive);
   l[n]=std::isfinite(a)?float(sl96::clamp(a,-1.,1.)):0.f;r[n]=std::isfinite(b)?float(sl96::clamp(b,-1.,1.)):0.f;
  }
  midi.clear();
 }
 static constexpr std::array<const char*,8> ids={"brightness","body","width","attack","hardness","duration","level","multi"};
 static juce::String gateId(int ch,int k){return "part"+juce::String(ch+1)+".gate."+(k?"pattern":"depth");}
 static juce::String tapeId(int ch,int k){static const char* names[]={"driveDb","tone","mix","outputDb"};return "part"+juce::String(ch+1)+".tape."+names[k];}
 static juce::String phraseId(int ch,int m){return "part"+juce::String(ch+1)+".macro."+juce::String(m+1);}
 static juce::String eqRateId(int ch,int k){return "part"+juce::String(ch+1)+".eq.lfo"+juce::String(k+1)+".rate";}
 static juce::String eqId(int ch,int b,int k){static const char* n[]={"type","hz","gain","q","lfoOct","lfoDb","phase","lfoSource"};return "part"+juce::String(ch+1)+".eq."+juce::String(b+1)+"."+n[k];}
 static juce::AudioProcessorValueTreeState::ParameterLayout layout(){juce::AudioProcessorValueTreeState::ParameterLayout p;const char* labels[]={"Brillo","Cuerpo","Anchura","Ataque","Dureza","Duracion","Nivel"};float defaults[]={.65f,.24f,.7f,.2f,.25f,.4f,.7f};for(int i=0;i<7;++i)p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[i],1},labels[i],juce::NormalisableRange<float>{0,1},defaults[i]));p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[7],1},"Multi",false));
  const char* names[]={"Open","Space","Punch","Motion","Lift","Width","Length","Swirl"};
  for(int ch=0;ch<8;++ch)for(int m=0;m<8;++m)p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{phraseId(ch,m),1},"Part "+juce::String(ch+1)+" "+names[m],juce::NormalisableRange<float>{0,1},(m==0||m==5||m==6)?.5f:0.f));
  for(int ch=0;ch<8;++ch)for(int k=0;k<2;++k){juce::NormalisableRange<float> rg{.05f,12.f};rg.setSkewForCentre(.4f);p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{eqRateId(ch,k),1},"Part "+juce::String(ch+1)+" EQ LFO "+juce::String(k+1)+" Hz",rg,k?.13f:.4f));}
  const char* en[]={"Type","Hz","Gain dB","Q","LFO oct","LFO dB","Stereo phase","LFO source"};
  const float lo[]={0,20,-18,.3f,-3,-12,0,0},hi[]={5,20000,18,12,3,12,180,1},df[]={0,1000,0,.7071068f,0,0,0,0};
  for(int ch=0;ch<8;++ch)for(int b=0;b<5;++b)for(int k=0;k<8;++k){auto label="Part "+juce::String(ch+1)+" EQ "+juce::String(b+1)+" "+en[k];juce::NormalisableRange<float> rg{lo[k],hi[k],(k==0||k==7)?1.f:0.f};if(k==1||k==3)rg.setSkewForCentre(k==1?1000.f:1.f);p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{eqId(ch,b,k),1},label,rg,df[k]));}
  const char* tn[]={"Tape drive dB","Tape tone","Tape mix","Tape output dB"};const float tl[]={0,0,0,-12},th[]={18,1,1,6},td[]={6,.35f,0,0};
  for(int ch=0;ch<8;++ch)for(int k=0;k<4;++k)p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{tapeId(ch,k),1},"Part "+juce::String(ch+1)+" "+tn[k],juce::NormalisableRange<float>{tl[k],th[k]},td[k]));
  juce::StringArray gates;for(auto& g:sl96::gatePatterns)gates.add(g.id);
  for(int ch=0;ch<8;++ch){p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{gateId(ch,0),1},"Part "+juce::String(ch+1)+" Gate depth",juce::NormalisableRange<float>{0,1},0.f));p.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{gateId(ch,1),1},"Part "+juce::String(ch+1)+" Gate pattern",gates,0));}
  return p;}
 juce::AudioProcessorValueTreeState state;std::array<std::atomic<float>*,8> values{};std::array<juce::SmoothedValue<float>,7> smooth{};std::unique_ptr<sl96::Engine> engine;std::vector<sl96::Effects> fx;std::array<std::array<std::atomic<float>*,8>,8> phraseValues{};std::array<std::array<float,8>,8> lastPhrase{};std::array<std::array<std::atomic<float>*,2>,8> eqRateValues{};std::array<std::array<std::array<std::atomic<float>*,8>,5>,8> eqValues{};std::array<std::array<std::array<float,8>,5>,8> lastEQ{};std::array<std::array<std::atomic<float>*,4>,8> tapeValues{};std::array<std::array<std::atomic<float>*,2>,8> gateValues{};std::array<std::array<float,2>,8> lastGate{};bool activeMulti=false;
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new SoundLabProcessor();}

