#pragma once
#include <juce_core/juce_core.h>
#include <stdexcept>
namespace lab96::exchange {
// Invoke only from a worker. Configuration comes from the user's local environment.
template<class Stop>
juce::File open(const juce::File& package,bool soundOnly,Stop cancelled){
    const auto env=[](const char* n){return juce::SystemStats::getEnvironmentVariable(n,{});};
    auto python=env("LAB96_PYTHON"),script=env("LAB96_PREVIEW_WORKER"),config=env("LAB96_PREVIEW_CONFIG");
    if(python.isEmpty()||script.isEmpty()||config.isEmpty())throw std::runtime_error("Configure Lab96 worker");
    auto dir=juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory)
        .getChildFile("Lab96").getChildFile("Imported").getChildFile(juce::Uuid().toString());
    juce::StringArray args{python,script,"--request",package.getFullPathName(),"--config",config,"--out",dir.getFullPathName()};
    if(soundOnly)args.add("--sound-only");
    juce::ChildProcess process;
    if(!process.start(args,0))throw std::runtime_error("Cannot launch Lab96 worker");
    const auto deadline=juce::Time::getMillisecondCounterHiRes()+600000.;
    while(!process.waitForProcessToFinish(50)){
        if(cancelled()||juce::Time::getMillisecondCounterHiRes()>deadline){
            process.kill();throw std::runtime_error("LAB96 import cancelled");
        }
    }
    const auto file=dir.getChildFile(soundOnly?"bank.txt":"rhythm.preview");
    if(process.getExitCode()!=0||!file.existsAsFile())throw std::runtime_error("Incompatible or missing LAB96 part");
    return file;
}
}
