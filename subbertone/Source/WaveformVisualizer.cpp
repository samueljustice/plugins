#include "WaveformVisualizer.h"
#include "LearnView.h"
#include "PluginProcessor.h"

#include <cmath>

namespace
{
    namespace learn = subbertone::learn;

    // LINES, at design size (the editor scales everything uniformly). The plot inside the scope: the octave labels to
    // its left, the tags to its right; above it the switch and the readouts, below it the times, then the legend and
    // the level.
    constexpr float c_linesAxisWidth = 96.0f;     // as LEARN's view
    constexpr float c_linesTagColumn = 104.0f;
    constexpr float c_linesTop = 40.0f;
    constexpr float c_linesBottom = 48.0f;

    constexpr double c_linesWholeSeconds = 15.0;  // a passage up to this long shows whole ...
    constexpr double c_linesPageSeconds = 10.0;   // ... a longer one a page this long at a time ...
    constexpr double c_linesPageStep = 8.0;       // ... turned when the playhead is this far into it
    constexpr double c_linesHoldMs = 400.0;       // the lines stay this long after playback in the passage was last seen

    const juce::Identifier c_viewShowLines { "viewShowLines" };
}

//==============================================================================
/** The learned lines of the passage shown: LearnPlot's grid, lines and tags, over the whole scope. Buffered: drawn
    again only when the passage, the page or the size changes. */
class WaveformVisualizer::LinesLane final : public juce::Component
{
public:
    explicit LinesLane(const Theme::Fonts& fonts)
        : m_plot(fonts)
    {
        setInterceptsMouseClicks(false, false);
        setOpaque(false);
        setBufferedToImage(true);
    }

    const LearnPlot& plot() const noexcept { return m_plot; }

    /** The region to show (null: none) and the playhead, which picks the page of a long one. */
    void show(const std::shared_ptr<const learn::Snapshot>& snapshot, const learn::Region* region, double playhead)
    {
        bool changed = false;

        if (region != m_plot.getRegion() || snapshot.get() != m_snapshot)
        {
            // Another region, or this one changed (another line followed, gap fill, analysed again): every Snapshot
            // is new when anything learned changes.
            m_snapshot = snapshot.get();
            m_plot.setRegion(snapshot, region);

            if (region != nullptr)
                m_plot.fitPitch();

            changed = true;
        }

        if (region != nullptr)
        {
            const double start = region->followStartSeconds();
            const double end = std::max(start + 1.0e-3, region->followEndSeconds());
            double from = start, to = end;

            if (end - start > c_linesWholeSeconds)
            {
                const double into = juce::jlimit(0.0, end - start, playhead - start);
                const double page = std::floor(into / c_linesPageStep);
                from = std::min(start + page * c_linesPageStep, end - c_linesPageSeconds);
                to = from + c_linesPageSeconds;
            }

            if (changed || ! juce::exactlyEqual(from, m_plot.getStart()) || ! juce::exactlyEqual(to, m_plot.getEnd()))
            {
                m_plot.setTimeRange(from, to);
                changed = true;
            }
        }

        if (changed)
            rebuild();
    }

    void resized() override
    {
        rebuild();
    }

    void paint(juce::Graphics& g) override
    {
        if (m_plot.getRegion() == nullptr)
            return;

        m_plot.paintGrid(g, c_linesAxisWidth);
        m_plot.paintLines(g, -1);
        m_plot.paintTags(g, -1);
    }

private:
    void rebuild()
    {
        auto area = getLocalBounds().toFloat();
        area.removeFromLeft(c_linesAxisWidth);
        area.removeFromRight(c_linesTagColumn);
        area.removeFromTop(c_linesTop);
        area.removeFromBottom(c_linesBottom);
        m_plot.setArea(area);
        m_plot.rebuild();
        repaint();
    }

    LearnPlot m_plot;
    const learn::Snapshot* m_snapshot = nullptr;   // the one shown (compared only)
};

//==============================================================================
WaveformVisualizer::WaveformVisualizer(SubbertoneAudioProcessor& audioProcessor)
    : m_audioProcessor(audioProcessor)
{
    m_logo = std::make_unique<LogoOutline>(BinaryData::sjlogo_svg, static_cast<size_t>(BinaryData::sjlogo_svgSize));

    // Restore the trace toggles saved with the session.
    m_showInput = m_audioProcessor.getViewOption("viewShowInput", true);
    m_showHarmonicResidual = m_audioProcessor.getViewOption("viewShowHarmonics", true);
    m_showOutput = m_audioProcessor.getViewOption("viewShowOutput", true);

    // Don't make component opaque so paint() is called for text overlay
    setOpaque(false);

    // Enable mouse clicks (on the scope's rows, and on the LINES switch)
    setInterceptsMouseClicks(true, true);

    // LINES: hidden until something is learned; its lines are drawn only while they show.
    m_linesOn = m_audioProcessor.getViewOption(c_viewShowLines, false);
    m_linesButton.setButtonText("LINES");
    m_linesButton.setTitle("Lines");
    m_linesButton.setClickingTogglesState(true);
    m_linesButton.setToggleState(m_linesOn, juce::dontSendNotification);
    m_linesButton.setColour(juce::TextButton::buttonOnColourId, Theme::Colours::input.withAlpha(0.28f));
    m_linesButton.setColour(juce::TextButton::textColourOnId, Theme::Colours::text);
    m_linesButton.setTooltip("Show what LEARN learned in place of the traces, while the playhead is in a learned passage "
                             "or a learned sound plays: the line the sub follows, the sub, the other lines found with "
                             "their ratios, what the live tracker hears, and in red where the audio no longer matches.");
    m_linesButton.onClick = [this]
    {
        m_audioProcessor.setViewOption(c_viewShowLines, m_linesButton.getToggleState());
        setLinesOn(m_linesButton.getToggleState());
    };
    addChildComponent(m_linesButton);

    m_linesLane = std::make_unique<LinesLane>(*m_fonts);
    addChildComponent(*m_linesLane);
    m_linesLive = std::make_unique<LearnLiveLayer>(m_linesLane->plot());
    addChildComponent(*m_linesLive);
    
    // Initialize history buffers
    m_inputHistory.resize(c_historySize);
    m_outputHistory.resize(c_historySize);
    m_harmonicResidualHistory.resize(c_historySize);
    
    for (int i = 0; i < c_historySize; ++i)
    {
        m_inputHistory[i].resize(512, 0.0f);
        m_outputHistory[i].resize(512, 0.0f);
        m_harmonicResidualHistory[i].resize(512, 0.0f);
    }

    m_inputBuffer.resize(2048, 0.0f);
    m_outputBuffer.resize(2048, 0.0f);
    m_harmonicResidualBuffer.resize(2048, 0.0f);
    
    m_openGLContext.setRenderer(this);
    m_openGLContext.attachTo(*this);
    m_openGLContext.setContinuousRepainting(true);
    
    startTimerHz(60); // 60 FPS update
}

WaveformVisualizer::~WaveformVisualizer()
{
    stopTimer();
    m_openGLContext.detach();
    m_linesLive.reset();   // it draws the lane's plot
    m_linesLane.reset();
}

void WaveformVisualizer::resized()
{
    const float labelWidth = juce::GlyphArrangement::getStringWidth(m_fonts->label(10.0f), "LINES");
    m_linesButton.setBounds(14, 10, juce::roundToInt(labelWidth) + 22, 20);
    m_linesLane->setBounds(getLocalBounds());
    m_linesLive->setBounds(getLocalBounds());
}

//==============================================================================
// LINES
//==============================================================================
void WaveformVisualizer::updateLines(const learn::Status& status, const std::shared_ptr<const learn::Snapshot>& snapshot,
                                     const std::vector<learn::TrailPoint>& trail)
{
    using Timeline = learn::LearnAudio::TimelineState;

    const bool learned = snapshot != nullptr && ! snapshot->regions.empty();
    m_linesButton.setVisible(learned);

    // The region to show: the one the playhead plays in, while it moves there, and for a moment after (a loop's wrap, a
    // host's long blocks); none once playback stops or leaves it.
    const double now = juce::Time::getMillisecondCounterHiRes();
    const bool moved = status.playheadKnown && (! m_lastPlayheadKnown || ! juce::exactlyEqual(status.playheadSeconds, m_lastPlayhead));
    m_lastPlayheadKnown = status.playheadKnown;
    m_lastPlayhead = status.playheadSeconds;

    const learn::Region* region = nullptr;

    if (m_linesOn && learned)
    {
        if (moved && status.timeline == Timeline::playing && status.regionHere != 0 && snapshot->findId(status.regionHere) != nullptr)
        {
            m_linesRegion = status.regionHere;
            m_linesSeenMs = now;
        }

        if (m_linesRegion != 0 && now - m_linesSeenMs < c_linesHoldMs)
            region = snapshot->findId(m_linesRegion);
    }

    if (region == nullptr)
    {
        m_linesRegion = 0;
        setLinesVisible(false);
        return;
    }

    const auto* shownBefore = m_linesLane->plot().getRegion();
    m_linesLane->show(snapshot, region, status.playheadSeconds);

    if (region != shownBefore)
    {
        m_linesTitle = LearnView::describeSpan(*region, *snapshot);
        repaint(m_linesButton.getBounds().withWidth(getWidth() / 2));   // the title beside the switch
    }

    setLinesVisible(true);

    LearnLiveLayer::collect(m_linesLane->plot(), trail, status, m_linesDots, m_linesBands);
    m_linesLive->set(m_linesDots, m_linesBands, status.playheadKnown, status.playheadSeconds, status.timeline == Timeline::playing);
}

juce::Range<double> WaveformVisualizer::getLinesSpan() const
{
    const auto& plot = m_linesLane->plot();
    return plot.getRegion() != nullptr ? juce::Range<double>(plot.getStart(), plot.getEnd()) : juce::Range<double>();
}

double WaveformVisualizer::getLinesMismatchSeconds() const
{
    return m_linesLive->getBandSeconds();
}

void WaveformVisualizer::setLinesOn(bool on)
{
    if (on == m_linesOn)
        return;

    m_linesOn = on;
    m_linesButton.setToggleState(on, juce::dontSendNotification);

    // Off: the traces at once. On: the lines from the next update, if the playhead is in a learned passage.
    if (! on)
    {
        m_linesRegion = 0;
        setLinesVisible(false);
    }
}

void WaveformVisualizer::setLinesVisible(bool visible)
{
    if (visible == m_linesVisible)
        return;

    m_linesVisible = visible;
    m_linesShowing.store(visible, std::memory_order_relaxed);
    m_linesLane->setVisible(visible);
    m_linesLive->setVisible(visible);
    m_readoutKey = -1;

    if (! visible)
    {
        // Let go of the region: what it holds is kept alive by the plot until another is shown.
        m_linesLane->show(nullptr, nullptr, 0.0);
        m_linesLive->set({}, {}, false, 0.0, false);
    }

    repaint();
}

juce::Rectangle<int> WaveformVisualizer::readoutArea() const
{
    // The pitch readouts and, before them, where the pitch comes from (see paint()).
    const auto row = getLocalBounds().reduced(14, 12).removeFromTop(18);
    return row.withLeft(row.getRight() - 420);
}

juce::Rectangle<int> WaveformVisualizer::levelArea() const
{
    const auto row = getLocalBounds().reduced(14, 10).removeFromBottom(16);
    return row.withLeft(row.getRight() - 160);
}

void WaveformVisualizer::repaintReadoutsIfChanged()
{
    // What the readouts show: the pitch to a tenth of a hertz, LEARNED or LIVE, and the segments lit.
    const float fundamental = m_audioProcessor.getCurrentFundamental();
    // Both pitches as drawn: the SUB's tenth can change within one tenth of the input's (40.06 and 40.12 Hz both read
    // IN 40.1, but SUB 20.0 and 20.1).
    const auto tenths = fundamental > 0.0f ? static_cast<juce::int64>(std::llround(fundamental * 10.0f)) : 0;
    const auto subTenths = fundamental > 0.0f ? static_cast<juce::int64>(std::llround(fundamental * 5.0f)) : 0;
    const int lit = juce::roundToInt(juce::jlimit(0.0f, 1.0f, m_audioProcessor.getPitchConfidence()) * 5.0f);
    const juce::int64 key = ((tenths * 65536 + subTenths) * 2 + (m_audioProcessor.isPitchLearned() ? 1 : 0)) * 8 + lit;

    if (key != m_readoutKey)
    {
        m_readoutKey = key;
        repaint(readoutArea());
    }
}

void WaveformVisualizer::setFrameGlow(juce::Colour colour)
{
    const auto argb = colour.getARGB();

    // While the lines show, nothing repaints the whole scope every frame: the frame is repainted when its glow changes.
    if (m_frameGlow.exchange(argb, std::memory_order_relaxed) != argb && m_linesVisible)
        repaintFrame();
}

void WaveformVisualizer::repaintFrame()
{
    constexpr int width = 8;   // as the glow (paint())
    const auto b = getLocalBounds();
    repaint(b.withHeight(width));
    repaint(b.withTrimmedTop(b.getHeight() - width));
    repaint(b.withWidth(width));
    repaint(b.withTrimmedLeft(b.getWidth() - width));
}

void WaveformVisualizer::drawLegendRow(juce::Graphics& g, int centreY, const juce::String& name, juce::Colour colour, bool on)
{
    const auto chip = juce::Rectangle<float>(14.0f, static_cast<float>(centreY) - 9.0f, 112.0f, 18.0f);
    const float alpha = on ? 1.0f : 0.35f;

    g.setColour(Theme::Colours::scope.withAlpha(0.65f));
    g.fillRoundedRectangle(chip, 9.0f);

    g.setColour(colour.withAlpha(alpha));
    g.fillEllipse(juce::Rectangle<float>(7.0f, 7.0f).withCentre({ chip.getX() + 11.0f, chip.getCentreY() }));

    g.setFont(m_fonts->label(10.5f));
    g.setColour(Theme::Colours::text.withAlpha(on ? 0.9f : 0.35f));
    g.drawText(name, chip.withTrimmedLeft(22.0f), juce::Justification::centredLeft, false);
}

void WaveformVisualizer::paint(juce::Graphics& g)
{
    using namespace Theme::Colours;

    const auto bounds = getLocalBounds();

    if (m_linesVisible)
    {
        // The learned lines in place of the traces (the OpenGL view draws none meanwhile): on the scope's own black,
        // with the passage named beside the switch.
        g.fillAll(m_bgColor);

        if (const auto title = m_linesButton.getBounds().withX(m_linesButton.getRight() + 12).withWidth(getWidth() / 2);
            g.clipRegionIntersects(title))
        {
            g.setFont(m_fonts->label(10.5f));
            g.setColour(textDim);
            g.drawText(m_linesTitle, title, juce::Justification::centredLeft, true);
        }
    }
    else
    {
        if (!m_openGLContext.isAttached())
        {
            g.fillAll(m_bgColor);
            g.setColour(textDim);
            g.setFont(m_fonts->body(12.0f));
            g.drawText("OpenGL not available", bounds, juce::Justification::centred);
        }

        // Legend rows double as the click-to-toggle zones (top / middle / bottom thirds).
        const int third = getHeight() / 3;
        drawLegendRow(g, third / 2,             "INPUT",     m_inputColor,            m_showInput);
        drawLegendRow(g, third + third / 2,     "HARMONICS", m_harmonicResidualColor, m_showHarmonicResidual);
        drawLegendRow(g, 2 * third + third / 2, "SUB OUT",   m_outputColor,           m_showOutput);
    }

    // While the lines show, most repaints are a few pixels of them: text is laid out before it is clipped, so what
    // isn't being repainted is left out.
    const auto due = [this, &g](juce::Rectangle<int> area) { return ! m_linesVisible || g.clipRegionIntersects(area); };

    // Readouts, top right
    const float fundamental = m_audioProcessor.getCurrentFundamental();
    auto readout = bounds.reduced(14, 12).removeFromTop(18);

    g.setFont(m_fonts->body(12.5f));

    if (! due(readoutArea()))
    {
        // (Not being repainted.)
    }
    else if (fundamental > 0.0f)
    {
        const auto subText = "SUB " + juce::String(fundamental * 0.5f, 1) + " Hz";
        const auto f0Text  = "IN " + juce::String(fundamental, 1) + " Hz";

        g.setColour(m_outputColor);
        g.drawText(subText, readout.removeFromRight(120), juce::Justification::centredRight, false);
        g.setColour(m_inputColor);
        const auto inBox = readout.removeFromRight(118);
        g.drawText(f0Text, inBox, juce::Justification::centredRight, false);

        // Where that pitch comes from, just before IN: placed for the widest reading, so it stays put as IN changes.
        const float inLeft = static_cast<float>(inBox.getRight()) - juce::GlyphArrangement::getStringWidth(m_fonts->body(12.5f), "IN 999.9 Hz");
        drawPitchSource(g, inLeft - 12.0f, static_cast<float>(inBox.getCentreY()));
    }
    else
    {
        g.setColour(textFaint);
        g.drawText("NO PITCH", readout.removeFromRight(120), juce::Justification::centredRight, false);
    }

    // Level, bottom right
    if (due(levelArea()))
    {
        g.setFont(m_fonts->body(11.5f));
        g.setColour(m_signalAboveThreshold ? good : textFaint);
        g.drawText(m_signalText, bounds.reduced(14, 10).removeFromBottom(16), juce::Justification::centredRight, false);
    }

    if (m_linesVisible)
    {
        // What each mark is, left of the level.
        const auto legend = bounds.reduced(14, 10).removeFromBottom(16).withTrimmedRight(170);

        if (g.clipRegionIntersects(legend))
            LearnPlot::paintLegend(g, legend.toFloat(), *m_fonts);
    }
    else
    {
        g.setColour(textFaint.withAlpha(0.7f));
        g.setFont(m_fonts->label(9.5f));
        g.drawText("CLICK A ROW TO TOGGLE", bounds.reduced(14, 10).removeFromBottom(16), juce::Justification::centred, false);
    }

    // Frame
    g.setColour(outlineSoft);
    g.drawRect(bounds, 1);

    // LEARN's glow on the frame, fading inwards, clear of the legend and the readouts (they start 10 px in). Painted
    // here because nothing the editor paints over the OpenGL view would show; this overlay is drawn every frame anyway.
    if (const auto glow = juce::Colour(m_frameGlow.load(std::memory_order_relaxed)); glow.getAlpha() > 0)
    {
        constexpr int width = 8;

        for (int i = 0; i < width; ++i)
        {
            const float d = (static_cast<float>(i) + 0.5f) / static_cast<float>(width);
            g.setColour(glow.withMultipliedAlpha((1.0f - d) * (1.0f - d)));
            g.drawRect(bounds.reduced(i), 1);
        }
    }
}

void WaveformVisualizer::drawPitchSource(juce::Graphics& g, float right, float centreY)
{
    using namespace Theme::Colours;

    // LEARNED (the sub follows a curve LEARN worked out) or LIVE (the tracker), and a five-segment meter of how sure
    // that source is: the curve's confidence there, or the tracker's.
    const bool learned = m_audioProcessor.isPitchLearned();
    const float confidence = juce::jlimit(0.0f, 1.0f, m_audioProcessor.getPitchConfidence());
    const auto accent = learned ? input : textDim;

    constexpr int segments = 5;
    constexpr float width = 4.0f, height = 9.0f, gap = 2.0f;
    const int lit = juce::roundToInt(confidence * static_cast<float>(segments));
    const float left = right - static_cast<float>(segments) * width - static_cast<float>(segments - 1) * gap;

    for (int i = 0; i < segments; ++i)
    {
        g.setColour(i < lit ? accent : outline);
        g.fillRoundedRectangle(juce::Rectangle<float>(left + static_cast<float>(i) * (width + gap), centreY - 0.5f * height, width, height), 1.0f);
    }

    g.setFont(m_fonts->label(10.0f));
    g.setColour(accent);
    g.drawText(learned ? "LEARNED" : "LIVE", juce::Rectangle<float>(left - 90.0f, centreY - 9.0f, 82.0f, 18.0f),
               juce::Justification::centredRight, false);
}

void WaveformVisualizer::visibilityChanged()
{
    if (isVisible())
        startTimerHz(60);
    else
        stopTimer();
}

void WaveformVisualizer::updateIdleState()
{
    // "Quiet" = nothing tracked and the input below about -50 dBFS. After 1.5 s of
    // quiet, fade the logo in slowly; fade it out quickly the moment sound returns.
    const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const bool quiet = m_audioProcessor.getCurrentFundamental() <= 0.0f
                    && m_audioProcessor.getCurrentSignalLevel() < 0.003f;

    if (!quiet)
        m_quietSinceSeconds = -1.0;
    else if (m_quietSinceSeconds < 0.0)
        m_quietSinceSeconds = now;

    const bool idle = quiet && (now - m_quietSinceSeconds) > 1.5;
    float opacity = m_logoOpacity.load();

    if (idle)
    {
        if (opacity <= 0.0f)
            m_logoStartSeconds = now; // restart the sketch each time we go idle
        opacity = std::min(1.0f, opacity + 1.0f / (60.0f * 0.9f));
    }
    else
    {
        opacity = std::max(0.0f, opacity - 1.0f / (60.0f * 0.15f));
    }

    m_logoOpacity = opacity;
}

void WaveformVisualizer::timerCallback()
{
    updateIdleState();

    // Follow the saved view options, so a host state recall updates an open editor.
    m_showInput = m_audioProcessor.getViewOption("viewShowInput", true);
    m_showHarmonicResidual = m_audioProcessor.getViewOption("viewShowHarmonics", true);
    m_showOutput = m_audioProcessor.getViewOption("viewShowOutput", true);
    setLinesOn(m_audioProcessor.getViewOption(c_viewShowLines, false));

    // Update waveform history
    m_audioProcessor.getInputWaveform(m_inputBuffer);
    m_audioProcessor.getOutputWaveform(m_outputBuffer);
    m_audioProcessor.getHarmonicResidualWaveform(m_harmonicResidualBuffer);
    
    // Downsample to 512 points for performance
    const int targetSize = 512;
    m_inputHistory[m_historyWritePos].resize(targetSize);
    m_outputHistory[m_historyWritePos].resize(targetSize);
    m_harmonicResidualHistory[m_historyWritePos].resize(targetSize);
    
    if (!m_inputBuffer.empty())
    {
        const float ratio = m_inputBuffer.size() / float(targetSize);
        for (int i = 0; i < targetSize; ++i)
        {
            const int idx = static_cast<int>(i * ratio);
            m_inputHistory[m_historyWritePos][i] = m_inputBuffer[idx] * 2.0f; // Scale up for visibility
        }
    }
    else
    {
        // Clear if no input
        for (int i = 0; i < targetSize; ++i)
        {
            m_inputHistory[m_historyWritePos][i] = 0.0f;
        }
    }
    
    if (!m_outputBuffer.empty())
    {
        const float ratio = m_outputBuffer.size() / float(targetSize);
        for (int i = 0; i < targetSize; ++i)
        {
            const int idx = static_cast<int>(i * ratio);
            m_outputHistory[m_historyWritePos][i] = m_outputBuffer[idx] * 2.0f; // Scale up for visibility
        }
    }
    else
    {
        // Clear if no output
        for (int i = 0; i < targetSize; ++i)
        {
            m_outputHistory[m_historyWritePos][i] = 0.0f;
        }
    }
    
    if (!m_harmonicResidualBuffer.empty())
    {
        const float ratio = m_harmonicResidualBuffer.size() / float(targetSize);

        for (int i = 0; i < targetSize; ++i)
        {
            const int idx = static_cast<int>(i * ratio);
            m_harmonicResidualHistory[m_historyWritePos][i] = m_harmonicResidualBuffer[idx] * 2.0f; // Scale up for visibility
        }
    }
    else
    {
        // Clear if no harmonic residual
        for (int i = 0; i < targetSize; ++i)
        {
            m_harmonicResidualHistory[m_historyWritePos][i] = 0.0f;
        }
    }
    
    // Update animation
    m_timeValue += 0.002f; // Slowed down by 10x
    
    // Signal-based rotation
    float signalEnergy = 0.0f;

    if (!m_inputHistory.empty() && !m_inputHistory[m_historyWritePos].empty())
    {
        // Calculate RMS energy of current input
        for (float sample : m_inputHistory[m_historyWritePos])
        {
            signalEnergy += sample * sample;
        }
        signalEnergy = std::sqrt(signalEnergy / m_inputHistory[m_historyWritePos].size());
    }

    m_historyWritePos = (m_historyWritePos + 1) % c_historySize;
    
    // Oscillate between -20 and +20 degrees based on time and signal
    // Convert degrees to radians: 20 degrees = 0.349 radians
    const float oscillationY = std::sin(m_timeValue * 0.8f) * 0.349f; // Gentle oscillation
    const float signalModulationY = signalEnergy * 0.2f * std::sin(m_timeValue * 2.0f); // Signal adds variation
    
    m_targetRotationY = oscillationY + signalModulationY;
    m_targetRotationY = std::clamp(m_targetRotationY, -0.349f, 0.349f); // Clamp to +/-20 degrees
    
    // Add X-axis rotation too
    const float oscillationX = std::sin(m_timeValue * 0.6f + 1.57f) * 0.349f; // Different phase for variety
    const float signalModulationX = signalEnergy * 0.15f * std::sin(m_timeValue * 1.5f + 0.785f);
    
    float targetRotationX = 0.5f + oscillationX + signalModulationX; // Base angle + oscillation
    targetRotationX = std::clamp(targetRotationX, 0.15f, 0.85f); // Keep some perspective
    
    // Smooth the rotation changes
    m_rotationY = m_rotationY * 0.9f + m_targetRotationY * 0.1f; // Smooth interpolation
    m_rotationX = m_rotationX * 0.9f + targetRotationX * 0.1f;
    
    // Also vary the camera distance slightly based on signal
    m_targetCameraZ = -8.0f - signalEnergy * 2.0f;
    m_cameraZ = m_cameraZ * 0.95f + m_targetCameraZ * 0.05f;
    
    // Trigger OpenGL repaint
    m_openGLContext.triggerRepaint();

    // Also trigger normal repaint for text overlay. While the lines show, only the readouts, when they change: the
    // lines move with the editor's updates (updateLines()), and only where they move.
    if (m_linesVisible)
        repaintReadoutsIfChanged();
    else
        repaint();
}

void WaveformVisualizer::mouseDown(const juce::MouseEvent& event)
{
    // The rows' traces are not on show while the lines are.
    if (m_linesVisible)
        return;

    // Get click position relative to component
    const int clickY = event.y;
    const int height = getHeight();
    
    // Three zones: top third input, middle harmonics, bottom sub output.
    if (clickY < height / 3)
    {
        m_showInput = !m_showInput;
        m_audioProcessor.setViewOption("viewShowInput", m_showInput);
    }
    else if (clickY < 2 * height / 3)
    {
        m_showHarmonicResidual = !m_showHarmonicResidual;
        m_audioProcessor.setViewOption("viewShowHarmonics", m_showHarmonicResidual);
    }
    else
    {
        m_showOutput = !m_showOutput;
        m_audioProcessor.setViewOption("viewShowOutput", m_showOutput);
    }

    repaint();
}

void WaveformVisualizer::setSignalText(const juce::String& text, bool aboveThreshold)
{
    // While the lines show, only the level's own corner, and only when it changes (see timerCallback()).
    if (m_linesVisible)
    {
        if (text != m_signalText || aboveThreshold != m_signalAboveThreshold)
        {
            m_signalText = text;
            m_signalAboveThreshold = aboveThreshold;
            repaint(levelArea());
        }

        return;
    }

    m_signalText = text;
    m_signalAboveThreshold = aboveThreshold;
    repaint();
}

void WaveformVisualizer::newOpenGLContextCreated()
{
}

void WaveformVisualizer::renderOpenGL()
{
    using namespace juce::gl;
    
    const float desktopScale = static_cast<float>(m_openGLContext.getRenderingScale());
    glViewport(0, 0, 
               juce::roundToInt(desktopScale * getWidth()),
               juce::roundToInt(desktopScale * getHeight()));
    
    // Clear with deep blue-black
    glClearColor(m_bgColor.getFloatRed(), m_bgColor.getFloatGreen(), 
                 m_bgColor.getFloatBlue(), m_bgColor.getFloatAlpha());
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    
    // Additive blending gives the trails a soft glow where they overlap.
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_LINE_SMOOTH);
    glHint(GL_LINE_SMOOTH_HINT, GL_NICEST);
    
    // While the learned lines show, the overlay covers the scope: nothing to draw under it.
    if (m_linesShowing.load(std::memory_order_relaxed))
        return;

    const float logoOpacity = m_logoOpacity.load();
    m_traceAlpha = 1.0f - logoOpacity;

    // Draw perspective grid
    drawPerspectiveGrid();
    
    // Draw waveforms with trails
    if (m_showInput)
        drawWaveform3D(m_inputHistory, m_inputColor, 0.5f, true);

    if (m_showHarmonicResidual)
        drawWaveform3D(m_harmonicResidualHistory, m_harmonicResidualColor, 0.0f, false);

    if (m_showOutput)
        drawWaveform3D(m_outputHistory, m_outputColor, -0.5f, false);

    if (m_logo != nullptr && m_logo->isLoaded() && logoOpacity > 0.001f)
    {
        const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        m_logo->render(static_cast<float>(now - m_logoStartSeconds.load()), logoOpacity,
                       static_cast<float>(getWidth()) / static_cast<float>(std::max(1, getHeight())));
    }
}

void WaveformVisualizer::openGLContextClosing()
{
}

void WaveformVisualizer::drawPerspectiveGrid()
{
    using namespace juce::gl;

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-1.0, 1.0, -1.0, 1.0, 1.0, 100.0);
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, -5.0f);
    glRotatef(m_rotationX * 57.3f, 1.0f, 0.0f, 0.0f);
    glRotatef(m_rotationY * 57.3f, 0.0f, 1.0f, 0.0f);
    glRotatef(10.0f, 0.0f, 0.0f, 1.0f); // Slight tilt for style
    
    // Floor grid that fades into the distance.
    const float r = m_gridColor.getFloatRed(), gr = m_gridColor.getFloatGreen(), b = m_gridColor.getFloatBlue();

    glLineWidth(1.0f);
    glBegin(GL_LINES);
    for (int i = -20; i <= 20; ++i)
    {
        // Lines running into the screen: bright near, faded far.
        glColor4f(r, gr, b, 0.9f);
        glVertex3f(i * 0.8f, -1.0f, 0.0f);
        glColor4f(r, gr, b, 0.0f);
        glVertex3f(i * 0.8f, -1.0f, -10.0f);

        // Cross lines: alpha by depth.
        const float depth = (i + 20) / 40.0f; // 0 far .. 1 near
        glColor4f(r, gr, b, 0.9f * depth);
        glVertex3f(-16.0f, -1.0f, i * 0.25f - 5.0f);
        glVertex3f(16.0f, -1.0f, i * 0.25f - 5.0f);
    }
    glEnd();
}

void WaveformVisualizer::drawWaveform3D(const std::vector<std::vector<float>>& history, const juce::Colour& color, float yOffset, bool isInput)
{
    using namespace juce::gl;
    
    juce::ignoreUnused(isInput);

    if (history.empty())
        return;
    
    // Use immediate mode for 3D drawing
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glFrustum(-1.0, 1.0, -1.0, 1.0, 1.0, 100.0);
    
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, 0.0f, m_cameraZ);
    glRotatef(m_rotationX * 57.3f, 1.0f, 0.0f, 0.0f);
    glRotatef(m_rotationY * 57.3f, 0.0f, 1.0f, 0.0f);
    glRotatef(10.0f, 0.0f, 0.0f, 1.0f); // Slight tilt for style
    
    // Draw waveform trails
    for (int h = 0; h < c_historySize; ++h)
    {
        const int histIdx = (m_historyWritePos - h - 1 + c_historySize) % c_historySize;

        const std::vector<float>& waveform = history[histIdx];
        
        if (waveform.empty() || waveform.size() < 2)
            continue;
        
        const float age = static_cast<float>(h) / c_historySize;
        const float intensity = (1.0f - age) * (1.0f - age);
        const float zPos = -static_cast<float>(h) * 0.3f;

        const auto strip = [&]
        {
            glBegin(GL_LINE_STRIP);
            for (size_t i = 0; i < waveform.size(); ++i)
            {
                const float x = (i / float(waveform.size() - 1)) * 16.0f - 8.0f;
                const float y = waveform[i] * 2.0f + yOffset;
                glVertex3f(x, y, zPos);
            }
            glEnd();
        };

        if (h == 0)
        {
            // Wide, faint halo under the newest trace.
            glColor4f(color.getFloatRed(), color.getFloatGreen(), color.getFloatBlue(), 0.12f * m_traceAlpha);
            glLineWidth(9.0f);
            strip();
            glColor4f(color.getFloatRed(), color.getFloatGreen(), color.getFloatBlue(), 0.25f * m_traceAlpha);
            glLineWidth(4.5f);
            strip();
        }

        glColor4f(color.getFloatRed(), color.getFloatGreen(), color.getFloatBlue(), (h == 0 ? 1.0f : 0.45f) * intensity * m_traceAlpha);
        glLineWidth(h == 0 ? 2.0f : std::max(1.0f, 1.8f - h * 0.05f));
        strip();
    }
}
