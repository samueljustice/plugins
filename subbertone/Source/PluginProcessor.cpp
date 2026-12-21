#include "PluginProcessor.h"

#include "DiagnosticLog.h"
#include "PluginEditor.h"

namespace
{
    // Host-facing value text. These match the editor's knob readouts, so generic
    // host editors, automation lanes and rack recalls (e.g. Soundminer) show the
    // same values as the plugin UI.
    juce::String signedOneDecimal(float v, const char* unit)
    {
        const float rounded = std::round(v * 10.0f) / 10.0f;
        if (std::abs(rounded) < 0.05f)
            return juce::String("0.0") + unit;
        return (rounded > 0.0f ? "+" : "") + juce::String(rounded, 1) + unit;
    }

    float parseNumber(const juce::String& text)
    {
        const float value = text.retainCharacters("0123456789.-").getFloatValue();
        return text.containsIgnoreCase("k") ? value * 1000.0f : value;
    }

    juce::AudioParameterFloatAttributes hertz()
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return v >= 1000.0f ? juce::String(v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                                                                                : juce::String(juce::roundToInt(v)) + " Hz"; })
            .withValueFromStringFunction(parseNumber);
    }

    juce::AudioParameterFloatAttributes percent()
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return juce::String(juce::roundToInt(v)) + "%"; })
            .withValueFromStringFunction(parseNumber);
    }

    juce::AudioParameterFloatAttributes decibels()
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return signedOneDecimal(v, " dB"); })
            .withValueFromStringFunction(parseNumber);
    }

    juce::AudioParameterFloatAttributes octaves()
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return signedOneDecimal(v, " oct"); })
            .withValueFromStringFunction(parseNumber);
    }

    juce::AudioParameterFloatAttributes milliseconds()
    {
        return juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([](float v, int) { return v >= 1000.0f ? juce::String(v / 1000.0f, 2) + " s"
                                                                                : juce::String(juce::roundToInt(v)) + " ms"; })
            .withValueFromStringFunction([](const juce::String& t) { const float v = parseNumber(t);
                                                                      return t.containsIgnoreCase("ms") ? v : (t.trim().endsWithIgnoreCase("s") ? v * 1000.0f : v); });
    }

    const juce::Identifier c_stateVersion  { "stateVersion" };
    const juce::Identifier c_pluginVersion { "pluginVersion" };
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SubbertoneAudioProcessor();
}

SubbertoneAudioProcessor::SubbertoneAudioProcessor()
#ifndef JucePlugin_PreferredChannelConfigurations
     : AudioProcessor(BusesProperties()
                     #if !JucePlugin_IsMidiEffect
                      #if !JucePlugin_IsSynth
                       .withInput("Input", juce::AudioChannelSet::stereo(), true)
                      #endif
                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                     #endif
                       )
#endif
      , m_parameters(*this, nullptr, juce::Identifier("SubbertoneParameters"), createParameterLayout())
      , m_presetManager(m_parameters, [this](const juce::AudioProcessorListener::ChangeDetails& details) { m_hostDisplay.post(details); })
{
    m_inputVisualBuffer.assign(c_visualBufferSize, 0.0f);
    m_outputVisualBuffer.assign(c_visualBufferSize, 0.0f);
    m_harmonicResidualVisualBuffer.assign(c_visualBufferSize, 0.0f);

    m_mixParam              = m_parameters.getRawParameterValue("mix");
    m_distortionParam       = m_parameters.getRawParameterValue("distortion");
    m_distortionTypeParam   = m_parameters.getRawParameterValue("distortionType");
    m_toneParam             = m_parameters.getRawParameterValue("distortionTone");
    m_postDriveLowpassParam = m_parameters.getRawParameterValue("postDriveLowpass");
    m_outputGainParam       = m_parameters.getRawParameterValue("outputGain");
    m_pitchThresholdParam   = m_parameters.getRawParameterValue("pitchThreshold");
    m_fundamentalLimitParam = m_parameters.getRawParameterValue("fundamentalLimit");
    m_filterResonanceParam  = m_parameters.getRawParameterValue("filterResonance");
    m_filterModeParam       = m_parameters.getRawParameterValue("filterMode");
    m_filterEnvAmountParam  = m_parameters.getRawParameterValue("filterEnvAmount");
    m_filterEnvReleaseParam = m_parameters.getRawParameterValue("filterEnvRelease");
    m_pitchGlideParam       = m_parameters.getRawParameterValue("pitchGlide");
    m_overtoneAmountParam   = m_parameters.getRawParameterValue("overtoneAmount");
    for (int k = 1; k <= 16; ++k)
        m_harmonicParams[static_cast<size_t>(k)] = m_parameters.getRawParameterValue("harmonic" + juce::String(k));
    m_inflateEffectParam    = m_parameters.getRawParameterValue("inflateEffect");
    m_inflateCurveParam     = m_parameters.getRawParameterValue("inflateCurve");
    m_limiterOnParam        = m_parameters.getRawParameterValue("limiterOn");
    m_limiterCeilingParam   = m_parameters.getRawParameterValue("limiterCeiling");
    m_limiterReleaseParam   = m_parameters.getRawParameterValue("limiterRelease");
    m_loCutOnParam          = m_parameters.getRawParameterValue("loCutOn");
    m_loCutFreqParam        = m_parameters.getRawParameterValue("loCutFreq");
    m_phaseAlignParam       = m_parameters.getRawParameterValue("phaseAlign");
    m_subOctave2Param       = m_parameters.getRawParameterValue("subOctave2");
    m_subOctave3Param       = m_parameters.getRawParameterValue("subOctave3");
    m_weldOnParam           = m_parameters.getRawParameterValue("weldOn");
    m_weldAmountParam       = m_parameters.getRawParameterValue("weldAmount");
    m_weldSplitParam        = m_parameters.getRawParameterValue("weldSplit");
    m_weldCharacterParam    = m_parameters.getRawParameterValue("weldCharacter");
    m_weldPushLowParam      = m_parameters.getRawParameterValue("weldPushLow");
    m_weldPushHighParam     = m_parameters.getRawParameterValue("weldPushHigh");
    m_weldLevelLowParam     = m_parameters.getRawParameterValue("weldLevelLow");
    m_weldLevelHighParam    = m_parameters.getRawParameterValue("weldLevelHigh");
    m_weldSlopeParam        = m_parameters.getRawParameterValue("weldSlope");
    m_weldSqueezeParam      = m_parameters.getRawParameterValue("weldSqueeze");
    m_weldHeatParam         = m_parameters.getRawParameterValue("weldHeat");
    m_weldSubGlueParam      = m_parameters.getRawParameterValue("weldSubGlue");

    // What is learned is saved with the session, so a change to it (on whatever thread made it: the worker
    // publishes new regions) should make the host see the session as changed.
    m_learnStore.setChangeCallback([this] { m_hostDisplay.post(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true)); });

    // Learning by sound. The log is made here, never first on the audio thread (it is written only once an instance
    // learns by sound).
    static std::atomic<std::uint32_t> instances { 0 };
    subbertone::DiagnosticLog::instance();
    m_soundListener.setInstanceId(++instances);
}

juce::AudioProcessorValueTreeState::ParameterLayout SubbertoneAudioProcessor::createParameterLayout()
{
    // IDs, ranges (with their skews and steps) and order never change, so saved sessions and host automation, which
    // store each value as 0..1 of its range, keep mapping to the same parameters and values. A default may change: it is
    // what new instances, Init and the host's reset use. Wherever a session or preset has no value for a parameter, it
    // takes the default the parameter was first given instead (PresetManager::getValueWhenAbsent()), so it keeps its
    // sound.
    using Float = juce::AudioParameterFloat;
    using Choice = juce::AudioParameterChoice;
    using Range = juce::NormalisableRange<float>;

    juce::AudioProcessorValueTreeState::ParameterLayout parameterLayout
    {
        std::make_unique<Float>(juce::ParameterID("mix", 0), "Mix", Range(0.0f, 100.0f), 50.0f, percent()),

        // 30 %: the clean sub and its harmonics start out about equally loud, whatever the Type.
        std::make_unique<Float>(juce::ParameterID("distortion", 0), "Drive", Range(0.0f, 100.0f), 30.0f, percent()),

        std::make_unique<Choice>(juce::ParameterID("distortionType", 0), "Drive Type",
                                 juce::StringArray{ "Tape", "Valve", "Console", "Transformer", "Rectifier", "Wavefolder" }, 0),

        std::make_unique<Float>(juce::ParameterID("distortionTone", 1), "Filter Cutoff", Range(20.0f, 20000.0f, 0.1f, 0.5f), 1000.0f, hertz()),

        std::make_unique<Float>(juce::ParameterID("filterResonance", 1), "Filter Resonance", Range(0.0f, 100.0f, 0.1f), 0.0f, percent()),

        std::make_unique<Choice>(juce::ParameterID("filterMode", 1), "Filter Mode",
                                 juce::StringArray{ "Lowpass", "Bandpass", "Notch" }, 0),

        std::make_unique<Float>(juce::ParameterID("filterEnvAmount", 1), "Filter Env Amount", Range(-4.0f, 4.0f, 0.01f), 0.0f, octaves()),

        std::make_unique<Float>(juce::ParameterID("filterEnvRelease", 1), "Filter Env Release", Range(5.0f, 2000.0f, 0.1f, 0.35f), 150.0f, milliseconds()),

        std::make_unique<Float>(juce::ParameterID("postDriveLowpass", 1), "Hi Cut", Range(20.0f, 20000.0f, 0.1f, 0.5f), 20000.0f, hertz()),

        std::make_unique<Float>(juce::ParameterID("outputGain", 0), "Output Gain", Range(-24.0f, 24.0f), 0.0f, decibels()),

        // -50 dB: quiet sources (notes peaking around -30 dBFS) keep their sub; on louder ones it acts like -40 dB.
        std::make_unique<Float>(juce::ParameterID("pitchThreshold", 0), "Threshold", Range(-60.0f, -20.0f), -50.0f, decibels()),

        std::make_unique<Float>(juce::ParameterID("fundamentalLimit", 0), "Max Pitch", Range(100.0f, 800.0f), 250.0f, hertz()),

        // Added in 1.2.0 (appended so earlier parameters keep their positions). The default is
        // 1.1.0's fixed glide, so 1.1.0 sessions (which have no pitchGlide) recall unchanged.
        std::make_unique<Float>(juce::ParameterID("pitchGlide", 2), "Glide", Range(5.0f, 500.0f, 0.1f, 0.4f), 12.0f, milliseconds()),

        std::make_unique<Float>(juce::ParameterID("overtoneAmount", 2), "Overtones", Range(0.0f, 100.0f, 0.1f), 0.0f, percent())

    };

    // Harmonic editor: H1 is the sub itself, H2..H16 its harmonics (relative to the sub).
    static constexpr float defaults[17] { 0.0f, 100.0f, 60.0f, 40.0f, 30.0f, 24.0f, 20.0f };
    for (int k = 1; k <= 16; ++k)
        parameterLayout.add(std::make_unique<Float>(juce::ParameterID("harmonic" + juce::String(k), 2),
                                                    k == 1 ? juce::String("Sub Level (H1)") : "Harmonic H" + juce::String(k),
                                                    Range(0.0f, 100.0f, 0.1f), defaults[k], percent()));

    // Master output stage: Density (a loudness and density shaper), then a look-ahead brickwall limiter.
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("inflateEffect", 2), "Density", Range(0.0f, 100.0f, 0.1f), 0.0f, percent()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("inflateCurve", 2), "Density Shape", Range(-100.0f, 100.0f, 0.1f), 0.0f,
                                                juce::AudioParameterFloatAttributes()
                                                    .withStringFromValueFunction([](float v, int) { const int i = juce::roundToInt(v); return (i > 0 ? "+" : "") + juce::String(i); })
                                                    .withValueFromStringFunction(parseNumber)));
    // Ceiling -1 dB leaves a margin for true-peak limits; a 150 ms release keeps limited bass clean.
    parameterLayout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("limiterOn", 2), "Limiter", false));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("limiterCeiling", 2), "Limiter Ceiling", Range(-12.0f, 0.0f, 0.1f), -1.0f, decibels()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("limiterRelease", 2), "Limiter Release", Range(1.0f, 1000.0f, 0.1f, 0.4f), 150.0f, milliseconds()));

    // Steep (48 dB/oct) low cut on the generated sub, S2 and S3, for systems that can't play the lowest subs.
    parameterLayout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("loCutOn", 2), "Lo Cut", false));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("loCutFreq", 2), "Lo Cut Frequency", Range(10.0f, 80.0f, 0.1f, 0.6f), 30.0f, hertz()));

    // Phase Align: the generated partials follow the phases of the input's own harmonics (see
    // SubharmonicEngine.h). Appended after every 1.2.0 parameter. Off is Classic, the 1.2.0 sound, and
    // a state or preset without this parameter loads with it off, so it recalls exactly as before.
    parameterLayout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("phaseAlign", 3), "Phase Align", false));

    // The deeper subs, S2 and S3 in the harmonic strip: sines two and three octaves below the input, relative to the
    // unit sub like the harmonic bars. Appended after every earlier parameter (hosts such as Logic address AU
    // parameters by index). At 0, their default, the sound is exactly what it was without them, and a state or preset
    // without them loads them at 0.
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("subOctave2", 4), "Sub Level (S2, 1/4)", Range(0.0f, 100.0f, 0.1f), 0.0f, percent()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("subOctave3", 4), "Sub Level (S3, 1/8)", Range(0.0f, 100.0f, 0.1f), 0.0f, percent()));

    // WELD, the two-band saturator between OUTPUT and MASTER (WeldProcessor.h), appended after every earlier parameter.
    // Off by default, and a state or preset without these loads with WELD off: the sound is then what it was, delayed by
    // WELD's fixed delay, which is always reported with the rest of the latency. The TUNE set follows the four on the
    // strip; everything else WeldProcessor has stays at its own default.
    parameterLayout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID("weldOn", 5), "WELD", false));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldAmount", 5), "WELD Amount", Range(0.0f, 100.0f, 0.1f), 35.0f, percent()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldSplit", 5), "WELD Split", Range(40.0f, 8000.0f, 0.1f, 0.3f), 400.0f, hertz()));
    parameterLayout.add(std::make_unique<Choice>(juce::ParameterID("weldCharacter", 5), "WELD Character", juce::StringArray { "FLARE", "WARM" }, 0));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldPushLow", 5), "WELD Low Drive", Range(0.0f, 48.0f, 0.1f), 48.0f, decibels()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldPushHigh", 5), "WELD High Drive", Range(0.0f, 48.0f, 0.1f), 48.0f, decibels()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldLevelLow", 5), "WELD Low Trim", Range(-12.0f, 12.0f, 0.1f), 0.0f, decibels()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldLevelHigh", 5), "WELD High Trim", Range(-12.0f, 12.0f, 0.1f), 0.0f, decibels()));
    parameterLayout.add(std::make_unique<Choice>(juce::ParameterID("weldSlope", 5), "WELD Crossover", juce::StringArray { "GENTLE", "MEDIUM", "STEEP" }, 1));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldSqueeze", 5), "WELD Squeeze", Range(0.0f, 100.0f, 0.1f), 100.0f, percent()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldHeat", 5), "WELD Heat", Range(0.0f, 100.0f, 0.1f), 100.0f, percent()));
    parameterLayout.add(std::make_unique<Float>(juce::ParameterID("weldSubGlue", 5), "WELD Sub Glue", Range(0.0f, 100.0f, 0.1f), 100.0f, percent()));

    return parameterLayout;
}

juce::AudioProcessorEditor* SubbertoneAudioProcessor::createEditor()
{
    return new SubbertoneAudioProcessorEditor(*this);
}

bool SubbertoneAudioProcessor::hasEditor() const
{
    return true;
}

const juce::String SubbertoneAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool SubbertoneAudioProcessor::acceptsMidi() const
{
#if JucePlugin_WantsMidiInput
    return true;
#else
    return false;
#endif
}

bool SubbertoneAudioProcessor::producesMidi() const
{
#if JucePlugin_ProducesMidiOutput
    return true;
#else
    return false;
#endif
}

bool SubbertoneAudioProcessor::isMidiEffect() const
{
#if JucePlugin_IsMidiEffect
    return true;
#else
    return false;
#endif
}

double SubbertoneAudioProcessor::getTailLengthSeconds() const
{
    return 0.15; // voicing-gate release
}

// Host programs: the factory presets, plus a last "User Preset" program for every other
// sound (user presets, unsaved sounds, 1.1.0 sessions). User presets are not listed one by
// one, because hosts cache the program list and it would go stale as files change. Without
// the extra entry, every non-factory sound would report program 0, and a VST3 host could
// then never select "Init": JUCE only calls setCurrentProgram when the program changes.
int SubbertoneAudioProcessor::getNumPrograms()
{
    return PresetManager::getNumFactory() + 1;
}

int SubbertoneAudioProcessor::getCurrentProgram()
{
    const int factoryIndex = m_presetManager.getCurrentFactoryIndex();
    return factoryIndex >= 0 ? factoryIndex : PresetManager::getNumFactory();
}

void SubbertoneAudioProcessor::setCurrentProgram(int index)
{
    // Applied right away on the calling thread (hosts may call this from any thread, and JUCE's
    // AU wrapper does so synchronously for kAudioUnitProperty_PresentPreset), so the program
    // and the state reflect it as soon as this returns. "User Preset" itself does nothing.
    if (juce::isPositiveAndBelow(index, PresetManager::getNumFactory()))
        m_presetManager.loadFactoryPresetForHost(index);
    else if (index == PresetManager::getNumFactory() && getCurrentProgram() != index)
        // "User Preset" can't be chosen while a factory preset is current: tell the host, so its
        // program display snaps back. (JUCE's VST3 wrapper then sets its Program parameter to
        // getCurrentProgram(), which does not call setCurrentProgram again, so nothing reloads.)
        m_hostDisplay.post(juce::AudioProcessorListener::ChangeDetails().withProgramChanged(true));
}

const juce::String SubbertoneAudioProcessor::getProgramName(int index)
{
    // Names come from the immutable factory table, never from the (refreshable) preset list.
    if (juce::isPositiveAndBelow(index, PresetManager::getNumFactory()))
        return PresetManager::getFactoryPresetName(index);

    if (index == PresetManager::getNumFactory())
        return "User Preset";

    return {};
}

void SubbertoneAudioProcessor::changeProgramName(int index, const juce::String& newName)
{
    juce::ignoreUnused(index, newName); // factory programs are read-only
}

//==============================================================================
void SubbertoneAudioProcessor::HostDisplayUpdater::post(const juce::AudioProcessorListener::ChangeDetails& details)
{
    const int flags = (details.programChanged ? c_programChanged : 0)
                    | (details.nonParameterStateChanged ? c_stateChanged : 0);

    if (flags == 0)
        return;

    // Always delivered from the message thread, after the current call returns: the JUCE 8
    // wrappers expect updateHostDisplay there (the VST3 one reads its Program parameter), and
    // it is never re-entered from inside a host call. Bursts (an editor resize) coalesce.
    m_flags.fetch_or(flags);
    triggerAsyncUpdate();
}

void SubbertoneAudioProcessor::HostDisplayUpdater::handleAsyncUpdate()
{
    const int flags = m_flags.exchange(0);

    if (flags != 0)
        m_processor.updateHostDisplay(juce::AudioProcessorListener::ChangeDetails()
                                          .withProgramChanged((flags & c_programChanged) != 0)
                                          .withNonParameterStateChanged((flags & c_stateChanged) != 0));
}

//==============================================================================
void SubbertoneAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    // Everything needed for a full recall: every parameter, the current preset and its
    // edited flag, and the editor's view options. Built on a private copy of the tree.
    juce::ValueTree state = m_parameters.copyState();
    state.removeAllProperties(nullptr);

    // APVTS only writes a value once a parameter has changed; write every one, so a session
    // keeps its exact sound even if a later version changes a default.
    for (auto child : state)
    {
        if (!child.hasType("PARAM") || child.hasProperty("value"))
            continue;

        if (auto* value = m_parameters.getRawParameterValue(child.getProperty("id").toString()))
            child.setProperty("value", value->load(), nullptr);
    }

    state.setProperty(c_stateVersion, 2, nullptr);
    state.setProperty(c_pluginVersion, JucePlugin_VersionString, nullptr);

    {
        const juce::ScopedLock sl(m_viewLock);
        for (const auto& option : m_viewOptions)
            state.setProperty(option.name, option.value, nullptr);
    }

    m_presetManager.writeToState(state);

    if (std::unique_ptr<juce::XmlElement> xml { state.createXml() })
    {
        // LEARN's data: a child of its own, written even when nothing is learned, so that loading this state
        // replaces whatever another instance had learned.
        m_learnStore.writeState(*xml);
        copyXmlToBinary(*xml, destData);
    }
}

void SubbertoneAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));

    if (xmlState == nullptr || !xmlState->hasTagName(m_parameters.state.getType()))
        return;

    // LEARN's data is taken out of the XML before anything else reads it, so it never reaches the parameter tree
    // (which would keep a copy and write it twice). A state without it (saved before Learn existed) keeps what is
    // learned; one with it replaces it, and captures and jobs still running for the old data stop.
    if (m_learnStore.takeState(*xmlState) != subbertone::learn::LearnStore::StateResult::absent)
        m_learner.stateLoaded();

    // Everything that isn't a parameter is read from the XML (a private copy) first.
    const auto presetInfo = PresetManager::readStateInfo(*xmlState);

    juce::NamedValueSet viewOptions;
    for (int i = 0; i < xmlState->getNumAttributes(); ++i)
    {
        const auto name = xmlState->getAttributeName(i);
        const auto value = xmlState->getAttributeValue(i);

        // A non-finite number ("nan", "inf") counts as missing, so the editor uses its default.
        if (name.startsWith("view") && std::isfinite(value.getDoubleValue()))
            viewOptions.set(name, value);
    }

    {
        const juce::ScopedLock sl(m_viewLock);
        m_viewOptions = std::move(viewOptions);
    }

    // The parameter tree: PARAM children only. Non-finite values are dropped.
    auto tree = juce::ValueTree::fromXml(*xmlState);
    tree.removeAllProperties(nullptr);

    for (auto child : tree)
        if (child.hasProperty("value") && !std::isfinite(static_cast<double>(child.getProperty("value"))))
            child.removeProperty("value", nullptr);

    // A parameter the state has no value for (a state saved before the parameter existed, or one edited by hand) gets
    // PresetManager::getValueWhenAbsent(), the default it was first given, whatever its default is today: the session
    // then recalls exactly as it sounded. A 1.0 or 1.1 state lacks every later parameter, a 1.2 state Phase Align (it
    // loads off), a 1.3 state S2 and S3 (they load at 0). Every such parameter gets an entry with that value:
    // replaceState() would otherwise keep whatever this instance had, so a session loaded into an instance already in
    // use would not recall exactly. (APVTS finds a parameter's entry by its id alone.)
    for (auto* parameter : getParameters())
    {
        auto* ranged = dynamic_cast<juce::RangedAudioParameter*>(parameter);

        if (ranged == nullptr)
            continue;

        const float absent = PresetManager::getValueWhenAbsent(*ranged);
        bool listed = false;

        for (auto child : tree)
        {
            if (child.getProperty("id").toString() != ranged->paramID)
                continue;

            listed = true;

            if (!child.hasProperty("value"))
                child.setProperty("value", absent, nullptr);
        }

        if (!listed)
            tree.appendChild(juce::ValueTree("PARAM", { { "id", ranged->paramID }, { "value", absent } }), nullptr);
    }

    m_presetManager.restoreState(presetInfo, [this, &tree] { m_parameters.replaceState(tree); });
}

bool SubbertoneAudioProcessor::getViewOption(const juce::Identifier& option, bool defaultValue) const
{
    const juce::ScopedLock sl(m_viewLock);

    if (const auto* value = m_viewOptions.getVarPointer(option))
        return static_cast<bool>(*value);

    return defaultValue;
}

void SubbertoneAudioProcessor::setViewOption(const juce::Identifier& option, bool value)
{
    setViewValue(option, value);
}

juce::var SubbertoneAudioProcessor::getViewValue(const juce::Identifier& option, const juce::var& defaultValue) const
{
    const juce::ScopedLock sl(m_viewLock);
    return m_viewOptions.getWithDefault(option, defaultValue);
}

void SubbertoneAudioProcessor::setViewValue(const juce::Identifier& option, const juce::var& value)
{
    if ((value.isDouble() || value.isInt() || value.isInt64()) && !std::isfinite(static_cast<double>(value)))
        return;

    {
        const juce::ScopedLock sl(m_viewLock);

        // Compared as text: values read back from a state are strings.
        if (const auto* existing = m_viewOptions.getVarPointer(option); existing != nullptr && existing->toString() == value.toString())
            return;

        m_viewOptions.set(option, value);
    }

    // Saved with the session, so the host should see the session as changed.
    m_hostDisplay.post(juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged(true));
}

#ifndef JucePlugin_PreferredChannelConfigurations
bool SubbertoneAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
#if JucePlugin_IsMidiEffect
    juce::ignoreUnused(layouts);
    return true;
#else
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono() && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

#if ! JucePlugin_IsSynth
    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;
#endif

    return true;
#endif
}
#endif

void SubbertoneAudioProcessor::releaseResources()
{
    m_soundListener.release();
}

void SubbertoneAudioProcessor::setNonRealtime(bool isNonRealtime) noexcept
{
    AudioProcessor::setNonRealtime(isNonRealtime);
    m_offlineEdges.fetch_add(1, std::memory_order_release);
}

void SubbertoneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    m_monoBuffer.assign(c_chunkSize, 0.0f);
    m_wetBuffer.assign(c_chunkSize, 0.0f);
    m_residualBuffer.assign(c_chunkSize, 0.0f);

    m_subharmonicEngine.setParameters(readEngineParameters());
    m_subharmonicEngine.prepare(sampleRate);

    // The limiter's look-ahead delays the whole output by a fixed amount, whether
    // or not it is switched on, and so does WELD's (on or off), so the reported latency never changes.
    const int numChannels = std::max(2, getTotalNumOutputChannels());
    prepareWeld(sampleRate, numChannels);
    m_master.setParameters(readMasterParameters());
    m_master.setInputDelay(m_weldLatency);   // so that with WELD off the output is the earlier one delayed, bit for bit
    m_master.prepare(sampleRate, numChannels);
    setLatencySamples(m_master.getLatencySamples() + m_weldLatency);

    // Bypass path: a delay of exactly the reported latency, per channel.
    m_dryDelayLength = std::max(0, getLatencySamples());
    m_dryDelay.assign(static_cast<size_t>(numChannels), std::vector<float>(static_cast<size_t>(m_dryDelayLength), 0.0f));
    m_dryChunk.assign(static_cast<size_t>(numChannels), std::vector<float>(c_chunkSize, 0.0f));
    m_channelPointers.assign(static_cast<size_t>(numChannels), nullptr);
    m_dryDelayPosition = 0;
    m_bypassFadeStep = static_cast<float>(1.0 / std::max(1.0, c_bypassFadeSeconds * (sampleRate > 0.0 ? sampleRate : 44100.0)));
    m_snapBypassFade = true;
    m_wasBypassed = false;
    m_resetRequestsHandled = m_resetRequests.load(std::memory_order_acquire); // this is a reset already

    constexpr double smoothingSeconds = 0.02;
    m_mixSmoothed.reset(sampleRate, smoothingSeconds);
    m_outputGainSmoothed.reset(sampleRate, smoothingSeconds);
    m_mixSmoothed.setCurrentAndTargetValue(m_mixParam->load() * 0.01f);
    m_outputGainSmoothed.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(m_outputGainParam->load()));

    m_currentFundamental.store(0.0f);
    m_currentSignalLevelDb.store(0.0f);

    // LEARN: the listener's filters and grids for this rate (its buffers only once Learn is used); a capture that
    // was under way at another rate is asked for again. AudioSuite has no timeline to learn on.
    const bool audioSuite = m_audioSuiteForTesting >= 0 ? m_audioSuiteForTesting != 0 : juce::PluginHostType::isInAAXAudioSuite(*this);
    m_inAudioSuite.store(audioSuite, std::memory_order_relaxed);
    m_learnAudio.prepare(sampleRate);
    m_soundListener.prepare(sampleRate, samplesPerBlock);
    m_learner.setAudioSuite(audioSuite);
    m_learner.prepare();
    m_liveConfidence = 0.0f;
    m_pitchLearned.store(false, std::memory_order_relaxed);
    m_pitchConfidence.store(0.0f, std::memory_order_relaxed);
}

void SubbertoneAudioProcessor::reset()
{
    // May be called from any thread while audio is running: only count the request.
    m_resetRequests.fetch_add(1, std::memory_order_release);
}

MasterProcessor::Parameters SubbertoneAudioProcessor::readMasterParameters() const
{
    MasterProcessor::Parameters p;
    p.inflateEffect = m_inflateEffectParam->load() * 0.01f;
    p.inflateCurve  = m_inflateCurveParam->load() * 0.01f;
    p.limiterOn     = m_limiterOnParam->load() >= 0.5f;
    p.ceilingDb     = m_limiterCeilingParam->load();
    p.releaseMs     = m_limiterReleaseParam->load();
    return p;
}

SubharmonicEngine::Parameters SubbertoneAudioProcessor::readEngineParameters() const
{
    SubharmonicEngine::Parameters p;
    p.distortion       = m_distortionParam->load() * 0.01f;
    p.saturationType   = static_cast<int>(m_distortionTypeParam->load());
    p.toneHz           = m_toneParam->load();
    p.postLowpassHz    = m_postDriveLowpassParam->load();
    p.thresholdDb      = m_pitchThresholdParam->load();
    p.maxFundamentalHz = m_fundamentalLimitParam->load();
    p.resonance        = m_filterResonanceParam->load() * 0.01f;
    p.filterMode       = static_cast<int>(m_filterModeParam->load());
    p.envAmountOctaves = m_filterEnvAmountParam->load();
    p.envReleaseMs     = m_filterEnvReleaseParam->load();
    p.glideMs          = m_pitchGlideParam->load();
    p.overtoneAmount   = m_overtoneAmountParam->load() * 0.01f;
    for (int k = 1; k <= 16; ++k)
        p.harmonicLevels[static_cast<size_t>(k)] = m_harmonicParams[static_cast<size_t>(k)]->load() * 0.01f;
    p.loCutOn          = m_loCutOnParam->load() >= 0.5f;
    p.loCutHz          = m_loCutFreqParam->load();
    p.phaseAlign       = m_phaseAlignParam->load() >= 0.5f;
    p.subOctave2       = m_subOctave2Param->load() * 0.01f;
    p.subOctave3       = m_subOctave3Param->load() * 0.01f;
    return p;
}

int SubbertoneAudioProcessor::readWeldSlope() const
{
    const int index = juce::jlimit(0, 2, static_cast<int>(m_weldSlopeParam->load()));
    return index == 0 ? 6 : (index == 1 ? 12 : 24);
}

WeldProcessor::Parameters SubbertoneAudioProcessor::readWeldParameters() const
{
    WeldProcessor::Parameters p;
    p.amount        = static_cast<double>(m_weldAmountParam->load()) * 0.01;
    p.splitHz       = static_cast<double>(m_weldSplitParam->load());
    p.character     = m_weldCharacterParam->load() >= 0.5f ? WeldProcessor::Character::warm : WeldProcessor::Character::flare;
    p.glowPushDb    = { static_cast<double>(m_weldPushLowParam->load()), static_cast<double>(m_weldPushHighParam->load()) };
    p.levelDb       = { static_cast<double>(m_weldLevelLowParam->load()), static_cast<double>(m_weldLevelHighParam->load()) };
    p.slope         = readWeldSlope();
    p.squeeze       = static_cast<double>(m_weldSqueezeParam->load()) * 0.01;
    p.heat          = static_cast<double>(m_weldHeatParam->load()) * 0.01;
    p.subGlue       = static_cast<double>(m_weldSubGlueParam->load()) * 0.01;
    return p;
}

void SubbertoneAudioProcessor::prepareWeld(double sampleRate, int numChannels)
{
    const auto parameters = readWeldParameters();

    for (auto& weld : m_weld)
    {
        weld.prepare(sampleRate, numChannels, c_chunkSize);
        weld.setParameters(parameters);
    }

    m_weldLatency = m_weld[0].getLatencySamples();

    const auto channels = static_cast<size_t>(numChannels);
    m_weldDelay.assign(channels, std::vector<float>(static_cast<size_t>(m_weldLatency), 0.0f));
    m_weldPlain.assign(channels, std::vector<float>(c_chunkSize, 0.0f));
    m_weldSource.assign(channels, std::vector<float>(c_chunkSize, 0.0f));
    m_weldOther.assign(channels, std::vector<float>(c_chunkSize, 0.0f));
    m_weldSub.assign(c_chunkSize, 0.0f);
    m_weldPointers.assign(channels, nullptr);

    const double rate = sampleRate > 0.0 ? sampleRate : 44100.0;
    m_weldFadeStep = static_cast<float>(1.0 / std::max(1.0, c_weldFadeSeconds * rate));
    m_weldSlopeFadeStep = static_cast<float>(1.0 / std::max(1.0, c_weldSlopeFadeSeconds * rate));

    resetWeld();
}

void SubbertoneAudioProcessor::resetWeld()
{
    // Audio thread (or prepareToPlay): no allocation. Both processors start from rest, on today's values.
    for (auto& weld : m_weld)
        weld.reset();

    for (auto& channel : m_weldDelay)
        std::fill(channel.begin(), channel.end(), 0.0f);

    m_weldDelayPosition = 0;
    m_weldTarget = m_weldOnParam->load() >= 0.5f;
    m_weldRunning = m_weldTarget;
    m_weldFade = m_weldTarget ? 1.0f : 0.0f;
    m_weldSlope = m_weldNextSlope = readWeldSlope();
    m_weldSlopeFading = false;
    m_weldSlopeFade = 0.0f;

    for (auto& shaping : m_weldShaping)
        shaping.store(0.0f, std::memory_order_relaxed);
}

void SubbertoneAudioProcessor::beginWeldBlock()
{
    m_weldTarget = m_weldOnParam->load() >= 0.5f;
    const int slope = readWeldSlope();

    if (m_weldTarget && ! m_weldRunning)
    {
        // Switched on from off: WELD starts from rest, with today's slope, and fades in over the plain path.
        m_weld[static_cast<size_t>(m_weldActive)].reset();
        m_weldSlope = slope;
        m_weldRunning = true;
    }

    if (m_weldRunning && m_weldTarget && ! m_weldSlopeFading && slope != m_weldSlope)
    {
        // A new Slope starts in the other processor, from rest, and takes over over c_weldSlopeFadeSeconds. A Slope
        // changed again meanwhile is picked up once this crossfade is done.
        m_weld[static_cast<size_t>(1 - m_weldActive)].reset();
        m_weldNextSlope = slope;
        m_weldSlopeFading = true;
        m_weldSlopeFade = 0.0f;
    }

    if (! m_weldRunning)
        return;

    auto parameters = readWeldParameters();
    parameters.slope = m_weldSlope;
    m_weld[static_cast<size_t>(m_weldActive)].setParameters(parameters);

    if (m_weldSlopeFading)
    {
        parameters.slope = m_weldNextSlope;
        m_weld[static_cast<size_t>(1 - m_weldActive)].setParameters(parameters);
    }
}

void SubbertoneAudioProcessor::processWeld(juce::AudioBuffer<float>& buffer, int start, int numSamples, int numWeldChannels,
                                           int numOutChannels)
{
    // The plain path, always fed, so it is warm whenever WELD is switched.
    for (int ch = 0; ch < numOutChannels; ++ch)
    {
        const float* in = buffer.getReadPointer(ch, start);
        float* out = m_weldPlain[static_cast<size_t>(ch)].data();

        if (m_weldLatency == 0)
        {
            std::copy(in, in + numSamples, out);
            continue;
        }

        float* ring = m_weldDelay[static_cast<size_t>(ch)].data();
        int position = m_weldDelayPosition;

        for (int i = 0; i < numSamples; ++i)
        {
            out[i] = ring[position];
            ring[position] = in[i];

            if (++position == m_weldLatency)
                position = 0;
        }
    }

    if (m_weldLatency > 0)
        m_weldDelayPosition = (m_weldDelayPosition + numSamples) % m_weldLatency;

    if (! m_weldRunning)
    {
        // WELD off: the plain delay, bit for bit.
        for (int ch = 0; ch < numOutChannels; ++ch)
            std::copy_n(m_weldPlain[static_cast<size_t>(ch)].data(), numSamples, buffer.getWritePointer(ch, start));
        return;
    }

    // WELD, in place on the input's share of the mix (m_weldSource, filled by the mix loop), with the generated sub's
    // share given separately. During a Slope change the other processor runs on a copy of the same.
    const auto active = static_cast<size_t>(m_weldActive);
    const auto other = static_cast<size_t>(1 - m_weldActive);

    if (m_weldSlopeFading)
    {
        for (int ch = 0; ch < numWeldChannels; ++ch)
        {
            std::copy_n(m_weldSource[static_cast<size_t>(ch)].data(), numSamples, m_weldOther[static_cast<size_t>(ch)].data());
            m_weldPointers[static_cast<size_t>(ch)] = m_weldOther[static_cast<size_t>(ch)].data();
        }

        m_weld[other].process(m_weldPointers.data(), numWeldChannels, m_weldSub.data(), numSamples);
    }

    for (int ch = 0; ch < numWeldChannels; ++ch)
        m_weldPointers[static_cast<size_t>(ch)] = m_weldSource[static_cast<size_t>(ch)].data();

    m_weld[active].process(m_weldPointers.data(), numWeldChannels, m_weldSub.data(), numSamples);

    if (m_weldSlopeFading)
    {
        float fade = m_weldSlopeFade;

        for (int i = 0; i < numSamples; ++i)
        {
            fade = std::min(1.0f, fade + m_weldSlopeFadeStep);
            m_weldSlopeWeights[static_cast<size_t>(i)] = fade * fade * (3.0f - 2.0f * fade);
        }

        m_weldSlopeFade = fade;

        for (int ch = 0; ch < numWeldChannels; ++ch)
        {
            float* a = m_weldSource[static_cast<size_t>(ch)].data();
            const float* b = m_weldOther[static_cast<size_t>(ch)].data();

            for (int i = 0; i < numSamples; ++i)
            {
                const float w = m_weldSlopeWeights[static_cast<size_t>(i)];
                a[i] = w >= 1.0f ? b[i] : a[i] + w * (b[i] - a[i]);
            }
        }

        if (fade >= 1.0f)
        {
            // The new slope has taken over.
            m_weldActive = 1 - m_weldActive;
            m_weldSlope = m_weldNextSlope;
            m_weldSlopeFading = false;
            m_weldSlopeFade = 0.0f;
        }
    }

    // The switch: a crossfade between the plain path and WELD's output (smoothstep of a linear ramp).
    const float target = m_weldTarget ? 1.0f : 0.0f;
    const bool settled = juce::exactlyEqual(m_weldFade, target);

    if (! settled)
    {
        float fade = m_weldFade;

        for (int i = 0; i < numSamples; ++i)
        {
            fade = target > fade ? std::min(target, fade + m_weldFadeStep) : std::max(target, fade - m_weldFadeStep);
            m_weldWeights[static_cast<size_t>(i)] = fade * fade * (3.0f - 2.0f * fade);
        }

        m_weldFade = fade;
    }

    for (int ch = 0; ch < numOutChannels; ++ch)
    {
        float* out = buffer.getWritePointer(ch, start);
        const float* plain = m_weldPlain[static_cast<size_t>(ch)].data();

        if (ch >= numWeldChannels)
        {
            std::copy_n(plain, numSamples, out);   // a silent channel WELD does not run on
            continue;
        }

        const float* weld = m_weldSource[static_cast<size_t>(ch)].data();

        if (settled)
        {
            std::copy_n(target >= 1.0f ? weld : plain, numSamples, out);
            continue;
        }

        for (int i = 0; i < numSamples; ++i)
        {
            const float w = m_weldWeights[static_cast<size_t>(i)];
            out[i] = w >= 1.0f ? weld[i] : (w <= 0.0f ? plain[i] : plain[i] + w * (weld[i] - plain[i]));
        }
    }

    if (! m_weldTarget && m_weldFade <= 0.0f)
    {
        // Faded out: WELD stops until it is switched on again.
        m_weldRunning = false;
        m_weldSlopeFading = false;
        m_weldSlopeFade = 0.0f;
    }
}

void SubbertoneAudioProcessor::endWeldBlock()
{
    double low = 0.0, high = 0.0, unused = 0.0;
    m_weld[static_cast<size_t>(1 - m_weldActive)].takeShaping(unused, unused);
    m_weld[static_cast<size_t>(m_weldActive)].takeShaping(low, high);
    const double heard = m_weldRunning ? static_cast<double>(m_weldFade) : 0.0;
    m_weldShaping[0].store(static_cast<float>(low * heard), std::memory_order_relaxed);
    m_weldShaping[1].store(static_cast<float>(high * heard), std::memory_order_relaxed);
}

void SubbertoneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    render(buffer, false);
}

void SubbertoneAudioProcessor::processBlockBypassed(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    render(buffer, true);
}

void SubbertoneAudioProcessor::handlePendingReset(bool bypassed)
{
    const auto requests = m_resetRequests.load(std::memory_order_acquire);
    const auto pending = requests - m_resetRequestsHandled;

    if (pending == 0)
        return;

    m_resetRequestsHandled = requests;

    // JUCE's AU wrapper resets the plug-in once each time bypass is switched on. That is not a
    // transport jump: the processed sound is fading out and keeps running underneath, and the
    // delayed input must continue without a gap. So one reset arriving together with entering
    // bypass is ignored; any further one (e.g. the host's own reset at transport start, after
    // bypass was switched on while stopped) is a real reset.
    if (bypassed && !m_wasBypassed && pending == 1)
        return;

    m_subharmonicEngine.setParameters(readEngineParameters());
    m_subharmonicEngine.reset();
    m_master.reset(); // the next setParameters() jumps straight to the current values

    for (auto& channel : m_dryDelay)
        std::fill(channel.begin(), channel.end(), 0.0f);
    m_dryDelayPosition = 0;

    m_mixSmoothed.setCurrentAndTargetValue(m_mixParam->load() * 0.01f);
    m_outputGainSmoothed.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(m_outputGainParam->load()));
    m_bypassFade = bypassed ? 1.0f : 0.0f;
    resetWeld();
}

void SubbertoneAudioProcessor::delayDry(const juce::AudioBuffer<float>& buffer, int start, int numSamples, int numInputs, int numChannels)
{
    for (int ch = 0; ch < numChannels; ++ch)
    {
        // A mono input feeding a stereo output is heard on both channels.
        const int source = ch < numInputs ? ch : (numInputs == 1 ? 0 : -1);
        const float* in = source >= 0 ? buffer.getReadPointer(source, start) : nullptr;
        float* out = m_dryChunk[static_cast<size_t>(ch)].data();

        if (m_dryDelayLength == 0)
        {
            for (int i = 0; i < numSamples; ++i)
                out[i] = in != nullptr ? in[i] : 0.0f;
            continue;
        }

        float* ring = m_dryDelay[static_cast<size_t>(ch)].data();
        int position = m_dryDelayPosition;

        for (int i = 0; i < numSamples; ++i)
        {
            out[i] = ring[position];
            ring[position] = in != nullptr ? in[i] : 0.0f;

            if (++position == m_dryDelayLength)
                position = 0;
        }
    }

    if (m_dryDelayLength > 0)
        m_dryDelayPosition = (m_dryDelayPosition + numSamples) % m_dryDelayLength;
}

void SubbertoneAudioProcessor::applyBypassFade(juce::AudioBuffer<float>& buffer, int start, int numSamples, int numChannels, float target)
{
    if (juce::exactlyEqual(m_bypassFade, target))
    {
        // Settled. Bypassed: the delayed input, bit for bit. Active: the processed output as is.
        if (target >= 1.0f)
            for (int ch = 0; ch < numChannels; ++ch)
                juce::FloatVectorOperations::copy(buffer.getWritePointer(ch, start), m_dryChunk[static_cast<size_t>(ch)].data(), numSamples);
        return;
    }

    // Fading: one weight per sample, shared by every channel (smoothstep of a linear ramp).
    float fade = m_bypassFade;
    for (int i = 0; i < numSamples; ++i)
    {
        fade = target > fade ? std::min(target, fade + m_bypassFadeStep) : std::max(target, fade - m_bypassFadeStep);
        m_fadeWeights[static_cast<size_t>(i)] = fade * fade * (3.0f - 2.0f * fade);
    }
    m_bypassFade = fade;

    for (int ch = 0; ch < numChannels; ++ch)
    {
        float* out = buffer.getWritePointer(ch, start);
        const float* dry = m_dryChunk[static_cast<size_t>(ch)].data();

        for (int i = 0; i < numSamples; ++i)
        {
            const float w = m_fadeWeights[static_cast<size_t>(i)];
            out[i] = w >= 1.0f ? dry[i] : (w <= 0.0f ? out[i] : out[i] + w * (dry[i] - out[i]));
        }
    }
}

void SubbertoneAudioProcessor::render(juce::AudioBuffer<float>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;

    const int numInputs  = getTotalNumInputChannels();
    const int numOutputs = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();
    const int numBufferChannels = buffer.getNumChannels();
    const int numChannels = std::min({ numInputs, numOutputs, numBufferChannels });

    for (int ch = numInputs; ch < std::min(numOutputs, numBufferChannels); ++ch)
        buffer.clear(ch, 0, numSamples);

    if (m_monoBuffer.size() < static_cast<size_t>(c_chunkSize))
    {
        buffer.clear(); // not prepared (hosts must call prepareToPlay first)
        return;
    }

    handlePendingReset(bypassed);

    if (m_snapBypassFade)
    {
        m_snapBypassFade = false;
        m_bypassFade = bypassed ? 1.0f : 0.0f;
    }

    if (numChannels <= 0 || numSamples <= 0)
    {
        m_wasBypassed = bypassed;
        return;
    }

    m_subharmonicEngine.setParameters(readEngineParameters());
    m_master.setParameters(readMasterParameters());
    m_mixSmoothed.setTargetValue(m_mixParam->load() * 0.01f);
    m_outputGainSmoothed.setTargetValue(juce::Decibels::decibelsToGain(m_outputGainParam->load()));
    beginWeldBlock();

    // LEARN: where this block lies on the host's timeline. Until Learn is first used the play head is read only
    // while an editor shows (to tell whether the host has a timeline at all), and no guide is ever given, so the
    // engine runs exactly as it always did.
    subbertone::learn::Transport transport;
    const subbertone::learn::Transport* learnTransport = &transport;
    const bool learnInUse = m_learnAudio.isInUse();

    if (learnInUse || m_timelineWatched.load(std::memory_order_relaxed))
    {
        readTransport(transport);
        m_hostTimeline.store(isUsableTimeline(transport, numSamples) ? 1 : 0, std::memory_order_relaxed);
        m_hostPlayedSeen.store(m_hostHasPlayed, std::memory_order_relaxed);
    }

    // Without a usable timeline (AudioSuite, the standalone app, a sound library's rack, a host that has not played
    // yet) LEARN learns and recognises sounds: the listener gives LearnAudio a position of its own. Elsewhere it hands
    // on the host's transport untouched.
    if (learnInUse)
    {
        subbertone::learn::SoundListener::Block block;
        block.host = &transport;
        block.snapshot = m_learnAudio.pin();
        block.hostHasPlayed = m_hostHasPlayed;
        block.nonRealtime = isNonRealtime();
        block.audioSuite = m_inAudioSuite.load(std::memory_order_relaxed);
        block.standalone = isStandaloneApp();
        block.channels = buffer.getArrayOfReadPointers();
        block.numChannels = numChannels;
        block.numSamples = numSamples;
        block.captureArmed = m_learnAudio.takeGate() && m_learnAudio.isCaptureArmed();
        block.resets = m_resetRequests.load(std::memory_order_acquire);
        block.offlineEdges = m_offlineEdges.load(std::memory_order_acquire);
        learnTransport = &m_soundListener.beginBlock(block);

        // A sound too short to learn, or a capture the audio dropped out of: LearnAudio drops what it captured and
        // waits for the sound again.
        if (m_soundListener.takeDiscardCapture())
            m_learnAudio.discardCapture();
    }
    else
    {
        // Learn unused: the listener only notes that a block came and whether audio sounds in it (a clock read and a
        // look at the input, which it never changes), so that LEARN, when it is first pressed, knows whether it joins
        // a sound already playing. Nothing the engine does depends on it.
        m_soundListener.noteIdleBlock(buffer.getArrayOfReadPointers(), numChannels, numSamples,
                                      m_resetRequests.load(std::memory_order_acquire),
                                      m_offlineEdges.load(std::memory_order_acquire));
    }

    // Where the listener gives a position of its own, its transport says when it plays: in a render, LearnAudio must
    // not take a held position for playback (it does so for hosts that leave "playing" off in offline bounces, which
    // still applies wherever the host's own transport is handed on).
    const bool listenerPosition = learnTransport != &transport;
    m_learnAudio.beginBlock(*learnTransport, numSamples, ! listenerPosition && isNonRealtime(), m_pitchGlideParam->load(),
                            m_pitchThresholdParam->load());

    // Output channels with a MASTER stage and a bypass path (every output channel in practice).
    const int numOutChannels = std::min({ numOutputs, numBufferChannels, static_cast<int>(m_dryDelay.size()) });
    const float bypassTarget = bypassed ? 1.0f : 0.0f;
    const float channelScale = 1.0f / static_cast<float>(numChannels);

    // Process in fixed-size chunks so any host block size works without allocation.
    for (int start = 0; start < numSamples; start += c_chunkSize)
    {
        const int n = std::min(c_chunkSize, numSamples - start);

        // The input through the bypass delay, before it is processed in place.
        delayDry(buffer, start, n, numInputs, numOutChannels);

        // Mono sum for analysis/generation
        for (int i = 0; i < n; ++i)
        {
            float sum = 0.0f;
            for (int ch = 0; ch < numChannels; ++ch)
                sum += buffer.getReadPointer(ch)[start + i];
            m_monoBuffer[static_cast<size_t>(i)] = sum * channelScale;
        }

        // LEARN hears the same mono sum, and guides the engine where it follows a learned curve (null: live).
        const auto* guide = m_learnAudio.processChunk(m_monoBuffer.data(), start, n);
        m_subharmonicEngine.process(m_monoBuffer.data(), m_wetBuffer.data(), m_residualBuffer.data(), n, guide);

        if (m_learnAudio.isListening())
            m_learnAudio.addTrailPoint(m_subharmonicEngine.getDetector().getFrequency(), m_subharmonicEngine.getSubFrequency(),
                                       m_subharmonicEngine.isGuided());

        // Mix: smoothers advance once per sample, shared by every channel. While WELD runs it also gets the input's
        // share and the generated sub's share apart (the sub is mono, the same in every channel).
        const bool weldRunning = m_weldRunning;

        for (int i = 0; i < n; ++i)
        {
            const float mix  = m_mixSmoothed.getNextValue();
            const float gain = m_outputGainSmoothed.getNextValue();
            const float wet  = m_wetBuffer[static_cast<size_t>(i)];

            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* data = buffer.getWritePointer(ch);
                const float dry = data[start + i];
                data[start + i] = gain * (dry * (1.0f - mix) + wet * mix);

                if (weldRunning)
                    m_weldSource[static_cast<size_t>(ch)][static_cast<size_t>(i)] = gain * (dry * (1.0f - mix));
            }

            if (weldRunning)
                m_weldSub[static_cast<size_t>(i)] = gain * (wet * mix);
        }

        pushVisualSamples(m_monoBuffer.data(), buffer.getReadPointer(0) + start, m_residualBuffer.data(), n);

        // WELD runs on the channels that carry the mix: a mono input feeding a stereo output is heard on both.
        int numWeldChannels = std::min(numChannels, numOutChannels);

        if (numInputs == 1 && numOutputs >= 2 && numBufferChannels >= 2)
        {
            buffer.copyFrom(1, start, buffer, 0, start, n);

            if (numOutChannels >= 2)
            {
                numWeldChannels = 2;

                if (weldRunning)
                    std::copy_n(m_weldSource[0].data(), n, m_weldSource[1].data());
            }
        }

        // WELD, after OUTPUT and before MASTER: or, while it is off, a plain delay of the same length.
        processWeld(buffer, start, n, numWeldChannels, numOutChannels);

        // MASTER: inflate + brickwall limiter on the final output (all channels, linked).
        for (int ch = 0; ch < numOutChannels; ++ch)
            m_channelPointers[static_cast<size_t>(ch)] = buffer.getWritePointer(ch, start);
        m_master.process(m_channelPointers.data(), numOutChannels, n);

        // Host bypass: crossfade to / from the delayed input.
        applyBypassFade(buffer, start, n, numOutChannels, bypassTarget);
    }

    endWeldBlock();
    m_gainReductionDb.store(m_master.getGainReductionDb(), std::memory_order_relaxed);

    m_currentFundamental.store(m_subharmonicEngine.getFundamental());

    for (int k = 1; k <= 16; ++k)
        m_harmonicActivity[static_cast<size_t>(k)].store(m_subharmonicEngine.getHarmonicActivity(k), std::memory_order_relaxed);
    for (int octaves = 2; octaves <= 3; ++octaves)
        m_subOctaveActivity[static_cast<size_t>(octaves - 2)].store(m_subharmonicEngine.getSubOctaveActivity(octaves), std::memory_order_relaxed);
    m_currentSignalLevelDb.store(m_subharmonicEngine.getInputRms());

    // The pitch's source for the visualiser: the learned curve's confidence where it is followed, else the
    // tracker's, smoothed over about 100 ms.
    const bool learned = m_subharmonicEngine.isGuided();
    m_learnAudio.endBlock(learned);

    if (learnInUse)
        m_soundListener.endBlock(learned);

    const double blockSeconds = static_cast<double>(numSamples) / std::max(1.0, getSampleRate());
    m_liveConfidence += static_cast<float>(1.0 - std::exp(-blockSeconds / 0.1)) * (m_subharmonicEngine.getDetector().getConfidence() - m_liveConfidence);
    m_pitchLearned.store(learned, std::memory_order_relaxed);
    m_pitchConfidence.store(learned ? m_learnAudio.getLearnedConfidence() : m_liveConfidence, std::memory_order_relaxed);

    m_wasBypassed = bypassed;
}

bool SubbertoneAudioProcessor::hasHostTimeline() const
{
    // The standalone app's player reports a running sample count, but its transport never plays. Pro Tools'
    // AudioSuite renders a selection with the transport stopped, its time held at the selection's start.
    if (isStandaloneApp() || m_inAudioSuite.load(std::memory_order_relaxed))
        return false;

    return m_hostTimeline.load(std::memory_order_relaxed) != 0;
}

bool SubbertoneAudioProcessor::learnsBySound() const
{
    if (isStandaloneApp() || m_inAudioSuite.load(std::memory_order_relaxed))
        return true;

    // Once the host has played it has a timeline, and LEARN learns passages on it.
    if (m_hostPlayedSeen.load(std::memory_order_relaxed))
        return false;

    // Until then, a host with no usable timeline (a sound library's rack: no play head, or a count that runs on
    // without playing) learns sounds. One whose play head rests at a position like a stopped DAW's may still play.
    return m_hostTimeline.load(std::memory_order_relaxed) == 0;
}

bool SubbertoneAudioProcessor::mayLearnEitherWay() const
{
    if (isStandaloneApp() || m_inAudioSuite.load(std::memory_order_relaxed) || m_hostPlayedSeen.load(std::memory_order_relaxed))
        return false;

    // A play head that rests like a stopped DAW's, never played: LEARN learns the passage as soon as the host plays, or
    // a sound if it hears one first.
    return m_hostTimeline.load(std::memory_order_relaxed) > 0;
}

bool SubbertoneAudioProcessor::isUsableTimeline(const subbertone::learn::Transport& transport, int numSamples)
{
    // Audio thread. JUCE's wrappers report a position even where the host has no transport to give: a VST3 host that
    // sends no process context, time 0 without tempo or musical position; an AU host without the transport callback,
    // and JUCE's own player, a running count of the samples rendered that never plays. LEARN listens only while the
    // host plays (or renders offline), so until the host has played once, a time that runs on in real time without
    // playing, or a bare 0 without tempo, is no timeline. A stopped DAW holds its position, and any host that plays
    // has one from then on.
    const bool advancing = m_haveHostTime && transport.hasTime && transport.timeInSamples == m_nextHostTime;
    m_haveHostTime = transport.hasTime;
    m_nextHostTime = transport.timeInSamples + numSamples;

    if (! transport.hasTime)
        return false;

    if (transport.isPlaying)
        m_hostHasPlayed = true;

    if (m_hostHasPlayed)
        return true;

    if (advancing && ! isNonRealtime())
        return false;

    return transport.hasBpm || transport.hasPpq || transport.timeInSamples != 0;
}

void SubbertoneAudioProcessor::readTransport(subbertone::learn::Transport& transport) const
{
    // Valid only inside processBlock (render() is called from there). Every field is optional.
    auto* playHead = getPlayHead();

    if (playHead == nullptr)
        return;

    const auto position = playHead->getPosition();

    if (!position.hasValue())
        return;

    if (const auto samples = position->getTimeInSamples())
    {
        transport.hasTime = true;
        transport.timeInSamples = *samples;
    }
    else if (const auto seconds = position->getTimeInSeconds(); seconds.hasValue() && std::abs(*seconds) < 1.0e7)
    {
        transport.hasTime = true;
        transport.timeInSamples = static_cast<std::int64_t>(std::llround(*seconds * getSampleRate()));
    }

    transport.isPlaying = position->getIsPlaying();
    transport.isLooping = position->getIsLooping();

    if (const auto loop = position->getLoopPoints())
    {
        transport.hasLoopPoints = true;
        transport.loopStartPpq = loop->ppqStart;
        transport.loopEndPpq = loop->ppqEnd;
    }

    if (const auto ppq = position->getPpqPosition())
    {
        transport.hasPpq = true;
        transport.ppq = *ppq;
    }

    if (const auto bpm = position->getBpm())
    {
        transport.hasBpm = true;
        transport.bpm = *bpm;
    }
}

void SubbertoneAudioProcessor::pushVisualSamples(const float* input, const float* output, const float* residual, int numSamples)
{
    int pos = m_visualWritePos.load(std::memory_order_relaxed);

    for (int i = 0; i < numSamples; ++i)
    {
        m_inputVisualBuffer[static_cast<size_t>(pos)] = input[i];
        m_outputVisualBuffer[static_cast<size_t>(pos)] = output[i];
        m_harmonicResidualVisualBuffer[static_cast<size_t>(pos)] = residual[i];
        pos = (pos + 1) % c_visualBufferSize;
    }

    m_visualWritePos.store(pos, std::memory_order_release);
}

void SubbertoneAudioProcessor::copyVisualRing(const std::vector<float>& ring, std::vector<float>& dest) const
{
    if (dest.size() != static_cast<size_t>(c_visualBufferSize))
        dest.resize(c_visualBufferSize);

    const int readPos = m_visualWritePos.load(std::memory_order_acquire);

    for (int i = 0; i < c_visualBufferSize; ++i)
        dest[static_cast<size_t>(i)] = ring[static_cast<size_t>((readPos + i) % c_visualBufferSize)];
}

void SubbertoneAudioProcessor::getInputWaveform(std::vector<float>& dest) const
{
    copyVisualRing(m_inputVisualBuffer, dest);
}

void SubbertoneAudioProcessor::getOutputWaveform(std::vector<float>& dest) const
{
    copyVisualRing(m_outputVisualBuffer, dest);
}

void SubbertoneAudioProcessor::getHarmonicResidualWaveform(std::vector<float>& dest) const
{
    copyVisualRing(m_harmonicResidualVisualBuffer, dest);
}
