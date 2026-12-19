// Justex's offline tests: the real processor and editor, with no host, no network and nothing on screen.
//
//   JustexTests        run everything; exits non-zero if anything failed
//
// What they cover (the checks the prototype's sanity script made against a recording, here on made-up sound):
//   - silence in gives silence out; the latency the host is told is the one the sound has
//   - MIX at 0, BYPASS, and the host's bypass each give the input back exactly, late by the latency
//   - every built-in preset at 44.1, 48 and 96 kHz and several block sizes: no NaN or infinity, no runaway level,
//     the limiter working where the preset says it should
//   - the same settings render the same samples twice over, and after the state is saved and loaded into a new
//     instance; a preset loaded by name and the same preset restored from a saved state sound the same
//   - the three presets added after the first release: their settings, their tooltips, where they sit when stepping
//     back from Absolute unit; and the earlier presets render as they did before those were added
//   - mono, reset() between blocks, A / B
//   - presets on disk: the folder, saving and reading back, and the one-time move from the older test folders
//     (macOS only, inside a made-up home folder; on Windows the preset folder can't be pointed elsewhere, so
//     those are skipped and nothing on disk is touched)
//   - the editor built off screen: no window, no update check, a picture of the panel can be drawn
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

namespace {
int failures = 0, checks = 0;
void check(bool ok, const juce::String& what) {
    ++checks;
    if (!ok) { ++failures; std::printf("FAIL  %s\n", what.toRawUTF8()); }
}
void section(const char* name) { std::printf("== %s\n", name); }

void set(JustexProcessor& p, const char* id, float value) {
    auto* prm = p.apvts.getParameter(id);
    prm->setValueNotifyingHost(prm->convertTo0to1(value));
}

// Loud, uneven, made-up sound: a 220 Hz tone in bursts that push the limiter by different amounts, under a
// quieter 3 kHz tone, with seeded noise and a few clicks. The right channel is a little quieter than the left.
juce::AudioBuffer<float> testSound(double rate, double seconds, float gain = 1.0f) {
    const int n = (int) (rate * seconds);
    juce::AudioBuffer<float> b(2, n);
    juce::Random r(1234);
    for (int i = 0; i < n; ++i) {
        const double t = i / rate;
        const float amp = std::fmod(t, 1.1) < 0.25 ? 3.0f + 2.0f * (float) std::fmod(t, 2.7) : 0.4f;
        float s = amp * (float) std::sin(2.0 * juce::MathConstants<double>::pi * 220.0 * t)
                + 0.05f * (float) std::sin(2.0 * juce::MathConstants<double>::pi * 3000.0 * t)
                + 0.02f * (r.nextFloat() * 2.0f - 1.0f);
        if (i % (int) (rate * 0.7) == 100) s += 1.5f;
        b.setSample(0, i, gain * s);
        b.setSample(1, i, gain * s * 0.8f);
    }
    return b;
}

juce::AudioBuffer<float> render(JustexProcessor& p, const juce::AudioBuffer<float>& in, int block, bool hostBypass = false,
                                const std::function<void(int)>& between = {}) {
    juce::AudioBuffer<float> out(in.getNumChannels(), in.getNumSamples());
    juce::AudioBuffer<float> buf(in.getNumChannels(), block);
    juce::MidiBuffer midi;
    int blockIndex = 0;
    for (int pos = 0; pos < in.getNumSamples(); pos += block, ++blockIndex) {
        const int len = juce::jmin(block, in.getNumSamples() - pos);
        buf.setSize(in.getNumChannels(), len, false, false, true);
        for (int c = 0; c < in.getNumChannels(); ++c) buf.copyFrom(c, 0, in, c, pos, len);
        if (between) between(blockIndex);
        if (hostBypass) p.processBlockBypassed(buf, midi); else p.processBlock(buf, midi);
        for (int c = 0; c < in.getNumChannels(); ++c) out.copyFrom(c, pos, buf, c, 0, len);
    }
    return out;
}

bool finite(const juce::AudioBuffer<float>& b) {
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i) if (!std::isfinite(b.getSample(c, i))) return false;
    return true;
}
float peak(const juce::AudioBuffer<float>& b, int from = 0) {
    float m = 0.0f;
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = from; i < b.getNumSamples(); ++i) m = juce::jmax(m, std::abs(b.getSample(c, i)));
    return m;
}
// Largest difference between out and in delayed by lat samples.
float delayedDifference(const juce::AudioBuffer<float>& out, const juce::AudioBuffer<float>& in, int lat) {
    float m = 0.0f;
    for (int c = 0; c < out.getNumChannels(); ++c)
        for (int i = 0; i < out.getNumSamples(); ++i) {
            const float expected = i >= lat ? in.getSample(c, i - lat) : 0.0f;
            m = juce::jmax(m, std::abs(out.getSample(c, i) - expected));
        }
    return m;
}
bool identical(const juce::AudioBuffer<float>& a, const juce::AudioBuffer<float>& b) {
    if (a.getNumChannels() != b.getNumChannels() || a.getNumSamples() != b.getNumSamples()) return false;
    for (int c = 0; c < a.getNumChannels(); ++c)
        if (std::memcmp(a.getReadPointer(c), b.getReadPointer(c), sizeof(float) * (size_t) a.getNumSamples()) != 0) return false;
    return true;
}

std::unique_ptr<JustexProcessor> fresh(double rate, int block) {
    auto p = std::make_unique<JustexProcessor>();
    p->setRateAndBufferSizeDetails(rate, block);
    p->prepareToPlay(rate, block);
    return p;
}

void testBasics() {
    section("silence, latency, MIX 0 and the bypasses");
    const double rate = 48000.0; const int block = 512;
    const int expected = 2 * (fr2::Limiter::latencySamples() + fr2::DeCrackle::latencySamples());
    {
        auto p = fresh(rate, block);
        check(p->getLatencySamples() == expected, "latency reported is two units and two de-crackles");
        check(p->getLatencySamples() == 2176, "latency is 2176 samples (as the manual says), got " + juce::String(p->getLatencySamples()));
        juce::AudioBuffer<float> silence(2, (int) rate * 2); silence.clear();
        const auto o = render(*p, silence, block);
        check(finite(o) && peak(o) < 1e-6f, "silence in, silence out (largest " + juce::String(peak(o)) + ")");
    }
    const auto in = testSound(rate, 3.0);
    {
        auto p = std::make_unique<JustexProcessor>(); set(*p, "mix", 0.0f); p->setRateAndBufferSizeDetails(rate, block); p->prepareToPlay(rate, block);
        const auto o = render(*p, in, block);
        const float d = delayedDifference(o, in, expected);
        check(d < 1e-6f, "MIX 0 gives the input back, late by the latency (largest difference " + juce::String(d) + ")");
    }
    {
        auto p = fresh(rate, block); set(*p, "bypass", 1.0f);
        const float d = delayedDifference(render(*p, in, block), in, expected);
        check(d < 1e-6f, "BYPASS gives the input back, late by the latency (largest difference " + juce::String(d) + ")");
    }
    {
        auto p = fresh(rate, block);
        const float d = delayedDifference(render(*p, in, block, true), in, expected);
        check(d < 1e-6f, "the host's bypass gives the input back, late by the latency (largest difference " + juce::String(d) + ")");
    }
    {
        // a quiet click on LINE, nothing limiting: it comes out where the latency says
        auto p = fresh(rate, block); set(*p, "micL", 0.0f); set(*p, "micR", 0.0f);
        juce::AudioBuffer<float> click(2, (int) rate); click.clear(); click.setSample(0, 1000, 0.01f); click.setSample(1, 1000, 0.01f);
        const auto o = render(*p, click, block);
        int at = 0; float m = 0.0f;
        for (int i = 0; i < o.getNumSamples(); ++i) if (std::abs(o.getSample(0, i)) > m) { m = std::abs(o.getSample(0, i)); at = i; }
        check(std::abs(at - (1000 + expected)) <= 2, "a quiet click comes out at " + juce::String(at) + ", expected " + juce::String(1000 + expected));
    }
}

void testPresets() {
    section("every built-in preset, three rates, several block sizes");
    JustexProcessor names;
    const auto presets = names.factoryPresets();
    check(presets.size() == 20, "20 built-in presets, got " + juce::String(presets.size()));
    for (double rate : { 44100.0, 48000.0, 96000.0 }) {
        const auto in = testSound(rate, 2.5);
        for (const auto& name : presets) {
            for (int block : { 64, 511, 2048 }) {
                auto p = fresh(rate, block);
                p->loadPreset(name);
                check(p->currentPreset() == name && !p->presetModified(), name + ": loads by name, unmodified");
                float deepest = 0.0f;
                const auto o = render(*p, in, block, false, [&](int) { deepest = juce::jmax(deepest, p->reduction.load()); });
                deepest = juce::jmax(deepest, p->reduction.load());
                const juce::String where = name + " at " + juce::String(rate / 1000.0, 1) + " kHz, blocks of " + juce::String(block);
                check(finite(o), where + ": no NaN or infinity");
                check(peak(o) < 8.0f, where + ": peak " + juce::String(juce::Decibels::gainToDecibels(peak(o)), 1) + " dBFS stays under +18");
                check(peak(o, o.getNumSamples() / 2) > 1e-3f, where + ": there is sound");
                if (name == "Converter only") check(deepest == 0.0f, where + ": limiter off, no reduction");
                if (name == "Engine hot" || name == "Door slam") check(deepest > 3.0f, where + ": the limiter works (" + juce::String(deepest, 1) + " dB)");
            }
        }
    }
}

void testSameSamples() {
    section("the same samples every time, and after saving and loading the state");
    const double rate = 48000.0; const int block = 480;
    const auto in = testSound(rate, 3.0);
    JustexProcessor names;
    for (const auto& name : names.factoryPresets()) {
        auto a = fresh(rate, block); a->loadPreset(name);
        auto b = fresh(rate, block); b->loadPreset(name);
        const auto oa = render(*a, in, block), ob = render(*b, in, block);
        check(identical(oa, ob), name + ": two instances render identical samples");

        juce::MemoryBlock state; a->getStateInformation(state);
        auto c = std::make_unique<JustexProcessor>();
        c->setStateInformation(state.getData(), (int) state.getSize());
        c->setRateAndBufferSizeDetails(rate, block); c->prepareToPlay(rate, block);
        check(c->currentPreset() == name && !c->presetModified(), name + ": the saved state names the preset, unmodified");
        auto d = fresh(rate, block); d->loadPreset(name);
        // c restored its parameters without a preset change, d loaded the preset by name, which dips the output for
        // half a second (so nobody is deafened stepping through presets). Compare after that.
        const auto oc = render(*c, in, block), od = render(*d, in, block);
        float m = 0.0f;
        for (int ch = 0; ch < 2; ++ch) for (int i = (int) rate; i < oc.getNumSamples(); ++i) m = juce::jmax(m, std::abs(oc.getSample(ch, i) - od.getSample(ch, i)));
        check(m < 1e-6f, name + ": restored from a saved state it sounds as loaded by name (largest difference " + juce::String(m) + ")");
    }
    {
        // A / B: switching to B and back keeps every setting
        auto p = fresh(rate, block); p->loadPreset("Gun punch");
        juce::MemoryBlock before; p->getStateInformation(before);
        p->switchAB(); check(p->isB(), "A / B: on B");
        p->switchAB(); check(!p->isB(), "A / B: back on A");
        check(std::abs(p->apvts.getRawParameterValue("level")->load() - 9.0f) < 1e-4f, "A / B: A's settings come back");
    }
}

void testBigOnes() {
    section("Bigganizer Ltd, Smashanizer and Slamanizer");
    struct Expected { const char* name; std::vector<std::pair<const char*, float>> set; const char* about; };
    const Expected added[] = {
        { "Bigganizer Ltd", { { "decrackle", 1.0f }, { "decrackleAmount", 3.5f }, { "match", 1.0f } },
          "Bigganizer with the limiter on: the body held, the tail pumping back." },
        { "Smashanizer", { { "twice", 1.0f }, { "decrackle", 1.0f }, { "decrackleAmount", 6.0f }, { "match", 1.0f } },
          "Bigganizer Ltd twice through. Smashed, not yet a brick." },
        { "Slamanizer", { { "level", 10.0f }, { "trimL", 0.827f }, { "trimR", 0.827f }, { "decrackle", 1.0f }, { "decrackleAmount", 4.5f }, { "match", 1.0f } },
          "One pass at full drive with de-crackle. Hard and loud, with the front still on it." },
    };
    const char* const ids[] = { "level", "levelOffset", "output", "mix", "limiter", "link", "attack", "release", "micL", "micR", "trimL", "trimR", "hpfL", "hpfR", "match", "decrackle", "decrackleAmount", "starve", "twice" };
    const double rate = 48000.0; const int block = 480;
    const auto in = testSound(rate, 3.0);
    JustexProcessor names;
    for (const auto& e : added) {
        const juce::String name(e.name);
        check(names.factoryPresets().contains(name), name + ": is a built-in preset");
        check(names.presetAbout(name) == e.about, name + ": its tooltip is the agreed line");
        auto p = fresh(rate, block); p->loadPreset(name);
        check(p->currentPreset() == name && !p->presetModified(), name + ": loads by name, unmodified");
        for (auto* id : ids) {
            auto* prm = p->apvts.getParameter(id);
            float want = prm->convertFrom0to1(prm->getDefaultValue());
            for (auto& [sid, v] : e.set) if (juce::String(sid) == id) want = v;
            const float got = p->apvts.getRawParameterValue(id)->load();
            check(std::abs(got - want) < 1e-4f, name + ": " + id + " is " + juce::String(want, 3) + ", got " + juce::String(got, 3));
        }
        const auto o = render(*p, in, block);
        check(finite(o), name + ": no NaN or infinity");
        check(peak(o, o.getNumSamples() / 2) > 1e-2f, name + ": not silent");
    }
    {
        // Slamanizer's TRIM reads +17.0 dB (+36.0 with MIC's 19 dB on the panel)
        auto p = fresh(rate, block); p->loadPreset("Slamanizer");
        check(p->apvts.getParameter("trimL")->getCurrentValueAsText() == "17.0 dB", "Slamanizer: TRIM reads 17.0 dB, got " + p->apvts.getParameter("trimL")->getCurrentValueAsText());
    }
    {
        // stepping back (left) from Absolute unit meets the big ones in this order
        const char* const back[] = { "Bigganizer", "Bigganizer Ltd", "Smashanizer", "Slamanizer", "Brickanizer", "Sausaganizer", "Low Battery!!" };
        auto p = fresh(rate, block); p->loadPreset("Absolute unit");
        for (auto* n : back) { p->stepPreset(-1); check(p->currentPreset() == n, "stepping back: " + juce::String(n) + ", got " + p->currentPreset()); }
        for (int i = 5; i >= 0; --i) { p->stepPreset(1); check(p->currentPreset() == back[i], "stepping on: " + juce::String(back[i]) + ", got " + p->currentPreset()); }
        p->stepPreset(1); check(p->currentPreset() == "Absolute unit", "stepping on from Bigganizer: Absolute unit, got " + p->currentPreset());
    }
}

// The presets that were there before the three above still render as they did: the energy and the peak of each one's
// render of the test sound (48 kHz, blocks of 480), as measured from the build before they were added. The margin is
// far under anything audible and wide enough for another compiler or processor.
void testExistingPresetsUnchanged() {
    section("the earlier presets sound as they did");
    struct Golden { const char* name; double energyDb, peakDb; };
    const Golden golden[] = {
        { "Absolute unit", 57.4462, 10.7678 },
        { "Bigganizer", 57.8759, 11.7271 },
        { "Brickanizer", 57.9503, 10.2701 },
        { "Converter only", 56.9670, 11.3317 },
        { "Door slam", 57.4280, 10.5614 },
        { "Door slam smooth", 57.4421, 10.5824 },
        { "Engine hot", 57.3767, 11.4833 },
        { "Gun punch", 57.3745, 11.7760 },
        { "Half and half", 57.7344, 14.6737 },
        { "Limiter rides", 57.2631, 12.7704 },
        { "Low Battery!!", 57.6681, 10.5366 },
        { "Quick grab", 57.4441, 11.6910 },
        { "Sausaganizer", 57.9488, 10.4986 },
        { "Slow hands", 57.3774, 11.5250 },
        { "Trim wide open", 57.6412, 11.5035 },
        { "Two limiters", 57.3934, 11.6358 },
        { "Wind cut hot", 57.3755, 12.1233 },
    };
    const double rate = 48000.0; const int block = 480;
    const auto in = testSound(rate, 3.0);
    for (const auto& g : golden) {
        auto p = fresh(rate, block); p->loadPreset(g.name);
        const auto o = render(*p, in, block);
        double e = 0.0; for (int c = 0; c < o.getNumChannels(); ++c) for (int i = 0; i < o.getNumSamples(); ++i) e += (double) o.getSample(c, i) * o.getSample(c, i);
        const double eDb = 10.0 * std::log10(e + 1e-30), pDb = 20.0 * std::log10((double) peak(o) + 1e-30);
        check(std::abs(eDb - g.energyDb) < 0.01 && std::abs(pDb - g.peakDb) < 0.01,
              juce::String(g.name) + ": energy " + juce::String(eDb, 4) + " dB (was " + juce::String(g.energyDb, 4) + "), peak " + juce::String(pDb, 4) + " dB (was " + juce::String(g.peakDb, 4) + ")");
    }
}

void testMonoAndReset() {
    section("mono, and reset() between blocks");
    const double rate = 48000.0; const int block = 256;
    {
        auto p = std::make_unique<JustexProcessor>();
        juce::AudioProcessor::BusesLayout mono; mono.inputBuses.add(juce::AudioChannelSet::mono()); mono.outputBuses.add(juce::AudioChannelSet::mono());
        check(p->setBusesLayout(mono), "mono layout accepted");
        p->setRateAndBufferSizeDetails(rate, block); p->prepareToPlay(rate, block); p->loadPreset("Door slam");
        auto st = testSound(rate, 2.0); juce::AudioBuffer<float> in(1, st.getNumSamples()); in.copyFrom(0, 0, st, 0, 0, st.getNumSamples());
        const auto o = render(*p, in, block);
        check(finite(o) && peak(o) < 8.0f && peak(o) > 1e-3f, "mono: sound, finite and bounded");
    }
    {
        auto p = fresh(rate, block); p->loadPreset("Brickanizer");
        const auto in = testSound(rate, 2.0);
        const auto o = render(*p, in, block, false, [&](int i) { if (i % 7 == 3) p->reset(); });
        check(finite(o) && peak(o) < 8.0f, "reset() between blocks: finite and bounded");
    }
}

void testPresetFiles(const juce::File& home) {
    section("presets on disk");
   #if JUCE_MAC
    const auto folder = JustexProcessor::presetFolder();
    check(folder == home.getChildFile("Library/Audio/Presets/SammyJs/Justex"), "preset folder is ~/Library/Audio/Presets/SammyJs/Justex, got " + folder.getFullPathName());
    // set up before the first call by main(): one preset in each older folder, one of them also already in the new one
    check(folder.getChildFile("From the first test folder.justex").existsAsFile(), "a preset in Sammy J Plugins/Justex/Presets is moved across");
    check(folder.getChildFile("From the second test folder.justex").existsAsFile(), "a preset in Sweet Justice Sound/Justex/Presets is moved across");
    check(folder.getChildFile("Both.justex").loadFileAsString().contains("NEW"), "a preset already in the new folder is not overwritten");
    check(home.getChildFile("Library/Application Support/Sammy J Plugins/Justex/Presets/Both.justex").existsAsFile(), "the older copy of that one stays where it was");

    auto p = fresh(48000.0, 512);
    set(*p, "level", 8.25f); set(*p, "attack", 0.3f);
    check(p->saveUserPreset("My test"), "a preset of your own saves");
    check(folder.getChildFile("My test.justex").existsAsFile(), "it is a file in the preset folder");
    check(p->orderedPresets().contains("My test"), "it is in the list");
    check(!p->saveUserPreset("Gun punch"), "a built-in preset's name can't be taken");
    auto q = fresh(48000.0, 512); q->loadPreset("My test");
    check(std::abs(q->apvts.getRawParameterValue("level")->load() - 8.25f) < 1e-4f && std::abs(q->apvts.getRawParameterValue("attack")->load() - 0.3f) < 1e-4f,
          "a new instance loads it with the same settings");
    check(p->renameUserPreset("My test", "Renamed") && folder.getChildFile("Renamed.justex").existsAsFile(), "it can be renamed");
    const auto order = p->orderedPresets();
    check(order[0] == "Absolute unit" && order[order.size() - 1] == "Bigganizer" && order[order.size() - 7] == "Low Battery!!",
          "the list starts with Absolute unit and ends Low Battery!!, Sausaganizer, Brickanizer, Slamanizer, Smashanizer, Bigganizer Ltd, Bigganizer");
   #else
    juce::ignoreUnused(home);
    std::printf("   (skipped: on Windows the preset folder is the real one)\n");
   #endif
}

void testEditor(const juce::File& home) {
    section("the editor, off screen");
    const int desktopBefore = juce::Desktop::getInstance().getNumComponents();
    {
        auto p = fresh(48000.0, 512);
        check(p->wrapperType == juce::AudioProcessor::wrapperType_Undefined, "built outside a host");
        std::unique_ptr<juce::AudioProcessorEditor> ed(p->createEditor());
        check(ed != nullptr && ed->getWidth() > 0 && ed->getHeight() > 0, "the editor has a size");
        check(!ed->isOnDesktop(), "the editor is not on the desktop");
        auto* je = dynamic_cast<JustexEditor*>(ed.get());
        check(je != nullptr, "it is Justex's editor");
        const auto in = testSound(48000.0, 1.0);
        render(*p, in, 512, false, [&](int i) { if (je != nullptr && i % 3 == 0) je->tick(); });
        p->loadPreset("Low Battery!!"); if (je != nullptr) for (int i = 0; i < 5; ++i) je->tick();
        ed->setSize(ed->getWidth() * 3 / 2, ed->getHeight() * 3 / 2);
        const auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, 1.0f);
        check(img.isValid() && img.getWidth() == ed->getWidth(), "a picture of the panel can be drawn");
        if (je != nullptr) { je->showAbout(); const auto a = ed->createComponentSnapshot(ed->getLocalBounds(), true, 0.5f); check(a.isValid(), "the About card draws"); }
        check(juce::Desktop::getInstance().getNumComponents() == desktopBefore, "nothing was put on the desktop");
    }
    check(juce::Desktop::getInstance().getNumComponents() == desktopBefore, "nothing left on the desktop");
   #if JUCE_MAC
    check(!home.getChildFile("Library/Application Support/Sammy J/Updates.settings").exists(), "the update check did not run (no Updates.settings)");
   #else
    juce::ignoreUnused(home);
   #endif
}
} // namespace

int main() {
    // A made-up home folder, so the presets and the update cache this touches are not the user's own.
    // JUCE finds the home folder through NSHomeDirectory(), which follows CFFIXED_USER_HOME (not HOME) when it is
    // set before the first look. On Windows the folders can't be moved, so the tests that write files are skipped.
   #if JUCE_MAC
    const char* tmp = std::getenv("TMPDIR");
    const auto home = juce::File(juce::String(tmp != nullptr && *tmp != 0 ? tmp : "/tmp")).getChildFile("justex-tests-" + juce::String(juce::Time::currentTimeMillis()));
    home.createDirectory();
    setenv("CFFIXED_USER_HOME", home.getFullPathName().toRawUTF8(), 1);
    if (juce::File::getSpecialLocation(juce::File::userHomeDirectory) != home) {
        std::printf("FAIL  could not point the home folder at %s (it is %s): not running the tests\n", home.getFullPathName().toRawUTF8(),
                    juce::File::getSpecialLocation(juce::File::userHomeDirectory).getFullPathName().toRawUTF8());
        return 1;
    }
    const auto support = home.getChildFile("Library/Application Support");
    support.getChildFile("Sammy J Plugins/Justex/Presets/From the first test folder.justex").create();
    support.getChildFile("Sweet Justice Sound/Justex/Presets/From the second test folder.justex").create();
    support.getChildFile("Sammy J Plugins/Justex/Presets/Both.justex").replaceWithText("OLD");
    home.getChildFile("Library/Audio/Presets/SammyJs/Justex/Both.justex").create();
    home.getChildFile("Library/Audio/Presets/SammyJs/Justex/Both.justex").replaceWithText("NEW");
   #else
    const juce::File home;
   #endif

    int result = 0;
    {
        juce::ScopedJuceInitialiser_GUI gui;
        testPresetFiles(home);   // first: the move from the older folders happens on the first look at the folder
        testBasics();
        testPresets();
        testSameSamples();
        testBigOnes();
        testExistingPresetsUnchanged();
        testMonoAndReset();
        testEditor(home);
        std::printf("\n%d checks, %d failed\n", checks, failures);
        result = failures == 0 ? 0 : 1;
    }
   #if JUCE_MAC
    home.deleteRecursively();
   #endif
    return result;
}
