// A real native editor host. OS mouse/key input comes from the separate QA driver process.
#include "PluginEditor.h"
#include <iostream>
#if JUCE_LINUX
#include <dlfcn.h>
#endif
class MouseHost final : private juce::Timer, public juce::MouseListener
{
  public:
    std::unique_ptr<StromvoiceProcessor> processor = std::make_unique<StromvoiceProcessor>(false);
    juce::DocumentWindow window{"Stromvoice native mouse test", live::chassis, 0};
    juce::File folder;
    int requestedScale = 100, ticks = 0;
    juce::String lastEvent;
    void mouseDown(const juce::MouseEvent &e) override
    {
        lastEvent = "DOWN " + e.eventComponent->getName();
        std::cout << lastEvent << std::endl;
    }
    void mouseUp(const juce::MouseEvent &e) override
    {
        lastEvent = "UP " + e.eventComponent->getName();
        std::cout << lastEvent << std::endl;
    }
    MouseHost(const juce::File &destination, int percent) : folder(destination), requestedScale(percent)
    {
        folder.createDirectory();
        processor->prepareToPlay(48000, 512);
        window.setUsingNativeTitleBar(false);
        window.setContentOwned(processor->createEditor(), true);
        int width = 660 * percent / 100;
        if (const auto *screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            width = live::EditorGeometry::fitToScreen(width, screen->userArea.getWidth() - 40,
                                                      screen->userArea.getHeight() - 80);
        window.centreWithSize(width + 2, live::EditorGeometry::heightFor(width) + 30);
        window.addMouseListener(this, true);
        window.setVisible(true);
        window.toFront(true);
        juce::AudioBuffer<float> silence(2, 512);
        silence.clear();
        juce::MidiBuffer midi;
        processor->processBlock(silence, midi);
        processor->engine.serviceAnalysis();
        startTimer(40);
    }
    juce::Component *find(const juce::String &name, juce::Component *root = nullptr)
    {
        if (!root)
            root = window.getContentComponent();
        if (root->getName() == name)
            return root;
        for (int i = 0; i < root->getNumChildComponents(); ++i)
            if (auto *p = find(name, root->getChildComponent(i)))
                return p;
        return nullptr;
    }
    void capture(const char *trigger, const char *image)
    {
        auto request = folder.getChildFile(trigger);
        if (!request.existsAsFile())
            return;
        request.deleteFile();
        auto file = folder.getChildFile(image);
        file.deleteFile();
        juce::FileOutputStream stream(file);
        juce::PNGImageFormat().writeImageToStream(window.createComponentSnapshot(window.getLocalBounds()),
                                                  stream);
    }
    void timerCallback() override
    {
        if (folder.getChildFile("stop").existsAsFile())
        {
            stopTimer();
            juce::JUCEApplication::quit();
            return;
        }
        auto *obj = new juce::DynamicObject();
        obj->setProperty("ready", ++ticks >= 5);
        obj->setProperty("last_mouse_event", lastEvent);
        obj->setProperty("input", processor->parameters.getRawParameterValue("sv_input")->load());
        obj->setProperty("broadcast", processor->parameters.getRawParameterValue("sv_broadcast")->load());
        obj->setProperty("output", processor->parameters.getRawParameterValue("sv_output")->load());
        obj->setProperty("requested_scale", requestedScale);
        obj->setProperty("editor_width", window.getContentComponent()->getWidth());
        const auto centre = window.getContentComponent()->getScreenBounds().getCentre();
        obj->setProperty("focus_x", centre.x);
        obj->setProperty("focus_y", centre.y);
        auto *controls = new juce::DynamicObject();
        for (const auto &name : {"Input Gain minus", "Input Gain plus", "Output Gain minus",
                                 "Output Gain plus", "Input Gain value", "Output Gain value", "Broadcast"})
            if (auto *c = find(name))
            {
                auto *item = new juce::DynamicObject();
                const auto p = c->getScreenBounds().getCentre();
                item->setProperty("x", p.x);
                item->setProperty("y", p.y);
                if (auto *label = dynamic_cast<juce::Label *>(c))
                {
                    item->setProperty("editing", label->getCurrentTextEditor() != nullptr);
                    item->setProperty("text", label->getText());
                }
                controls->setProperty(name, juce::var(item));
            }
        obj->setProperty("controls", juce::var(controls));
        auto temp = folder.getChildFile("state.tmp");
        temp.replaceWithText(juce::JSON::toString(juce::var(obj)));
        temp.moveFileTo(folder.getChildFile("state.json"));
        capture("capture-before", "mouse-before.png");
        capture("capture-after", "mouse-after.png");
    }
};
class MouseApplication final : public juce::JUCEApplication
{
  public:
    std::unique_ptr<MouseHost> host;
    const juce::String getApplicationName() override
    {
        return "Stromvoice native mouse QA";
    }
    const juce::String getApplicationVersion() override
    {
        return "0.5.0";
    }
    void initialise(const juce::String &) override
    {
        const auto args = getCommandLineParameterArray();
        if (args.size() != 2)
        {
            setApplicationReturnValue(2);
            quit();
            return;
        }
        host = std::make_unique<MouseHost>(juce::File(args[0]), args[1].getIntValue());
    }
    void shutdown() override
    {
        host.reset();
    }
};
START_JUCE_APPLICATION(MouseApplication)
