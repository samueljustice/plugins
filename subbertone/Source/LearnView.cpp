#include "LearnView.h"

#include "SubbertoneLookAndFeel.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace
{
    namespace learn = subbertone::learn;
    using Activity = learn::Status::Activity;
    using Timeline = learn::LearnAudio::TimelineState;

    // Design-size layout (the editor scales everything uniformly)
    constexpr int c_headerHeight = 32;        // as the editor's section headers
    constexpr int c_statusHeight = 28;
    constexpr int c_controlInset = 5;         // controls are 22 px tall, as LO CUT and LIMIT
    constexpr float c_regionMinFontHeight = 9.5f;  // the region selector's text shrinks to fit, down to this
    constexpr float c_axisWidth = 96.0f;      // octave labels, left of the plot ("C6  1.05 kHz" fits)
    constexpr float c_tagColumn = 104.0f;     // line tags, right of the plot
    constexpr float c_plotTop = 12.0f;
    constexpr float c_timeAxisHeight = 20.0f;
    constexpr float c_hitTolerance = 6.0f;    // screen px either side of a line that still counts as on it

    const juce::String c_separator = "  /  ";

    juce::String percentText(float share)
    {
        return LearnText::percent(share);
    }

    juce::String millisecondsText(double ms)
    {
        return ms >= 1000.0 ? juce::String(ms / 1000.0, 2) + " s" : juce::String(juce::roundToInt(ms)) + " ms";
    }

    juce::String rateText(double rate)
    {
        const double k = rate / 1000.0;
        return (std::abs(k - std::round(k)) < 1.0e-6 ? juce::String(juce::roundToInt(k)) : juce::String(k, 1)) + " kHz";
    }

    float lineWidth(const juce::Font& font, const juce::String& text)
    {
        return LearnText::width(font, text);
    }

    bool sameRatio(float a, float b)
    {
        return a > 0.0f && b > 0.0f && std::abs(std::log(a / b)) < 1.0e-3f;
    }
}

//==============================================================================
/** The pitch lane: what LearnPlot draws (the lines, grid and tags), with what one can do there: hover a line, click
    it or its tag to follow it, zoom the frequency axis. Buffered: it is drawn again only when what it shows changes,
    while the live layer above it moves with playback. */
class LearnView::PitchLane final : public juce::Component, public juce::TooltipClient
{
public:
    PitchLane(LearnView& owner, const Theme::Fonts& fonts)
        : m_owner(owner)
        , m_fonts(fonts)
        , m_plot(fonts)
    {
        setOpaque(false);
        setBufferedToImage(true);
    }

    /** A region to show (null: none). refit: fit the frequency axis to it; else the zoom stays, unless it was never
        changed. */
    void setRegion(std::shared_ptr<const learn::Snapshot> snapshot, const learn::Region* region, bool refit)
    {
        m_hover = -1;
        m_plot.setRegion(std::move(snapshot), region);

        if (region != nullptr && (refit || ! m_userZoom))
        {
            m_userZoom = false;
            m_plot.fitPitch();
        }

        rebuild();
    }

    /** What LEARN is doing: with no region, the lane says so instead. */
    void setActivity(const learn::Status& status)
    {
        juce::String title, hint;
        float progress = -1.0f;

        switch (status.activity)
        {
            case Activity::armed:
                title = "WAITING FOR PLAYBACK";
                hint = status.timeline == Timeline::none ? "THIS HOST ISN'T REPORTING A PLAYING TIMELINE HERE"
                                                         : "START THE LOOP IN YOUR HOST";
                break;

            case Activity::capturing:
                title = status.progress >= 0.0f ? "LISTENING TO THE LOOP (" + percentText(status.progress) + ")"
                                                : "LISTENING (" + juce::String(status.heardSeconds, 1) + " s)";
                hint = "KEEP IT PLAYING";
                progress = status.progress;
                break;

            case Activity::analysing:
                title = "WORKING OUT THE PITCH (" + percentText(status.progress) + ")";
                progress = juce::jmax(0.0f, status.progress);
                break;

            case Activity::idle:
                title = "NOTHING LEARNED YET";

                if (status.outcome == learn::Status::Outcome::failed && status.failure == learn::Status::Failure::nothingPitched)
                    hint = "NOTHING IN WHAT WAS HEARD HAD A PITCH  /  CHECK THE THRESHOLD AND TRY AGAIN";
                else if (status.outcome == learn::Status::Outcome::failed && status.failure == learn::Status::Failure::loopTooShort)
                    hint = "THE LOOP IS SHORTER THAN A SECOND  /  LENGTHEN IT IN YOUR HOST, THEN CLICK LEARN";
                else
                    hint = "LOOP THE TRICKY PART IN YOUR HOST, THEN CLICK LEARN";
                break;
        }

        if (title != m_emptyTitle || hint != m_emptyHint || std::abs(progress - m_emptyProgress) > 1.0e-3f)
        {
            m_emptyTitle = title;
            m_emptyHint = hint;
            m_emptyProgress = progress;

            if (m_plot.getRegion() == nullptr)
                repaint();
        }
    }

    const LearnPlot& plot() const noexcept { return m_plot; }
    const learn::Region* getRegion() const noexcept { return m_plot.getRegion(); }

    //==============================================================================
    juce::String getTooltip() override
    {
        if (m_plot.getRegion() == nullptr)
            return {};

        const auto& lines = m_plot.getLines();

        if (m_hover >= 0 && m_hover < static_cast<int>(lines.size()))
        {
            const auto& line = lines[static_cast<std::size_t>(m_hover)];
            const auto strength = m_plot.isScored() && line.score > 0.0f ? " (" + percentText(line.score) + " as strong as the strongest)"
                                                                         : juce::String();

            if (line.followed)
                return "The sub follows this line, an octave below it.";

            if (sameRatio(line.ratio, 1.0f))
                return "The line the analysis chose" + strength + ". Click to follow it.";

            return "The line at " + LearnView::describeRatio(line.ratio) + " of the one the analysis chose" + strength
                   + ". Click to follow it.";
        }

        return "Click a line, or its tag on the right, to follow it. The wheel zooms the frequency axis; double-click "
               "fits it again.";
    }

    void resized() override
    {
        rebuild();
    }

    void paint(juce::Graphics& g) override
    {
        using namespace Theme::Colours;

        const auto bounds = getLocalBounds().toFloat();
        g.setColour(scope);
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(outlineSoft);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);

        if (m_plot.getRegion() == nullptr)
        {
            paintEmpty(g, bounds);
            return;
        }

        m_plot.paintGrid(g, c_axisWidth);
        m_plot.paintLines(g, m_hover);
        m_plot.paintTags(g, m_hover);
    }

    //==============================================================================
    void mouseMove(const juce::MouseEvent& e) override
    {
        setHover(lineAt(e.position));
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        setHover(-1);
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        // The line pressed, on the plot or by its tag. A click follows it when it is let go on that same line, as a
        // button clicks when let go on it: however long it was held, however much it moved along the line. (JUCE's
        // "dragged" is true of any press held 300 ms, so it would turn away a deliberate click.)
        const int line = e.mods.isPopupMenu() ? -1 : lineAt(e.position);
        m_pressedRatio = line >= 0 ? m_plot.getLines()[static_cast<std::size_t>(line)].ratio : 0.0f;
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        const float pressed = std::exchange(m_pressedRatio, 0.0f);

        // (The second click of a double-click is answered by mouseDoubleClick(); a right-click asks for a menu.)
        if (e.getNumberOfClicks() != 1 || e.mods.isPopupMenu())
            return;

        const int line = lineAt(e.position);

        if (line < 0)
            return;

        const auto& released = m_plot.getLines()[static_cast<std::size_t>(line)];

        if (sameRatio(released.ratio, pressed) && ! released.followed)
            m_owner.followLine(released.ratio);
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        if (m_plot.getRegion() == nullptr || lineAt(e.position) >= 0)
            return;

        m_userZoom = false;
        m_plot.fitPitch();
        rebuild();
    }

    void mouseWheelMove(const juce::MouseEvent& e, const juce::MouseWheelDetails& wheel) override
    {
        const float delta = wheel.deltaY * (wheel.isReversed ? -1.0f : 1.0f);

        if (m_plot.getRegion() == nullptr || ! m_plot.getArea().contains(e.position) || juce::exactlyEqual(delta, 0.0f) || wheel.isInertial)
        {
            juce::Component::mouseWheelMove(e, wheel);
            return;
        }

        // Zoom around the frequency under the mouse.
        const auto plot = m_plot.getArea();
        const double low = m_plot.getLow(), high = m_plot.getHigh();
        const double share = juce::jlimit(0.0, 1.0, static_cast<double>((plot.getBottom() - e.position.y) / plot.getHeight()));
        const double anchor = low + share * (high - low);
        const double span = (high - low) * std::exp(-2.0 * static_cast<double>(delta));
        const double newLow = anchor - share * span;
        m_plot.setPitchRange(newLow, newLow + span);
        m_userZoom = true;
        rebuild();
    }

private:
    // The plot, inside the lane: the octave labels to its left, the times under it and the tags to its right.
    juce::Rectangle<float> plotArea() const
    {
        auto r = getLocalBounds().toFloat();
        r.removeFromLeft(c_axisWidth);
        r.removeFromRight(c_tagColumn);
        r.removeFromTop(c_plotTop);
        r.removeFromBottom(c_timeAxisHeight);
        return r;
    }

    void rebuild()
    {
        m_plot.setArea(plotArea());
        m_plot.rebuild();
        repaint();
    }

    void paintEmpty(juce::Graphics& g, juce::Rectangle<float> bounds) const
    {
        using namespace Theme::Colours;

        const auto centre = bounds.getCentre();
        g.setFont(m_fonts.heading(11.0f));
        g.setColour(textDim);
        g.drawText(m_emptyTitle, juce::Rectangle<float>(bounds.getWidth(), 18.0f).withCentre(centre.translated(0.0f, -12.0f)),
                   juce::Justification::centred, false);

        if (m_emptyProgress >= 0.0f)
        {
            const auto track = juce::Rectangle<float>(220.0f, 4.0f).withCentre(centre.translated(0.0f, 6.0f));
            g.setColour(outline);
            g.fillRoundedRectangle(track, 2.0f);
            g.setColour(input);
            g.fillRoundedRectangle(track.withWidth(std::max(4.0f, track.getWidth() * juce::jlimit(0.0f, 1.0f, m_emptyProgress))), 2.0f);
        }

        g.setFont(m_fonts.label(9.5f));
        g.setColour(textFaint);
        g.drawText(m_emptyHint, juce::Rectangle<float>(bounds.getWidth(), 16.0f).withCentre(centre.translated(0.0f, 22.0f)),
                   juce::Justification::centred, false);
    }

    // The line under a point: a tag, else the nearest line within a few screen pixels (-1: none).
    int lineAt(juce::Point<float> position) const
    {
        const auto* region = m_plot.getRegion();

        if (region == nullptr || m_plot.numFrames() == 0)
            return -1;

        const auto& lines = m_plot.getLines();

        for (std::size_t i = 0; i < lines.size(); ++i)
            if (lines[i].hasTag && lines[i].tagBounds.expanded(2.0f).contains(position))
                return static_cast<int>(i);

        const auto plot = m_plot.getArea();

        if (! plot.expanded(0.0f, c_hitTolerance).contains(position))
            return -1;

        const float scale = juce::Component::getApproximateScaleFactorForComponent(this);
        const float tolerance = c_hitTolerance / (scale > 0.0f ? scale : 1.0f);
        const double seconds = m_plot.getStart() + static_cast<double>((position.x - plot.getX()) / plot.getWidth())
                                                   * (m_plot.getEnd() - m_plot.getStart());
        const double index = (seconds - region->alignmentSeconds - region->firstFrameSeconds) / learn::c_frameSeconds;
        const auto centre = static_cast<juce::int64>(std::llround(index));
        int best = -1;
        float bestDistance = tolerance;

        for (std::size_t i = 0; i < lines.size(); ++i)
        {
            const auto& line = lines[i];
            const double offset = std::log2(static_cast<double>(line.ratio));

            // A few frames either side, so a steep line is as easy to hit as a flat one.
            for (auto f = centre - 3; f <= centre + 3; ++f)
            {
                if (f < 0 || f >= static_cast<juce::int64>(m_plot.numFrames()) || ! m_plot.presentAt(line, static_cast<std::size_t>(f)))
                    continue;

                const auto frame = static_cast<std::size_t>(f);
                const auto p = juce::Point<float>(m_plot.xFor(m_plot.frameSeconds(frame)),
                                                  m_plot.yFor(static_cast<double>(m_plot.log2At(frame)) + offset));
                const float distance = p.getDistanceFrom(position);

                if (distance < bestDistance)
                {
                    bestDistance = distance;
                    best = static_cast<int>(i);
                }
            }
        }

        return best;
    }

    void setHover(int line)
    {
        if (line == m_hover)
            return;

        m_hover = line;
        const bool choosable = line >= 0 && ! m_plot.getLines()[static_cast<std::size_t>(line)].followed;
        setMouseCursor(choosable ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
        repaint();
    }

    LearnView& m_owner;
    const Theme::Fonts& m_fonts;
    LearnPlot m_plot;

    bool m_userZoom = false;
    int m_hover = -1;
    float m_pressedRatio = 0.0f;                         // the line the mouse was pressed on (0: none)

    juce::String m_emptyTitle, m_emptyHint;
    float m_emptyProgress = -1.0f;
};

//==============================================================================
/** The region selector: a pill like the preset name, with a chevron like the editor's selectors. */
class LearnView::MenuButton final : public juce::TextButton
{
public:
    void paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override
    {
        using namespace Theme::Colours;

        auto& lf = getLookAndFeel();
        lf.drawButtonBackground(g, *this, findColour(juce::TextButton::buttonColourId), isMouseOverButton, isButtonDown);

        auto r = getLocalBounds().toFloat().reduced(0.5f);
        const float pad = std::round(r.getHeight() * 0.5f);
        const auto chevronArea = r.removeFromRight(pad + 8.0f);
        r.removeFromLeft(pad);

        // A long name (ten regions or more, 10 h or more along the timeline or before -1 h) shrinks a little rather
        // than lose its end time. (Down to a size that still reads: a name too long even then ends in "...". A pixel
        // of slack: Graphics::drawText() drops a word that overruns its area by any amount.)
        const auto label = getButtonText();
        auto font = lf.getTextButtonFont(*this, getHeight());

        while (font.getHeight() > c_regionMinFontHeight && lineWidth(font, label) > r.getWidth() - 1.0f)
            font = font.withHeight(std::max(c_regionMinFontHeight, font.getHeight() - 0.5f));

        g.setFont(font);
        g.setColour(isEnabled() ? Theme::Colours::text : textFaint);   // (a Button has a member called text)
        g.drawText(label, r, juce::Justification::centredLeft, true);

        const auto c = chevronArea.getCentre().translated(-2.0f, 0.0f);
        juce::Path chevron;
        chevron.startNewSubPath(c.x - 4.0f, c.y - 2.0f);
        chevron.lineTo(c.x, c.y + 2.0f);
        chevron.lineTo(c.x + 4.0f, c.y - 2.0f);
        g.setColour(isEnabled() ? input : textFaint);
        g.strokePath(chevron, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

/** Close: a small pill with a cross drawn in strokes. */
class LearnView::CloseButton final : public juce::Button
{
public:
    CloseButton()
        : juce::Button("Close")
    {
        setTitle("Close");
    }

    void paintButton(juce::Graphics& g, bool isMouseOverButton, bool isButtonDown) override
    {
        using namespace Theme::Colours;

        getLookAndFeel().drawButtonBackground(g, *this, findColour(juce::TextButton::buttonColourId), isMouseOverButton, isButtonDown);

        const auto c = getLocalBounds().toFloat().getCentre();
        const float s = static_cast<float>(getHeight()) * 0.16f;
        juce::Path cross;
        cross.startNewSubPath(c.x - s, c.y - s);
        cross.lineTo(c.x + s, c.y + s);
        cross.startNewSubPath(c.x + s, c.y - s);
        cross.lineTo(c.x - s, c.y + s);
        g.setColour(isMouseOverButton || isButtonDown ? Theme::Colours::text : textDim);   // (a Button has a member called text)
        g.strokePath(cross, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

//==============================================================================
LearnView::LearnView(learn::Learner& learner, const Theme::Fonts& fonts)
    : m_learner(learner)
    , m_fonts(fonts)
{
    using namespace Theme::Colours;

    setOpaque(false);   // a rounded panel: its corners show the editor behind
    setWantsKeyboardFocus(true);

    m_regionButton = std::make_unique<MenuButton>();
    m_regionButton->setTooltip("The learned region on show. Its menu lists every region learned here, and can forget this one.");
    m_regionButton->setColour(juce::PopupMenu::highlightedBackgroundColourId, input);   // its menu's accent
    m_regionButton->onClick = [this] { showRegionMenu(); };
    addAndMakeVisible(*m_regionButton);

    for (auto* label : { &m_methodLabel, &m_gapFillLabel })
    {
        label->setColour(juce::Label::textColourId, textDim);
        label->setJustificationType(juce::Justification::centredLeft);
        label->setInterceptsMouseClicks(false, false);
        addAndMakeVisible(*label);
    }

    m_methodLabel.setText("METHOD", juce::dontSendNotification);
    m_gapFillLabel.setText("GAP FILL", juce::dontSendNotification);

    const juce::String again = " Choosing one analyses the region on show again (or, if its audio is no longer kept, "
                               "learns the loop with it on its next pass).";
    const std::array<std::pair<const char*, juce::String>, 3> methods {{
        { "AUTO",   "Auto: the analysis tries both methods and keeps the one that fits the sound." + again },
        { "ENGINE", "Engine: for sounds whose partials all move together, such as engines and drones." + again },
        { "TONAL",  "Tonal: for notes, such as bass lines and melodies." + again } }};

    for (std::size_t k = 0; k < m_methodButtons.size(); ++k)
    {
        auto& button = m_methodButtons[k];
        button.setButtonText(methods[k].first);
        button.setTooltip(methods[k].second);
        button.setColour(juce::TextButton::buttonOnColourId, input.withAlpha(0.28f));
        button.setColour(juce::TextButton::textColourOnId, text);
        button.onClick = [this, k] { chooseMethod(static_cast<learn::Method>(k)); };

        // A screen reader reads which one is lit. (No radio group: JUCE's would click the one it switches off too.
        // refreshControls() lights exactly one, whatever a click or a screen reader's toggle did.)
        button.setToggleable(true);
        addAndMakeVisible(button);
    }

    m_gapFillSlider.setTitle("Gap fill");   // what a screen reader calls it (the caption beside it is a label of its own)
    m_gapFillSlider.setSliderStyle(juce::Slider::LinearHorizontal);
    m_gapFillSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    m_gapFillSlider.setRange(0.0, learn::c_maxGapFillSeconds * 1000.0, 1.0);
    m_gapFillSlider.setSkewFactorFromMidPoint(200.0);
    m_gapFillSlider.setDoubleClickReturnValue(true, learn::c_defaultGapFillSeconds * 1000.0);
    m_gapFillSlider.setValue(learn::c_defaultGapFillSeconds * 1000.0, juce::dontSendNotification);
    m_gapFillSlider.setColour(juce::Slider::rotarySliderFillColourId, input);
    m_gapFillSlider.textFromValueFunction = [](double v) { return millisecondsText(v); };
    m_gapFillSlider.setTooltip("The longest stretch without a clear pitch that the learned curve bridges, joining the pitch "
                               "either side. Silences are never bridged, so notes keep their ends.");
    m_gapFillSlider.onValueChange = [this] { setGapFillFromSlider(false); };
    m_gapFillSlider.onDragEnd = [this] { setGapFillFromSlider(true); };
    addAndMakeVisible(m_gapFillSlider);

    m_gapFillValue.setFont(m_fonts.body(12.0f));
    m_gapFillValue.setColour(juce::Label::textColourId, text);
    m_gapFillValue.setJustificationType(juce::Justification::centredLeft);
    m_gapFillValue.setInterceptsMouseClicks(false, false);
    m_gapFillValue.setText(millisecondsText(m_gapFillSlider.getValue()), juce::dontSendNotification);
    addAndMakeVisible(m_gapFillValue);

    m_followButton.setButtonText("USE LEARNED");
    m_followButton.setClickingTogglesState(true);
    m_followButton.setToggleState(true, juce::dontSendNotification);
    m_followButton.setColour(juce::TextButton::buttonOnColourId, input.withAlpha(0.28f));
    m_followButton.setColour(juce::TextButton::textColourOnId, text);
    m_followButton.setTooltip("Follow what was learned. Off, the pitch is tracked live everywhere, and what was learned is kept.");
    m_followButton.onClick = [this] { m_learner.setFollow(m_followButton.getToggleState()); };
    addAndMakeVisible(m_followButton);

    m_clearButton.setButtonText("CLEAR");
    m_clearButton.setTooltip("Forget everything learned here. UNDO brings it back for 10 s.");
    m_clearButton.onClick = [this] { m_learner.forgetAll(); applyState(m_learner.getStatus(), m_learner.getSnapshot()); };
    addAndMakeVisible(m_clearButton);

    m_undoButton.setButtonText("UNDO");
    m_undoButton.setTooltip("Bring back what was just forgotten.");
    m_undoButton.onClick = [this] { m_learner.undoForget(); applyState(m_learner.getStatus(), m_learner.getSnapshot()); };
    addAndMakeVisible(m_undoButton);

    m_closeButton = std::make_unique<CloseButton>();
    m_closeButton->setTooltip("Back to the scope (Esc). Double-clicking LEARN (or Shift-Return on it) opens this view again.");
    m_closeButton->onClick = [this] { if (onClose) onClose(); };
    addAndMakeVisible(*m_closeButton);

    m_lane = std::make_unique<PitchLane>(*this, fonts);
    addAndMakeVisible(*m_lane);
    m_live = std::make_unique<LearnLiveLayer>(m_lane->plot());
    addAndMakeVisible(*m_live);

    applyState(m_learner.getStatus(), m_learner.getSnapshot());
}

LearnView::~LearnView() = default;

//==============================================================================
juce::String LearnView::describeRatio(float ratio)
{
    return LearnText::ratio(ratio);
}

juce::String LearnView::describeMethod(learn::Method method)
{
    switch (method)
    {
        case learn::Method::Engine: return "Engine";
        case learn::Method::Tonal:  return "Tonal";
        case learn::Method::Auto:   break;
    }

    return "Auto";
}

juce::String LearnView::describeSpan(const learn::Region& region, const learn::Snapshot& snapshot)
{
    if (! region.isBySound())
        return formatTime(region.followStartSeconds()) + " - " + formatTime(region.followEndSeconds());

    // SOUND 3 · 7.8 S · LEARNED 14:32: its place among the sounds in the order they were learned, its length, and when.
    int number = 1;

    for (const auto& other : snapshot.regions)
        if (other->isBySound() && other.get() != &region && other->learnedBefore(region))
            ++number;

    const auto when = juce::Time(static_cast<juce::int64>(region.anchor->learnedAt) * 1000);
    return "SOUND " + juce::String(number) + juce::String(juce::CharPointer_UTF8(" \xc2\xb7 "))
         + juce::String(region.durationSeconds(), 1) + " S" + juce::String(juce::CharPointer_UTF8(" \xc2\xb7 "))
         + "LEARNED " + when.formatted("%H:%M");
}

juce::String LearnView::formatTime(double seconds)
{
    return LearnText::time(seconds);
}

//==============================================================================
void LearnView::update(const learn::Status& status, const std::shared_ptr<const learn::Snapshot>& snapshot,
                       const std::vector<learn::TrailPoint>& trail)
{
    applyState(status, snapshot);
    applyTrail(trail);
    refreshStatusRow();   // again after the trail: the status line says how much no longer matches
}

void LearnView::applyState(const learn::Status& status, const std::shared_ptr<const learn::Snapshot>& snapshot)
{
    m_status = status;

    if (snapshot == nullptr)
        return;

    const bool changed = m_snapshot == nullptr || snapshot->revision != m_revision;
    m_snapshot = snapshot;
    m_revision = snapshot->revision;

    const auto before = m_selected;
    chooseRegion(*m_snapshot, status);

    if (changed || m_selected != before)
        m_lane->setRegion(m_snapshot, selectedRegion(), m_selected != before);

    m_lane->setActivity(status);

    // A METHOD click that armed LEARN is news while LEARN waits or listens.
    if (m_methodArmed && status.activity != Activity::armed && status.activity != Activity::capturing)
        m_methodArmed = false;

    refreshControls();
    refreshStatusRow();
}

void LearnView::applyTrail(const std::vector<learn::TrailPoint>& trail)
{
    std::vector<LearnLiveLayer::Dot> dots;
    std::vector<LearnLiveLayer::Band> bands;
    LearnLiveLayer::collect(m_lane->plot(), trail, m_status, dots, bands);

    m_live->set(std::move(dots), std::move(bands), m_status.playheadKnown, m_status.playheadSeconds,
                m_status.timeline == Timeline::playing);
}

const learn::Region* LearnView::selectedRegion() const
{
    return m_snapshot != nullptr ? m_snapshot->findId(m_selected) : nullptr;
}

void LearnView::chooseRegion(const learn::Snapshot& snapshot, const learn::Status& status)
{
    // The playhead moved into another region: show that one.
    if (status.regionHere != 0 && status.regionHere != m_lastRegionHere && snapshot.findId(status.regionHere) != nullptr)
        m_selected = status.regionHere;

    m_lastRegionHere = status.regionHere;

    if (snapshot.findId(m_selected) == nullptr)
    {
        // Gone (analysed anew, cut back by a newer region, forgotten): the region that overlaps where it was the most,
        // else the one at the playhead, else the newest.
        std::uint32_t best = 0;
        double overlap = 0.0;

        if (m_selected != 0)
        {
            for (const auto& region : snapshot.regions)
            {
                const double shared = std::min(m_selectedEnd, region->followEndSeconds())
                                    - std::max(m_selectedStart, region->followStartSeconds());

                if (shared > overlap)
                {
                    overlap = shared;
                    best = region->id;
                }
            }
        }

        if (best == 0 && snapshot.findId(status.regionHere) != nullptr)
            best = status.regionHere;

        if (best == 0)
        {
            const learn::Region* newest = nullptr;

            for (const auto& region : snapshot.regions)
                if (newest == nullptr || newest->learnedBefore(*region))
                    newest = region.get();

            best = newest != nullptr ? newest->id : 0;
        }

        m_selected = best;
    }

    if (const auto* region = snapshot.findId(m_selected))
    {
        m_selectedStart = region->followStartSeconds();
        m_selectedEnd = region->followEndSeconds();
    }
}

void LearnView::selectRegion(std::uint32_t id)
{
    if (m_snapshot == nullptr || m_snapshot->findId(id) == nullptr || id == m_selected)
        return;

    m_selected = id;
    chooseRegion(*m_snapshot, m_status);
    m_lane->setRegion(m_snapshot, selectedRegion(), true);
    refreshControls();
    refreshStatusRow();
}

void LearnView::refreshStatusRow()
{
    // Repainted only when the line changes: a row that reads the same, repainted 20 times a second, is wasted, and
    // drawn in one with whatever else is repainted in that frame it is not cheap (see the class notes).
    auto runs = statusRuns();

    if (runs != m_shownRuns)
    {
        m_shownRuns = std::move(runs);
        repaint(m_statusRow);
    }
}

void LearnView::refreshControls()
{
    const auto* region = selectedRegion();
    const int count = m_snapshot != nullptr ? static_cast<int>(m_snapshot->regions.size()) : 0;
    int index = 0;

    for (int i = 0; i < count; ++i)
        if (m_snapshot->regions[static_cast<std::size_t>(i)]->id == m_selected)
            index = i;

    m_regionButton->setButtonText(region != nullptr ? juce::String(index + 1) + " OF " + juce::String(count) + c_separator
                                                          + describeSpan(*region, *m_snapshot)
                                                    : juce::String("NOTHING LEARNED YET"));
    m_regionButton->setTooltip(region != nullptr && region->isBySound() && ! m_status.bySound
                                   ? juce::String("Learned from a sound; followed only where there is no timeline.")
                                   : juce::String());
    m_regionButton->setEnabled(count > 0);

    // METHOD: what the capture or analysis under way uses, else what the region on show asked for.
    const auto method = m_status.activity != Activity::idle ? m_status.method
                      : region != nullptr                   ? region->requested
                                                            : learn::Method::Auto;

    for (std::size_t k = 0; k < m_methodButtons.size(); ++k)
        m_methodButtons[k].setToggleState(static_cast<std::size_t>(method) == k, juce::dontSendNotification);

    m_gapFillSlider.setEnabled(region != nullptr);

    if (region != nullptr && ! m_gapFillSlider.isMouseButtonDown())
        m_gapFillSlider.setValue(static_cast<double>(region->gapFillSeconds) * 1000.0, juce::dontSendNotification);

    m_gapFillValue.setText(millisecondsText(m_gapFillSlider.getValue()), juce::dontSendNotification);
    m_gapFillValue.setColour(juce::Label::textColourId, region != nullptr ? Theme::Colours::text : Theme::Colours::textFaint);

    m_followButton.setToggleState(m_status.follow, juce::dontSendNotification);
    m_clearButton.setEnabled(count > 0 || m_status.activity != Activity::idle);
    m_undoButton.setEnabled(m_status.canUndo);
}

//==============================================================================
double LearnView::getMismatchSeconds() const
{
    return m_live->getBandSeconds();
}

juce::String LearnView::getStatusText() const
{
    juce::String text;

    for (const auto& run : m_shownRuns)
        text << run.text;

    return text;
}

void LearnView::followLine(float ratio)
{
    if (const auto* region = selectedRegion())
        if (m_learner.setLine(region->id, ratio))
            applyState(m_learner.getStatus(), m_learner.getSnapshot());
}

void LearnView::chooseMethod(learn::Method method)
{
    if (const auto* region = selectedRegion())
    {
        if (m_status.activity == Activity::idle && region->requested == method)
            return;   // what it was learned with already

        m_methodArmed = ! m_learner.relearn(region->id, method);
    }
    else
    {
        m_methodArmed = m_learner.startLearning(method);
    }

    m_armedMethod = method;
    applyState(m_learner.getStatus(), m_learner.getSnapshot());
}

void LearnView::setGapFillFromSlider(bool dragEnded)
{
    const double ms = m_gapFillSlider.getValue();
    m_gapFillValue.setText(millisecondsText(ms), juce::dontSendNotification);

    // While the slider is dragged the curve follows a few times a second, not at every step: each change is a new
    // state for the host to save. Where it is let go always applies.
    const double now = juce::Time::getMillisecondCounterHiRes();

    if (! dragEnded && m_gapFillSlider.isMouseButtonDown() && now - m_lastGapFillMs < c_gapFillDragIntervalMs)
        return;

    m_lastGapFillMs = now;

    // Against what is learned now (the snapshot on show may be a change behind).
    const auto seconds = static_cast<float>(ms / 1000.0);
    const auto current = m_learner.getSnapshot();

    if (const auto* region = current != nullptr ? current->findId(m_selected) : nullptr)
        if (! juce::approximatelyEqual(region->gapFillSeconds, seconds))
            m_learner.setGapFill(region->id, seconds);
}

void LearnView::showRegionMenu()
{
    if (m_snapshot == nullptr || m_snapshot->regions.empty())
        return;

    constexpr int forgetItem = 10000;
    std::vector<std::uint32_t> ids;

    juce::PopupMenu menu;
    menu.setLookAndFeel(&getLookAndFeel());   // a menu without a parent window would use JUCE's default look
    menu.addSectionHeader("LEARNED REGIONS");

    // Sounds learned without a timeline first, newest first; then passages in timeline order.
    std::vector<std::shared_ptr<const learn::Region>> order(m_snapshot->regions.begin(), m_snapshot->regions.end());
    std::stable_sort(order.begin(), order.end(), [](const auto& a, const auto& b)
    {
        if (a->isBySound() != b->isBySound())
            return a->isBySound();

        return a->isBySound() && a->anchor->learnedAt > b->anchor->learnedAt;
    });

    for (const auto& region : order)
    {
        ids.push_back(region->id);
        menu.addItem(static_cast<int>(ids.size()), juce::String(static_cast<int>(ids.size())) + "   "
                         + describeSpan(*region, *m_snapshot) + " (" + describeMethod(region->used) + ")",
                     true, region->id == m_selected);
    }

    menu.addSeparator();
    menu.addItem(forgetItem, "Forget this region", selectedRegion() != nullptr);

    menu.showMenuAsync(SubbertoneLookAndFeel::menuOptionsFor(*m_regionButton, m_regionButton->getWidth()),
                       [safe = juce::Component::SafePointer<LearnView>(this), ids, forget = m_selected](int result)
    {
        if (safe == nullptr || result == 0)
            return;

        if (result == forgetItem)
        {
            safe->m_learner.forgetRegion(forget);   // the region named when the menu opened
            safe->applyState(safe->m_learner.getStatus(), safe->m_learner.getSnapshot());
        }
        else if (result >= 1 && result <= static_cast<int>(ids.size()))
        {
            safe->selectRegion(ids[static_cast<std::size_t>(result - 1)]);
        }
    });
}

//==============================================================================
std::vector<LearnView::Run> LearnView::statusRuns() const
{
    using namespace Theme::Colours;

    std::vector<Run> runs;
    const auto upper = [](learn::Method m) { return describeMethod(m).toUpperCase(); };
    const auto with = m_status.method == learn::Method::Auto ? juce::String() : " WITH " + upper(m_status.method);

    // What LEARN is doing, first.
    switch (m_status.activity)
    {
        case Activity::armed:
            runs.push_back({ m_methodArmed ? "PLAY THE LOOP AGAIN TO LEARN IT WITH " + upper(m_armedMethod)
                                           : juce::String("WAITING FOR PLAYBACK: START THE LOOP"), input });
            break;

        case Activity::capturing:
            runs.push_back({ (m_status.progress >= 0.0f ? "LISTENING TO THE LOOP (" + percentText(m_status.progress) + ")"
                                                        : "LISTENING (" + juce::String(m_status.heardSeconds, 1) + " s)") + with, input });
            break;

        case Activity::analysing:
            runs.push_back({ "WORKING OUT THE PITCH" + with + " (" + percentText(m_status.progress) + ")", input });
            break;

        case Activity::idle:
            break;
    }

    const auto* region = selectedRegion();

    if (region == nullptr)
        return runs;

    const auto separator = [&runs] { if (! runs.empty()) runs.push_back({ c_separator, textFaint }); };
    const auto& quality = region->quality;
    const auto method = region->requested == learn::Method::Auto ? "AUTO: " + upper(region->used) : upper(region->used);

    separator();
    runs.push_back({ method, textDim });

    // The warnings next, before the figures: a line too long for its row is cut at its end (paintStatusLine()), and
    // what it then loses should be a figure, never a warning.
    if (const double live = m_live->getBandSeconds(); live >= 0.05)
    {
        separator();
        runs.push_back({ juce::String(live, 1) + " s NO LONGER MATCHES: TRACKED LIVE", bad });
    }

    if (region->uncertain)
    {
        separator();
        runs.push_back({ "AMBIGUOUS: CHECK THE LINE", output });
    }

    // STEPS: where the line moves by more than a semitone at once, each move counted once (a bass line's note
    // changes; an engine's line glides, so it has few if any).
    for (const auto& item : { "LINE " + describeRatio(region->lineRatio),
                              percentText(quality.voicedShare) + " VOICED",
                              juce::String(quality.jumps) + (quality.jumps == 1 ? " STEP" : " STEPS"),
                              millisecondsText(static_cast<double>(quality.bridgedSeconds) * 1000.0) + " FILLED",
                              "CONF " + juce::String(quality.meanConfidence, 2),
                              "LEARNED AT " + rateText(region->learnedRate),
                              juce::String(region->durationSeconds(), 1) + " s" })
    {
        separator();
        runs.push_back({ item, textDim });
    }

    return runs;
}

void LearnView::paintStatusLine(juce::Graphics& g, juce::Rectangle<float> area) const
{
    const auto font = m_fonts.label(10.0f);
    g.setFont(font);

    for (const auto& run : m_shownRuns)
    {
        const float width = lineWidth(font, run.text);
        g.setColour(run.colour);

        if (width > area.getWidth())
        {
            // The rest does not fit: as much as does, then "...".
            auto text = run.text;

            while (text.isNotEmpty() && lineWidth(font, text.trimEnd() + "...") > area.getWidth())
                text = text.dropLastCharacters(1);

            if (text.trim().isNotEmpty())
                g.drawText(text.trimEnd() + "...", area, juce::Justification::centredLeft, false);

            return;
        }

        g.drawText(run.text, area, juce::Justification::centredLeft, false);
        area.removeFromLeft(width);
    }
}

void LearnView::paint(juce::Graphics& g)
{
    using namespace Theme::Colours;

    const auto bounds = getLocalBounds().toFloat();

    if (auto* lf = dynamic_cast<SubbertoneLookAndFeel*>(&getLookAndFeel()))
    {
        lf->drawPanel(g, bounds, "LEARN", input, static_cast<float>(c_headerHeight));
    }
    else
    {
        g.setColour(panel);
        g.fillRoundedRectangle(bounds, 8.0f);
    }

    // The legend and the status line only when their row is drawn: most repaints in the view are a few pixels of the
    // lane, and the row is text.
    if (g.clipRegionIntersects(m_statusRow))
    {
        auto status = m_statusRow.toFloat().reduced(14.0f, 0.0f);
        const float legend = LearnPlot::paintLegend(g, status, m_fonts);
        paintStatusLine(g, status.withTrimmedRight(legend + 24.0f));
    }
}

void LearnView::resized()
{
    auto bounds = getLocalBounds();
    m_headerRow = bounds.removeFromTop(c_headerHeight);
    m_statusRow = bounds.removeFromBottom(c_statusHeight);
    m_laneArea = bounds.reduced(12, 0).withTrimmedTop(10);
    m_lane->setBounds(m_laneArea);
    m_live->setBounds(m_laneArea);

    // Header: after the dot and title (as SubbertoneLookAndFeel::drawPanel draws them), the region, METHOD and
    // GAP FILL; USE LEARNED, CLEAR, UNDO and close on the right.
    auto row = m_headerRow.reduced(12, c_controlInset);
    const auto caption = [this](const juce::String& text)
    {
        return juce::roundToInt(lineWidth(m_fonts.label(10.5f), text)) + 12;
    };

    row.removeFromLeft(14 + juce::roundToInt(lineWidth(m_fonts.heading(11.0f), "LEARN")) + 22);
    m_regionButton->setBounds(row.removeFromLeft(276));
    row.removeFromLeft(22);
    m_methodLabel.setBounds(row.removeFromLeft(caption(m_methodLabel.getText())));

    constexpr std::array<int, 3> methodWidths { 58, 70, 62 };

    for (std::size_t k = 0; k < m_methodButtons.size(); ++k)
    {
        m_methodButtons[k].setBounds(row.removeFromLeft(methodWidths[k]));
        row.removeFromLeft(4);
    }

    row.removeFromLeft(18);
    m_gapFillLabel.setBounds(row.removeFromLeft(caption(m_gapFillLabel.getText())));
    m_gapFillSlider.setBounds(row.removeFromLeft(150));
    row.removeFromLeft(8);
    m_gapFillValue.setBounds(row.removeFromLeft(64));

    m_closeButton->setBounds(row.removeFromRight(row.getHeight()));
    row.removeFromRight(10);
    m_undoButton.setBounds(row.removeFromRight(64));
    row.removeFromRight(6);
    m_clearButton.setBounds(row.removeFromRight(64));
    row.removeFromRight(16);
    m_followButton.setBounds(row.removeFromRight(118));
}

bool LearnView::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::escapeKey)
    {
        if (onClose)
            onClose();

        return true;
    }

    return false;
}
