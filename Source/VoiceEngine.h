// Copyright (C) 2026 Stromschlag Audio · AGPL-3.0. Causal narration DSP; no analysis work in process().
#pragma once
#include "VoiceAnalysis.h"
#include "VoiceBroadcast.h"
#include "VoiceDeesser.h"
#include "VoiceProtect.h"
#include "VoiceSustain.h"
namespace voice
{
class Engine
{
  public:
    // Diagnostic only, deliberately not a host parameter or delivered UI control.
    std::atomic<bool> auditionRemoved{false};
    std::atomic<bool> eqEnabled{true}, deessEnabled{true};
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
        input.prepare(sr, 20, controls.input);
        output.prepare(sr, 20, controls.output);
        clean.prepare(sr, 30, controls.clean / 100);
        enhance.prepare(sr, 30, controls.enhance / 100);
        dynamics.prepare(sr, 30, controls.dynamics / 100);
        dereverbAmount.prepare(sr, 30, controls.dereverb);
        removedMix.prepare(sr, 5, auditionRemoved.load() ? 1 : 0);
        sustain.prepare(sr);
        deesser.prepare(sr);
        broadcast.prepare(sr, profile);
        broadcastMix.prepare(sr, 30, controls.broadcast ? 1 : 0);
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
        deHz.prepare(sr, 250, profile.v[Profile::DeessHz]);
        reference.prepare(sr, 250, profile.v[Profile::Reference]);
        calibratedMix.prepare(sr, 250, profile.v[Profile::Valid]);
        resHz.prepare(sr, 250, profile.v[Profile::ResonanceHz]);
        resDb.prepare(sr, 250, profile.v[Profile::ResonanceDb]);
        bodyHz.prepare(sr, 250, profile.v[Profile::BodyHz]);
        presenceHz.prepare(sr, 250, profile.v[Profile::PresenceHz]);
        airHz.prepare(sr, 250, profile.v[Profile::AirHz]);
        fastEnv = rmsEnv = expEnv = expReduction = 0;
        shortEnv = makeupActivity = deBefore = deAfter = roomBefore = roomAfter = cleanEnv = cleanShort =
            cleanActivity = 0;
        pauseSamples = 0;
        compression.prepare(sr);
        activityFloor.prepare(sr, 250, profile.v[Profile::Activity]);
        for (int k = 0; k < 4; ++k)
            makeupCurve[size_t(k)].prepare(sr, 250, profile.v[size_t(Profile::Makeup25 + k)]);
        hold = 0;
        expDetA = pole(.2, sr);
        expDetR = pole(35, sr);
        rmsA = pole(8, sr);
        rmsR = pole(100, sr);
        peakA = pole(.25, sr);
        peakR = pole(45, sr);
        expA = pole(40, sr);
        expR = pole(.25, sr);
        shortA = pole(1, sr);
        shortR = pole(18, sr);
        cleanShortR = pole(6, sr);
        makeupA = pole(1.5, sr);
        makeupR = pole(50, sr);
        fastGainA = pole(.35, sr);
        status.store(profile.v[Profile::Relearn] > .5 ? LearnStatus::Relearn
                     : profile.v[Profile::Valid] > .5
                         ? (profile.v[Profile::DeessRelearn] > .5 ? LearnStatus::RelearnDeess
                                                                  : LearnStatus::Calibrated)
                         : LearnStatus::Ready);
        progress.store(0);
        broadcastBefore = broadcastAfter = 0;
        protect.prepare(sr);
        settle = true;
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
        next.dereverb = valid(next.dereverb, 0, 100, 0);
        if (next.broadcast && !controls.broadcast && broadcastMix.value == 0)
            broadcast.prepare(sr, profile);
        controls = next;
        broadcastMix.target = next.broadcast ? 1 : 0;
        input.target = next.input;
        output.target = next.output;
        clean.target = next.clean / 100;
        enhance.target = next.enhance / 100;
        dynamics.target = next.dynamics / 100;
        wet.target = next.bypass ? 0 : 1;
        dereverbAmount.target = next.dereverb;
        removedMix.target = auditionRemoved.load(std::memory_order_relaxed) ? 1 : 0;
    }
    template <class T> void process(T *const *audio, int channels, int samples, Controls next) noexcept
    {
        setControls(next);
        acceptCommands();
        if (settle)
            settleControls();
        channels = std::clamp(channels, 0, 2);
        if (channels == 0)
            return;
        const bool capture = activeToken != 0 || analysis.displayEnabled.load(std::memory_order_relaxed);
        for (int i = 0; i < samples; ++i)
        {
            const double inDb = input.tick(), inGain = gain(inDb), outGain = gain(output.tick()),
                         cl = std::pow(clean.tick(), .8), en = enhance.tick(), dy = dynamics.tick(),
                         mix = wet.tick();
            const double broadcastBlend = broadcastMix.tick();
            activityFloor.tick();
            for (auto &k : makeupCurve)
                k.tick();
            hp.tick();
            body.tick();
            presence.tick();
            air.tick();
            mud.tick();
            mudHz.tick();
            compThreshold.tick();
            fastThreshold.tick();
            noiseThreshold.tick();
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
            std::array<double, 2> raw{}, x{};
            double detector = 0, power = 0, postPower = 0;
            for (int c = 0; c < channels; ++c)
            {
                raw[size_t(c)] = safe(double(audio[c][i]));
                const double pre = raw[size_t(c)] * inGain;
                meter.input = std::max(meter.input, float(std::min(1e12, std::abs(pre))));
                auto &f = filters[size_t(c)];
                x[size_t(c)] = f[1].tick(f[0].tick(pre));
                detector = std::max(detector, std::abs(x[size_t(c)]));
                power += x[size_t(c)] * x[size_t(c)] / channels;

                if (capture)
                {
                    packet.audio[size_t(c)][size_t(packetCount)] = std::abs(pre) < 1e10 ? float(pre) : 0;
                    if (std::abs(raw[size_t(c)]) >= .999)
                        ++packet.clipped;
                }
            }
            // Main audio order: LC -> De-Reverb -> CLEAN -> EQ/De-Esser -> DYNAMICS -> Output.
            // CLEAN measures post-sustain level; its speech hold observes unattenuated low-cut audio
            // to avoid double-cutting endings. Natural de-essing observes actual post-EQ audio.
            // DYNAMICS retains its original low-cut sidechain.
            std::array<double, 2> roomInput = x, roomOutput{};
            if (channels == 1)
                roomInput[1] = roomInput[0];
            const double roomAmount = dereverbAmount.tick(), removed = removedMix.tick();
            sustain.tick(roomInput.data(), roomOutput.data(), roomAmount);
            double cleanDetector = 0;
            for (int c = 0; c < channels; ++c)
            {
                const double v = roomOutput[size_t(c)];
                cleanDetector = std::max(cleanDetector, std::abs(v));
                postPower += v * v / channels;
                roomBefore += roomInput[size_t(c)] * roomInput[size_t(c)] / channels;
                roomAfter += v * v / channels;
            }
            cleanEnv = follow(cleanEnv, cleanDetector, expDetA, expDetR);
            cleanShort = follow(cleanShort, postPower, shortA, cleanShortR);
            cleanActivity = follow(cleanActivity, power, shortA, cleanShortR);
            // Exactly these envelopes are captured for LEARN, after the actual fourth-order low cut.
            expEnv = follow(expEnv, detector, expDetA, expDetR);
            rmsEnv = follow(rmsEnv, detector * detector, rmsA, rmsR);
            fastEnv = follow(fastEnv, detector, peakA, peakR);
            shortEnv = follow(shortEnv, power, shortA, shortR);
            const double level = db(std::sqrt(std::max(0.0, rmsEnv))), peakLevel = db(fastEnv);
            const double offset = (inDb - reference.value) * calibratedMix.value;
            const double expThreshold = noiseThreshold.value + offset;
            const double shortLevel = db(std::sqrt(shortEnv)), floor = activityFloor.value + offset;
            const double cleanLevel = db(std::sqrt(cleanShort));
            if (db(std::sqrt(cleanActivity)) > floor || detector > gain(floor + 8))
            {
                hold = int(sr * .12);
                pauseSamples = 0;
            }
            else if (hold > 0)
                --hold;
            else
                pauseSamples = std::min(pauseSamples + 1, int(sr * 2));
            const double established =
                cleanLevel < floor - 2 ? std::clamp((pauseSamples / sr - .008) / .15, 0.0, 1.0) : 0;
            const double expTarget =
                hold > 0 ? 0
                         : std::max(std::min(12.0, kneeAbove(-db(cleanEnv), -expThreshold, 8) * .9),
                                    30 * established) *
                               cl;
            expReduction = follow(expReduction, expTarget, expA, expR);
            const double compressorReduction = compression.tick(
                level, peakLevel, dy, compThreshold.value + offset, fastThreshold.value + offset);
            makeupActivity = follow(makeupActivity, activityFraction(shortLevel, floor), makeupA, makeupR);
            const double at = std::clamp(dy * 4, 0.0, 4.0);
            const int lo = int(at);
            const double left = lo == 0 ? 0 : makeupCurve[size_t(lo - 1)].value;
            const double right = lo >= 4 ? left : makeupCurve[size_t(lo)].value;
            const double learnedMakeup = left + (right - left) * (at - lo);
            const double makeup = std::clamp(learnedMakeup * makeupActivity, 0.0, 14.0);
            const double cleanGain = gain(-expReduction),
                         amplitude = gain(-compressorReduction + makeup) * outGain;
            std::array<double, 2> enhanced{}, deProcessed{};
            for (int c = 0; c < channels; ++c)
            {
                double selected = roomOutput[size_t(c)] * cleanGain;
                auto &f = filters[size_t(c)];
                for (int k = 2; k < eqStages; ++k)
                    selected = f[size_t(k)].tick(selected);
                enhanced[size_t(c)] = selected;
                deBefore += selected * selected / channels;
            }
            deesser.tick(enhanced.data(), deProcessed.data(), channels,
                         deessEnabled.load(std::memory_order_relaxed)
                             ? NaturalDeesser::amountForEnhance(en * 100)
                             : 0);
            std::array<double, 2> broadcastInput{}, broadcastOutput{};
            for (int c = 0; c < channels; ++c)
                broadcastInput[size_t(c)] = roomOutput[size_t(c)] * cleanGain;
            Broadcast::Reading broadcastReading{};
            if (broadcastBlend > 0)
            {
                broadcast.tick(broadcastInput.data(), broadcastOutput.data(), channels, en, dy, shortLevel,
                               floor, offset, eqEnabled.load(std::memory_order_relaxed),
                               deessEnabled.load(std::memory_order_relaxed));
                broadcastReading = broadcast.reading();
            }
            broadcastBefore += broadcastReading.before;
            broadcastAfter += broadcastReading.after;
            std::array<double, 2> finished{};
            double finishedPeak = 0;
            for (int c = 0; c < channels; ++c)
            {
                const double selected = deProcessed[size_t(c)];
                deAfter += selected * selected / channels;
                const double legacy = selected * amplitude, modern = broadcastOutput[size_t(c)] * outGain;
                finished[size_t(c)] = broadcastBlend == 0   ? legacy
                                      : broadcastBlend == 1 ? modern
                                                            : legacy + broadcastBlend * (modern - legacy);
                finishedPeak = std::max(finishedPeak, std::abs(finished[size_t(c)]));
            }
            const double protection = protect.tick(finishedPeak);
            for (int c = 0; c < channels; ++c)
            {
                const double normal = finished[size_t(c)] * protection;
                const double residual = roomInput[size_t(c)] - roomOutput[size_t(c)];
                const double processed = removed == 0   ? normal
                                         : removed == 1 ? residual
                                                        : normal + removed * (residual - normal);
                const double result = mix == 0   ? raw[size_t(c)]
                                      : mix == 1 ? processed
                                                 : raw[size_t(c)] + mix * (processed - raw[size_t(c)]);
                audio[c][i] =
                    std::abs(result) <= double(std::numeric_limits<T>::max()) ? T(safe(result)) : T(0);
                meter.output = std::max(meter.output, float(std::min(1e12, std::abs(double(audio[c][i])))));
            }
            meter.expander = std::max(meter.expander, float(expReduction * mix));
            meter.compressor = std::max(
                meter.compressor,
                float((compressorReduction + broadcastBlend * (broadcastReading.body + broadcastReading.peak -
                                                               compressorReduction)) *
                      mix));
            meter.deesserControl =
                std::max(meter.deesserControl,
                         float((deesser.controlReductionDb() +
                                broadcastBlend * (broadcastReading.control - deesser.controlReductionDb())) *
                               mix));
            meter.makeup = std::max(
                meter.makeup, float((makeup + broadcastBlend * (broadcastReading.makeup - makeup)) * mix));
            meter.protect = std::max(meter.protect, float(protect.reductionDb() * mix));
            meter.rider = float(broadcastReading.rider * broadcastBlend * mix);
            meter.broadcastBody =
                std::max(meter.broadcastBody, float(broadcastReading.body * broadcastBlend * mix));
            meter.broadcastPeak =
                std::max(meter.broadcastPeak, float(broadcastReading.peak * broadcastBlend * mix));
            if (capture)
            {
                auto &f = packet.feature;
                f.power += power;
                f.peak = std::max(f.peak, detector);
                f.rmsDb += level;
                f.peakDb += peakLevel;
                f.expDb += db(expEnv);
                f.hfDb += deesser.highLevelDb();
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
    std::array<std::array<Filter, eqStages>, 2> filters{};
    Smooth input, output, clean, enhance, dynamics, wet, hp, body, presence, air, mud, compThreshold,
        fastThreshold, noiseThreshold, deHz, reference, calibratedMix, resHz, resDb, bodyHz, presenceHz,
        airHz, mudHz, activityFloor;
    std::array<Smooth, 4> makeupCurve;
    Compression compression;
    Smooth dereverbAmount, removedMix;
    Sustain sustain;
    NaturalDeesser deesser;
    Broadcast broadcast;
    Smooth broadcastMix;
    PeakProtect protect;
    bool settle = true; // first block after prepare(): start on the stored values, never fade in to them
    uint64_t phase = 0, restoredRevision = 0, sessionCounter = 0, activeToken = 0;
    int frameSamples = 480, frameCount = 0, packetCount = 0, hold = 0, pauseSamples = 0;
    AnalysisPacket packet;
    MeterFrame meter;
    double rmsEnv = 0, expEnv = 0, fastEnv = 0, expReduction = 0;
    double shortEnv = 0, makeupActivity = 0, deBefore = 0, deAfter = 0, roomBefore = 0, roomAfter = 0;
    double broadcastBefore = 0, broadcastAfter = 0;
    double cleanEnv = 0, cleanShort = 0, cleanActivity = 0, cleanShortR = 0;
    double shortA = 0, shortR = 0, makeupA = 0, makeupR = 0;
    double expDetA = 0, expDetR = 0, rmsA = 0, rmsR = 0, peakA = 0, peakR = 0, expA = 0, expR = 0, compA = 0,
           compR = 0, fastGainA = 0, fastGainR = 0;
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
        broadcast.setProfile(p);
        calibratedMix.target = p.v[Profile::Valid];
        activityFloor.target = p.v[Profile::Activity];
        for (int k = 0; k < 4; ++k)
            makeupCurve[size_t(k)].target = p.v[size_t(Profile::Makeup25 + k)];
        hp.target = p.v[Profile::HP];
        body.target = p.v[Profile::Body];
        presence.target = p.v[Profile::Presence];
        air.target = p.v[Profile::Air];
        mud.target = p.v[Profile::Mud];
        mudHz.target = p.v[Profile::MudHz];
        compThreshold.target = p.v[Profile::Comp];
        fastThreshold.target = p.v[Profile::FastComp];
        noiseThreshold.target = p.v[Profile::Noise];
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
                      : p.v[Profile::Valid] > .5
                          ? (profile.v[Profile::DeessRelearn] > .5 ? LearnStatus::RelearnDeess
                                                                   : LearnStatus::Calibrated)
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
        if (activeToken && std::abs(controls.input - learnInput) > .009)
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
    // Audio thread, no allocation. Loading a project or starting an export begins with the saved sound.
    void settleControls() noexcept
    {
        settle = false;
        for (auto *s : {&input,      &output,       &clean,         &enhance,       &dynamics,
                        &wet,        &hp,           &body,          &presence,      &air,
                        &mud,        &compThreshold, &fastThreshold, &noiseThreshold, &deHz,
                        &reference,  &calibratedMix, &resHz,         &resDb,         &bodyHz,
                        &presenceHz, &airHz,        &mudHz,         &activityFloor, &dereverbAmount,
                        &removedMix, &broadcastMix})
            s->value = s->target;
        for (auto &k : makeupCurve)
            k.value = k.target;
        broadcast.prepare(sr, profile);
        updateFilters();
    }
    double learnInput = 0;
    void updateFilters() noexcept
    {
        const double en = eqEnabled.load(std::memory_order_relaxed) ? std::pow(enhance.value, .85) : 0;
        const std::array<Coeff, eqStages> c{
            highpass(sr, hp.value, hpQ1),
            highpass(sr, hp.value, hpQ2),
            shelf(sr, bodyHz.value, body.value * en, false),
            peak(sr, mudHz.value, mud.value * en, .8),
            peak(sr, presenceHz.value, std::min(presence.value, 2.2) * en, .9),
            shelf(sr, airHz.value, std::min(air.value, 2.0) * en, true),
            peak(sr, resHz.value, resDb.value * en, 2)};
        for (size_t channel = 0; channel < filters.size(); ++channel)
        {
            for (size_t i = 0; i < c.size(); ++i)
                filters[channel][i].c = c[i];
        }
        deesser.configure(float(deHz.value), 12000);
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
            // Once all25s are complete, only display packets can be lost while the worker replays.
            if (activeToken && analysis.progress.load(std::memory_order_relaxed) < 1)
                stopLearn(LearnStatus::AnalysisOverload);
        }
        packet = {};
        packetCount = 0;
    }
    void finishMeter() noexcept
    {
        meter.deesser =
            deBefore > 1e-20
                ? float(std::clamp(10 * std::log10(deBefore / std::max(1e-24, deAfter)), 0.0, 12.0) *
                        wet.value)
                : 0;
        meter.deesser =
            float(meter.deesser +
                  broadcastMix.value *
                      ((broadcastBefore > 1e-24
                            ? std::clamp(10 * std::log10(broadcastBefore / std::max(broadcastAfter, 1e-24)),
                                         0., 14.)
                            : 0) *
                           wet.value -
                       meter.deesser));
        meter.broadcastMix = float(broadcastMix.value);
        meter.broadcastEq = broadcast.coefficients();
        meter.dereverb =
            roomBefore > 1e-24
                ? float(std::clamp(10 * std::log10(roomBefore / std::max(1e-24, roomAfter)), 0., 30.) *
                        wet.value)
                : 0;
        deBefore = deAfter = roomBefore = roomAfter = broadcastBefore = broadcastAfter = 0;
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
