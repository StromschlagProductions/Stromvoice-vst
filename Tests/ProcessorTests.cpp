#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Test.h"
#include "Signals.h"
#include <iostream>
void set(StromvoiceProcessor& p,const char* id,float v){auto* parameter=p.parameters.getParameter(id);parameter->setValueNotifyingHost(parameter->convertTo0to1(v));}
int main(){try{
    juce::ScopedJuceInitialiser_GUI gui;juce::MidiBuffer midi;
    auto p=std::make_unique<StromvoiceProcessor>();check(p->getName()=="Stromvoice","DAW product name");check(p->getParameters().size()==6,"five controls and bypass only");check(p->getBypassParameter()!=nullptr,"host bypass parameter");
    for(double sr:{44100.,48000.,96000.,192000.})for(int channels:{1,2})for(int block:{1,31,512,2048}) {
        auto layout=p->getBusesLayout();layout.inputBuses.set(0,channels==1?juce::AudioChannelSet::mono():juce::AudioChannelSet::stereo());layout.outputBuses=layout.inputBuses;
        check(p->setBusesLayout(layout),"mono / stereo");p->prepareToPlay(sr,block);check(p->getLatencySamples()==0,"reported host latency exactly zero");
        juce::AudioBuffer<float> audio(channels,block);audio.clear();for(int c=0;c<channels;++c)audio.setSample(c,0,.2f);p->processBlock(audio,midi);
        check(std::abs(audio.getSample(0,0))>.01f,"first sample response; no processing delay");
    }
    p=std::make_unique<StromvoiceProcessor>();p->prepareToPlay(48000,256);p->requestLearn(1);juce::AudioBuffer<double> audio(2,256);
    for(int k=0;k<4700;++k){for(int i=0;i<256;++i){const double v=speechSample(uint64_t(k*256+i),48000);audio.setSample(0,i,v);audio.setSample(1,i,-v);}p->processBlock(audio,midi);}
    check(p->engine.status.load()==voice::LearnStatus::Calibrated,"processor calibration succeeds");
    const auto profile=p->currentProfile();set(*p,"sv_input",6);set(*p,"sv_clean",62);set(*p,"sv_enhance",38);set(*p,"sv_dynamics",77);set(*p,"sv_output",-3);p->rememberEditorWidth(825);
    juce::MemoryBlock state;p->getStateInformation(state);auto restored=std::make_unique<StromvoiceProcessor>();restored->setStateInformation(state.getData(),int(state.getSize()));
    check(restored->currentProfile().v==profile.v,"calibration restored even before audio starts");
    check(restored->editorWidth()==825,"window recall");for(const char* id:{"sv_input","sv_clean","sv_enhance","sv_dynamics","sv_output","sv_bypass"})check(restored->parameters.getRawParameterValue(id)->load()==p->parameters.getRawParameterValue(id)->load(),"parameter recall");
    juce::MemoryBlock repeat;restored->getStateInformation(repeat);check(repeat==state,"full state round trip before audio");
    restored->prepareToPlay(48000,256);audio.clear();restored->processBlock(audio,midi);check(restored->currentProfile().v==profile.v,"profile consumed without mutation");
    restored->getStateInformation(repeat);check(repeat==state,"full state round trip after audio");
    const char bad[]{'n','o','t','x','m','l'};restored->setStateInformation(bad,6);juce::MemoryBlock afterBad;restored->getStateInformation(afterBad);check(afterBad==state,"malformed state ignored");
    set(*restored,"sv_bypass",1);for(int k=0;k<500;++k){audio.clear();restored->processBlock(audio,midi);}audio.setSample(0,0,.125);audio.setSample(1,0,-.25);restored->processBlock(audio,midi);check(audio.getSample(0,0)==.125&&audio.getSample(1,0)==-.25,"processor full bypass exact");
    // Proportional transformed surface, layout geometry, direct and state-driven size recall.
    std::unique_ptr<juce::AudioProcessorEditor> editor(restored->createEditor());auto* actual=static_cast<StromvoiceEditor*>(editor.get());
    for(int scale:{75,100,125,150,200}){const int w=660*scale/100;editor->setSize(w,live::EditorGeometry::heightFor(w));check(actual->layoutProblems().isEmpty(),actual->layoutProblems().joinIntoString("; ").toStdString());check(std::abs(actual->contentScale()-float(scale)/100)<.002f,"uniform GUI scale");}
    check(live::EditorGeometry::fitToScreen(1320,1280,900)==698,"screen fit preserves aspect");
    std::cout<<"PASS "<<checks<<" processor/GUI checks\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
