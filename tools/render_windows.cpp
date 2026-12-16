#define NOMINMAX
#include "pluginterfaces/base/ibstream.h"
#include "pluginterfaces/base/ipluginbase.h"
#include "pluginterfaces/vst/ivstaudioprocessor.h"
#include "pluginterfaces/vst/ivstcomponent.h"
#include "pluginterfaces/vst/ivsthostapplication.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>
#include <windows.h>
using namespace Steinberg;
using namespace Steinberg::Vst;
struct Host : IHostApplication
{
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override
    {
        if (FUnknownPrivate::iidEqual(i, IHostApplication::iid) ||
            FUnknownPrivate::iidEqual(i, FUnknown::iid))
        {
            *o = this;
            return kResultOk;
        }
        *o = nullptr;
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override
    {
        return 1;
    }
    uint32 PLUGIN_API release() override
    {
        return 1;
    }
    tresult PLUGIN_API getName(String128 n) override
    {
        const char16_t *name = u"Stromvoice local offline diagnostic";
        std::copy(name, name + 35, n);
        return kResultOk;
    }
    tresult PLUGIN_API createInstance(TUID, TUID, void **o) override
    {
        *o = nullptr;
        return kNoInterface;
    }
};
struct Stream : IBStream
{
    std::vector<char> data;
    int64 position = 0;
    tresult PLUGIN_API queryInterface(const TUID i, void **o) override
    {
        if (FUnknownPrivate::iidEqual(i, IBStream::iid) || FUnknownPrivate::iidEqual(i, FUnknown::iid))
        {
            *o = this;
            return kResultOk;
        }
        *o = nullptr;
        return kNoInterface;
    }
    uint32 PLUGIN_API addRef() override
    {
        return 1;
    }
    uint32 PLUGIN_API release() override
    {
        return 1;
    }
    tresult PLUGIN_API read(void *b, int32 count, int32 *got) override
    {
        int32 n = int32(std::min<int64>(count, std::max<int64>(0, int64(data.size()) - position)));
        if (n)
            std::memcpy(b, data.data() + position, size_t(n));
        position += n;
        if (got)
            *got = n;
        return kResultOk;
    }
    tresult PLUGIN_API write(void *b, int32 n, int32 *w) override
    {
        data.resize(size_t(position + n));
        std::memcpy(data.data() + position, b, size_t(n));
        position += n;
        if (w)
            *w = n;
        return kResultOk;
    }
    tresult PLUGIN_API seek(int64 n, int32 mode, int64 *r) override
    {
        position = std::max<int64>(0, n + (mode == kIBSeekCur   ? position
                                           : mode == kIBSeekEnd ? int64(data.size())
                                                                : 0));
        if (r)
            *r = position;
        return kResultOk;
    }
    tresult PLUGIN_API tell(int64 *p) override
    {
        *p = position;
        return kResultOk;
    }
};
std::vector<char> load(const char *path)
{
    std::ifstream f(path, std::ios::binary | std::ios::ate);
    if (!f)
        throw std::runtime_error(std::string("Cannot read ") + path);
    std::vector<char> x(size_t(f.tellg()));
    f.seekg(0);
    f.read(x.data(), x.size());
    return x;
}
void ok(tresult r, const char *what)
{
    if (r != kResultOk)
        throw std::runtime_error(std::string(what) + " result=" + std::to_string(r));
}
int main(int argc, char **argv)
{
    try
    {
        if (argc != 7)
        {
            std::cerr << "DLL INPUT.f32 OUTPUT.f32 STATE.bin SAMPLERATE RESTORED_STATE.bin\n";
            return 1;
        }
        CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        HMODULE lib = LoadLibraryA(argv[1]);
        if (!lib)
            throw std::runtime_error("LoadLibrary=" + std::to_string(GetLastError()));
        auto init = reinterpret_cast<bool (*)()>(GetProcAddress(lib, "InitDll"));
        if (init && !init())
            throw std::runtime_error("InitDll failed");
        auto factory = reinterpret_cast<IPluginFactory *(*)()>(GetProcAddress(lib, "GetPluginFactory"))();
        IComponent *component = nullptr;
        PClassInfo info{};
        bool found = false;
        for (int32 i = 0; i < factory->countClasses(); ++i)
        {
            ok(factory->getClassInfo(i, &info), "class info");
            if (std::string(info.category) == "Audio Module Class")
            {
                found = true;
                break;
            }
        }
        if (!found || std::string(info.name) != "Stromvoice")
            throw std::runtime_error("Unexpected plugin identity");
        ok(factory->createInstance(info.cid, IComponent::iid, reinterpret_cast<void **>(&component)),
           "create component");
        Host host;
        ok(component->initialize(&host), "initialize");
        IAudioProcessor *processor = nullptr;
        ok(component->queryInterface(IAudioProcessor::iid, reinterpret_cast<void **>(&processor)),
           "processor");
        SpeakerArrangement arrangement = SpeakerArr::kMono;
        ok(processor->setBusArrangements(&arrangement, 1, &arrangement, 1), "mono buses");
        ok(component->activateBus(kAudio, kInput, 0, true), "activate input");
        ok(component->activateBus(kAudio, kOutput, 0, true), "activate output");
        double sr = std::stod(argv[5]);
        ProcessSetup setup{kOffline, kSample32, 256, sr};
        ok(processor->setupProcessing(setup), "setup");
        Stream state;
        state.data = load(argv[4]);
        ok(component->setState(&state), "restore state");
        ok(component->setActive(true), "activate");
        ok(processor->setProcessing(true), "processing");
        std::vector<float> input(256), output(256);
        float *in[]{input.data()};
        float *out[]{output.data()};
        AudioBusBuffers ib{}, ob{};
        ib.numChannels = ob.numChannels = 1;
        ib.channelBuffers32 = in;
        ob.channelBuffers32 = out;
        ProcessData d{};
        d.processMode = kOffline;
        d.symbolicSampleSize = kSample32;
        d.numInputs = d.numOutputs = 1;
        d.inputs = &ib;
        d.outputs = &ob;
        for (int n = 0; n < int(sr * 2); n += 256)
        {
            std::fill(input.begin(), input.end(), 0);
            d.numSamples = std::min(256, int(sr * 2) - n);
            ok(processor->process(d), "warm");
        }
        auto original = load(argv[2]);
        if (original.size() % 4)
            throw std::runtime_error("Bad f32 size");
        std::vector<float> result(original.size() / 4);
        const float *x = reinterpret_cast<const float *>(original.data());
        for (size_t offset = 0; offset < result.size(); offset += 256)
        {
            d.numSamples = int32(std::min<size_t>(256, result.size() - offset));
            std::copy_n(x + offset, d.numSamples, input.data());
            ok(processor->process(d), "audio");
            std::copy_n(output.data(), d.numSamples, result.data() + offset);
        }
        std::ofstream f(argv[3], std::ios::binary);
        f.write(reinterpret_cast<const char *>(result.data()), result.size() * 4);
        f.close();
        Stream saved;
        ok(component->getState(&saved), "state snapshot");
        std::ofstream sf(argv[6], std::ios::binary);
        sf.write(saved.data.data(), saved.data.size());
        sf.close();
        std::cout << "Plugin=" << info.name << "; latency=" << processor->getLatencySamples()
                  << "; samples=" << result.size() << "; rate=" << sr << "; mode=offline; mono; block=256\n";
        ok(processor->setProcessing(false), "stop");
        ok(component->setActive(false), "deactivate");
        processor->release();
        ok(component->terminate(), "terminate");
        component->release();
        factory->release();
        if (auto exit = reinterpret_cast<bool (*)()>(GetProcAddress(lib, "ExitDll")))
            exit();
        FreeLibrary(lib);
        CoUninitialize();
        return 0;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
        return 2;
    }
}
