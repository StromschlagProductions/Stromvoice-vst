// Copyright (C) 2026 Stromschlag Audio · AGPL-3.0. Causal narration DSP; no analysis work in process().
#pragma once
#include "VoiceAnalysis.h"
namespace voice
{
class Engine
{
  public:
    Monitor monitor;
    Analysis analysis;
    ProfileExchange restored, published;
    std::atomic<int> command{0};
    std::atomic<LearnStatus> status{LearnStatus::Ready};
    std::atomic<float> progress{0};
    std::atomic<uint64_t> consumedRestore{0};
    Engine() noexcept
    {
        restored.store(profile);
        published.store(profile);
    }
    void prepare(double rate)
    {
        sr = std::isfinite(rate) && rate >= 8000 && rate <= 768000 ? rate : 48000;
        analysis.prepare(sr);
        frameSamples = std::max(1, int(std::round(sr * .01)));
        phase = 0;
        frameCount = 0;
        meter = {};
        packet = {};
        packetCount = 0;
        activeToken = 0;
        for (auto &channel : filters)
            for (auto &filter : channel)
                filter.reset();
        for (auto &f : deDetectors)
            f.reset();
        input.prepare(sr, 20, controls.input);
        output.prepare(sr, 20, controls.output);
        clean.prepare(sr, 30, controls.clean / 100);
        enhance.prepare(sr, 30, controls.enhance / 100);
        dynamics.prepare(sr, 30, controls.dynamics / 100);
        wet.prepare(sr, 5, controls.bypass ? 0 : 1);
        hp.prepare(sr, 250, profile.v[Profile::HP]);
        body.prepare(sr, 250, profile.v[Profile::Body]);
        presence.prepare(sr, 250, profile.v[Profile::Presence]);
        air.prepare(sr, 250, profile.v[Profile::Air]);
        mud.prepare(sr, 250, profile.v[Profile::Mud]);
        mudHz.prepare(sr, 250, profile.v[Profile::MudHz]);
        compThreshold.prepare(sr, 250, profile.v[Profile::Comp]);
        fastThreshold.prepare(sr, 250, profile.v[Profile::FastComp]);
        noiseThreshold.prepare(sr, 250, profile.v[Profile::Noise]);
        deThreshold.prepare(sr, 250, profile.v[Profile::Deess]);
        deHz.prepare(sr, 250, profile.v[Profile::DeessHz]);
        reference.prepare(sr, 250, profile.v[Profile::Reference]);
        calibratedMix.prepare(sr, 250, profile.v[Profile::Valid]);
        resHz.prepare(sr, 250, profile.v[Profile::ResonanceHz]);
        resDb.prepare(sr, 250, profile.v[Profile::ResonanceDb]);
        bodyHz.prepare(sr, 250, profile.v[Profile::BodyHz]);
        presenceHz.prepare(sr, 250, profile.v[Profile::PresenceHz]);
        airHz.prepare(sr, 250, profile.v[Profile::AirHz]);
        fastEnv = rmsEnv = expEnv = deEnv = expReduction = slowReduction = fastReduction = deReduction = 0;
        hold = 0;
        expDetA = pole(.2, sr);
        expDetR = pole(35, sr);
        rmsA = pole(8, sr);
        rmsR = pole(100, sr);
        peakA = pole(.25, sr);
        peakR = pole(45, sr);
        expA = pole(80, sr);
        expR = pole(.25, sr);
        deA = pole(.6, sr);
        deR = pole(65, sr);
        deEnvA = pole(2, sr);
        deEnvR = pole(45, sr);
        fastGainA = pole(.35, sr);
        status.store(profile.v[Profile::Relearn] > .5 ? LearnStatus::Relearn
                     : profile.v[Profile::Valid] > .5 ? LearnStatus::Calibrated
                                                      : LearnStatus::Ready);
        progress.store(0);
        updateFilters();
    }
    void serviceAnalysis()
    {
        analysis.service();
    }
    double sampleRate() const noexcept
    {
        return sr;
    }
    void setControls(Controls next) noexcept
    {
        auto valid = [](double x, double lo, double hi, double fallback)
        { return std::isfinite(x) ? std::clamp(x, lo, hi) : fallback; };
        next.input = valid(next.input, -24, 24, 0);
        next.output = valid(next.output, -24, 24, 0);
        next.clean = valid(next.clean, 0, 100, 25);
        next.enhance = valid(next.enhance, 0, 100, 50);
        next.dynamics = valid(next.dynamics, 0, 100, 40);
        controls = next;
        input.target = next.input;
        output.target = next.output;
        clean.target = next.clean / 100;
        enhance.target = next.enhance / 100;
        dynamics.target = next.dynamics / 100;
        wet.target = next.bypass ? 0 : 1;
    }
    template <class T> void process(T *const *audio, int channels, int samples, Controls next) noexcept
    {
        setControls(next);
        acceptCommands();
        channels = std::clamp(channels, 0, 2);
        if (channels == 0)
            return;
        const bool capture = activeToken != 0 || analysis.displayEnabled.load(std::memory_order_relaxed);
        for (int i = 0; i < samples; ++i)
        {
            const double inDb = input.tick(), inGain = gain(inDb), outGain = gain(output.tick()),
                         cl = std::pow(clean.tick(), .8), en = std::pow(enhance.tick(), .85),
                         dy = dynamics.tick(), mix = wet.tick();
            hp.tick();
            body.tick();
            presence.tick();
            air.tick();
            mud.tick();
            mudHz.tick();
            compThreshold.tick();
            fastThreshold.tick();
            noiseThreshold.tick();
            deThreshold.tick();
            deHz.tick();
            reference.tick();
            calibratedMix.tick();
            resHz.tick();
            resDb.tick();
            bodyHz.tick();
            presenceHz.tick();
            airHz.tick();
            if ((phase++ % 32) == 0)
                updateFilters();
            std::array<double, 2> raw{}, x{}, hf{};
            double detector = 0, hfDetector = 0, power = 0;
            for (int c = 0; c < channels; ++c)
            {
                raw[size_t(c)] = safe(double(audio[c][i]));
                const double pre = raw[size_t(c)] * inGain;
                meter.input = std::max(meter.input, float(std::min(1e12, std::abs(pre))));
                auto &f = filters[size_t(c)];
                x[size_t(c)] = f[1].tick(f[0].tick(pre));
                detector = std::max(detector, std::abs(x[size_t(c)]));
                power += x[size_t(c)] * x[size_t(c)] / channels;
                hfDetector = std::max(hfDetector, std::abs(deDetectors[size_t(c)].tick(x[size_t(c)])));
                for (int k = 2; k < eqStages; ++k)
                    x[size_t(c)] = f[size_t(k)].tick(x[size_t(c)]);
                hf[size_t(c)] = f[eqStages].tick(x[size_t(c)]);
                if (capture)
                {
                    packet.audio[size_t(c)][size_t(packetCount)] = std::abs(pre) < 1e10 ? float(pre) : 0;
                    if (std::abs(raw[size_t(c)]) >= .999)
                        ++packet.clipped;
                }
            }
            // Exactly these envelopes are captured for LEARN, after the actual fourth-order low cut.
            expEnv = follow(expEnv, detector, expDetA, expDetR);
            rmsEnv = follow(rmsEnv, detector * detector, rmsA, rmsR);
            fastEnv = follow(fastEnv, detector, peakA, peakR);
            deEnv = follow(deEnv, hfDetector * hfDetector, deEnvA, deEnvR);
            const double level = db(std::sqrt(std::max(0.0, rmsEnv))), peakLevel = db(fastEnv),
                         hfLevel = db(std::sqrt(std::max(0.0, deEnv)));
            const double offset = (inDb - reference.value) * calibratedMix.value;
            const double expThreshold = noiseThreshold.value + offset;
            if (detector > gain(expThreshold + 5))
                hold = int(sr * .12);
            else if (hold > 0)
                --hold;
            const double expTarget =
                hold > 0 ? 0 : std::min(18.0, kneeAbove(-db(expEnv), -expThreshold, 8) * .9) * cl;
            expReduction = follow(expReduction, expTarget, expA, expR);
            const double ratio = 1 + 3.5 * dy, peakRatio = 1 + 7 * dy;
            const double slowTarget = std::min(
                24.0, kneeAbove(level, compThreshold.value + offset + (.5 - dy) * 12, 8) * (1 - 1 / ratio));
            const double fastTarget =
                std::min(9.0, kneeAbove(peakLevel, fastThreshold.value + offset + (.5 - dy) * 8, 5) *
                                  (1 - 1 / peakRatio));
            slowReduction = follow(slowReduction, slowTarget, compA, compR);
            fastReduction = follow(fastReduction, fastTarget, fastGainA, fastGainR);
            const double hfRatio = deEnv / std::max(1e-24, rmsEnv);
            const double deTarget =
                hfRatio > .055 ? std::min(6.0, kneeAbove(hfLevel, deThreshold.value + offset, 6) * .75) * en
                               : 0;
            deReduction = follow(deReduction, deTarget, deA, deR);
            // Bounded, preset compensation; never an adaptive loudness normalizer.
            const double makeup = std::clamp((4.0 + calibratedMix.value) * dy, 0.0, 5.0);
            const double amplitude = gain(-expReduction - slowReduction - fastReduction + makeup) * outGain,
                         highGain = gain(-deReduction);
            for (int c = 0; c < channels; ++c)
            {
                const double processed = (x[size_t(c)] + (highGain - 1) * hf[size_t(c)]) * amplitude;
                const double result = mix == 0   ? raw[size_t(c)]
                                      : mix == 1 ? processed
                                                 : raw[size_t(c)] + mix * (processed - raw[size_t(c)]);
                audio[c][i] =
                    std::abs(result) <= double(std::numeric_limits<T>::max()) ? T(safe(result)) : T(0);
                meter.output = std::max(meter.output, float(std::min(1e12, std::abs(double(audio[c][i])))));
            }
            meter.expander = std::max(meter.expander, float(expReduction * mix));
            meter.compressor = std::max(meter.compressor, float((slowReduction + fastReduction) * mix));
            meter.deesser = std::max(meter.deesser, float(deReduction * mix));
            if (capture)
            {
                auto &f = packet.feature;
                f.power += power;
                f.peak = std::max(f.peak, detector);
                f.rmsDb += level;
                f.peakDb += peakLevel;
                f.expDb += db(expEnv);
                f.hfDb += hfLevel;
                f.inputDb += inDb;
                if (++packetCount == analysisChunk)
                    finishPacket(channels);
            }
            if (++frameCount == frameSamples)
                finishMeter();
        }
    }

  private:
    Profile profile;
    Controls controls;
    double sr = 48000;
    std::array<std::array<Filter, eqStages + 1>, 2> filters{};
    std::array<Filter, 2> deDetectors;
    Smooth input, output, clean, enhance, dynamics, wet, hp, body, presence, air, mud, compThreshold,
        fastThreshold, noiseThreshold, deThreshold, deHz, reference, calibratedMix, resHz, resDb, bodyHz,
        presenceHz, airHz, mudHz;
    uint64_t phase = 0, restoredRevision = 0, sessionCounter = 0, activeToken = 0;
    int frameSamples = 480, frameCount = 0, packetCount = 0, hold = 0;
    AnalysisPacket packet;
    MeterFrame meter;
    double rmsEnv = 0, expEnv = 0, fastEnv = 0, deEnv = 0, expReduction = 0, slowReduction = 0,
           fastReduction = 0, deReduction = 0;
    double expDetA = 0, expDetR = 0, rmsA = 0, rmsR = 0, peakA = 0, peakR = 0, expA = 0, expR = 0, compA = 0,
           compR = 0, fastGainA = 0, fastGainR = 0, deA = 0, deR = 0, deEnvA = 0, deEnvR = 0;
    void stopLearn(LearnStatus s) noexcept
    {
        activeToken = 0;
        analysis.requestedToken.store(0, std::memory_order_release);
        status.store(s, std::memory_order_release);
        progress.store(0);
        packetCount = 0;
        packet = {};
    }
    void apply(const Profile &p) noexcept
    {
        const bool changed = p.v != profile.v;
        if (profile.v[Profile::Valid] < .5 && p.v[Profile::Valid] > .5)
            reference.value = p.v[Profile::Reference];
        profile = p;
        calibratedMix.target = p.v[Profile::Valid];
        hp.target = p.v[Profile::HP];
        body.target = p.v[Profile::Body];
        presence.target = p.v[Profile::Presence];
        air.target = p.v[Profile::Air];
        mud.target = p.v[Profile::Mud];
        mudHz.target = p.v[Profile::MudHz];
        compThreshold.target = p.v[Profile::Comp];
        fastThreshold.target = p.v[Profile::FastComp];
        noiseThreshold.target = p.v[Profile::Noise];
        deThreshold.target = p.v[Profile::Deess];
        deHz.target = p.v[Profile::DeessHz];
        reference.target = p.v[Profile::Reference];
        resHz.target = p.v[Profile::ResonanceHz];
        resDb.target = p.v[Profile::ResonanceDb];
        bodyHz.target = p.v[Profile::BodyHz];
        presenceHz.target = p.v[Profile::PresenceHz];
        airHz.target = p.v[Profile::AirHz];
        if (changed)
            published.store(p);
    }
    void acceptCommands() noexcept
    {
        Profile p;
        uint64_t revision = 0;
        if (restored.load(p, &revision) && revision != restoredRevision)
        {
            restoredRevision = revision;
            apply(p);
            consumedRestore.store(revision, std::memory_order_release);
            stopLearn(p.v[Profile::Relearn] > .5 ? LearnStatus::Relearn
                      : p.v[Profile::Valid] > .5 ? LearnStatus::Calibrated
                                                 : LearnStatus::Ready);
        }
        const int cmd = command.exchange(0, std::memory_order_acq_rel);
        if (cmd == 1)
        {
            activeToken = ++sessionCounter;
            learnInput = controls.input;
            packetCount = 0;
            packet = {};
            analysis.progress.store(0);
            progress.store(0);
            analysis.requestedToken.store(activeToken, std::memory_order_release);
            status.store(LearnStatus::Learning);
        }
        if (cmd == 2)
            stopLearn(LearnStatus::Cancelled);
        if (cmd == 3)
        {
            apply(Profile{});
            stopLearn(LearnStatus::Ready);
        }
        if (activeToken && std::abs(controls.input - learnInput) > .5)
            stopLearn(LearnStatus::InputChanged);
        if (activeToken && analysis.completedToken.load(std::memory_order_acquire) == activeToken)
        {
            const auto outcome = analysis.resultStatus.load(std::memory_order_relaxed);
            if (outcome == LearnStatus::Calibrated && analysis.result.load(p))
            {
                apply(p);
                stopLearn(outcome);
                progress.store(1);
            }
            else if (outcome != LearnStatus::Calibrated)
                stopLearn(outcome);
        }
        if (activeToken)
            progress.store(analysis.progress.load(std::memory_order_relaxed), std::memory_order_relaxed);
    }
    double learnInput = 0;
    void updateFilters() noexcept
    {
        const double en = std::pow(enhance.value, .85), dy = dynamics.value;
        const std::array<Coeff, eqStages + 1> c{highpass(sr, hp.value, hpQ1),
                                                highpass(sr, hp.value, hpQ2),
                                                shelf(sr, bodyHz.value, body.value * en, false),
                                                peak(sr, mudHz.value, mud.value * en, .8),
                                                peak(sr, presenceHz.value, presence.value * en, .7),
                                                shelf(sr, airHz.value, air.value * en, true),
                                                peak(sr, resHz.value, resDb.value * en, 2),
                                                selectiveHighpass(sr, deHz.value)};
        for (size_t channel = 0; channel < filters.size(); ++channel)
        {
            for (size_t i = 0; i < c.size(); ++i)
                filters[channel][i].c = c[i];
            deDetectors[channel].c = c.back();
        }
        compA = pole(8 - 4 * dy, sr);
        compR = pole(90 + 15 * std::min(10.0, slowReduction), sr);
        fastGainR = pole(45 + 5 * std::min(6.0, fastReduction), sr);
    }
    void finishPacket(int channels) noexcept
    {
        auto &f = packet.feature;
        f.power /= analysisChunk;
        f.rmsDb /= analysisChunk;
        f.peakDb /= analysisChunk;
        f.expDb /= analysisChunk;
        f.hfDb /= analysisChunk;
        f.inputDb /= analysisChunk;
        packet.channels = channels;
        packet.token = activeToken;
        packet.targetInput = controls.input;
        packet.hp = hp.value;
        if (!analysis.queue.push(packet))
        {
            analysis.dropped.fetch_add(1, std::memory_order_relaxed);
            if (activeToken)
                stopLearn(LearnStatus::AnalysisOverload);
        }
        packet = {};
        packetCount = 0;
    }
    void finishMeter() noexcept
    {
        if (monitor.enabled.load(std::memory_order_relaxed))
        {
            for (size_t i = 0; i < eqStages; ++i)
                meter.eq[i] = filters[0][i].c;
            meter.sampleRate = float(sr);
            meter.bypassMix = float(wet.value);
            monitor.push(meter);
        }
        meter = {};
        frameCount = 0;
    }
};
} // namespace voice
