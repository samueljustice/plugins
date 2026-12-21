#pragma once

#include <JuceHeader.h>

#include "KnobTaper.h"
#include "Theme.h"

#include <array>
#include <functional>
#include <memory>

/**
 * A row of labelled choices drawn as one pill (FLARE / WARM; GENTLE / MEDIUM / STEEP), bound to a choice parameter.
 * A click picks a choice; the host hears it as one gesture. With the keyboard focus, Left and Right step through
 * the choices and Space moves to the next one (round to the first); screen readers see it as a combo box whose
 * value is the chosen label.
 */
class WeldChoiceSwitch final : public juce::Component, public juce::SettableTooltipClient
{
public:
    WeldChoiceSwitch(juce::RangedAudioParameter& parameter, juce::StringArray labels, const Theme::Fonts& fonts, juce::Colour accent);

    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseMove(const juce::MouseEvent&) override;
    void mouseExit(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void focusGained(FocusChangeType) override { repaint(); }
    void focusLost(FocusChangeType) override { repaint(); }
    std::unique_ptr<juce::AccessibilityHandler> createAccessibilityHandler() override;

    int getIndex() const noexcept { return m_index; }
    /** A choice's share of the switch (equal shares), and the font its label is drawn in. */
    juce::Rectangle<float> getSegment(int index) const;
    juce::Font getLabelFont() const { return m_fonts.label(10.0f); }
    const juce::StringArray& getLabels() const noexcept { return m_labels; }
    /** Picks a choice as a click would (one gesture); out-of-range indices are ignored. */
    void choose(int index);

private:
    int indexAt(juce::Point<float> position) const;

    juce::StringArray m_labels;
    const Theme::Fonts& m_fonts;
    juce::Colour m_accent;
    int m_index = 0;
    int m_hover = -1;
    juce::ParameterAttachment m_attachment;
};

/** WELD's two meters: how much each band is being shaped. */
class WeldMeters final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit WeldMeters(const Theme::Fonts& fonts) : m_fonts(fonts) { setInterceptsMouseClicks(true, false); }

    /** Bar lengths, 0..1, low band first. Repaints only when a bar moves visibly. */
    void setLevels(float low, float high);
    float getLevel(int band) const noexcept { return m_levels[static_cast<size_t>(band)]; }

    void paint(juce::Graphics&) override;

private:
    const Theme::Fonts& m_fonts;
    std::array<float, 2> m_levels {};
};

/**
 * WELD's strip along the bottom of the editor: the ON switch, AMOUNT, SPLIT, FLARE / WARM, a meter per band and TUNE,
 * which opens the finer controls to the right (the strip grows across the editor) and closes them again. Whether TUNE
 * is open is kept with the session as a view option (closed when a session has none).
 */
class WeldStrip final : public juce::Component
{
public:
    /** isTuneOpen / setTuneOpen read and keep TUNE's state (the processor's view options). */
    WeldStrip(juce::AudioProcessorValueTreeState& parameters, const Theme::Fonts& fonts,
              std::function<bool()> isTuneOpen, std::function<void(bool)> setTuneOpen);
    ~WeldStrip() override;

    static constexpr int c_height = 58;

    /** The strip's least width at design size, closed or with TUNE open. Given more with TUNE open, the TUNE controls
        spread out to fill it. */
    static int getWidthFor(bool tuneOpen);
    bool isTuneOpen() const { return m_tuneButton.getToggleState(); }

    /** Called when TUNE opens or closes (the owner sets the strip's new width). */
    std::function<void()> onTuneChanged;

    /** The meters: how much each band is being shaped (WELD's added level against the band's own, 0 = none). */
    void setShaping(float low, float high);

    void paint(juce::Graphics&) override;
    void resized() override;
    void lookAndFeelChanged() override;

    // For tests: the controls by name.
    juce::Button& getOnButton() { return m_onButton; }
    juce::Button& getTuneButton() { return m_tuneButton; }
    WeldMeters& getMeters() { return m_meters; }
    juce::Component* findControl(const juce::String& paramId);

private:
    struct Knob
    {
        TaperedKnob slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
        juce::String paramId;
        int width = 0;   // at design size: the knob, then its name above its value
    };

    void setupKnob(Knob& knob, const juce::String& name, const juce::String& paramId, const juce::String& tooltip,
                   int width = 0);   // 0: the usual width
    void setupCaption(juce::Label& label, const juce::String& text);
    void layoutKnob(Knob& knob, juce::Rectangle<int> cell);
    void tuneChanged();             // a click on TUNE: shows or hides, keeps the state, tells the owner
    void showTune(bool open);

    juce::AudioProcessorValueTreeState& m_parameters;
    const Theme::Fonts& m_fonts;
    std::function<bool()> m_isTuneOpen;
    std::function<void(bool)> m_setTuneOpen;

    juce::TextButton m_onButton;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> m_onAttachment;
    Knob m_amount, m_split;
    std::unique_ptr<WeldChoiceSwitch> m_character;
    juce::Label m_characterCaption, m_meterCaption;
    WeldMeters m_meters { m_fonts };
    juce::TextButton m_tuneButton;

    // TUNE
    Knob m_pushLow, m_pushHigh, m_levelLow, m_levelHigh, m_squeeze, m_heat, m_subGlue;
    std::unique_ptr<WeldChoiceSwitch> m_slope;
    juce::Label m_slopeCaption;

    std::array<float, 2> m_meter {};   // the bars, 0..1, falling back slowly
    int m_tuneDividerX = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WeldStrip)
};
