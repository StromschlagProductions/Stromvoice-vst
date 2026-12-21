#include "PluginEditor.h"
#include "PluginProcessor.h"
#include "Signals.h"
#include "Test.h"
#include <iostream>
void set(StromvoiceProcessor &p, const char *id, float v)
{
    auto *parameter = p.parameters.getParameter(id);
    parameter->setValueNotifyingHost(parameter->convertTo0to1(v));
}
// Calibration as stored by an older version, with makeup converted to the v1.2 DYNAMICS law.
voice::Profile storedForV12(const juce::XmlElement &calibration)
{
    voice::Profile p;
    for (size_t i = 0; i < voice::Profile::Count; ++i)
        p.v[i] = calibration.getDoubleAttribute(voice::Profile::names[i], p.v[i]);
    p.migrateDynamics();
    return p;
}
int main(int argc, char **argv)
{
    try
    {
        juce::ScopedJuceInitialiser_GUI gui;
        const auto titleFont = live::productFont();
        check(titleFont.getTypefacePtr() != nullptr && titleFont.getTypefacePtr()->getName() == "Selawik",
              "embedded product font");
        check(titleFont.getTypefaceStyle() == "Bold" && !titleFont.getFallbackEnabled(),
              "real bold face, no OS fallback");
        check(std::abs(titleFont.getHeight() - 38) < .01f, "release title font height");
        const auto badge = live::ZeroLatencyBadge::alignedRight(636, 67.5f);
        check(std::abs(badge.getCentreY() - 67.5f) < .01f && badge.getHeight() == 64,
              "release badge alignment");
        juce::MidiBuffer midi;
        auto p = std::make_unique<StromvoiceProcessor>(false);
        check(p->getName() == "Stromvoice", "DAW product name");
        check(p->getParameters().size() == 8, "existing seven plus appended Broadcast only");
        check(p->getBypassParameter() != nullptr, "host bypass parameter");
        for (double sr : {44100., 48000., 96000., 192000.})
            for (int channels : {1, 2})
                for (int block : {1, 31, 512, 2048})
                {
                    auto layout = p->getBusesLayout();
                    layout.inputBuses.set(0, channels == 1 ? juce::AudioChannelSet::mono()
                                                           : juce::AudioChannelSet::stereo());
                    layout.outputBuses = layout.inputBuses;
                    check(p->setBusesLayout(layout), "mono / stereo");
                    p->prepareToPlay(sr, block);
                    check(p->getLatencySamples() == 0, "reported host latency exactly zero");
                    juce::AudioBuffer<float> audio(channels, block);
                    audio.clear();
                    for (int c = 0; c < channels; ++c)
                        audio.setSample(c, 0, .2f);
                    p->processBlock(audio, midi);
                    check(std::abs(audio.getSample(0, 0)) > .01f,
                          "first sample response; no processing delay");
                }
        p = std::make_unique<StromvoiceProcessor>(false);
        p->prepareToPlay(48000, 256);
        p->requestLearn(1);
        juce::AudioBuffer<double> audio(2, 256);
        for (int k = 0; k < 4700; ++k)
        {
            for (int i = 0; i < 256; ++i)
            {
                const double v = speechSample(uint64_t(k * 256 + i), 48000);
                audio.setSample(0, i, v);
                audio.setSample(1, i, -v);
            }
            p->processBlock(audio, midi);
            p->engine.serviceAnalysis();
        }
        check(p->engine.status.load() == voice::LearnStatus::Calibrated, "processor calibration succeeds");
        const auto profile = p->currentProfile();
        set(*p, "sv_input", 6);
        set(*p, "sv_clean", 62);
        set(*p, "sv_enhance", 38);
        set(*p, "sv_dynamics", 77);
        set(*p, "sv_output", -3);
        set(*p, "sv_dereverb", 73);
        set(*p, "sv_broadcast", 1);
        p->rememberEditorWidth(825);
        juce::MemoryBlock state;
        p->getStateInformation(state);
        if (argc > 1)
            check(
                juce::File(juce::String::fromUTF8(argv[1])).replaceWithData(state.getData(), state.getSize()),
                "write actual learned state for native wrapper integration");
        auto restored = std::make_unique<StromvoiceProcessor>(false);
        restored->setStateInformation(state.getData(), int(state.getSize()));
        for (size_t i = 0; i < profile.v.size(); ++i)
            if (std::abs(restored->currentProfile().v[i] - profile.v[i]) > 1e-9)
                std::cerr << "profile mismatch " << i << ": " << profile.v[i] << " vs "
                          << restored->currentProfile().v[i] << "\n";
        check(restored->currentProfile().v == profile.v, "calibration restored even before audio starts");
        check(restored->editorWidth() == 825, "window recall");
        for (const char *id : {"sv_input", "sv_clean", "sv_enhance", "sv_dynamics", "sv_output", "sv_bypass",
                               "sv_dereverb", "sv_broadcast"})
            check(restored->parameters.getRawParameterValue(id)->load() ==
                      p->parameters.getRawParameterValue(id)->load(),
                  "parameter recall");
        juce::MemoryBlock repeat;
        restored->getStateInformation(repeat);
        check(repeat == state, "full state round trip before audio");
        restored->prepareToPlay(48000, 256);
        audio.clear();
        restored->processBlock(audio, midi);
        check(restored->currentProfile().v == profile.v, "profile consumed without mutation");
        restored->getStateInformation(repeat);
        check(repeat == state, "full state round trip after audio");
        const char bad[]{'n', 'o', 't', 'x', 'm', 'l'};
        restored->setStateInformation(bad, 6);
        juce::MemoryBlock afterBad;
        restored->getStateInformation(afterBad);
        check(afterBad == state, "malformed state ignored");
        for (int variant = 0; variant < 5; ++variant)
        {
            auto xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
            if (variant == 0)
                xml->setAttribute("schema", 99);
            if (variant == 1)
                xml->getChildByName("CALIBRATION")->setAttribute("hp", 500);
            if (variant == 2)
                xml->getChildByName("CALIBRATION")->setAttribute("body", "nan");
            if (variant == 3)
                xml->addChildElement(new juce::XmlElement(*xml->getChildByName("CALIBRATION")));
            if (variant == 4)
                xml->addChildElement(new juce::XmlElement(*xml->getChildElement(0)));
            juce::MemoryBlock badState;
            juce::AudioProcessor::copyXmlToBinary(*xml, badState);
            restored->setStateInformation(badState.getData(), int(badState.getSize()));
            restored->getStateInformation(afterBad);
            check(afterBad == state, "invalid structured state rejected atomically");
        }
        // Load bytes generated by the actual previous v0.3 processor, not rewritten v0.4 XML.
        if (argc > 1)
        {
            juce::MemoryBlock old03;
            check(juce::File(juce::String::fromUTF8(argv[1]))
                      .getSiblingFile("calibration-v03.bin")
                      .loadFileAsData(old03),
                  "genuine v0.3 state fixture");
            auto original03 = juce::AudioProcessor::getXmlFromBinary(old03.getData(), int(old03.getSize()));
            check(original03 && original03->getIntAttribute("schema") == 3, "fixture really schema3");
            auto compatibility = std::make_unique<StromvoiceProcessor>(false);
            set(*compatibility, "sv_dereverb", 91);
            compatibility->setStateInformation(old03.getData(), int(old03.getSize()));
            check(compatibility->parameters.getRawParameterValue("sv_dereverb")->load() == 0,
                  "old project explicitly resets added stage to zero");
            for (const char *id :
                 {"sv_input", "sv_clean", "sv_enhance", "sv_dynamics", "sv_output", "sv_bypass"})
                for (auto *child : original03->getChildIterator())
                    if (child->getStringAttribute("id") == id)
                        check(compatibility->parameters.getRawParameterValue(id)->load() ==
                                  float(child->getDoubleAttribute("value")),
                              "genuine v0.3 parameter preserved");
            check(compatibility->currentProfile().v[voice::Profile::DeessRelearn] == 1,
                  "old valid profile requests DE-ESS learning without discarding DYNAMICS");
            for (size_t i = 0; i < 34; ++i)
                if (i != voice::Profile::Deess && i != voice::Profile::DeessRatio &&
                    i != voice::Profile::DeessHz)
                    check(std::abs(compatibility->currentProfile().v[i] -
                                   storedForV12(*original03->getChildByName("CALIBRATION")).v[i]) < 1e-9,
                          "genuine v0.3 DYNAMICS/EQ calibration preserved");
        }
        if (argc > 1)
        {
            juce::MemoryBlock old04;
            check(juce::File(juce::String::fromUTF8(argv[1]))
                      .getSiblingFile("calibration-v04.bin")
                      .loadFileAsData(old04),
                  "genuine v0.4 state fixture");
            auto oldXml = juce::AudioProcessor::getXmlFromBinary(old04.getData(), int(old04.getSize()));
            check(oldXml && oldXml->getIntAttribute("schema") == 4, "fixture is original v0.4 schema4");
            auto migrated04 = std::make_unique<StromvoiceProcessor>(false);
            migrated04->setStateInformation(old04.getData(), int(old04.getSize()));
            check(migrated04->parameters.getRawParameterValue("sv_dereverb")->load() == 73,
                  "v0.4 De-Reverb value retained");
            for (auto field : {voice::Profile::Comp, voice::Profile::FastComp, voice::Profile::Activity,
                               voice::Profile::Makeup25, voice::Profile::Makeup50, voice::Profile::Makeup75,
                               voice::Profile::Makeup100})
                check(std::abs(migrated04->currentProfile().v[size_t(field)] -
                               storedForV12(*oldXml->getChildByName("CALIBRATION")).v[size_t(field)]) < 1e-9,
                      "v0.4 learned DYNAMICS retained");
            check(migrated04->currentProfile().v[voice::Profile::EchoMs] == 0,
                  "old project gets no invented echo model");
        }
        if (argc > 1)
        {
            juce::MemoryBlock old05;
            check(juce::File(juce::String::fromUTF8(argv[1]))
                      .getSiblingFile("calibration-v05.bin")
                      .loadFileAsData(old05),
                  "genuine synthetic v0.5 fixture");
            auto old = juce::AudioProcessor::getXmlFromBinary(old05.getData(), int(old05.getSize()));
            check(old && old->getChildByName("CALIBRATION")->getIntAttribute("model") == 4,
                  "fixture really model4");
            auto migrated = std::make_unique<StromvoiceProcessor>(false);
            migrated->setStateInformation(old05.getData(), int(old05.getSize()));
            const auto imported = migrated->currentProfile();
            for (size_t field = 0; field < voice::Profile::Count; ++field)
                if (field != voice::Profile::DeessRatio && field != voice::Profile::DeessRelearn &&
                    field != voice::Profile::DeessHz)
                    check(std::abs(imported.v[field] -
                                   storedForV12(*old->getChildByName("CALIBRATION")).v[field]) < 1e-9,
                          "v0.5 DYNAMICS/CLEAN/EQ/echo calibration retained");
        }
        if (argc > 1)
        {
            juce::MemoryBlock old06;
            check(juce::File(juce::String::fromUTF8(argv[1]))
                      .getSiblingFile("calibration-v06.bin")
                      .loadFileAsData(old06),
                  "genuine synthetic v0.6 fixture");
            auto old = juce::AudioProcessor::getXmlFromBinary(old06.getData(), int(old06.getSize()));
            check(old && old->getChildByName("CALIBRATION")->getIntAttribute("model") == 5,
                  "v0.6 fixture really model5");
            auto migrated = std::make_unique<StromvoiceProcessor>(false);
            migrated->setStateInformation(old06.getData(), int(old06.getSize()));
            for (size_t field = 0; field < voice::Profile::Count; ++field)
                if (field != voice::Profile::DeessHz && field != voice::Profile::DeessRelearn)
                    check(std::abs(migrated->currentProfile().v[field] -
                                   storedForV12(*old->getChildByName("CALIBRATION")).v[field]) < 1e-9,
                          "model5 preserves calibration outside the intentionally replaced de-esser");
            // A formerly qualified echo changes the de-esser detector path, not the state layout.
            auto *cal = old->getChildByName("CALIBRATION");
            cal->setAttribute("echoMs", 31);
            cal->setAttribute("echoGain", .5);
            cal->setAttribute("echoConfidence", 1);
            cal->setAttribute("deessRelearn", 0);
            juce::MemoryBlock qualified;
            juce::AudioProcessor::copyXmlToBinary(*old, qualified);
            migrated->setStateInformation(qualified.getData(), int(qualified.getSize()));
            check(migrated->currentProfile().v[voice::Profile::DeessRelearn] == 1,
                  "only formerly qualified echo requests OPTIONAL detector recalibration");
            check(migrated->currentProfile().v[voice::Profile::EchoMs] == 31,
                  "legacy echo values retained for state roundtrip, ignored by new sustain audio");
        }
        if (argc > 1)
        {
            juce::MemoryBlock old07;
            check(juce::File(juce::String::fromUTF8(argv[1]))
                      .getSiblingFile("calibration-v07.bin")
                      .loadFileAsData(old07),
                  "genuine synthetic v0.7 fixture");
            auto old = juce::AudioProcessor::getXmlFromBinary(old07.getData(), int(old07.getSize()));
            auto *cal = old->getChildByName("CALIBRATION");
            check(cal->getIntAttribute("model") == 6, "v0.7 fixture really model6");
            auto migrated = std::make_unique<StromvoiceProcessor>(false);
            migrated->setStateInformation(old07.getData(), int(old07.getSize()));
            for (size_t field = 0; field < voice::Profile::Count; ++field)
                if (field != voice::Profile::DeessHz && field != voice::Profile::DeessRelearn)
                    check(std::abs(migrated->currentProfile().v[field] -
                                   storedForV12(*cal).v[field]) < 1e-9,
                          "v0.7 calibration retained outside deliberate Natural range migration");
            check(std::abs(migrated->currentProfile().v[voice::Profile::DeessHz] -
                           std::clamp(cal->getDoubleAttribute("deessHz") * .85, 4000., 7500.)) < 1e-9,
                  "old detector centre maps to Natural lower band edge");
            for (auto *parameter : migrated->getParameters())
                if (auto *identified = dynamic_cast<juce::AudioProcessorParameterWithID *>(parameter))
                    for (auto *child : old->getChildIterator())
                        if (child->getStringAttribute("id") == identified->paramID)
                            check(std::abs(
                                      migrated->parameters.getRawParameterValue(identified->paramID)->load() -
                                      child->getDoubleAttribute("value")) < 1e-6,
                                  "all v0.7 host parameter values and automation mappings retained");
            juce::MemoryBlock roundtrip;
            migrated->getStateInformation(roundtrip);
            auto saved =
                juce::AudioProcessor::getXmlFromBinary(roundtrip.getData(), int(roundtrip.getSize()));
            check(saved->getChildByName("CALIBRATION")->getIntAttribute("model") == 7,
                  "migrated save is model7");
        }
        if (argc > 1)
        {
            juce::MemoryBlock old10actual;
            check(juce::File(juce::String::fromUTF8(argv[1]))
                      .getSiblingFile("calibration-v10.bin")
                      .loadFileAsData(old10actual),
                  "genuine v1.0 Windows DLL state fixture");
            auto old =
                juce::AudioProcessor::getXmlFromBinary(old10actual.getData(), int(old10actual.getSize()));
            check(old->getIntAttribute("schema") == 5 &&
                      old->getChildByName("CALIBRATION")->getIntAttribute("model") == 7,
                  "official v1.0 fixture layout");
            auto imported = std::make_unique<StromvoiceProcessor>(false);
            set(*imported, "sv_broadcast", 1);
            imported->setStateInformation(old10actual.getData(), int(old10actual.getSize()));
            check(imported->parameters.getRawParameterValue("sv_broadcast")->load() == 0,
                  "genuine old v1.0 state disables previously active Broadcast");
            for (size_t i = 0; i < voice::Profile::Count; ++i)
                check(std::abs(
                          imported->currentProfile().v[i] -
                          storedForV12(*old->getChildByName("CALIBRATION")).v[i]) <
                          1e-9,
                      "actual v1.0 calibration retained, makeup converted");
            check(imported->editorWidth() == old->getIntAttribute("uiW"),
                  "actual v1.0 window geometry retained");
            for (auto *child : old->getChildIterator())
                if (child->hasTagName("PARAM"))
                    check(std::abs(imported->parameters.getRawParameterValue(child->getStringAttribute("id"))
                                       ->load() -
                                   child->getDoubleAttribute("value")) < 1e-6,
                          "genuine v1.0 parameter mapping/value retained");
        }
        // A genuine model7-shaped v1.0 state must force a currently active new mode OFF.
        auto old10 = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
        old10->setAttribute("schema", 5);
        for (auto *child : old10->getChildIterator())
            if (child->getStringAttribute("id") == "sv_broadcast")
            {
                old10->removeChildElement(child, true);
                break;
            }
        juce::MemoryBlock old10state;
        juce::AudioProcessor::copyXmlToBinary(*old10, old10state);
        auto compatibility10 = std::make_unique<StromvoiceProcessor>(false);
        set(*compatibility10, "sv_broadcast", 1);
        compatibility10->setStateInformation(old10state.getData(), int(old10state.getSize()));
        check(compatibility10->parameters.getRawParameterValue("sv_broadcast")->load() == 0,
              "v1.0 loading forces Broadcast OFF even after ON");
        check(compatibility10->currentProfile().v == profile.v, "v1.0 model7 calibration is unchanged");
        check(restored->parameters.getRawParameterValue("sv_broadcast")->load() == 1,
              "new Broadcast state recalled ON");
        {
            // A v1.0/v1.1 state carries no DYNAMICS marker: convert makeup once, never a second time.
            auto unmarked = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
            auto *calibration = unmarked->getChildByName("CALIBRATION");
            check(calibration->getIntAttribute("dynamics") == 2, "v1.2 state is marked");
            calibration->removeAttribute("dynamics");
            juce::MemoryBlock olderState, again;
            juce::AudioProcessor::copyXmlToBinary(*unmarked, olderState);
            auto older = std::make_unique<StromvoiceProcessor>(false);
            older->setStateInformation(olderState.getData(), int(olderState.getSize()));
            auto converted = profile;
            converted.migrateDynamics();
            check(older->currentProfile().v == converted.v && converted.v != profile.v,
                  "v1.1 makeup converted to the v1.2 DYNAMICS law");
            older->getStateInformation(again);
            auto second = std::make_unique<StromvoiceProcessor>(false);
            second->setStateInformation(again.getData(), int(again.getSize()));
            check(second->currentProfile().v == converted.v, "conversion happens only once");
        }
        // A genuine model2-shaped state preserves automation but requires new detector/makeup learning.
        auto v2xml = juce::AudioProcessor::getXmlFromBinary(state.getData(), int(state.getSize()));
        v2xml->setAttribute("schema", 2);
        for (auto *child : v2xml->getChildIterator())
            if (child->getStringAttribute("id") == "sv_broadcast")
            {
                v2xml->removeChildElement(child, true);
                break;
            }
        for (auto *child : v2xml->getChildIterator())
            if (child->getStringAttribute("id") == "sv_dereverb")
            {
                v2xml->removeChildElement(child, true);
                break;
            }
        auto *v2cal = v2xml->getChildByName("CALIBRATION");
        v2cal->setAttribute("model", 2);
        for (size_t i = 28; i < voice::Profile::names.size(); ++i)
            v2cal->removeAttribute(voice::Profile::names[i]);
        juce::MemoryBlock v2state;
        juce::AudioProcessor::copyXmlToBinary(*v2xml, v2state);
        auto v2migrated = std::make_unique<StromvoiceProcessor>(false);
        v2migrated->setStateInformation(v2state.getData(), int(v2state.getSize()));
        check(v2migrated->parameters.getRawParameterValue("sv_dynamics")->load() == 77,
              "v0.2 automation retained");
        check(v2migrated->currentProfile().v[voice::Profile::Valid] == 0 &&
                  v2migrated->currentProfile().v[voice::Profile::Relearn] == 1,
              "v0.2 calibration requires new LEARN");
        // Old host automation/geometry survives; incompatible v0.1 calibration explicitly requests LEARN.
        auto legacy = p->parameters.copyState();
        while (legacy.getChildWithName("CALIBRATION").isValid())
            legacy.removeChild(legacy.getChildWithName("CALIBRATION"), nullptr);
        legacy.setProperty("schema", 1, nullptr);
        for (auto child : legacy)
            if (child["id"].toString() == "sv_broadcast")
            {
                legacy.removeChild(child, nullptr);
                break;
            }
        for (auto child : legacy)
            if (child["id"].toString() == "sv_dereverb")
            {
                legacy.removeChild(child, nullptr);
                break;
            }
        legacy.setProperty("uiW", 990, nullptr);
        juce::ValueTree oldCalibration("CALIBRATION");
        const std::array<double, 17> oldValues{75,  -.6, 1,   .2, -24, -56, -29,  6000, 0,
                                               -24, -12, -65, 18, .75, 1,   1000, 0};
        for (size_t i = 0; i < oldValues.size(); ++i)
            oldCalibration.setProperty(voice::Profile::names[i], oldValues[i], nullptr);
        legacy.addChild(oldCalibration, -1, nullptr);
        juce::MemoryBlock oldState;
        juce::AudioProcessor::copyXmlToBinary(*legacy.createXml(), oldState);
        auto migrated = std::make_unique<StromvoiceProcessor>(false);
        migrated->setStateInformation(oldState.getData(), int(oldState.getSize()));
        check(migrated->editorWidth() == 990, "legacy geometry retained");
        check(migrated->parameters.getRawParameterValue("sv_dynamics")->load() == 77,
              "legacy host parameter ID/value retained");
        check(migrated->currentProfile().v[voice::Profile::Valid] == 0 &&
                  migrated->currentProfile().v[voice::Profile::HP] == 90,
              "legacy calibration replaced by new low-cut factory model");
        migrated->prepareToPlay(48000, 256);
        audio.clear();
        migrated->processBlock(audio, midi);
        check(migrated->engine.status.load() == voice::LearnStatus::Relearn,
              "legacy calibration visibly requests relearn");
        migrated->getStateInformation(oldState);
        auto migratedXml =
            juce::AudioProcessor::getXmlFromBinary(oldState.getData(), int(oldState.getSize()));
        check(migratedXml->getIntAttribute("schema") == 6 &&
                  migratedXml->getChildByName("CALIBRATION")->getIntAttribute("model") == 7,
              "migration is saved as schema6/model7");
        auto asynchronous = std::make_unique<StromvoiceProcessor>();
        asynchronous->prepareToPlay(48000, 512);
        std::unique_ptr<juce::AudioProcessorEditor> asyncEditor(asynchronous->createEditor());
        std::function<bool(juce::Component &)> triggerLearn = [&](juce::Component &component)
        {
            if (auto *button = dynamic_cast<juce::TextButton *>(&component))
                if (button->getButtonText() == "LEARN VOICE")
                {
                    button->onClick();
                    return true;
                }
            for (int i = 0; i < component.getNumChildComponents(); ++i)
                if (triggerLearn(*component.getChildComponent(i)))
                    return true;
            return false;
        };
        check(triggerLearn(*asyncEditor), "real editor LEARN handler");
        juce::AudioBuffer<float> asyncBuffer(2, 512);
        for (int block = 0; block < 2470; ++block)
        {
            for (int i = 0; i < 512; ++i)
            {
                const float v = float(speechSample(uint64_t(block * 512 + i), 48000));
                asyncBuffer.setSample(0, i, v);
                asyncBuffer.setSample(1, i, -v);
            }
            asynchronous->processBlock(asyncBuffer, midi);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        juce::AudioBuffer<float> drain(2, 0);
        for (int wait = 0; wait < 15000 && asynchronous->engine.status.load() == voice::LearnStatus::Learning;
             ++wait)
        {
            asynchronous->processBlock(drain, midi);
            std::this_thread::sleep_for(std::chrono::milliseconds(1));
        }
        check(asynchronous->engine.status.load() == voice::LearnStatus::Calibrated &&
                  asynchronous->currentProfile().v[voice::Profile::Valid] == 1,
              "background worker calibration reaches actual processor");
        asyncEditor.reset();
        asynchronous->releaseResources();
        // Background consumer lifecycle, including repeated host prepare/release.
        auto background = std::make_unique<StromvoiceProcessor>();
        for (int n = 0; n < 3; ++n)
        {
            background->prepareToPlay(n % 2 ? 44100 : 48000, 256);
            audio.clear();
            background->processBlock(audio, midi);
            background->releaseResources();
        }
        set(*restored, "sv_bypass", 1);
        for (int k = 0; k < 500; ++k)
        {
            audio.clear();
            restored->processBlock(audio, midi);
        }
        audio.setSample(0, 0, .125);
        audio.setSample(1, 0, -.25);
        restored->processBlock(audio, midi);
        check(audio.getSample(0, 0) == .125 && audio.getSample(1, 0) == -.25, "processor full bypass exact");
        const double tiny = std::numeric_limits<double>::denorm_min() * 2;
        audio.clear();
        audio.setSample(0, 0, tiny);
        restored->processBlock(audio, midi);
        check(audio.getSample(0, 0) == tiny, "double dry subnormal preserved");
        juce::AudioBuffer<float> tinyFloat(2, 1);
        tinyFloat.clear();
        const float tinyF = std::numeric_limits<float>::denorm_min() * 2;
        tinyFloat.setSample(0, 0, tinyF);
        restored->processBlock(tinyFloat, midi);
        check(tinyFloat.getSample(0, 0) == tinyF, "float dry subnormal preserved");
        // Proportional transformed surface, layout geometry, direct and state-driven size recall.
        std::unique_ptr<juce::AudioProcessorEditor> editor(restored->createEditor());
        auto *actual = static_cast<StromvoiceEditor *>(editor.get());
        for (int scale : {75, 100, 125, 150, 200})
        {
            const int w = 660 * scale / 100;
            editor->setSize(w, live::EditorGeometry::heightFor(w));
            for (int state : {0, 1, 2})
            {
                (void)state; // State-independent sustain caption, no learned echo status.
                check(actual->layoutProblems().isEmpty(),
                      actual->layoutProblems().joinIntoString("; ").toStdString());
            }
            check(std::abs(actual->contentScale() - float(scale) / 100) < .002f, "uniform GUI scale");
        }
        check(live::EditorGeometry::fitToScreen(1320, 1280, 900) == 698, "screen fit preserves aspect");
        std::cout << "PASS " << checks << " processor/GUI checks\n";
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
