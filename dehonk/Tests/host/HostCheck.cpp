// A small console host for the plug-in's own processor (the JUCE side, not just the core). It
// checks what the offline harness cannot: which channel layouts the plug-in accepts, that the LFE
// it finds in each layout comes out untouched, how it behaves with odd buffers and with a layout
// change, which stem formats the JUCE AAX wrapper would offer Pro Tools, the dialogue sidechain
// bus (which layouts it takes, that it is only read, that Pro Tools would be offered a key input)
// that a state from the first test build is read (Link as a percentage becomes a mode), that
// the window's choice of picture (pond or graph) is kept with the state and as the default for new
// instances, with older states opening in the pond, and that what the fourth test build added (the
// two upper ranges, each range's own amount, the lowest edge down to 20 Hz, one range's Delta) is
// there as new parameters with a new version hint, is off or locked in every older state, and
// reaches the sound.
//
// Built from the plug-in's CMake project, not by default:
//   cmake --build dehonk/build --config Release --target DeHonkHostCheck
// then run dehonk/build/DeHonkHostCheck_artefacts/DeHonkHostCheck (under a Release/ folder there
// with Xcode or Visual Studio). The exit code is 1 if any check failed.
#include "FirstBuildStates.h"
#include <JuceHeader.h>

#include "DeHonkCore.h"
#include "../../Source/PluginProcessor.h"
#include "../../Source/RangeNames.h"
#include "../../Source/ViewChoice.h"

#include <cstring>
#include <iostream>
#include <vector>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
using S = juce::AudioChannelSet;

int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl;
    if (! ok)
        ++failures;
}

/** Noise with two ringing resonances (151 and 247 Hz) per channel, different on every channel. */
const std::vector<std::vector<float>>& signal()
{
    static const std::vector<std::vector<float>> sig = []
    {
        const int n = 48000 * 5;
        std::vector<std::vector<float>> s (16, std::vector<float> ((size_t) n));
        for (int c = 0; c < 16; ++c)
        {
            juce::Random r (99 + c);
            double lp = 0, y1[2] {}, y2[2] {};
            const double f[2] = { 151.0, 247.0 };
            for (int i = 0; i < n; ++i)
            {
                const double w = r.nextDouble() * 2.0 - 1.0;
                lp += 0.02 * (w - lp);
                double v = 2.0 * lp;
                for (int k = 0; k < 2; ++k)
                {
                    const double rr = 0.9985, th = juce::MathConstants<double>::twoPi * f[k] / 48000.0;
                    const double y = 2 * rr * std::cos (th) * y1[k] - rr * rr * y2[k] + w * 0.004;
                    y2[k] = y1[k];
                    y1[k] = y;
                    v += y;
                }
                s[(size_t) c][(size_t) i] = (float) juce::jlimit (-1.0, 1.0, v);
            }
        }
        return s;
    }();
    return sig;
}

void fill (juce::AudioBuffer<float>& b, juce::int64 pos)
{
    const auto& s = signal();
    for (int c = 0; c < b.getNumChannels(); ++c)
        for (int i = 0; i < b.getNumSamples(); ++i)
            b.setSample (c, i, s[(size_t) c][(size_t) ((pos + i) % (juce::int64) s[0].size())]);
}

struct RunResult
{
    std::vector<int> differing;     // per buffer channel: samples in the second half that differ from the input
    bool finite = true;
};

/** Runs `seconds` of the test signal through `p` in blocks of `block` with `bufChannels` buffer
    channels, and compares each output sample with its input over the second half. */
RunResult run (juce::AudioProcessor& p, int bufChannels, int block, double seconds, bool bypassed = false)
{
    RunResult r;
    r.differing.assign ((size_t) bufChannels, 0);
    juce::MidiBuffer midi;
    const auto total = (juce::int64) (seconds * 48000.0);
    juce::AudioBuffer<float> in (bufChannels, block), io (bufChannels, block);
    for (juce::int64 pos = 0; pos < total; pos += block)
    {
        fill (in, pos);
        io.makeCopyOf (in, true);
        if (bypassed)
            p.processBlockBypassed (io, midi);
        else
            p.processBlock (io, midi);
        for (int c = 0; c < bufChannels; ++c)
            for (int i = 0; i < block; ++i)
            {
                const float v = io.getSample (c, i);
                r.finite = r.finite && std::isfinite (v);
                if (pos > total / 2)
                    r.differing[(size_t) c] += std::memcmp (in.getReadPointer (c) + i, io.getReadPointer (c) + i, sizeof (float)) != 0 ? 1 : 0;
            }
    }
    return r;
}

/** One character per channel: '=' passed through bit for bit, 'T' treated. */
juce::String show (const std::vector<int>& d)
{
    juce::String s;
    for (auto v : d)
        s << (v == 0 ? "=" : "T");
    return s;
}

/** The main input and output as `set`, and the dialogue sidechain as `key` (off by default). */
juce::AudioProcessor::BusesLayout layoutFor (const S& in, const S& out, const S& key = S::disabled())
{
    juce::AudioProcessor::BusesLayout bl;
    bl.inputBuses.add (in);
    bl.inputBuses.add (key);
    bl.outputBuses.add (out);
    return bl;
}

bool apply (juce::AudioProcessor& p, const S& set, bool prepare, const S& key = S::disabled())
{
    const auto bl = layoutFor (set, set, key);
    if (prepare)
        p.releaseResources();
    if (! p.setBusesLayout (bl))
        return false;
    if (prepare)
    {
        p.setRateAndBufferSizeDetails (48000.0, 512);
        p.prepareToPlay (48000.0, 512);
    }
    return true;
}

void setParam (juce::AudioProcessor& p, const char* id, float normalised)
{
    for (auto* prm : p.getParameters())
        if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (prm))
            if (w->paramID == id)
                w->setValueNotifyingHost (normalised);
}

/** A processor acting all the time (Threshold at its lowest), at full Depth, so that every
    treated channel is visibly changed. Lookahead stays at its default of 0. */
std::unique_ptr<juce::AudioProcessor> makeProcessor()
{
    std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
    setParam (*p, "threshold", 0.0f);
    setParam (*p, "depth", 1.0f);
    return p;
}

struct LayoutEntry
{
    const char* name;
    S set;
};
} // namespace

int main()
{
    juce::ScopedJuceInitialiser_GUI juceInit;

    // The window's settings file is kept in a folder of this check's own, never the user's.
    const auto settingsFolder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                                    .getChildFile ("DeHonkHostCheck-" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));
    ViewChoice::folderOverride() = settingsFolder;

    const LayoutEntry supported[] = {
        { "mono", S::mono() }, { "stereo", S::stereo() }, { "LCR", S::createLCR() }, { "LCRS", S::createLCRS() },
        { "quad", S::quadraphonic() }, { "5.0", S::create5point0() }, { "5.1", S::create5point1() },
        { "6.0", S::create6point0() }, { "6.1", S::create6point1() }, { "7.0", S::create7point0() },
        { "7.1", S::create7point1() }, { "7.0 SDDS", S::create7point0SDDS() }, { "7.1 SDDS", S::create7point1SDDS() },
        { "5.0.2", S::create5point0point2() }, { "5.1.2", S::create5point1point2() }, { "5.0.4", S::create5point0point4() },
        { "5.1.4", S::create5point1point4() }, { "7.0.2", S::create7point0point2() }, { "7.1.2", S::create7point1point2() },
        { "7.0.4", S::create7point0point4() }, { "7.1.4", S::create7point1point4() },
    };
    const LayoutEntry refused[] = {
        { "7.1.6", S::create7point1point6() }, { "9.1.4", S::create9point1point4() }, { "discrete 6", S::discreteChannels (6) },
        { "ambisonic 1", S::ambisonic (1) }, { "6.0 Music", S::create6point0Music() }, { "6.1 Music", S::create6point1Music() },
        { "hexagonal", S::hexagonal() }, { "octagonal", S::octagonal() }, { "pentagonal", S::pentagonal() },
    };

    std::cout << "[ RUN  ] layouts accepted and refused, the LFE untouched" << std::endl;
    {
        auto p = makeProcessor();
        for (const auto& l : supported)
        {
            const auto bl = layoutFor (l.set, l.set);
            if (! p->checkBusesLayoutSupported (bl) || ! p->checkBusesLayoutSupported (layoutFor (l.set, l.set, S::mono()))
                || ! p->checkBusesLayoutSupported (layoutFor (l.set, l.set, S::stereo())) || p->checkBusesLayoutSupported (layoutFor (l.set, l.set, S::createLCR())))
            {
                check (false, juce::String (l.name) + ": refused, or not with the sidechain off, mono and stereo and nothing else");
                continue;
            }
            apply (*p, l.set, true);
            const auto r = run (*p, l.set.size(), 512, 3.0);
            const int lfe = l.set.getChannelIndexForType (S::LFE);
            bool ok = r.finite && p->getLatencySamples() == 0;
            for (int c = 0; c < l.set.size(); ++c)
                ok = ok && ((c == lfe) == (r.differing[(size_t) c] == 0));
            check (ok, juce::String (l.name) + " (" + l.set.getSpeakerArrangementAsString() + "): accepted, " + show (r.differing)
                           + (lfe >= 0 ? ", LFE at " + juce::String (lfe) + " bit-identical to its input" : ", no LFE")
                           + ", every other channel treated, latency " + juce::String (p->getLatencySamples()));
        }
        for (const auto& l : refused)
        {
            check (! p->checkBusesLayoutSupported (layoutFor (l.set, l.set)) && ! p->checkBusesLayoutSupported (layoutFor (l.set, l.set, S::mono())),
                   juce::String (l.name) + ": refused");
        }
        check (! p->checkBusesLayoutSupported (layoutFor (S::stereo(), S::create5point1())), "stereo in, 5.1 out: refused");
    }

    std::cout << "[ RUN  ] odd buffers" << std::endl;
    {
        auto p = makeProcessor();
        apply (*p, S::create7point1point4(), true);
        juce::MidiBuffer midi;
        juce::AudioBuffer<float> empty (12, 0);
        p->processBlock (empty, midi);
        check (true, "a buffer of zero samples on 7.1.4: no crash");

        const auto wide = run (*p, 14, 512, 2.0);
        check (wide.finite && wide.differing[3] == 0 && wide.differing[12] == 0 && wide.differing[13] == 0 && wide.differing[0] > 0,
               "14 buffer channels on a 12-channel bus: " + show (wide.differing) + " (the LFE and the two extra untouched)");

        const auto narrow = run (*p, 8, 512, 2.0);
        bool allThrough = narrow.finite;
        for (auto d : narrow.differing)
            allThrough = allThrough && d == 0;
        check (allThrough, "8 buffer channels on a 12-channel bus: " + show (narrow.differing) + " (passed through)");

        for (int block : { 1, 4096 })
        {
            const auto r = run (*p, 12, block, 2.0);
            check (r.finite && r.differing[3] == 0 && r.differing[0] > 0, "block " + juce::String (block) + " against a prepared 512: " + show (r.differing));
        }

        const auto byp = run (*p, 12, 512, 2.0, true);
        bool through = byp.finite;
        for (auto d : byp.differing)
            through = through && d == 0;
        check (through, "processBlockBypassed at Lookahead 0: " + show (byp.differing) + " (the input, once the switch has faded)");
    }

    std::cout << "[ RUN  ] layout change" << std::endl;
    {
        auto p = makeProcessor();
        apply (*p, S::create5point1(), true);
        apply (*p, S::create7point1point4(), false);
        const auto before = run (*p, 12, 512, 1.0);
        bool through = before.finite;
        for (auto d : before.differing)
            through = through && d == 0;
        check (through, "5.1 -> 7.1.4 without prepareToPlay: " + show (before.differing) + " (passed through)");
        apply (*p, S::create7point1point4(), true);
        const auto after = run (*p, 12, 512, 2.0);
        check (after.finite && after.differing[3] == 0 && after.differing[0] > 0, "then prepareToPlay: " + show (after.differing) + " (treated)");

        // The same channel count, a different layout: 7.0 has no LFE, 6.1 has one.
        apply (*p, S::create7point0(), true);
        apply (*p, S::create6point1(), false);
        const auto same = run (*p, 7, 512, 1.0);
        bool same0 = same.finite;
        for (auto d : same.differing)
            same0 = same0 && d == 0;
        check (same0, "7.0 -> 6.1 (both 7 channels) without prepareToPlay: " + show (same.differing) + " (passed through)");
        apply (*p, S::create6point1(), true);
        const int lfe = S::create6point1().getChannelIndexForType (S::LFE);
        const auto sameAfter = run (*p, 7, 512, 2.0);
        bool ok = sameAfter.finite;
        for (int c = 0; c < 7; ++c)
            ok = ok && ((c == lfe) == (sameAfter.differing[(size_t) c] == 0));
        check (ok, "then prepareToPlay: " + show (sameAfter.differing) + ", LFE at " + juce::String (lfe) + " untouched");
    }

    // The JUCE AAX wrapper's own probe (its fullBusesLayoutFromMainLayout): from the default
    // layout, Bus::isLayoutSupported for the input then the output, then checkBusesLayoutSupported.
    // What passes is what Pro Tools is offered as stem formats.
    std::cout << "[ RUN  ] AAX stem formats" << std::endl;
    {
        std::unique_ptr<juce::AudioProcessor> q (createPluginFilter());
        std::vector<LayoutEntry> all (std::begin (supported), std::end (supported));
        all.insert (all.end(), std::begin (refused), std::end (refused));
        int offered = 0, mixed = 0;
        juce::String names;
        for (const auto& lin : all)
            for (const auto& lout : all)
            {
                auto cur = q->getBusesLayout();
                if (! q->getBus (true, 0)->isLayoutSupported (lin.set, &cur)) continue;
                if (! q->getBus (false, 0)->isLayoutSupported (lout.set, &cur)) continue;
                if (cur.getMainInputChannelSet() != lin.set || cur.getMainOutputChannelSet() != lout.set) continue;
                if (! q->checkBusesLayoutSupported (cur)) continue;
                ++offered;
                mixed += lin.set == lout.set ? 0 : 1;
                names << lin.name << " ";
            }
        check (offered == (int) std::size (supported) && mixed == 0,
               "offers " + juce::String (offered) + " (need " + juce::String ((int) std::size (supported)) + "), " + juce::String (mixed) + " with input and output different: " + names);
    }

    // The dialogue sidechain.
    std::cout << "[ RUN  ] dialogue sidechain" << std::endl;
    {
        // The AAX wrapper offers a key input when the second input bus is mono in the layout it
        // settles on (from the default layout with every bus on), and lets Pro Tools switch it
        // off if the plug-in also takes the bus disabled.
        std::unique_ptr<juce::AudioProcessor> q (createPluginFilter());
        const bool twoIns = q->getBusCount (true) == 2 && q->getBusCount (false) == 1;
        const auto def = q->getBusesLayout();
        const bool monoKey = twoIns && q->getBus (true, 1)->getDefaultLayout() == S::mono();
        auto cur = def;
        const bool canMono = twoIns && q->getBus (true, 1)->isLayoutSupported (S::mono(), &cur) && cur.getChannelSet (true, 1) == S::mono();
        check (twoIns && monoKey && canMono && q->checkBusesLayoutSupported (layoutFor (S::create7point1point4(), S::create7point1point4(), S::mono()))
                   && q->checkBusesLayoutSupported (layoutFor (S::create7point1point4(), S::create7point1point4())),
               "two input buses, the second (\"" + (twoIns ? q->getBus (true, 1)->getName() : juce::String()) + "\") mono by default and may be off: Pro Tools is offered a mono key input, in every stem format");

        // The key's channels come after the main input's in the buffer and are only read.
        for (const auto& key : { S::mono(), S::stereo() })
            for (const auto& set : { S::mono(), S::stereo(), S::create5point1(), S::create7point1point4() })
            {
                auto p = makeProcessor();
                const bool applied = apply (*p, set, true, key);
                const int total = set.size() + key.size();
                const auto off = applied ? run (*p, total, 512, 2.0) : RunResult {};
                setParam (*p, "dialogue", 1.0f);
                const auto on = applied ? run (*p, total, 512, 3.0) : RunResult {};
                const int lfe = set.getChannelIndexForType (S::LFE);
                bool ok = applied && off.finite && on.finite;
                // Off: every main channel but the LFE is treated. On, with a key that is the first
                // channels of the mix itself: the first channel's bands are all the dialogue's.
                for (int c = 0; ok && c < total; ++c)
                {
                    const bool keyChannel = c >= set.size();
                    ok = ok && ((c == lfe || keyChannel) == (off.differing[(size_t) c] == 0));
                    ok = ok && (! keyChannel || on.differing[(size_t) c] == 0);
                }
                check (ok, juce::String (set.getDescription()) + " with a " + key.getDescription() + " sidechain: Dialogue off " + show (off.differing)
                               + ", on " + show (on.differing) + " (the key's channels, last, are never written)");
            }

        // Dialogue on with the mix itself as the key: everything is the dialogue's, nothing is cut.
        {
            auto p = makeProcessor();
            apply (*p, S::mono(), true, S::mono());
            setParam (*p, "dialogue", 1.0f);
            juce::MidiBuffer midi;
            juce::AudioBuffer<float> io (2, 512);
            int differing = 0;
            for (juce::int64 pos = 0; pos < 48000 * 4; pos += 512)
            {
                fill (io, pos);
                io.copyFrom (1, 0, io, 0, 0, 512);
                juce::AudioBuffer<float> in;
                in.makeCopyOf (io);
                p->processBlock (io, midi);
                if (pos > 48000 * 2)
                    for (int i = 0; i < 512; ++i)
                        differing += juce::exactlyEqual (io.getSample (0, i), in.getSample (0, i)) ? 0 : 1;
            }
            check (differing == 0, "mono, Dialogue on, the key the mix itself: nothing is cut once settled (" + juce::String (differing) + " samples differ from the input)");
        }
    }

    // A state saved by the first test build: Link was a percentage, and the parameters added
    // since are not in it.
    std::cout << "[ RUN  ] state from the first test build" << std::endl;
    {
        const auto valueOf = [] (juce::AudioProcessor& p, const char* id)
        {
            for (auto* prm : p.getParameters())
                if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (prm))
                    if (w->paramID == id)
                        return w->convertFrom0to1 (w->getValue());
            return -1.0f;
        };
        for (float link : { 100.0f, 50.0f, 49.0f, 0.0f })
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            // Anything but the defaults first, so that what is restored is seen to be restored.
            setParam (*p, "linkMode", 0.5f);
            setParam (*p, "dialogue", 1.0f);
            setParam (*p, "fogTimingLocked", 0.0f);
            setParam (*p, "dialogueAmount", 0.2f);
            setParam (*p, "detection", 1.0f);
            juce::XmlElement old ("DeHonk");
            old.setAttribute ("stateVersion", 1);
            const auto add = [&old] (const char* id, double v)
            {
                auto* c = old.createNewChildElement ("PARAM");
                c->setAttribute ("id", id);
                c->setAttribute ("value", v);
            };
            add ("threshold", -22.0);
            add ("link", (double) link);
            add ("mix", 80.0);
            juce::MemoryBlock data;
            juce::AudioProcessor::copyXmlToBinary (old, data);
            p->setStateInformation (data.getData(), (int) data.getSize());
            const int mode = juce::roundToInt (valueOf (*p, "linkMode"));
            const bool ok = mode == (link >= 50.0f ? 0 : 2) && valueOf (*p, "dialogue") == 0.0f && valueOf (*p, "fogTimingLocked") == 1.0f
                         && valueOf (*p, "dialogueAmount") == 100.0f && valueOf (*p, "detection") == 0.0f && std::abs (valueOf (*p, "threshold") + 22.0f) < 0.01f && std::abs (valueOf (*p, "mix") - 80.0f) < 0.01f;
            check (ok, "Link " + juce::String (link, 0) + " % is read as " + (mode == 0 ? "Linked" : mode == 1 ? "Grouped" : "Unlinked")
                           + "; Threshold and Mix restored; what the state does not have (Dialogue, its Amount, the ranges' timing, Detection) at its default");

            // And what is saved now comes back as it was.
            setParam (*p, "linkMode", 0.5f);
            setParam (*p, "dialogue", 1.0f);
            setParam (*p, "tubTimingLocked", 0.0f);
            setParam (*p, "detection", 1.0f);
            juce::MemoryBlock now;
            p->getStateInformation (now);
            std::unique_ptr<juce::AudioProcessor> q (createPluginFilter());
            q->setStateInformation (now.getData(), (int) now.getSize());
            check (juce::roundToInt (valueOf (*q, "linkMode")) == 1 && valueOf (*q, "dialogue") == 1.0f && valueOf (*q, "tubTimingLocked") == 0.0f
                       && valueOf (*q, "detection") == 1.0f,
                   "saved with Link Grouped, Dialogue on, Tub's timing unlocked and Detection Steady: restored the same in a new instance");
        }
        // States the first test build really saved (Tests/host/FirstBuildStates.h): one on each
        // of its factory presets, one on its "User preset" entry, one with settings moved.
        {
            struct Expect { const char* program; float threshold, depth, sharpness, release, maxCut, mix; int linkMode, lookahead; bool woof; };
            // In the order of FirstBuildStates.h. Three of its presets have new names since: each
            // must come back under its new one.
            const Expect expected[] = {
                { "Master bus",              -16.0f, 50.0f,  20.0f, 400.0f, 6.0f, 100.0f, 0, 0, false },
                { "After a bass enhancer",   -24.0f, 50.0f,  20.0f, 400.0f, 6.0f, 100.0f, 0, 0, false },
                { "Printed stem",            -30.0f, 60.0f,  20.0f, 400.0f, 6.0f, 100.0f, 0, 2, false },
                { "Narrow focus only",       -16.0f, 50.0f, 100.0f, 700.0f, 6.0f, 100.0f, 0, 0, false },
                { "Master bus, heavy",       -16.0f, 80.0f,  20.0f, 400.0f, 9.0f, 100.0f, 0, 0, true },
                { "Master bus",              -16.0f, 50.0f,  20.0f, 400.0f, 6.0f, 100.0f, 0, 0, false },
                { "Master bus",              -22.0f, 50.0f,  20.0f, 400.0f, 6.0f,  80.0f, 2, 0, false },
            };
            const int numStates = (int) (sizeof (firstBuild::states) / sizeof (firstBuild::states[0]));
            check (numStates == (int) (sizeof (expected) / sizeof (expected[0])), "seven states saved by the first test build are kept with the check");
            for (int i = 0; i < juce::jmin (numStates, (int) (sizeof (expected) / sizeof (expected[0]))); ++i)
            {
                const auto& e = expected[i];
                juce::MemoryBlock data;
                const bool decoded = data.fromBase64Encoding (firstBuild::states[i].base64);
                std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
                setParam (*p, "linkMode", 0.5f);
                setParam (*p, "dialogue", 1.0f);
                setParam (*p, "barkTimingLocked", 0.0f);
                setParam (*p, "link", 0.2f);
                setParam (*p, "detection", 1.0f);
                for (const char* id : { "upperAOn", "upperBOn", "edge5", "edge6", "upperADepth", "upperBMaxCut", "woofFocus", "tubMaxCut" })
                    setParam (*p, id, 1.0f);
                for (const char* id : { "woofAmountLocked", "fogAmountLocked", "upperAAmountLocked", "upperBTimingLocked" })
                    setParam (*p, id, 0.0f);
                p->setStateInformation (data.getData(), (int) data.getSize());
                const auto near = [&] (const char* id, float want) { return std::abs (valueOf (*p, id) - want) < 0.01f; };
                const juce::String program = p->getProgramName (p->getCurrentProgram());
                const bool values = near ("threshold", e.threshold) && near ("depth", e.depth) && near ("sharpness", e.sharpness) && near ("release", e.release)
                                 && near ("maxCut", e.maxCut) && near ("mix", e.mix) && juce::roundToInt (valueOf (*p, "linkMode")) == e.linkMode
                                 && juce::roundToInt (valueOf (*p, "lookahead")) == e.lookahead && (valueOf (*p, "woofOn") >= 0.5f) == e.woof;
                const bool added = valueOf (*p, "dialogue") == 0.0f && valueOf (*p, "dialogueAmount") == 100.0f && valueOf (*p, "barkTimingLocked") == 1.0f
                                && near ("barkAttack", 14.0f) && near ("barkRelease", 400.0f) && near ("link", 100.0f)
                                && valueOf (*p, "detection") == 0.0f
                                // the fourth test build's: the upper ranges off, every amount locked, every own value at its default
                                && valueOf (*p, "upperAOn") == 0.0f && valueOf (*p, "upperBOn") == 0.0f && near ("edge5", 3000.0f) && near ("edge6", 6000.0f)
                                && valueOf (*p, "woofAmountLocked") == 1.0f && valueOf (*p, "fogAmountLocked") == 1.0f && valueOf (*p, "upperAAmountLocked") == 1.0f
                                && valueOf (*p, "upperBTimingLocked") == 1.0f && near ("upperADepth", 50.0f) && near ("upperBMaxCut", 4.0f)
                                && near ("woofFocus", 20.0f) && near ("tubMaxCut", 6.0f) && near ("edge0", 60.0f);
                const bool named = e.program == nullptr ? program == "User preset" : program == e.program;
                check (decoded && values && added && named,
                       "a state the first test build saved (" + juce::String (firstBuild::states[i].what) + "): its values come back, Link as "
                           + (e.linkMode == 0 ? "Linked" : "Unlinked") + ", what it does not have at its default, and the host is shown \"" + program + "\"");
            }
        }
        // A state saved by an early 0.0.2 (stateVersion 2, Link as a mode, Dialogue there) from
        // before Detection existed, restored over an instance at Steady: it comes back at Fast.
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            setParam (*p, "detection", 1.0f);
            setParam (*p, "dialogue", 0.0f);
            juce::XmlElement early ("DeHonk");
            early.setAttribute ("stateVersion", 2);
            const auto add = [&early] (const char* id, double v)
            {
                auto* c = early.createNewChildElement ("PARAM");
                c->setAttribute ("id", id);
                c->setAttribute ("value", v);
            };
            add ("threshold", -20.0);
            add ("linkMode", 2.0);
            add ("dialogue", 1.0);
            add ("dialogueAmount", 60.0);
            juce::MemoryBlock data;
            juce::AudioProcessor::copyXmlToBinary (early, data);
            p->setStateInformation (data.getData(), (int) data.getSize());
            check (valueOf (*p, "detection") == 0.0f && juce::roundToInt (valueOf (*p, "linkMode")) == 2 && valueOf (*p, "dialogue") == 1.0f
                       && std::abs (valueOf (*p, "dialogueAmount") - 60.0f) < 0.01f && std::abs (valueOf (*p, "threshold") + 20.0f) < 0.01f,
                   "an early 0.0.2 state without Detection, restored over Steady: Detection back at Fast, Link Unlinked, Dialogue on at 60 %, Threshold -20");
        }
        // A user preset file saved before Detection existed, loaded while at Steady: Fast. The file
        // is written to a temporary folder, never the user's preset folder.
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            auto* dh = dynamic_cast<DeHonkAudioProcessor*> (p.get());
            setParam (*p, "detection", 1.0f);
            const auto dir = juce::File::getSpecialLocation (juce::File::tempDirectory).getNonexistentChildFile ("dehonk-hostcheck", "");
            dir.createDirectory();
            const auto file = dir.getChildFile ("Before detection.dehonkpreset");
            file.replaceWithText ("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n"
                                  "<DeHonkPreset name=\"Before detection\" pluginVersion=\"0.0.2\">\n"
                                  "  <Param id=\"threshold\" value=\"-18\"/>\n"
                                  "  <Param id=\"linkMode\" value=\"0\"/>\n"
                                  "  <Param id=\"dialogue\" value=\"0\"/>\n"
                                  "</DeHonkPreset>\n");
            const bool loaded = dh != nullptr && dh->getPresetManager().loadPresetFile (file);
            check (loaded && valueOf (*p, "detection") == 0.0f && std::abs (valueOf (*p, "threshold") + 18.0f) < 0.01f,
                   "a user preset file from before Detection, loaded while at Steady: Detection back at Fast, Threshold -18");
            dir.deleteRecursively();
        }
        // A state as the third test build saved it (stateVersion 2, every parameter it had, a
        // range's timing unlocked, the lowest edge at the 45 Hz it could reach), restored over an
        // instance with the fourth's additions switched on: everything it has comes back, and
        // everything it does not have is off, locked or at its default.
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            for (const char* id : { "upperAOn", "upperBOn", "edge5", "upperBDepth", "barkMaxCut" })
                setParam (*p, id, 1.0f);
            for (const char* id : { "tubAmountLocked", "barkAmountLocked", "upperBAmountLocked", "upperATimingLocked" })
                setParam (*p, id, 0.0f);
            juce::XmlElement third ("DeHonk");
            third.setAttribute ("stateVersion", 2);
            third.setAttribute ("view", "graph");
            const auto add = [&third] (const char* id, double v)
            {
                auto* c = third.createNewChildElement ("PARAM");
                c->setAttribute ("id", id);
                c->setAttribute ("value", v);
            };
            add ("threshold", -19.0); add ("depth", 65.0); add ("sharpness", 30.0); add ("speed", 70.0); add ("maxCut", 7.5); add ("release", 250.0);
            add ("woofOn", 1.0); add ("tubOn", 1.0); add ("fogOn", 0.0); add ("barkOn", 1.0); add ("snapOn", 1.0);
            add ("edge0", 45.0); add ("edge1", 120.0); add ("edge2", 210.0); add ("edge3", 450.0); add ("edge4", 2000.0);
            add ("linkMode", 0.0); add ("lookahead", 1.0); add ("mix", 90.0); add ("trim", -1.0); add ("bypass", 0.0); add ("impactGuard", 60.0);
            add ("dialogue", 0.0); add ("dialogueAmount", 100.0); add ("detection", 1.0);
            for (const char* range : { "woof", "tub", "fog", "bark" })
            {
                const juce::String r (range);
                add ((r + "TimingLocked").toRawUTF8(), r == "tub" ? 0.0 : 1.0);
                add ((r + "Attack").toRawUTF8(), r == "tub" ? 30.0 : 14.0);
                add ((r + "Release").toRawUTF8(), r == "tub" ? 900.0 : 400.0);
            }
            juce::MemoryBlock data;
            juce::AudioProcessor::copyXmlToBinary (third, data);
            p->setStateInformation (data.getData(), (int) data.getSize());
            const auto near = [&] (const char* id, float want) { return std::abs (valueOf (*p, id) - want) < 0.01f; };
            const bool kept = near ("threshold", -19.0f) && near ("depth", 65.0f) && near ("sharpness", 30.0f) && near ("speed", 70.0f) && near ("maxCut", 7.5f)
                           && near ("release", 250.0f) && near ("edge0", 45.0f) && near ("edge1", 120.0f) && near ("edge4", 2000.0f) && near ("impactGuard", 60.0f)
                           && valueOf (*p, "woofOn") == 1.0f && valueOf (*p, "fogOn") == 0.0f && valueOf (*p, "snapOn") == 1.0f && valueOf (*p, "detection") == 1.0f
                           && valueOf (*p, "tubTimingLocked") == 0.0f && near ("tubAttack", 30.0f) && near ("tubRelease", 900.0f) && valueOf (*p, "barkTimingLocked") == 1.0f;
            bool added = valueOf (*p, "upperAOn") == 0.0f && valueOf (*p, "upperBOn") == 0.0f && near ("edge5", 3000.0f) && near ("edge6", 6000.0f)
                      && valueOf (*p, "upperATimingLocked") == 1.0f && near ("upperAAttack", 14.0f) && near ("upperBRelease", 400.0f);
            for (const char* range : { "woof", "tub", "fog", "bark", "upperA", "upperB" })
            {
                const juce::String r (range);
                added = added && valueOf (*p, (r + "AmountLocked").toRawUTF8()) == 1.0f && near ((r + "Depth").toRawUTF8(), 50.0f)
                              && near ((r + "Focus").toRawUTF8(), 20.0f) && near ((r + "MaxCut").toRawUTF8(), r.startsWith ("upper") ? 4.0f : 6.0f);
            }
            auto* dh = dynamic_cast<DeHonkAudioProcessor*> (p.get());
            check (kept && added && dh != nullptr && dh->getView() == ViewChoice::graph,
                   "a state as the third test build saved it: every value it has comes back (Tub's timing unlocked, the lowest edge at 45 Hz, the graph); "
                   "the upper ranges are off, every range's amount is locked and every value it does not have is at its default");

            // And the fourth's own come back as saved: the lowest edge at 20 Hz, an upper range on
            // with its edges moved, a range's amount unlocked with its own three.
            setParam (*p, "edge0", 0.0f);
            setParam (*p, "upperAOn", 1.0f);
            setParam (*p, "edge5", 1.0f);
            setParam (*p, "fogAmountLocked", 0.0f);
            setParam (*p, "fogDepth", 0.8f);
            setParam (*p, "fogFocus", 0.6f);
            setParam (*p, "fogMaxCut", 1.0f);
            setParam (*p, "upperBTimingLocked", 0.0f);
            setParam (*p, "upperBAttack", 0.0f);
            juce::MemoryBlock now;
            p->getStateInformation (now);
            std::unique_ptr<juce::AudioProcessor> q (createPluginFilter());
            q->setStateInformation (now.getData(), (int) now.getSize());
            const auto nearQ = [&] (const char* id, float want) { return std::abs (valueOf (*q, id) - want) < 0.01f; };
            check (nearQ ("edge0", 20.0f) && valueOf (*q, "upperAOn") == 1.0f && valueOf (*q, "upperBOn") == 0.0f && nearQ ("edge5", 4000.0f)
                       && valueOf (*q, "fogAmountLocked") == 0.0f && nearQ ("fogDepth", 80.0f) && nearQ ("fogFocus", 60.0f) && nearQ ("fogMaxCut", 12.0f)
                       && valueOf (*q, "tubAmountLocked") == 1.0f && valueOf (*q, "upperBTimingLocked") == 0.0f && nearQ ("upperBAttack", 2.0f),
                   "saved with the lowest edge at 20 Hz, the first upper range on with its edge at 4 kHz, Fog's amount unlocked (80 %, 60, 12 dB) "
                   "and the second upper range's attack at 2 ms: restored the same in a new instance");
        }
        // The first test build's parameters keep their places in the order an AU host numbers them
        // by: all of them, "link" included, carry version hint 1 and everything added carries a higher one.
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            const juce::StringArray first { "threshold", "depth", "sharpness", "speed", "woofOn", "tubOn", "fogOn", "barkOn", "snapOn", "edge0", "edge1", "edge2",
                                            "edge3", "edge4", "link", "lookahead", "mix", "trim", "bypass", "maxCut", "release", "impactGuard" };
            int firstSeen = 0, wrongHints = 0;
            bool linkAutomatable = true;
            for (auto* q : p->getParameters())
                if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (q))
                {
                    const bool isFirst = first.contains (w->getParameterID());
                    firstSeen += isFirst ? 1 : 0;
                    wrongHints += (isFirst ? w->getVersionHint() == 1 : w->getVersionHint() > 1) ? 0 : 1;
                    if (w->getParameterID() == "link")
                        linkAutomatable = w->isAutomatable();
                }
            check (firstSeen == first.size() && wrongHints == 0 && ! linkAutomatable,
                   "all 22 parameters of the first test build are still there with version hint 1 (the old Link not automatable), and the "
                       + juce::String (p->getParameters().size() - first.size()) + " added since have a higher one");

            // The same for what the second and third test builds added (hint 2), and for the
            // fourth's own (hint 3): the 34 new ones are there, under new IDs only, with their
            // names, ranges and defaults.
            const juce::StringArray second { "linkMode", "dialogue", "dialogueAmount", "detection",
                                             "woofTimingLocked", "woofAttack", "woofRelease", "tubTimingLocked", "tubAttack", "tubRelease",
                                             "fogTimingLocked", "fogAttack", "fogRelease", "barkTimingLocked", "barkAttack", "barkRelease" };
            juce::StringArray fourth { "upperAOn", "upperBOn", "edge5", "edge6", "upperATimingLocked", "upperBTimingLocked",
                                       "upperAAttack", "upperBAttack", "upperARelease", "upperBRelease" };
            for (const char* range : { "woof", "tub", "fog", "bark", "upperA", "upperB" })
                for (const char* what : { "AmountLocked", "Depth", "Focus", "MaxCut" })
                    fourth.add (juce::String (range) + what);
            int secondOk = 0, fourthOk = 0, others = 0;
            juce::StringArray ids;
            for (auto* q : p->getParameters())
                if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (q))
                {
                    const auto id = w->getParameterID();
                    ids.add (id);
                    if (second.contains (id))      secondOk += w->getVersionHint() == 2 ? 1 : 0;
                    else if (fourth.contains (id)) fourthOk += w->getVersionHint() == 3 ? 1 : 0;
                    else if (! first.contains (id)) ++others;
                }
            ids.removeDuplicates (false);
            check (secondOk == second.size() && fourthOk == fourth.size() && fourth.size() == 34 && others == 0
                       && ids.size() == p->getParameters().size() && p->getParameters().size() == 72,
                   "the 16 parameters added for the second and third test builds still have version hint 2, and the " + juce::String (fourthOk)
                       + " added for the fourth have hint 3 and nothing else is there (" + juce::String (p->getParameters().size()) + " parameters, no ID twice)");

            const auto find = [&] (const char* id) -> juce::RangedAudioParameter*
            {
                for (auto* q : p->getParameters())
                    if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (q); w != nullptr && w->getParameterID() == id)
                        return w;
                return nullptr;
            };
            const auto spans = [&] (const char* id, float lo, float hi, float def)
            {
                auto* w = find (id);
                return w != nullptr && std::abs (w->convertFrom0to1 (0.0f) - lo) < 0.01f && std::abs (w->convertFrom0to1 (1.0f) - hi) < 0.01f
                    && std::abs (w->convertFrom0to1 (w->getDefaultValue()) - def) < 0.01f;
            };
            bool ranges = spans ("edge0", 20.0f, 80.0f, 60.0f) && spans ("edge4", 800.0f, 2200.0f, 1500.0f)
                       && spans ("edge5", 2500.0f, 4000.0f, 3000.0f) && spans ("edge6", 4500.0f, 7000.0f, 6000.0f)
                       && spans ("upperAOn", 0.0f, 1.0f, 0.0f) && spans ("upperBOn", 0.0f, 1.0f, 0.0f);
            for (const char* range : { "woof", "tub", "fog", "bark", "upperA", "upperB" })
            {
                const juce::String r (range);
                ranges = ranges && spans ((r + "TimingLocked").toRawUTF8(), 0.0f, 1.0f, 1.0f) && spans ((r + "Attack").toRawUTF8(), 2.0f, 100.0f, 14.0f)
                                && spans ((r + "Release").toRawUTF8(), 50.0f, 1500.0f, 400.0f) && spans ((r + "AmountLocked").toRawUTF8(), 0.0f, 1.0f, 1.0f)
                                && spans ((r + "Depth").toRawUTF8(), 0.0f, 100.0f, 50.0f) && spans ((r + "Focus").toRawUTF8(), 0.0f, 100.0f, 20.0f)
                                && spans ((r + "MaxCut").toRawUTF8(), 3.0f, 12.0f, r.startsWith ("upper") ? 4.0f : 6.0f);
            }
            // The host's names are made from the one table of range names.
            const juce::String a (dehonk::names::range[4]), b (dehonk::names::range[5]);
            const bool named = find ("upperAOn") != nullptr && find ("upperAOn")->getName (64) == a + " On" && find ("upperBMaxCut")->getName (64) == b + " Max Cut"
                            && find ("edge5")->getName (64) == "Edge " + a + "/" + b && find ("edge6")->getName (64) == "Edge " + b + " High"
                            && find ("woofOn")->getName (64) == "Woof On" && find ("edge4")->getName (64) == "Edge Bark High"
                            && find ("tubDepth")->getName (64) == "Tub Depth" && find ("fogAmountLocked")->getName (64) == "Fog Amount Locked"
                            && find ("upperAFocus")->getText (0.0f, 64) == "Broad" && find ("upperAMaxCut")->getText (find ("upperAMaxCut")->getDefaultValue(), 64) == "4.0 dB";
            check (ranges && named, "the lowest edge runs from 20 to 80 Hz (default 60); the new edges, switches, locks and own values have their ranges and defaults "
                                    "(upper ranges off, everything locked, own Max Cut 6 dB and 4 dB for the upper two); the host's names come from the names table ('"
                                        + (find ("upperAOn") != nullptr ? find ("upperAOn")->getName (64) : juce::String()) + "', '"
                                        + (find ("edge5") != nullptr ? find ("edge5")->getName (64) : juce::String()) + "')");
        }
        // One range's Delta is a way of listening, like Delta: not a parameter, held only while
        // Delta is on, not saved, and back to all of it when a state is restored.
        {
            std::unique_ptr<DeHonkAudioProcessor> q (dynamic_cast<DeHonkAudioProcessor*> (createPluginFilter()));
            bool isParam = false;
            for (auto* prm : q->juce::AudioProcessor::getParameters())
                if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (prm))
                    isParam = isParam || w->paramID.containsIgnoreCase ("solo");
            q->setSoloRange (2);
            const bool ignoredWithoutDelta = q->getSoloRange() == dehonk::kSoloAll;
            q->setSoloHonk (true);
            q->setSoloRange (2);
            const bool held = q->getSoloRange() == 2;
            q->setSoloRange (dehonk::kSoloSnap);
            const bool snap = q->getSoloRange() == dehonk::kSoloSnap;
            q->setSoloRange (99);
            const bool oddIsAll = q->getSoloRange() == dehonk::kSoloAll;
            q->setSoloRange (4);
            juce::MemoryBlock data;
            q->getStateInformation (data);
            bool inState = true;
            if (auto xml = juce::AudioProcessor::getXmlFromBinary (data.getData(), (int) data.getSize()))
                inState = xml->toString().containsIgnoreCase ("solo");
            q->setSoloHonk (false);
            const bool clearedByDeltaOff = q->getSoloRange() == dehonk::kSoloAll;
            q->setSoloHonk (true);
            const bool stillAll = q->getSoloRange() == dehonk::kSoloAll;
            q->setSoloRange (1);
            q->setStateInformation (data.getData(), (int) data.getSize());
            const bool clearedByState = ! q->isSoloHonk() && q->getSoloRange() == dehonk::kSoloAll;
            q->setSoloHonk (true);
            check (! isParam && ignoredWithoutDelta && held && snap && oddIsAll && ! inState && clearedByDeltaOff && stillAll && clearedByState
                       && q->getSoloRange() == dehonk::kSoloAll,
                   "one range's Delta is not a parameter and is not in the saved state; it is held only while Delta is on, and switching Delta off "
                   "or restoring a state puts it back to all of what is removed");
        }
        // What was added reaches the sound through the plug-in's own parameters. A ringing
        // resonance over quiet noise: at 2.2 kHz for the first upper range, at 31 Hz for Woof with
        // its edge at 20 Hz; and one range's Delta is not the whole Delta.
        {
            const auto render = [] (juce::AudioProcessor& q, double resonanceHz, double seconds, std::vector<float>* out, bool dry = false)
            {
                // The difference between out and in over the last third, as a mean square (0 = untouched).
                juce::MidiBuffer midi;
                juce::AudioBuffer<float> io (2, 512);
                juce::Random r (4242);
                double y1 = 0, y2 = 0, lp = 0, diff = 0;
                const double rr = resonanceHz > 500.0 ? 0.9992 : 0.99985, th = juce::MathConstants<double>::twoPi * resonanceHz / 48000.0;
                const auto total = (juce::int64) (seconds * 48000.0);
                for (juce::int64 pos = 0; pos < total; pos += 512)
                {
                    juce::AudioBuffer<float> in (2, 512);
                    for (int i = 0; i < 512; ++i)
                    {
                        const double w = r.nextDouble() * 2.0 - 1.0;
                        lp += 0.2 * (w - lp);
                        const double y = 2 * rr * std::cos (th) * y1 - rr * rr * y2 + w * (resonanceHz > 500.0 ? 0.004 : 0.0004);
                        y2 = y1;
                        y1 = y;
                        const float v = (float) juce::jlimit (-1.0, 1.0, 0.05 * lp + y);
                        in.setSample (0, i, v);
                        in.setSample (1, i, v);
                    }
                    io.makeCopyOf (in, true);
                    if (! dry)
                        q.processBlock (io, midi);
                    for (int i = 0; i < 512; ++i)
                    {
                        if (pos > 2 * total / 3)
                            diff += (double) (io.getSample (0, i) - in.getSample (0, i)) * (io.getSample (0, i) - in.getSample (0, i));
                        if (out != nullptr && pos > 2 * total / 3)
                            out->push_back (io.getSample (0, i));
                    }
                }
                return diff / (double) (total / 3);
            };
            const auto make = []
            {
                auto q = makeProcessor();
                apply (*q, S::stereo(), true);
                setParam (*q, "tubOn", 0.0f);
                setParam (*q, "fogOn", 0.0f);
                return q;
            };
            auto offP = make();
            const double off = render (*offP, 2200.0, 6.0, nullptr);
            auto onP = make();
            setParam (*onP, "upperAOn", 1.0f);
            setParam (*onP, "upperATimingLocked", 0.0f);
            setParam (*onP, "upperAAttack", 0.0f);          // 2 ms: it acts readily
            const double on = render (*onP, 2200.0, 6.0, nullptr);
            auto zeroP = make();
            setParam (*zeroP, "upperAOn", 1.0f);
            setParam (*zeroP, "upperATimingLocked", 0.0f);
            setParam (*zeroP, "upperAAttack", 0.0f);
            setParam (*zeroP, "upperAAmountLocked", 0.0f);
            setParam (*zeroP, "upperADepth", 0.0f);         // its own Depth at 0: nothing is cut there
            const double zero = render (*zeroP, 2200.0, 6.0, nullptr);
            check (off == 0.0 && on > 1.0e-7 && zero == 0.0,
                   "a resonance at 2.2 kHz: untouched with every range off, cut with the first upper range on, untouched again with that range's own Depth at 0 (difference "
                       + juce::String (10.0 * std::log10 (juce::jmax (1.0e-30, on)), 1) + " dB)");

            // The low reach, read from the frames the window is shown: with the edge at 60 Hz no
            // band under 58 Hz is ever cut; with it at 20 Hz they are, and never by more than 3 dB,
            // whatever Woof's own Max Cut says.
            const auto deepestUnder58 = [&] (float edge0Normalised)
            {
                std::unique_ptr<juce::AudioProcessor> q (make().release());
                setParam (*q, "woofOn", 1.0f);
                setParam (*q, "edge0", edge0Normalised);
                setParam (*q, "woofAmountLocked", 0.0f);
                setParam (*q, "woofDepth", 1.0f);
                setParam (*q, "woofMaxCut", 1.0f);          // 12 dB
                setParam (*q, "impactGuard", 0.0f);
                auto* dh = dynamic_cast<DeHonkAudioProcessor*> (q.get());
                dh->setEditorOpen (true);
                DeHonkAudioProcessor::DisplayReader reader;
                dehonk::DisplayFrame f;
                float deepest = 0.0f;
                for (int part = 0; part < 60; ++part)
                {
                    render (*q, 31.0, 0.2, nullptr);
                    while (dh->popLatestDisplayFrame (reader, f))
                        for (int k = 0; k < f.numBands && f.bandHz[k] < 58.0f; ++k)
                            deepest = juce::jmax (deepest, f.cutDb[k]);
                }
                dh->setEditorOpen (false);
                return deepest;
            };
            const float high = deepestUnder58 (std::log (60.0f / 20.0f) / std::log (80.0f / 20.0f)), low = deepestUnder58 (0.0f);
            check (high == 0.0f && low > 0.5f && low <= 3.001f,
                   "a resonance at 31 Hz, Woof on with its own Depth 100 % and Max Cut 12 dB: no cut under 58 Hz with the lowest edge at 60 Hz, and with it at 20 Hz a cut of "
                       + juce::String (low, 2) + " dB at most (never over 3 dB)");

            // Delta, all of it and one range of it.
            const auto deltaOf = [&] (int range, bool delta)
            {
                std::unique_ptr<juce::AudioProcessor> q (make().release());
                setParam (*q, "tubOn", 1.0f);
                setParam (*q, "upperAOn", 1.0f);
                setParam (*q, "upperATimingLocked", 0.0f);
                setParam (*q, "upperAAttack", 0.0f);
                auto* dh = dynamic_cast<DeHonkAudioProcessor*> (q.get());
                dh->setSoloHonk (delta);
                dh->setSoloRange (range);
                std::vector<float> out;
                render (*q, 2200.0, 6.0, &out);
                double power = 0;
                for (float v : out)
                    power += (double) v * v;
                return std::pair<double, std::vector<float>> (power / (double) juce::jmax ((size_t) 1, out.size()), out);
            };
            const auto whole = deltaOf (dehonk::kSoloAll, true), upper = deltaOf (dehonk::kUpperA, true), tub = deltaOf (1, true);
            const auto plain = deltaOf (dehonk::kSoloAll, false), plainAsked = deltaOf (dehonk::kUpperA, false);
            check (whole.first > 1.0e-8 && upper.first > 0.5 * whole.first && tub.first < 0.01 * whole.first && plain.second == plainAsked.second,
                   "Delta on that resonance: the first upper range's Delta carries it, Tub's carries next to nothing ("
                       + juce::String (10.0 * std::log10 (juce::jmax (1.0e-30, tub.first / juce::jmax (1.0e-30, whole.first))), 1)
                       + " dB of the whole), and with Delta off a range asked for changes nothing in the output");
        }
        // Attack (the "speed" parameter) is shown as the attack time its value gives, and typed
        // times come back to the same value: 0 is 40 ms, 50 about 14 ms, 100 is 5 ms.
        {
            std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
            juce::RangedAudioParameter* speed = nullptr;
            for (auto* q : p->getParameters())
                if (auto* w = dynamic_cast<juce::RangedAudioParameter*> (q); w != nullptr && w->getParameterID() == "speed")
                    speed = w;
            const bool ok = speed != nullptr && speed->getName (64) == "Attack"
                         && speed->getText (0.0f, 64) == "40 ms" && speed->getText (0.5f, 64) == "14 ms" && speed->getText (1.0f, 64) == "5.0 ms"
                         && std::abs (speed->getValueForText ("40 ms") - 0.0f) < 0.002f && std::abs (speed->getValueForText ("5 ms") - 1.0f) < 0.002f
                         && std::abs (speed->getValueForText ("14.1 ms") - 0.5f) < 0.01f && std::abs (speed->getValueForText ("0.02 s") - speed->getValueForText ("20")) < 0.001f;
            check (ok, "Attack shows the attack time (40 ms at 0, 14 ms at 50, 5.0 ms at 100) and reads typed times back (\""
                           + (speed != nullptr ? speed->getText (0.5f, 64) : juce::String()) + "\" at the default)");
        }
        // The window's picture: the pond or the graph. Not a parameter; kept with the state, and
        // the last one chosen is the one a new instance opens with.
        {
            const auto make = [] { return std::unique_ptr<DeHonkAudioProcessor> (dynamic_cast<DeHonkAudioProcessor*> (createPluginFilter())); };
            const auto stateOf = [] (juce::AudioProcessor& q) { juce::MemoryBlock data; q.getStateInformation (data); return data; };
            const int numParameters = make()->getParameters().state.getNumChildren();

            auto first = make();
            check (! ViewChoice::settingsFile().existsAsFile() && first->getView() == ViewChoice::pond,
                   "with no settings file a new instance opens in the pond");

            first->setView (ViewChoice::graph);
            const auto graphState = stateOf (*first);
            auto second = make();
            check (ViewChoice::settingsFile().existsAsFile() && ViewChoice::readDefault() == ViewChoice::graph && second->getView() == ViewChoice::graph,
                   "the graph chosen: it is written to " + ViewChoice::settingsFile().getFileName() + " and the next new instance opens in the graph");
            check (second->getParameters().state.getNumChildren() == numParameters && second->getParameters().getParameter ("view") == nullptr,
                   "the view is not a parameter (" + juce::String (numParameters) + " parameters as before)");

            second->setView (ViewChoice::pond);
            const auto pondState = stateOf (*second);
            auto third = make();
            check (third->getView() == ViewChoice::pond, "the pond chosen again: the next new instance opens in the pond");
            third->setStateInformation (graphState.getData(), (int) graphState.getSize());
            const bool toGraph = third->getView() == ViewChoice::graph;
            third->setStateInformation (pondState.getData(), (int) pondState.getSize());
            check (toGraph && third->getView() == ViewChoice::pond && ViewChoice::readDefault() == ViewChoice::pond,
                   "a state brings its own view back, graph or pond, and restoring one does not change the default for new instances");

            // States saved before there was a choice (the first test build's seven, and the 0.0.2
            // one as made here with its view taken out) open in the pond, whatever this instance
            // was showing and whatever the default is.
            make()->setView (ViewChoice::graph);        // the default for new instances is the graph again
            int inPond = 0;
            const int numStates = (int) (sizeof (firstBuild::states) / sizeof (firstBuild::states[0]));
            for (int i = 0; i < numStates; ++i)
            {
                juce::MemoryBlock data;
                data.fromBase64Encoding (firstBuild::states[i].base64);
                auto q = make();
                const bool wasGraph = q->getView() == ViewChoice::graph;
                q->setStateInformation (data.getData(), (int) data.getSize());
                inPond += (wasGraph && q->getView() == ViewChoice::pond) ? 1 : 0;
            }
            check (inPond == numStates, juce::String (inPond) + " of the " + juce::String (numStates)
                                        + " states saved by the first test build open in the pond in an instance that was showing the graph");
            {
                auto q = make();
                juce::MemoryBlock withView;
                q->getStateInformation (withView);
                bool had = false, stripped = false;
                juce::MemoryBlock without;
                if (auto xml = juce::AudioProcessor::getXmlFromBinary (withView.getData(), (int) withView.getSize()))
                {
                    had = xml->getStringAttribute (ViewChoice::stateAttribute) == "graph";
                    xml->removeAttribute (ViewChoice::stateAttribute);
                    juce::AudioProcessor::copyXmlToBinary (*xml, without);
                    stripped = true;
                }
                q->setStateInformation (without.getData(), (int) without.getSize());
                const bool pondWithout = q->getView() == ViewChoice::pond;
                // A value that is not one of the two is read as the pond.
                bool pondOdd = false;
                if (auto xml = juce::AudioProcessor::getXmlFromBinary (withView.getData(), (int) withView.getSize()))
                {
                    xml->setAttribute (ViewChoice::stateAttribute, "something else");
                    juce::MemoryBlock odd;
                    juce::AudioProcessor::copyXmlToBinary (*xml, odd);
                    q->setView (ViewChoice::graph);
                    q->setStateInformation (odd.getData(), (int) odd.getSize());
                    pondOdd = q->getView() == ViewChoice::pond;
                }
                check (had && stripped && pondWithout && pondOdd,
                       "a state of this version says which view; the same state without it, or with a value that is neither, opens in the pond");
            }
            // A settings file that cannot be read is taken as the pond.
            ViewChoice::settingsFile().replaceWithText ("not a settings file");
            const bool junkIsPond = ViewChoice::readDefault() == ViewChoice::pond && make()->getView() == ViewChoice::pond;
            ViewChoice::settingsFile().deleteFile();
            check (junkIsPond, "a settings file that is not one: a new instance opens in the pond");
        }

        // The mix kept for the graph's spectrum: nothing is written without a window, or with a
        // window that shows the pond; and what was written before the graph was last shown is
        // given as silence, not as new sound.
        {
            std::unique_ptr<DeHonkAudioProcessor> q (dynamic_cast<DeHonkAudioProcessor*> (createPluginFilter()));
            q->setPlayConfigDetails (2, 2, 48000.0, 512);
            q->prepareToPlay (48000.0, 512);
            juce::AudioBuffer<float> buffer (2, 512);
            juce::MidiBuffer midi;
            const auto run = [&] (int blocks, float level)
            {
                for (int b = 0; b < blocks; ++b)
                {
                    for (int ch = 0; ch < 2; ++ch)
                        for (int i = 0; i < 512; ++i)
                            buffer.setSample (ch, i, level);
                    q->processBlock (buffer, midi);
                }
            };
            std::vector<float> tail (4096);
            const auto loud = [&] { int n = 0; for (float v : tail) n += std::abs (v) > 0.01f ? 1 : 0; return n; };

            q->setView (ViewChoice::graph);
            run (20, 0.5f);
            const auto noWindow = q->readInputTail (tail.data(), (int) tail.size());
            const int noWindowLoud = loud();
            q->setView (ViewChoice::pond);
            q->setEditorOpen (true);
            run (20, 0.5f);
            const auto inPond = q->readInputTail (tail.data(), (int) tail.size());
            check (noWindow == 0 && noWindowLoud == 0 && inPond == 0,
                   "the mix is not kept for the graph without a window, or while the window shows the pond");

            q->setView (ViewChoice::graph);
            run (20, 0.5f);
            const auto inGraph = q->readInputTail (tail.data(), (int) tail.size());
            const int graphLoud = loud();
            check (inGraph == 20 * 512 && graphLoud == (int) tail.size(), "with the graph on show the mix going in is kept for its spectrum");

            // Back to the pond and to the graph again: the first block after is all that is new.
            q->setView (ViewChoice::pond);
            run (4, 0.5f);
            q->setView (ViewChoice::graph);
            run (1, 0.5f);
            const auto again = q->readInputTail (tail.data(), (int) tail.size());
            const int againLoud = loud();
            // A window closed and opened again in the graph: the same.
            q->setEditorOpen (false);
            run (4, 0.5f);
            q->setEditorOpen (true);
            run (2, 0.5f);
            q->readInputTail (tail.data(), (int) tail.size());
            const int reopenedLoud = loud();
            q->setEditorOpen (false);
            check (again == 21 * 512 && againLoud == 512 && reopenedLoud == 2 * 512,
                   "what was kept before the graph was last shown is given as silence (" + juce::String (againLoud) + " and " + juce::String (reopenedLoud)
                       + " samples of sound after 512 and 1024 new ones)");
            ViewChoice::settingsFile().deleteFile();
        }

        // Rubbish does not crash it.
        std::unique_ptr<juce::AudioProcessor> p (createPluginFilter());
        const char junk[] = "not a state";
        p->setStateInformation (junk, (int) sizeof (junk));
        p->setStateInformation (nullptr, 0);
        check (true, "a state that is not one, and an empty one: no crash");
    }

    settingsFolder.deleteRecursively();
    std::cout << (failures == 0 ? "all host checks passed" : juce::String (failures) + " host checks failed") << std::endl;
    return failures == 0 ? 0 : 1;
}
