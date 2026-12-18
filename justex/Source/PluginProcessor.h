#pragma once
#include <atomic>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include "fr2/Fr2Limiter.h"
#include "fr2/DeCrackle.h"

// Justex: the FR-2's limiter and converter as a plug-in. All the sound is in Source/fr2/Fr2Limiter.h.
class JustexProcessor : public juce::AudioProcessor {
public:
    JustexProcessor();
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void reset() override;
    void clearState();   // on the audio thread only
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlockBypassed(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Justex"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();

    // Presets: a few built in, and the user's own as files in presetFolder(). A preset holds every setting but
    // BYPASS and DELTA. All of this is for the message thread.
    juce::StringArray factoryPresets() const;
    juce::String presetAbout(const juce::String& name) const;
    juce::StringArray orderedPresets() const;
    juce::StringArray userPresets() const;
    bool isFactory(const juce::String& name) const { return factoryPresets().contains(name); }
    void loadPreset(const juce::String& name);
    bool saveUserPreset(const juce::String& name);
    bool deleteUserPreset(const juce::String& name);
    bool renameUserPreset(const juce::String& from, const juce::String& to);
    void stepPreset(int by);
    juce::String currentPreset() const { return presetName; }
    bool presetModified() const;
    static juce::File presetFolder();

    // A / B: two full sets of settings. The live one is in apvts; the other is kept here.
    void switchAB();
    bool isB() const { return onB; }

    // For the display, written by the audio thread once a block.
    std::atomic<float> meterOut[2] { {0.0f}, {0.0f} };  // linear peak after everything but OUTPUT
    std::atomic<float> meterDet[2] { {0.0f}, {0.0f} };  // linear peak at the limiter's detector
    std::atomic<float> reduction { 0.0f };              // dB
    std::atomic<bool>  clip[2] { {false}, {false} };
    static constexpr float secondPassDrive = 1.0f;   // 1 = x2's second pass driven as hard as the first (0.5 was rendered for comparison, 18 Dec)
    static constexpr float micGainDb = 19.0f;   // what the unit's mic input adds over a line fed straight in (measured on Test 3, 17 Dec)
    static constexpr float thresholdDb = fr2::FIT.thresholdDb;

private:
    std::vector<float> hot[2];   // how much of each sample the converter spent clipping
    fr2::DeCrackle clean1[2], clean2[2];   // after each unit
    fr2::Limiter engine, engine2;   // the second is the same unit again, in series, when x2 is on
    juce::AudioBuffer<float> dry, work;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::None> dryDelay { 256 }, wetDelay { 256 };
    juce::SmoothedValue<float> outGain, mixSm; juce::SmoothedValue<float> matchSm; double matchIn = 1e-4, matchOut = 1e-4; bool matchSeeded = false; std::atomic<bool> resetAsked { false };
    struct KW { double b[2][3], a[2][2], z[2][2][2] = {}; void set(double sr); inline double run(double x) { for (int k = 0; k < 2; ++k) { const double y = b[k][0] * x + z[k][0][0]; z[k][0][0] = b[k][1] * x - a[k][0] * y + z[k][0][1]; z[k][0][1] = b[k][2] * x - a[k][1] * y; x = y; } return x; } };   // the ear's weighting (BS.1770): a treble shelf and a bass cut, for MATCH's listening only
    std::atomic<bool> presetGuard { false }; long guardPos = -1;   // the output dip on a preset change
    KW kwIn[2], kwOut[2]; double matchHeard = 0.0; float matchSig = 0.0f, matchHold = 0.5f;
    juce::RangedAudioParameter* bypassParam = nullptr;
    std::atomic<float>* p(const char* id) { return apvts.getRawParameterValue(id); }
    std::atomic<float> *pLevel, *pOffset, *pOutput, *pMix, *pLimiter, *pLink, *pAttack, *pRelease, *pMic[2], *pTrim[2], *pHpf[2], *pDelta, *pMatch, *pBypass, *pDecrackle, *pDecrackleAmount, *pStarve = nullptr, *pTwice = nullptr;
    juce::ValueTree other; bool onB = false;
    juce::String presetName { "Absolute unit" }; std::vector<std::pair<juce::String, float>> presetValues;
    std::vector<std::pair<juce::String, float>> snapshot() const;
    void apply(const std::vector<std::pair<juce::String, float>>&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JustexProcessor)
};
