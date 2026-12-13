// Optional JUCE 8 adapter. Not compiled in the current environment.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "Core.hpp"
#include "Effects.hpp"
#include <memory>
class SoundLabProcessor final : public juce::AudioProcessor {
public:
 SoundLabProcessor(): AudioProcessor(BusesProperties().withOutput("Stereo",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"SoundLab96",layout()) {
  for(size_t i=0;i<ids.size();++i)values[i]=state.getRawParameterValue(ids[i]);
 }
 const juce::String getName()const override{return "Sound Lab 96";}
 bool acceptsMidi()const override{return true;} bool producesMidi()const override{return false;} bool isMidiEffect()const override{return false;}
 double getTailLengthSeconds()const override{return 3.0;}
 int getNumPrograms()override{return 1;} int getCurrentProgram()override{return 0;} void setCurrentProgram(int)override{} const juce::String getProgramName(int)override{return "Default";} void changeProgramName(int,const juce::String&)override{}
 bool isBusesLayoutSupported(const BusesLayout& l)const override{return l.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();}
 void prepareToPlay(double rate,int)override{engine=std::make_unique<sl96::Engine>(rate);fx.clear();for(int i=0;i<8;++i)fx.emplace_back(rate);for(size_t i=0;i<smooth.size();++i){smooth[i].reset(rate,.025);smooth[i].setCurrentAndTargetValue(values[i]->load());}activeMulti=false;}
 void releaseResources()override{engine.reset();fx.clear();}
 void processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi)override{
  juce::ScopedNoDenormals noDenormals;audio.clear();if(!engine||audio.getNumChannels()<2)return;
  bool multi=values[7]->load()>.5f;
  if(multi!=activeMulti){for(int ch=0;ch<8;++ch)engine->event(ch,11,123,0);activeMulti=multi;}
  for(size_t i=0;i<smooth.size();++i)smooth[i].setTargetValue(values[i]->load());
  auto it=midi.begin();auto end=midi.end();auto* l=audio.getWritePointer(0);auto* r=audio.getWritePointer(1);
  for(int n=0;n<audio.getNumSamples();++n){
   while(it!=end&&(*it).samplePosition<=n){auto m=*it;++it;if(m.numBytes<3)continue;int status=m.data[0],type=status>>4,ch=multi?status&15:0;if(type==8||type==9||type==11||type==14)engine->event(ch,type,m.data[1],m.data[2]);}
   std::array<float,7> macro{};for(size_t i=0;i<smooth.size();++i)macro[i]=smooth[i].getNextValue();
   for(int c=0;c<(multi?8:1);++c){auto& p=engine->parts[c].p;p.cut=300*std::exp2(4.8*macro[0]);p.sub=.5*macro[1];p.width=macro[2];p.attack=.004*std::exp2(7*macro[3]);p.drive=.8+1.4*macro[4];p.release=.05*std::exp2(5*macro[5]);p.gain=.18*macro[6];p.unison=3;}
   double a=0,b=0;for(int c=0;c<(multi?8:1);++c){double x=0,y=0;engine->parts[c].sample(x,y);fx[c].controlled(x,y,engine->parts[c].automation);a+=x;b+=y;}l[n]=float(sl96::clamp(a*.5,-1.,1.));r[n]=float(sl96::clamp(b*.5,-1.,1.));
  }midi.clear();
 }
 bool hasEditor()const override{return true;} juce::AudioProcessorEditor* createEditor()override{return new juce::GenericAudioProcessorEditor(*this);}
 void getStateInformation(juce::MemoryBlock& dst)override{if(auto xml=state.copyState().createXml())copyXmlToBinary(*xml,dst);}
 void setStateInformation(const void* data,int size)override{if(auto xml=getXmlFromBinary(data,size))if(xml->hasTagName(state.state.getType()))state.replaceState(juce::ValueTree::fromXml(*xml));}
private:
 static constexpr std::array<const char*,8> ids={"brightness","body","width","attack","hardness","duration","level","multi"};
 static juce::AudioProcessorValueTreeState::ParameterLayout layout(){juce::AudioProcessorValueTreeState::ParameterLayout p;const char* labels[]={"Brillo","Cuerpo","Anchura","Ataque","Dureza","Duracion","Nivel"};float defaults[]={.65f,.24f,.7f,.2f,.25f,.4f,.7f};for(int i=0;i<7;++i)p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ids[i],1},labels[i],juce::NormalisableRange<float>{0,1},defaults[i]));p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{ids[7],1},"Multi",false));return p;}
 juce::AudioProcessorValueTreeState state;std::array<std::atomic<float>*,8> values{};std::array<juce::SmoothedValue<float>,7> smooth{};std::unique_ptr<sl96::Engine> engine;std::vector<sl96::Effects> fx;bool activeMulti=false;
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter(){return new SoundLabProcessor();}
