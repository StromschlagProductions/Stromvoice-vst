// Offline envelope/automation/knock experiment, all printing outside the production audio callback.
#include "VoiceEngine.h"
#include <iostream>
#include <memory>
#include <random>
#include <vector>
using namespace voice;
int main()
{
    std::cout << "test,setting,peak_reduction_db,recovery_ms,max_gain_step\n";
    for (double strength : {.2, .4, .6, .8})
    {
        NaturalDeesser stage;
        stage.prepare(48000);
        double peak = 0, recovery = -1, previous = 1, step = 0;
        for (int n = 0; n < 48000; ++n)
        {
            double t = n / 48000.;
            double x = .07 * std::sin(2 * pi * 147 * t) + .03 * std::sin(2 * pi * 294 * t);
            if (t >= .2 && t < .4)
                x += .25 * std::sin(2 * pi * 6500 * t);
            double in[1]{x}, out[1]{};
            stage.tick(in, out, 1, strength);
            double gr = stage.controlReductionDb();
            peak = std::max(peak, gr);
            double g = gain(-gr);
            step = std::max(step, std::abs(g - previous));
            previous = g;
            if (n >= 19200 && recovery < 0 && gr < .1)
                recovery = (n - 19200) / 48.;
        }
        if (recovery < 0 || recovery > 150 || peak < 1)
            return 2;
        std::cout << "natural_burst," << strength << ',' << peak << ',' << recovery << ',' << step << '\n';
    }
    for (const char *shape : {"one_sample_knock", "three_ms_knock", "voice_onset"})
    {
        auto engine = std::make_unique<Engine>();
        engine->prepare(48000);
        engine->monitor.enabled.store(true);
        Controls c{0, 100, 0, 0, 0, false, 0};
        double opening = 0, postClosed = 0;
        MeterFrame meter;
        for (int n = 0; n < 120000; ++n)
        {
            double t = n / 48000., x = .0001 * std::sin(2 * pi * 1000 * t);
            if (n == 48000)
                x += .2;
            if (std::string(shape) == "three_ms_knock" && n > 48000 && n < 48144)
                x += .2 * std::sin(2 * pi * 3500 * t) * std::exp(-(n - 48000) / 40.);
            if (std::string(shape) == "voice_onset" && n > 48000 && n < 72000)
                x += .12 * std::sin(2 * pi * 147 * t) + .05 * std::sin(2 * pi * 294 * t);
            double *p[]{&x};
            engine->process(p, 1, 1, c);
            while (engine->monitor.pop(meter))
            {
                if (n >= 48000 && n < 72000)
                    opening = std::max(opening, 30. - meter.expander);
                if (n > 96000)
                    postClosed = meter.expander;
            }
        }
        std::cout << shape << ",100," << opening << ',' << postClosed << ",0\n";
    }
    for (double sr : {22050., 48000., 96000.})
    {
        Sustain sustain;
        sustain.prepare(sr);
        double previous = 1, maxStep = 0;
        NaturalDeesser deess;
        deess.prepare(sr);
        for (int n = 0; n < int(sr * 2); ++n)
        {
            double t = n / sr, amount = n < int(sr) ? 100 * t : 100 * (2 - t);
            double env = std::exp(-t * 14), x = .2 * std::cos(2 * pi * 723 * t) * env;
            double in[2]{x, -x}, out[2]{};
            sustain.tick(in, out, amount);
            double gr = sustain.currentGain();
            maxStep = std::max(maxStep, std::abs(gr - previous));
            previous = gr;
            double processed[2]{};
            deess.tick(out, processed, 2, NaturalDeesser::amountForEnhance(amount));
            if (!std::isfinite(processed[0]) || processed[0] != -processed[1])
                return 3;
        }
        std::cout << "automation_triangle," << sr << ",0,0," << maxStep << '\n';
    }
}
