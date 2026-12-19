#include "PluginProcessor.h"
#include <mutex>
#include "PluginEditor.h"

using APVTS = juce::AudioProcessorValueTreeState;

APVTS::ParameterLayout JustexProcessor::layout() {
    using F = juce::AudioParameterFloat; using B = juce::AudioParameterBool; using R = juce::NormalisableRange<float>;
    APVTS::ParameterLayout l;
    auto dB = [](float v, int) { return juce::String(v, 1) + " dB"; };
    auto attackMs = [](float v, int) { return juce::String(20.0f * std::pow(4.0f, v), 0) + " ms" + (std::abs(v) < 0.005f ? " (as the unit)" : ""); };
    auto releaseMs = [](float v, int) { return juce::String(150.0f * std::pow(4.0f, v), 0) + " ms" + (std::abs(v) < 0.005f ? " (as the unit)" : ""); };
    l.add(std::make_unique<F>(juce::ParameterID{"level", 1}, "Level", R(0.0f, 10.0f, 0.01f), 7.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(v, 1) + "  (" + juce::String(fr2::levelDb(v), 1) + " dB)"; })));
    l.add(std::make_unique<F>(juce::ParameterID{"levelOffset", 1}, "Level R offset", R(-10.0f, 10.0f, 0.01f), 0.0f));
    l.add(std::make_unique<F>(juce::ParameterID{"output", 1}, "Output", R(-24.0f, 24.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction(dB)));
    l.add(std::make_unique<F>(juce::ParameterID{"mix", 1}, "Mix", R(0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(v, 0) + " %"; })));
    l.add(std::make_unique<B>(juce::ParameterID{"limiter", 1}, "Limiter", true));
    l.add(std::make_unique<B>(juce::ParameterID{"link", 1}, "Link L+R", true));
    l.add(std::make_unique<F>(juce::ParameterID{"attack", 1}, "Attack", R(-1.0f, 1.0f, 0.01f), 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction(attackMs)));
    l.add(std::make_unique<F>(juce::ParameterID{"release", 1}, "Release", R(-1.0f, 1.0f, 0.01f), 0.0f, juce::AudioParameterFloatAttributes().withStringFromValueFunction(releaseMs)));
    for (auto c : { "L", "R" }) {
        const juce::String s(c);
        l.add(std::make_unique<B>(juce::ParameterID{"mic" + s, 1}, "Mic " + s, true));
        l.add(std::make_unique<F>(juce::ParameterID{"trim" + s, 1}, "Trim " + s, R(0.0f, 1.0f, 0.001f), 0.5f, juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) { return juce::String(fr2::trimDb(v, true), 1) + " dB"; })));
        l.add(std::make_unique<B>(juce::ParameterID{"hpf" + s, 1}, "HPF " + s, false));
    }
    l.add(std::make_unique<B>(juce::ParameterID{"decrackle", 1}, "De-crackle", false));
    l.add(std::make_unique<F>(juce::ParameterID{"decrackleAmount", 1}, "De-crackle amount", R(0.0f, 10.0f, 0.1f), 3.0f));
    l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"twice", 1}, "Twice (x2)", false));
    l.add(std::make_unique<F>(juce::ParameterID{"starve", 1}, "Low battery", R(0.0f, 1.0f, 0.01f), 0.0f));   // no control on the panel: presets and the host set it
    l.add(std::make_unique<B>(juce::ParameterID{"delta", 1}, "Delta", false));
    l.add(std::make_unique<B>(juce::ParameterID{"match", 1}, "Match", false));
    l.add(std::make_unique<B>(juce::ParameterID{"bypass", 1}, "Bypass", false));
    return l;
}

JustexProcessor::JustexProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true).withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "JUSTEX", layout()) {
    pLevel = p("level"); pOffset = p("levelOffset"); pOutput = p("output"); pMix = p("mix"); pLimiter = p("limiter"); pLink = p("link");
    pAttack = p("attack"); pRelease = p("release"); pMic[0] = p("micL"); pMic[1] = p("micR"); pTrim[0] = p("trimL"); pTrim[1] = p("trimR");
    pHpf[0] = p("hpfL"); pHpf[1] = p("hpfR"); pDelta = p("delta"); pMatch = p("match"); pBypass = p("bypass"); pDecrackle = p("decrackle"); pDecrackleAmount = p("decrackleAmount"); pStarve = p("starve"); pTwice = p("twice");
    bypassParam = apvts.getParameter("bypass");
    other = apvts.copyState();
    presetValues = snapshot();
}

bool JustexProcessor::isBusesLayoutSupported(const BusesLayout& l) const {
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return in == out && (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo());
}

void JustexProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    engine.prepare(sampleRate); engine2.prepare(sampleRate);
    for (auto* d : { &clean1[0], &clean1[1], &clean2[0], &clean2[1] }) d->prepare();
    const int one = fr2::Limiter::latencySamples(), latency = 2 * (one + fr2::DeCrackle::latencySamples());   // always two units' worth, so x1 / x2 can be switched without the host re-timing; on x1 the sound waits out the second unit's share
    wetDelay.setMaximumDelayInSamples(one + 1); wetDelay.prepare({ sampleRate, (juce::uint32) samplesPerBlock, 2 }); wetDelay.setDelay((float) one); wetDelay.reset();
    setLatencySamples(latency);
    dry.setSize(2, samplesPerBlock); work.setSize(2, samplesPerBlock); hot[0].assign((size_t) samplesPerBlock, 0.0f); hot[1].assign((size_t) samplesPerBlock, 0.0f);
    dryDelay.setMaximumDelayInSamples(latency + 1); dryDelay.prepare({ sampleRate, (juce::uint32) samplesPerBlock, 2 }); dryDelay.setDelay((float) latency); dryDelay.reset();
    outGain.reset(sampleRate, 0.02); mixSm.reset(sampleRate, 0.02); matchSm.reset(sampleRate, 0.05); matchSm.setCurrentAndTargetValue(0.5f); matchSeeded = false; for (auto& k : kwIn) k.set(sampleRate); for (auto& k : kwOut) k.set(sampleRate);
    outGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(pOutput->load())); mixSm.setCurrentAndTargetValue(pMix->load() * 0.01f);
}

// The host calls reset() when playback jumps: nothing of the old sound may ring on. It can call it from another thread while
// audio is running (JUCE's AU wrapper does when bypass is switched on), so reset() only asks, and the audio thread does
// the clearing at the start of its next block.
void JustexProcessor::reset() { resetAsked.store(true); }
void JustexProcessor::clearState() {
    engine.reset(); engine2.reset();
    for (auto* d : { &clean1[0], &clean1[1], &clean2[0], &clean2[1] }) d->reset();
    wetDelay.reset(); dryDelay.reset(); matchSeeded = false;
    for (auto& k : kwIn) k.set(getSampleRate()); for (auto& k : kwOut) k.set(getSampleRate());
}

void JustexProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    // keep the delay the host has been told about
    if (resetAsked.exchange(false)) clearState();
    for (int c = 0; c < buffer.getNumChannels() && c < 2; ++c) {
        auto* d = buffer.getWritePointer(c);
        for (int i = 0; i < buffer.getNumSamples(); ++i) { dryDelay.pushSample(c, d[i]); d[i] = dryDelay.popSample(c); }
    }
    reduction.store(0.0f);
}

void JustexProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&) {
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples(), chans = juce::jmin(2, buffer.getNumChannels());
    if (n == 0 || chans == 0) return;
    if (resetAsked.exchange(false)) clearState();
    if (work.getNumSamples() < n) { work.setSize(2, n, false, false, true); dry.setSize(2, n, false, false, true); }
    for (int c = 0; c < 2; ++c) work.copyFrom(c, 0, buffer, juce::jmin(c, chans - 1), 0, n);
    // the dry signal, late by the engine's latency, for MIX, DELTA and BYPASS
    for (int c = 0; c < 2; ++c) {
        const auto* s = work.getReadPointer(c); auto* d = dry.getWritePointer(c);
        for (int i = 0; i < n; ++i) { dryDelay.pushSample(c, s[i]); d[i] = dryDelay.popSample(c); }
    }
    const float level = pLevel->load(), off = pOffset->load();
    float drive[2];
    for (int c = 0; c < 2; ++c) {
        const bool mic = pMic[c]->load() > 0.5f;
        drive[c] = fr2::levelDb(level + (c == 1 ? off : 0.0f)) + fr2::trimDb(pTrim[c]->load(), true) + (mic ? micGainDb : 0.0f);   // LINE is the host's level as it is; MIC adds the unit's preamp
        engine.inputGainDb[c] = drive[c];
        engine.highPass[c] = pHpf[c]->load() > 0.5f;
    }
    if (chans == 1) { drive[1] = drive[0]; engine.inputGainDb[1] = drive[0]; engine.highPass[1] = engine.highPass[0]; }   // mono: the copy on the right must not be driven differently and pull the linked limiter down unheard
    engine.limiterOn = pLimiter->load() > 0.5f;
    engine.linked = pLink->load() > 0.5f;
    engine.attackScale = std::pow(4.0f, pAttack->load());
    engine.releaseScale = std::pow(4.0f, -pRelease->load());   // the knob is time: to the right is slower
    engine.starve = pStarve->load();
    engine.cornerRound = -1.0f;   // the clip is the plain clip; de-crackle comes after it now
    const bool dcOn = pDecrackle->load() > 0.5f;
    // The knob is spread over what was measured at each step (18 Dec, Ben: is this the best use of its range?). The settings
    // below were first laid along the knob directly, and most of what they did fell between 7 and 8 and between 9.5 and 10,
    // with 0 already doing most of the gentle end. So the knob's 0 to 10 is now laid over that line unevenly:
    //   0 to 1    gentler than the old 0 up to it: only the very worst spikes
    //   1 to 4    the old 0 to 7: smaller and smaller spikes taken (3 is the old 5, 3.5 the old 6)
    //   4 to 8    the old 7 to 8, where the lone clicks go: a quarter of it for each step
    //   8 to 10   the old 8 to 10, with the last half point, where the smoothing comes in, given a whole step
    // 8 and 10 are where they were, so presets made there are unchanged.
    static const float kn[] = { 0.0f, 1.0f, 3.0f, 4.0f, 8.0f, 8.5f, 9.0f, 10.0f }, was[] = { -8.0f, 0.0f, 5.0f, 7.0f, 8.0f, 9.0f, 9.5f, 10.0f };
    const float knob = juce::jlimit(0.0f, 10.0f, pDecrackleAmount->load()); int seg = 0; while (seg < 6 && knob > kn[seg + 1]) ++seg;
    const float amt = was[seg] + (knob - kn[seg]) / (kn[seg + 1] - kn[seg]) * (was[seg + 1] - was[seg]);
    // AMOUNT is the one control (Ben, 18 Dec: no more knobs, it should just do more as it is turned up). Three things
    // come in along that line (amt, the old knob position, worked out above):
    //   0 to 8   how small a spike the predictor takes: 6 spreads at 0, 3.9 at 5 (the setting the search found), 2.5 from 8 up
    //   4 to 8   the lone-spike bridge fades in. At full a sample four times further out than is usual around it is taken.
    //            Set against Ben's reference (Brickanizer followed by a de-click at full): the same spikes go, the texture
    //            stays, under 1 dB off the top.
    //            The look is repeated, up to four times at full: taking a big spike out uncovers the smaller ones that stood
    //            in its shadow, and one look left about half of them. It covers the whole of any frame that clipped. On
    //            Ben's second pair of references (18 Dec) this lands where his de-click does: Sausaganizer 47 spikes to 9
    //            (his 9), Brickanizer 81 to about 20 (his 31), for under 1 dB off the top.
    //   8 to 10  the notch fill fades in: the short dips that clipping twice leaves in the flat tops. At 10 a dip of up to
    //            24 samples (at 48 kHz) that falls a fifth of the way to zero is filled. Smoother and darker.
    const float dcThr = amt <= 5.0f ? 6.0f - 0.42f * amt : juce::jmax(2.5f, 3.9f - (1.4f / 3.0f) * (amt - 5.0f));
    const float sf = 10.0f * juce::jlimit(0.0f, 1.0f, (amt - 4.0f) / 4.0f), nf = 10.0f * juce::jlimit(0.0f, 1.0f, (amt - 8.0f) / 2.0f);
    const int dcDip = (int) std::lround(2.4 * nf * getSampleRate() / 48000.0);
    for (int c = 0; c < 2; ++c) for (auto* d : { &clean1[c], &clean2[c] }) { d->threshold = dcThr; d->dipMax = dcDip; d->dipDepth = 0.5f - 0.03f * nf; d->dipFlat = 2.0f - 0.175f * nf; d->clickZ = sf > 0.0f ? 12.0f - 0.8f * sf : 0.0f; d->clickFloor = 0.08f; d->clickAnywhere = true; d->clickPasses = 1 + (int) std::lround(0.3f * sf); }
    if ((int) hot[0].size() < n) { hot[0].resize((size_t) n); hot[1].resize((size_t) n); }
    engine.clipOut[0] = hot[0].data(); engine.clipOut[1] = hot[1].data();
    engine.process(work.getWritePointer(0), work.getWritePointer(1), n);
    for (int c = 0; c < 2; ++c) { auto* w = work.getWritePointer(c); for (int i = 0; i < n; ++i) w[i] = clean1[c].process(w[i], dcOn, hot[c][(size_t) i] > 0.0f); }
    const bool twice = pTwice->load() > 0.5f;
    if (twice) {   // drive, clean, drive, clean: the first unit's output goes into a second one set the same
        for (int c = 0; c < 2; ++c) { engine2.inputGainDb[c] = engine.inputGainDb[c] * secondPassDrive; engine2.highPass[c] = false; }
        engine2.limiterOn = engine.limiterOn; engine2.linked = engine.linked; engine2.attackScale = engine.attackScale; engine2.releaseScale = engine.releaseScale;
        engine2.cornerRound = engine.cornerRound; engine2.starve = engine.starve;
        engine2.clipOut[0] = hot[0].data(); engine2.clipOut[1] = hot[1].data();
        engine2.process(work.getWritePointer(0), work.getWritePointer(1), n);
    } else {
        for (int c = 0; c < 2; ++c) { auto* w = work.getWritePointer(c); for (int i = 0; i < n; ++i) { wetDelay.pushSample(c, w[i]); w[i] = wetDelay.popSample(c); } }
    }
    for (int c = 0; c < 2; ++c) { auto* w = work.getWritePointer(c); for (int i = 0; i < n; ++i) w[i] = clean2[c].process(w[i], dcOn && twice, hot[c][(size_t) i] > 0.0f); }   // on x1 this only keeps the time

    reduction.store(twice ? juce::jmax(engine.reductionDb.load(), engine2.reductionDb.load()) : engine.reductionDb.load());
    for (int c = 0; c < 2; ++c) { meterOut[c].store(engine.peakOut[c].load()); meterDet[c].store(engine.peakIn[c].load()); clip[c].store(engine.clipped[c].load()); }

    const bool bypass = pBypass->load() > 0.5f, delta = pDelta->load() > 0.5f, match = pMatch->load() > 0.5f;
    outGain.setTargetValue(juce::Decibels::decibelsToGain(pOutput->load()));
    mixSm.setTargetValue(pMix->load() * 0.01f);
    // The converter's full scale leaves at -6 dBFS. Past the clip the wave still overshoots (the converter's own
    // filter, and the output coupling leaning the flat tops), as it does from the unit's sockets, which sit 12.8 dB
    // under. Without the room, the host or the file would shave those peaks off flat.
    const float room = 0.5f;
    // MATCH sets the output so it is about as loud as the input. It used to take the drive gain back out by arithmetic,
    // which is right only while nothing limits: once the limiter and the clip hold the level, more drive made it quieter.
    // Now it listens: the energy of the sound going in and of the sound coming out are each averaged over a few seconds
    // (only while there is sound), and the output is scaled by their ratio. Both channels share one gain, so the balance
    // the unit makes is kept. Until it has heard anything it starts from the old arithmetic.
    {
        double ed = 0.0, ew = 0.0;
        for (int c = 0; c < 2; ++c) { const auto* d = dry.getReadPointer(c); const auto* w = work.getReadPointer(c); for (int i = 0; i < n; ++i) { const double a = kwIn[c].run(d[i]), b = kwOut[c].run(w[i]); ed += a * a; ew += b * b; } }   // weighted as the ear hears: clipping adds treble, which counts for more than its energy
        ed /= 2.0 * n; ew /= 2.0 * n;
        // a change of drive starts the listening again, so it settles in a fraction of a second and not over several
        const float sig = drive[0] + drive[1] + (twice ? 100.0f : 0.0f) + (engine.limiterOn ? 0.0f : 200.0f) + 50.0f * engine.starve;
        if (!matchSeeded || std::abs(sig - matchSig) > 0.25f) {
            // until it has heard a tenth of a second at the new setting it holds a starting gain: the old arithmetic the
            // first time, and after a change the gain it had, moved by as much as the drive moved
            if (!matchSeeded) matchHold = juce::Decibels::decibelsToGain(juce::jmax(-40.0f, -0.5f * (drive[0] + drive[1]))) * room;
            else matchHold = (float) juce::jlimit(1e-4, 30.0, (matchHeard >= 0.1 ? std::sqrt(matchIn / juce::jmax(1e-12, matchOut)) : (double) matchHold));
            matchHeard = 0.0; matchIn = matchOut = 0.0; matchSig = sig; matchSeeded = true;
        }
        if (ed > 1e-7) {   // only while there is sound (over -70 dBFS)
            const double dt = n / getSampleRate(), k = juce::jmin(1.0, dt / juce::jlimit(dt, 20.0, matchHeard + dt));   // a plain average of everything heard, up to the last twenty seconds: a short memory chases the music, turning loud passages down and quiet ones up
            matchIn += (ed - matchIn) * k; matchOut += (ew - matchOut) * k; matchHeard += dt;
        }
    }
    const float matchGain = match ? (float) juce::jlimit(1e-4, 30.0, matchHeard >= 0.1 ? std::sqrt(matchIn / juce::jmax(1e-12, matchOut)) : (double) matchHold) : room;   // off: the converter's full scale leaves at -6 dBFS
    matchSm.setTargetValue(matchGain);
    // A preset change can jump the drive by tens of dB before MATCH has heard the new setting, and the first moment
    // could be very loud. So every preset change dips the output 20 dB within 5 ms, holds it for 0.15 s and has it
    // back by half a second. (Ben, 18 Dec: so nobody is deafened stepping through presets.)
    const double gsr = getSampleRate(); const long gDown = (long) (0.005 * gsr), gHold = (long) (0.15 * gsr), gEnd = (long) (0.5 * gsr);
    if (presetGuard.exchange(false)) guardPos = guardPos >= gDown ? gDown : 0;
    for (int i = 0; i < n; ++i) {
        float gg = 1.0f;
        if (guardPos >= 0) {
            if (guardPos < gDown) gg = 1.0f - 0.9f * (float) guardPos / (float) gDown;
            else if (guardPos < gHold) gg = 0.1f;
            else { const float t = (float) (guardPos - gHold) / (float) (gEnd - gHold); gg = 0.1f + 0.9f * t * t * (3.0f - 2.0f * t); }
            if (++guardPos >= gEnd) guardPos = -1;
        }
        const float g = outGain.getNextValue() * gg, m = mixSm.getNextValue(), mg = matchSm.getNextValue();
        for (int c = 0; c < 2; ++c) {
            const float d = dry.getSample(c, i), w = work.getSample(c, i) * mg;
            float o = bypass ? d : (delta ? (w - d) : (d + (w - d) * m)) * g;
            work.setSample(c, i, o);
        }
    }
    if (chans == 1) { buffer.copyFrom(0, 0, work, 0, 0, n); }
    else for (int c = 0; c < 2; ++c) buffer.copyFrom(c, 0, work, c, 0, n);
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear(c, 0, n);
}

void JustexProcessor::switchAB() {
    auto now = apvts.copyState();
    apvts.replaceState(other.createCopy());
    other = now; onB = !onB;
}

// ---- presets ----
// What Sam and Ben like about the unit: the punch on loud sounds once the limiter engages, recordists overloading
// it on purpose, the slow limiter followed by a converter that clips hard. The built-in presets are those habits.
namespace {
    const char* const presetIds[] = { "level", "levelOffset", "output", "mix", "limiter", "link", "attack", "release", "micL", "micR", "trimL", "trimR", "hpfL", "hpfR", "match", "decrackle", "decrackleAmount", "starve", "twice" };
    struct Factory { const char* name; std::initializer_list<std::pair<const char*, float>> set; };
    const Factory factory[] = {
        { "Absolute unit",   { { "match", 1.0f } } },                                                                  // LEVEL 7, everything as it leaves the box
        { "Limiter rides", { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 8.0f }, { "match", 1.0f } } },                            // 3 dB in: the limiter works, nothing clips
        { "Gun punch",     { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 9.0f }, { "match", 1.0f } } },                            // the hit gets through before the limiter closes
        { "Engine hot",    { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 9.5f }, { "match", 1.0f } } },                            // held near the limiter's full depth
        { "Door slam",     { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 10.0f }, { "trimL", 0.62f }, { "trimR", 0.62f }, { "match", 1.0f } } },   // past the limiter's range, into the converter
        { "Converter only",{ { "micL", 0.0f }, { "micR", 0.0f }, { "level", 8.5f }, { "limiter", 0.0f }, { "match", 1.0f } } },       // limiter off: only the hard clip
        { "Wind cut hot",  { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 9.0f }, { "hpfL", 1.0f }, { "hpfR", 1.0f }, { "match", 1.0f } } },   // the low-cut keeps rumble from driving the limiter
        { "Slow hands",    { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 9.0f }, { "attack", 0.5f }, { "match", 1.0f } } },        // attack twice as slow: more of the front of each hit
        { "Quick grab",    { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 9.0f }, { "attack", -0.5f }, { "release", -0.5f }, { "match", 1.0f } } },
        { "Half and half", { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 10.0f }, { "mix", 50.0f }, { "match", 1.0f } } },         // the crushed sound under the clean one
        { "Trim wide open", { { "trimL", 1.0f }, { "trimR", 1.0f }, { "level", 7.0f }, { "match", 1.0f } } },   // MIC with TRIM at +26: the unit with a line fed into its mic input
        { "Door slam smooth", { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 10.0f }, { "trimL", 0.62f }, { "trimR", 0.62f }, { "match", 1.0f }, { "decrackle", 1.0f }, { "decrackleAmount", 3.0f } } },   // the same, with the corners of the clip rounded
        { "Two limiters",  { { "micL", 0.0f }, { "micR", 0.0f }, { "level", 9.0f }, { "link", 0.0f }, { "match", 1.0f } } },          // not on the unit: each channel on its own
        // Dave Farmer's trick, as Ben has it: clip a sound some 20 dB over, then take the crackle out, and it reads as big rather than broken
        { "Low Battery!!", { { "starve", 1.0f }, { "match", 1.0f } } },   // as the unit on a starved supply (invented: the real one holds steady, then switches off); displays dimmed, name flashing
        { "Bigganizer",    { { "limiter", 0.0f }, { "decrackle", 1.0f }, { "decrackleAmount", 3.5f }, { "match", 1.0f } } },   // MIC's 19 dB straight into the converter
        { "Bigganizer Ltd", { { "decrackle", 1.0f }, { "decrackleAmount", 3.5f }, { "match", 1.0f } } },   // Bigganizer with the limiter on (Ben, 19 Dec)
        { "Smashanizer",   { { "twice", 1.0f }, { "decrackle", 1.0f }, { "decrackleAmount", 6.0f }, { "match", 1.0f } } },   // Bigganizer Ltd through the unit twice (Ben, 19 Dec)
        { "Slamanizer",    { { "level", 10.0f }, { "trimL", 0.827f }, { "trimR", 0.827f }, { "decrackle", 1.0f }, { "decrackleAmount", 4.5f }, { "match", 1.0f } } },   // one pass, LEVEL 10 and TRIM +17 dB (Ben, 19 Dec)
        { "Brickanizer",   { { "twice", 1.0f }, { "level", 10.0f }, { "trimL", 0.62f }, { "trimR", 0.62f }, { "decrackle", 1.0f }, { "decrackleAmount", 8.0f }, { "match", 1.0f } } },   // even bigger: 35 dB of drive, the limiter fighting it, then the converter
        { "Sausaganizer",  { { "twice", 1.0f }, { "level", 10.0f }, { "trimL", 0.62f }, { "trimR", 0.62f }, { "decrackle", 1.0f }, { "decrackleAmount", 10.0f }, { "match", 1.0f } } },   // Brickanizer with the notches in its flat tops filled: fewer clicks, smoother (Ben, 18 Dec)
    };
}

// ~/Library/Audio/Presets/SammyJs/Justex on macOS, %APPDATA%\SammyJs\Justex\Presets on Windows, as the other
// Sammy J plug-ins keep theirs.
juce::File JustexProcessor::presetFolder() {
    const auto appData = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory);   // ~/Library on macOS
   #if JUCE_MAC
    const auto now = appData.getChildFile("Audio").getChildFile("Presets").getChildFile("SammyJs").getChildFile("Justex");
    const auto base = appData.getChildFile("Application Support");
   #else
    const auto now = appData.getChildFile("SammyJs").getChildFile("Justex").getChildFile("Presets");
    const auto& base = appData;
   #endif
    // Test builds kept presets in two older folders. Bring any across once, never over a preset of the same name.
    static std::once_flag moved;
    std::call_once(moved, [&] {
        for (auto* maker : { "Sammy J Plugins", "Sweet Justice Sound" }) {
            const auto old = base.getChildFile(maker).getChildFile("Justex").getChildFile("Presets");
            if (!old.isDirectory()) continue;
            now.createDirectory();
            for (auto& f : old.findChildFiles(juce::File::findFiles, false, "*.justex")) {
                const auto dest = now.getChildFile(f.getFileName());
                if (!dest.exists()) f.moveFileTo(dest);
            }
        }
    });
    return now;
}
juce::StringArray JustexProcessor::factoryPresets() const { juce::StringArray a; for (auto& f : factory) a.add(f.name); a.sort(true); return a; }   // alphabetical (Ben, 18 Dec)
// What a built-in preset is for, in a line: the tooltip over the preset's name.
juce::String JustexProcessor::presetAbout(const juce::String& name) const {
    static const std::pair<const char*, const char*> about[] = {
        { "Absolute unit",    "The unit as it leaves the box: MIC in, LEVEL at 7, limiter on. The place to start." },
        { "Limiter rides",    "LINE in and a few dB into the limiter. It works gently and nothing clips." },
        { "Gun punch",        "The front of each hit gets through before the limiter closes. For shots and impacts." },
        { "Engine hot",       "Held near the limiter's full depth. For loud sound that goes on." },
        { "Door slam",        "Past the limiter's range and into the converter's hard clip." },
        { "Converter only",   "Limiter off: nothing but the converter's hard clip." },
        { "Wind cut hot",     "Driven hard with the low cut in, so rumble does not work the limiter." },
        { "Slow hands",       "A slower attack: more of the front of each hit gets through." },
        { "Quick grab",       "A faster attack and release: the limiter grabs sooner and lets go sooner." },
        { "Half and half",    "The crushed sound mixed half and half with the clean one." },
        { "Trim wide open",   "MIC with TRIM full up: a line signal fed into the mic input." },
        { "Door slam smooth", "Door slam, with de-crackle rounding the corners of the clip." },
        { "Two limiters",     "Each channel limited on its own. The unit itself cannot do this." },
        { "Low Battery!!",    "The unit on a dying battery, as we imagine it: sagging and unsteady." },
        { "Bigganizer",       "MIC gain straight into the converter with the limiter off, then de-crackle. Big, not broken." },
        { "Bigganizer Ltd",   "Bigganizer with the limiter on: the body held, the tail pumping back." },
        { "Smashanizer",      "Bigganizer Ltd twice through. Smashed, not yet a brick." },
        { "Slamanizer",       "One pass at full drive with de-crackle. Hard and loud, with the front still on it." },
        { "Brickanizer",      "Through the unit twice at full drive, with de-crackle taking out the digital clicks. A brick." },
        { "Sausaganizer",     "Brickanizer with de-crackle at full: smoother and rounder." },
    };
    for (auto& a : about) if (name == a.first) return a.second;
    return "One of your own.";
}
juce::StringArray JustexProcessor::userPresets() const {
    juce::StringArray a; for (auto& f : presetFolder().findChildFiles(juce::File::findFiles, false, "*.justex")) a.add(f.getFileNameWithoutExtension());
    a.sortNatural(); return a;
}
std::vector<std::pair<juce::String, float>> JustexProcessor::snapshot() const {
    std::vector<std::pair<juce::String, float>> v; for (auto* id : presetIds) v.push_back({ id, apvts.getRawParameterValue(id)->load() }); return v;
}
void JustexProcessor::apply(const std::vector<std::pair<juce::String, float>>& v) {
    for (auto& [id, value] : v) if (auto* prm = apvts.getParameter(id)) { prm->beginChangeGesture(); prm->setValueNotifyingHost(prm->convertTo0to1(value)); prm->endChangeGesture(); }
}
void JustexProcessor::loadPreset(const juce::String& name) {
    presetGuard.store(true);
    std::vector<std::pair<juce::String, float>> v;
    for (auto* id : presetIds) { auto* prm = apvts.getParameter(id); v.push_back({ id, prm->convertFrom0to1(prm->getDefaultValue()) }); }
    bool found = false;
    for (auto& f : factory) if (name == f.name) { for (auto& [id, value] : f.set) for (auto& e : v) if (e.first == id) e.second = value; found = true; }
    if (!found) {
        auto xml = juce::parseXML(presetFolder().getChildFile(name + ".justex"));
        if (xml == nullptr || !xml->hasTagName("JUSTEX_PRESET")) return;
        for (auto* e : xml->getChildWithTagNameIterator("P")) for (auto& p_ : v) if (p_.first == e->getStringAttribute("id")) p_.second = (float) e->getDoubleAttribute("v", p_.second);
    }
    apply(v); presetName = name; presetValues = snapshot();
}
bool JustexProcessor::saveUserPreset(const juce::String& name) {
    const auto clean = juce::File::createLegalFileName(name.trim()); if (clean.isEmpty() || isFactory(clean)) return false;
    juce::XmlElement xml("JUSTEX_PRESET"); xml.setAttribute("name", clean);
    for (auto& [id, value] : snapshot()) { auto* e = xml.createNewChildElement("P"); e->setAttribute("id", id); e->setAttribute("v", (double) value); }
    presetFolder().createDirectory();
    if (!xml.writeTo(presetFolder().getChildFile(clean + ".justex"))) return false;
    presetName = clean; presetValues = snapshot(); return true;
}
bool JustexProcessor::deleteUserPreset(const juce::String& name) {
    if (isFactory(name)) return false;
    const bool ok = presetFolder().getChildFile(name + ".justex").moveToTrash();   // to the bin, so it can be got back
    if (ok && presetName == name) loadPreset("Absolute unit");
    return ok;
}
bool JustexProcessor::renameUserPreset(const juce::String& from, const juce::String& to) {
    const auto clean = juce::File::createLegalFileName(to.trim()); if (clean.isEmpty() || isFactory(from) || isFactory(clean)) return false;
    auto dest = presetFolder().getChildFile(clean + ".justex"); if (dest.existsAsFile()) return false;
    if (!presetFolder().getChildFile(from + ".justex").moveFileTo(dest)) return false;
    if (presetName == from) presetName = clean; return true;
}
// The order the presets are listed and stepped in (Ben, 18 Dec): Absolute unit first, then the rest alphabetically with
// your own among them, then Low Battery!! and the six big ones last, so that stepping back from Absolute unit goes Bigganizer,
// Bigganizer Ltd, Smashanizer, Slamanizer, Brickanizer, Sausaganizer. Sensible to the right, silly to the left.
juce::StringArray JustexProcessor::orderedPresets() const {
    static const char* const last[] = { "Low Battery!!", "Sausaganizer", "Brickanizer", "Slamanizer", "Smashanizer", "Bigganizer Ltd", "Bigganizer" };   // Low Battery!! just before Sausaganizer (Ben, 18 Dec); Slamanizer, Smashanizer and Bigganizer Ltd (Ben, 19 Dec)
    auto mid = factoryPresets(); mid.addArray(userPresets()); mid.removeString("Absolute unit"); for (auto* n : last) mid.removeString(n); mid.sort(true);
    juce::StringArray a; a.add("Absolute unit"); a.addArray(mid); for (auto* n : last) a.add(n); return a;
}
void JustexProcessor::stepPreset(int by) {
    const auto all = orderedPresets(); if (all.isEmpty()) return;
    int i = all.indexOf(presetName); if (i < 0) i = 0; else i = (i + by + all.size()) % all.size();
    loadPreset(all[i]);
}
bool JustexProcessor::presetModified() const {
    for (auto& [id, value] : presetValues) if (std::abs(apvts.getRawParameterValue(id)->load() - value) > 1e-4f) return true;
    return false;
}

void JustexProcessor::getStateInformation(juce::MemoryBlock& dest) {
    juce::ValueTree root("JUSTEX_STATE");
    root.setProperty("onB", onB, nullptr); root.setProperty("preset", presetName, nullptr);
    { juce::String pv; for (auto& [id, value] : presetValues) pv << id << "=" << juce::String(value, 5) << ";"; root.setProperty("presetValues", pv, nullptr); }
    auto live = apvts.copyState(); juce::ValueTree a("LIVE"); a.addChild(live, -1, nullptr); root.addChild(a, -1, nullptr);
    juce::ValueTree b("OTHER"); b.addChild(other.createCopy(), -1, nullptr); root.addChild(b, -1, nullptr);
    if (auto xml = root.createXml()) copyXmlToBinary(*xml, dest);
}

void JustexProcessor::setStateInformation(const void* data, int size) {
    if (auto xml = getXmlFromBinary(data, size)) {
        auto root = juce::ValueTree::fromXml(*xml);
        if (!root.hasType("JUSTEX_STATE")) return;
        auto live = root.getChildWithName("LIVE").getChild(0), oth = root.getChildWithName("OTHER").getChild(0);
        if (live.isValid()) apvts.replaceState(live.createCopy());
        if (oth.isValid()) other = oth.createCopy();
        onB = (bool) root.getProperty("onB", false);
        presetName = root.getProperty("preset", "Absolute unit").toString(); presetValues.clear();
        for (auto& kv : juce::StringArray::fromTokens(root.getProperty("presetValues", "").toString(), ";", "")) if (kv.contains("=")) presetValues.push_back({ kv.upToFirstOccurrenceOf("=", false, false), kv.fromFirstOccurrenceOf("=", false, false).getFloatValue() });
        if (presetValues.empty()) presetValues = snapshot();
    }
}

juce::AudioProcessorEditor* JustexProcessor::createEditor() { return new JustexEditor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new JustexProcessor(); }

void JustexProcessor::KW::set(double sr) {
    const double pi = 3.141592653589793;
    { const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196, K = std::tan(pi * f0 / sr), Vh = std::pow(10.0, G / 20.0), Vb = std::pow(Vh, 0.4996667741545416), a0 = 1.0 + K / Q + K * K;
      b[0][0] = (Vh + Vb * K / Q + K * K) / a0; b[0][1] = 2.0 * (K * K - Vh) / a0; b[0][2] = (Vh - Vb * K / Q + K * K) / a0; a[0][0] = 2.0 * (K * K - 1.0) / a0; a[0][1] = (1.0 - K / Q + K * K) / a0; }
    { const double f0 = 38.13547087602444, Q = 0.5003270373238773, K = std::tan(pi * f0 / sr), a0 = 1.0 + K / Q + K * K;
      b[1][0] = 1.0; b[1][1] = -2.0; b[1][2] = 1.0; a[1][0] = 2.0 * (K * K - 1.0) / a0; a[1][1] = (1.0 - K / Q + K * K) / a0; }
    for (auto& zz : z) for (auto& y : zz) y[0] = y[1] = 0.0;
}
