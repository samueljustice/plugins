#include "WeldStrip.h"

#include "SubbertoneLookAndFeel.h"

namespace
{
    // Design-size layout of the strip, left to right (see WeldStrip::resized()).
    constexpr int c_pad = 12;
    constexpr int c_titleWidth = 50;
    constexpr int c_switchWidth = 40, c_switchHeight = 22;
    constexpr int c_knobWidth = 104;           // a knob (a square the strip's inner height) and its name and value
    constexpr int c_knobHeight = 46;
    constexpr int c_knobGap = 6;
    constexpr int c_choiceWidth = 120;
    constexpr int c_crossoverWidth = 148;     // GENTLE / MEDIUM / STEEP, each in a third
    constexpr int c_tuneGap = 4;              // between the TUNE controls, before any extra width is shared out
    constexpr int c_meterWidth = 60;
    constexpr int c_tuneWidth = 60;
    constexpr int c_groupGap = 14;
    constexpr int c_captionY = 9, c_captionHeight = 16;
    constexpr int c_rowY = 28, c_rowHeight = 20;   // the switches and the meters, level with the knobs' values

    // The meters: the level of what WELD adds against the band's own, over this range of dB to a full bar.
    constexpr float c_meterFloorDb = -36.0f;
    constexpr float c_meterFallPerTick = 0.06f;   // per editor timer tick (20 Hz): a full bar falls in under a second

    int closedWidth()
    {
        return c_pad + c_titleWidth + 4 + c_switchWidth + c_groupGap + 2 * c_knobWidth + c_knobGap + c_groupGap + c_choiceWidth
             + c_groupGap + c_meterWidth + c_groupGap + c_tuneWidth + c_pad;
    }

    // The TUNE knobs, left to right: LOW DRIVE, HIGH DRIVE, LOW TRIM, HIGH TRIM, SQUEEZE, HEAT, SUB GLUE. Each is as
    // wide as the knob plus the longer of its name and its widest value, and a few pixels, so the row fits the editor.
    constexpr std::array<int, 7> c_tuneKnobWidths { 112, 118, 104, 112, 98, 84, 106 };

    int tuneWidth()
    {
        int knobs = 0;
        for (const int w : c_tuneKnobWidths)
            knobs += w;
        return c_groupGap + 1 + c_groupGap + knobs + 7 * c_tuneGap + c_crossoverWidth;
    }

    juce::String formatHertz(double v)
    {
        return v >= 1000.0 ? juce::String(v / 1000.0, v >= 10000.0 ? 1 : 2) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz";
    }

    juce::String signedDb(double v)
    {
        const double rounded = std::round(v * 10.0) / 10.0;
        if (std::abs(rounded) < 0.05)
            return "0.0 dB";
        return (rounded > 0.0 ? "+" : "") + juce::String(rounded, 1) + " dB";
    }
}

//==============================================================================
WeldChoiceSwitch::WeldChoiceSwitch(juce::RangedAudioParameter& parameter, juce::StringArray labels, const Theme::Fonts& fonts,
                                   juce::Colour accent)
    : m_labels(std::move(labels))
    , m_fonts(fonts)
    , m_accent(accent)
    , m_attachment(parameter, [this](float value)
                   {
                       const int index = juce::jlimit(0, juce::jmax(0, m_labels.size() - 1), juce::roundToInt(value));
                       if (index != m_index)
                       {
                           m_index = index;
                           repaint();
                       }
                   })
{
    setRepaintsOnMouseActivity(false);
    setWantsKeyboardFocus(true);
    m_attachment.sendInitialUpdate();
}

void WeldChoiceSwitch::choose(int index)
{
    if (! juce::isPositiveAndBelow(index, m_labels.size()) || index == m_index)
        return;

    m_attachment.setValueAsCompleteGesture(static_cast<float>(index));

    if (auto* handler = getAccessibilityHandler())
        handler->notifyAccessibilityEvent(juce::AccessibilityEvent::valueChanged);
}

bool WeldChoiceSwitch::keyPressed(const juce::KeyPress& key)
{
    if (key.isKeyCode(juce::KeyPress::leftKey))
        choose(m_index - 1);
    else if (key.isKeyCode(juce::KeyPress::rightKey))
        choose(m_index + 1);
    else if (key.isKeyCode(juce::KeyPress::spaceKey))
        choose((m_index + 1) % std::max(1, m_labels.size()));
    else
        return false;

    return true;
}

std::unique_ptr<juce::AccessibilityHandler> WeldChoiceSwitch::createAccessibilityHandler()
{
    // A combo box with the chosen label as its value: it can be read, set by label, and pressed to move on.
    class Value final : public juce::AccessibilityTextValueInterface
    {
    public:
        explicit Value(WeldChoiceSwitch& owner) : m_owner(owner) {}
        bool isReadOnly() const override { return false; }
        juce::String getCurrentValueAsString() const override { return m_owner.getLabels()[m_owner.getIndex()]; }
        void setValueAsString(const juce::String& text) override
        {
            const int index = m_owner.getLabels().indexOf(text.trim(), true);
            if (index >= 0)
                m_owner.choose(index);
        }

    private:
        WeldChoiceSwitch& m_owner;
    };

    return std::make_unique<juce::AccessibilityHandler>(
        *this, juce::AccessibilityRole::comboBox,
        juce::AccessibilityActions().addAction(juce::AccessibilityActionType::press,
                                               [this] { choose((m_index + 1) % std::max(1, m_labels.size())); }),
        juce::AccessibilityHandler::Interfaces { std::make_unique<Value>(*this) });
}

juce::Rectangle<float> WeldChoiceSwitch::getSegment(int index) const
{
    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    const float segment = r.getWidth() / static_cast<float>(std::max(1, m_labels.size()));
    return { r.getX() + segment * static_cast<float>(index), r.getY(), segment, r.getHeight() };
}

int WeldChoiceSwitch::indexAt(juce::Point<float> position) const
{
    if (m_labels.isEmpty() || getWidth() <= 0)
        return -1;

    return juce::jlimit(0, m_labels.size() - 1, static_cast<int>(position.x / static_cast<float>(getWidth()) * static_cast<float>(m_labels.size())));
}

void WeldChoiceSwitch::mouseDown(const juce::MouseEvent& e)
{
    choose(indexAt(e.position));
}

void WeldChoiceSwitch::mouseMove(const juce::MouseEvent& e)
{
    if (const int hover = indexAt(e.position); hover != m_hover)
    {
        m_hover = hover;
        repaint();
    }
}

void WeldChoiceSwitch::mouseExit(const juce::MouseEvent&)
{
    m_hover = -1;
    repaint();
}

void WeldChoiceSwitch::paint(juce::Graphics& g)
{
    using namespace Theme::Colours;

    const auto r = getLocalBounds().toFloat().reduced(0.5f);
    const float corner = r.getHeight() * 0.5f;
    const int count = std::max(1, m_labels.size());
    const float segment = r.getWidth() / static_cast<float>(count);

    g.setColour(background);
    g.fillRoundedRectangle(r, corner);
    g.setColour(outline);
    g.drawRoundedRectangle(r, corner, 1.0f);

    // The chosen segment: a pill in the accent, like the editor's switches when on.
    const auto chosen = juce::Rectangle<float>(r.getX() + segment * static_cast<float>(m_index), r.getY(), segment, r.getHeight()).reduced(1.5f);
    g.setColour(m_accent.withAlpha(0.28f));
    g.fillRoundedRectangle(chosen, chosen.getHeight() * 0.5f);
    g.setColour(m_accent.withAlpha(0.7f));
    g.drawRoundedRectangle(chosen, chosen.getHeight() * 0.5f, 1.0f);

    // The keyboard focus ring, as on the editor's buttons (shown once Tab has moved the focus here).
    if (SubbertoneLookAndFeel::shouldShowFocusRing(*this))
    {
        g.setColour(output);
        g.drawRoundedRectangle(r.reduced(0.25f), corner, 1.5f);
    }

    g.setFont(m_fonts.label(10.0f));

    for (int i = 0; i < m_labels.size(); ++i)
    {
        const auto area = juce::Rectangle<float>(r.getX() + segment * static_cast<float>(i), r.getY(), segment, r.getHeight());
        g.setColour(i == m_index ? text : (i == m_hover ? text.withAlpha(0.8f) : textDim));
        g.drawText(m_labels[i], area, juce::Justification::centred, false);
    }
}

//==============================================================================
void WeldMeters::setLevels(float low, float high)
{
    if (std::abs(low - m_levels[0]) < 0.004f && std::abs(high - m_levels[1]) < 0.004f)
        return;

    m_levels = { low, high };
    repaint();
}

void WeldMeters::paint(juce::Graphics& g)
{
    using namespace Theme::Colours;

    const auto font = m_fonts.label(9.0f);
    const float tag = 16.0f;
    auto area = getLocalBounds().toFloat();
    const float rowHeight = area.getHeight() * 0.5f;

    for (int band = 0; band < 2; ++band)
    {
        auto row = area.removeFromTop(rowHeight);
        g.setFont(font);
        g.setColour(textDim);
        g.drawText(band == 0 ? "LO" : "HI", row.removeFromLeft(tag), juce::Justification::centredLeft, false);

        const auto track = row.withSizeKeepingCentre(row.getWidth(), 4.0f);
        g.setColour(outline);
        g.fillRoundedRectangle(track, 2.0f);

        if (const float level = juce::jlimit(0.0f, 1.0f, m_levels[static_cast<size_t>(band)]); level > 0.0f)
        {
            g.setColour(weld);
            g.fillRoundedRectangle(track.withWidth(std::max(4.0f, track.getWidth() * level)), 2.0f);
        }
    }
}

//==============================================================================
WeldStrip::WeldStrip(juce::AudioProcessorValueTreeState& parameters, const Theme::Fonts& fonts,
                     std::function<bool()> isTuneOpen, std::function<void(bool)> setTuneOpen)
    : m_parameters(parameters)
    , m_fonts(fonts)
    , m_isTuneOpen(std::move(isTuneOpen))
    , m_setTuneOpen(std::move(setTuneOpen))
{
    using namespace Theme::Colours;

    m_onButton.setButtonText("ON");
    m_onButton.setClickingTogglesState(true);
    m_onButton.setTooltip("WELD: a saturator after OUTPUT and before MASTER. It thickens the sound and the generated sub "
                          "together, in two bands, and keeps about the same density of harmonics whether the source plays "
                          "quietly or loud. Off, the sound passes through as it was. WELD delays the sound by a small fixed "
                          "amount, on or off, so switching it never moves the timing.");
    m_onButton.setColour(juce::TextButton::buttonOnColourId, weld.withAlpha(0.28f));
    m_onButton.setColour(juce::TextButton::textColourOnId, text);
    addAndMakeVisible(m_onButton);
    m_onAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(m_parameters, "weldOn", m_onButton);

    setupKnob(m_amount, "AMOUNT", "weldAmount",
              "AMOUNT: how much of the saturated sound is blended in. On most material the loudness stays about the "
              "same; loud material comes out a little quieter as it is held in.");
    setupKnob(m_split, "SPLIT", "weldSplit",
              "SPLIT: where the low band ends and the high band starts. Each band is saturated on its own, so the rumble "
              "below SPLIT does not roughen the harmonics above it. Lower it to saturate more of the body together with "
              "the top.");

    if (auto* character = m_parameters.getParameter("weldCharacter"))
    {
        m_character = std::make_unique<WeldChoiceSwitch>(*character, juce::StringArray { "FLARE", "WARM" }, m_fonts, weld);
        m_character->setTooltip("FLARE lets the loud peaks through and throws the hottest ones in the high band further "
                                "out, with a slightly brighter top: the heavier sound. WARM rounds the peaks off, with a "
                                "slightly darker top: the smoother sound. Both sit at about the same loudness, and a switch "
                                "crossfades without a click.");
        addAndMakeVisible(*m_character);
    }

    setupCaption(m_characterCaption, "CHARACTER");
    setupCaption(m_meterCaption, "SHAPING");
    m_meters.setTooltip("How much WELD is shaping each band right now: the level of what it adds against the band's own "
                        "level. LO is the band below SPLIT, HI the band above it.");
    addAndMakeVisible(m_meters);

    m_tuneButton.setButtonText("TUNE");
    m_tuneButton.setClickingTogglesState(true);
    m_tuneButton.setTooltip("Shows the finer controls to the right: how hard each band is driven, each band's trim, how "
                            "steeply the bands part at SPLIT, Squeeze, Heat and Sub Glue. Click again to hide them; they "
                            "keep their settings.");
    m_tuneButton.setColour(juce::TextButton::buttonOnColourId, weld.withAlpha(0.18f));
    m_tuneButton.setColour(juce::TextButton::textColourOnId, text);
    m_tuneButton.setToggleState(m_isTuneOpen != nullptr && m_isTuneOpen(), juce::dontSendNotification);
    m_tuneButton.onClick = [this] { tuneChanged(); };
    addAndMakeVisible(m_tuneButton);

    // TUNE
    setupKnob(m_pushLow, "LOW DRIVE", "weldPushLow",
              "How hard the band below SPLIT is driven into the saturation. Less drive gives fewer, softer harmonics; the "
              "level stays matched either way.", c_tuneKnobWidths[0]);
    setupKnob(m_pushHigh, "HIGH DRIVE", "weldPushHigh",
              "How hard the band above SPLIT is driven into the saturation. Less drive gives fewer, softer harmonics; the "
              "level stays matched either way.", c_tuneKnobWidths[1]);
    setupKnob(m_levelLow, "LOW TRIM", "weldLevelLow",
              "Level of the band below SPLIT as it leaves WELD, the clean and the saturated sound in it together.", c_tuneKnobWidths[2]);
    setupKnob(m_levelHigh, "HIGH TRIM", "weldLevelHigh",
              "Level of the band above SPLIT as it leaves WELD, the clean and the saturated sound in it together.", c_tuneKnobWidths[3]);
    setupKnob(m_squeeze, "SQUEEZE", "weldSqueeze",
              "Holds back how much the saturated sound grows as the input gets louder: at 100% it rises 0.8 dB for every "
              "dB the input rises, so a run-up builds a little less. At 0% it follows the input's level exactly.", c_tuneKnobWidths[4]);
    setupKnob(m_heat, "HEAT", "weldHeat",
              "Flattens the band below SPLIT where it runs louder than about -12 dBFS, which adds rasp and holds loud "
              "material in, so it comes out a little quieter. Quieter material does not reach it. At 0% it is off.", c_tuneKnobWidths[5]);
    setupKnob(m_subGlue, "SUB GLUE", "weldSubGlue",
              "How much of the generated sub goes through the saturation together with the source. At 100% the two are "
              "thickened as one sound; at 0% the sub passes WELD clean.", c_tuneKnobWidths[6]);

    if (auto* slope = m_parameters.getParameter("weldSlope"))
    {
        m_slope = std::make_unique<WeldChoiceSwitch>(*slope, juce::StringArray { "GENTLE", "MEDIUM", "STEEP" }, m_fonts, weld);
        m_slope->setTooltip("How steeply the two bands part at SPLIT. GENTLE (6 dB per octave) overlaps them the most "
                            "and blends the smoothest; MEDIUM is 12 dB per octave; STEEP (24 dB per octave) keeps each "
                            "band to itself. A change crossfades over about 30 ms.");
        addChildComponent(*m_slope);
    }

    setupCaption(m_slopeCaption, "CROSSOVER");

    // What screen readers call the controls, and the order Tab takes through them: ON, AMOUNT, SPLIT, CHARACTER, TUNE,
    // then the TUNE controls left to right.
    m_onButton.setTitle("WELD");
    m_tuneButton.setTitle("WELD tune");
    if (m_character != nullptr) m_character->setTitle("WELD character");
    if (m_slope != nullptr) m_slope->setTitle("WELD crossover");

    int order = 0;
    for (juce::Component* c : std::initializer_list<juce::Component*> {
             &m_onButton, &m_amount.slider, &m_split.slider, m_character.get(), &m_tuneButton,
             &m_pushLow.slider, &m_pushHigh.slider, &m_levelLow.slider, &m_levelHigh.slider,
             &m_squeeze.slider, &m_heat.slider, &m_subGlue.slider, m_slope.get() })
        if (c != nullptr)
            c->setExplicitFocusOrder(++order);

    showTune(m_tuneButton.getToggleState());
}

WeldStrip::~WeldStrip()
{
    m_tuneButton.onClick = nullptr;
}

int WeldStrip::getWidthFor(bool tuneOpen)
{
    return closedWidth() + (tuneOpen ? tuneWidth() : 0);
}

void WeldStrip::setupKnob(Knob& knob, const juce::String& name, const juce::String& paramId, const juce::String& tooltip,
                          int width)
{
    auto& slider = knob.slider;
    knob.paramId = paramId;
    knob.width = width > 0 ? width : c_knobWidth;
    slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, knob.width - c_knobHeight - 2, 18);
    slider.setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setColour(juce::Slider::rotarySliderFillColourId, Theme::Colours::weld);
    slider.setTooltip(tooltip);
    slider.setTitle("WELD " + name.toLowerCase());

    // The attachment first: it sets the knob's text functions, which are then replaced by the strip's own.
    knob.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(m_parameters, paramId, slider);

    if (paramId == "weldAmount" || paramId == "weldSqueeze" || paramId == "weldHeat" || paramId == "weldSubGlue")
        slider.textFromValueFunction = [](double v) { return juce::String(juce::roundToInt(v)) + "%"; };
    else if (paramId == "weldSplit")
        slider.textFromValueFunction = [](double v) { return formatHertz(v); };
    else if (paramId == "weldPushLow" || paramId == "weldPushHigh")
        slider.textFromValueFunction = [](double v) { return juce::String(v, 1) + " dB"; };
    else
        slider.textFromValueFunction = [](double v) { return signedDb(v); };

    if (auto* param = m_parameters.getParameter(paramId))
    {
        // Typed values go through the parameter's own parser, as on the editor's other knobs.
        slider.valueFromTextFunction = [param](const juce::String& text)
        {
            return static_cast<double>(param->convertFrom0to1(param->getValueForText(text)));
        };
        slider.setDoubleClickReturnValue(true, param->convertFrom0to1(param->getDefaultValue()));

        // SPLIT moves in equal steps of pitch across the knob (400 Hz, its default, a little before 12 o'clock).
        if (paramId == "weldSplit")
            slider.setTaper(KnobTaper::logarithmic(40.0, 8000.0));
    }

    slider.updateText();
    addAndMakeVisible(slider);
    slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);   // rebuilds the box with ours

    knob.label.setText(name, juce::dontSendNotification);
    knob.label.setFont(m_fonts.label(10.0f));
    knob.label.setJustificationType(juce::Justification::centredLeft);
    knob.label.setBorderSize({ 1, 1, 1, 1 });
    knob.label.setColour(juce::Label::textColourId, Theme::Colours::textDim);
    knob.label.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(knob.label);
}

void WeldStrip::setupCaption(juce::Label& label, const juce::String& text)
{
    label.setText(text, juce::dontSendNotification);
    label.setFont(m_fonts.label(10.0f));
    label.setJustificationType(juce::Justification::centredLeft);
    label.setBorderSize({ 1, 1, 1, 1 });
    label.setColour(juce::Label::textColourId, Theme::Colours::textDim);
    label.setInterceptsMouseClicks(false, false);
    addAndMakeVisible(label);
}

void WeldStrip::tuneChanged()
{
    const bool open = m_tuneButton.getToggleState();
    showTune(open);

    if (m_setTuneOpen != nullptr)
        m_setTuneOpen(open);

    if (onTuneChanged != nullptr)
        onTuneChanged();
}

void WeldStrip::showTune(bool open)
{
    for (auto* knob : { &m_pushLow, &m_pushHigh, &m_levelLow, &m_levelHigh, &m_squeeze, &m_heat, &m_subGlue })
    {
        knob->slider.setVisible(open);
        knob->label.setVisible(open);
    }

    if (m_slope != nullptr)
        m_slope->setVisible(open);

    m_slopeCaption.setVisible(open);
    resized();
    repaint();
}

juce::Component* WeldStrip::findControl(const juce::String& paramId)
{
    for (auto* knob : { &m_amount, &m_split, &m_pushLow, &m_pushHigh, &m_levelLow, &m_levelHigh, &m_squeeze, &m_heat, &m_subGlue })
        if (knob->paramId == paramId)
            return &knob->slider;

    if (paramId == "weldOn")
        return &m_onButton;
    if (paramId == "weldCharacter")
        return m_character.get();
    if (paramId == "weldSlope")
        return m_slope.get();

    return nullptr;
}

void WeldStrip::setShaping(float low, float high)
{
    // A bar per band: full at the level WELD adds equal to the band's own, empty c_meterFloorDb below it. Rises at
    // once, falls back slowly so short bursts stay readable at the editor's 20 Hz.
    const std::array<float, 2> ratios { low, high };

    for (size_t band = 0; band < 2; ++band)
    {
        const float r = std::isfinite(ratios[band]) ? ratios[band] : 0.0f;
        const float db = r > 1.0e-6f ? 20.0f * std::log10(r) : -120.0f;
        const float level = juce::jlimit(0.0f, 1.0f, (db - c_meterFloorDb) / -c_meterFloorDb);
        m_meter[band] = std::max(level, m_meter[band] - c_meterFallPerTick);
    }

    m_meters.setLevels(m_meter[0], m_meter[1]);
}

void WeldStrip::resized()
{
    auto area = getLocalBounds();
    area.removeFromLeft(c_pad);
    area.removeFromLeft(c_titleWidth + 4);   // the dot and "WELD" (paint())

    auto centred = [](juce::Rectangle<int> column, int width, int height) { return column.withSizeKeepingCentre(width, height); };

    m_onButton.setBounds(centred(area.removeFromLeft(c_switchWidth), c_switchWidth, c_switchHeight));
    area.removeFromLeft(c_groupGap);

    auto knobCell = [&area]() { return area.removeFromLeft(c_knobWidth); };
    layoutKnob(m_amount, knobCell());
    area.removeFromLeft(c_knobGap);
    layoutKnob(m_split, knobCell());
    area.removeFromLeft(c_groupGap);

    auto captioned = [](juce::Rectangle<int> column, juce::Label& caption, juce::Component* control)
    {
        caption.setBounds(column.getX(), c_captionY, column.getWidth(), c_captionHeight);
        if (control != nullptr)
            control->setBounds(column.getX(), c_rowY, column.getWidth(), c_rowHeight);
    };

    captioned(area.removeFromLeft(c_choiceWidth), m_characterCaption, m_character.get());
    area.removeFromLeft(c_groupGap);
    captioned(area.removeFromLeft(c_meterWidth), m_meterCaption, &m_meters);
    area.removeFromLeft(c_groupGap);
    m_tuneButton.setBounds(centred(area.removeFromLeft(c_tuneWidth), c_tuneWidth, c_switchHeight));

    // TUNE, to the right of a divider.
    area.removeFromLeft(c_pad);   // the closed strip's right padding
    area.removeFromLeft(c_groupGap - c_pad + c_groupGap);
    m_tuneDividerX = area.getX() - c_groupGap;
    area.removeFromLeft(1);

    // Wider than its own width (the owner lines it up with the panels above): the extra goes evenly into the gaps
    // between the TUNE controls, so they spread to the right edge.
    const int extra = isTuneOpen() ? std::max(0, getWidth() - getWidthFor(true)) : 0;
    constexpr int gaps = 7;
    int gap = 0;
    auto nextGap = [&gap, extra](int base) { const int g = base + extra * (gap + 1) / gaps - extra * gap / gaps; ++gap; return g; };

    bool first = true;
    for (auto* knob : { &m_pushLow, &m_pushHigh, &m_levelLow, &m_levelHigh, &m_squeeze, &m_heat, &m_subGlue })
    {
        if (! first)
            area.removeFromLeft(nextGap(c_tuneGap));
        first = false;
        layoutKnob(*knob, area.removeFromLeft(knob->width));
    }

    area.removeFromLeft(nextGap(c_tuneGap));
    captioned(area.removeFromLeft(c_crossoverWidth), m_slopeCaption, m_slope.get());
}

void WeldStrip::lookAndFeelChanged()
{
    // The knobs' value boxes are made again with the new look: give them their text now, not at the next change.
    for (auto* knob : { &m_amount, &m_split, &m_pushLow, &m_pushHigh, &m_levelLow, &m_levelHigh, &m_squeeze, &m_heat, &m_subGlue })
        knob->slider.updateText();
}

void WeldStrip::layoutKnob(Knob& knob, juce::Rectangle<int> cell)
{
    const auto bounds = cell.withSizeKeepingCentre(cell.getWidth(), c_knobHeight);
    knob.slider.setBounds(bounds);
    knob.label.setBounds(bounds.getX() + c_knobHeight + 2, c_captionY, cell.getWidth() - c_knobHeight - 2, c_captionHeight);
}

void WeldStrip::paint(juce::Graphics& g)
{
    using namespace Theme::Colours;

    // A panel like the editor's sections, all one row: the accent dot and the title on the left.
    if (auto* lookAndFeel = dynamic_cast<SubbertoneLookAndFeel*>(&getLookAndFeel()))
    {
        lookAndFeel->drawPanel(g, getLocalBounds().toFloat(), "WELD", weld, static_cast<float>(getHeight()));
    }
    else
    {
        g.setColour(panel);
        g.fillRoundedRectangle(getLocalBounds().toFloat(), 8.0f);
    }

    if (isTuneOpen() && m_tuneDividerX > 0)
    {
        g.setColour(outlineSoft);
        g.fillRect(juce::Rectangle<float>(static_cast<float>(m_tuneDividerX), 10.0f, 1.0f, static_cast<float>(getHeight() - 20)));
    }
}
