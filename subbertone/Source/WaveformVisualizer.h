#pragma once

#include <JuceHeader.h>
#include "LearnLines.h"
#include "LearnWorker.h"
#include "Theme.h"

#include "LogoOutline.h"

#include <atomic>
#include <cstdint>
#include <memory>
#include <vector>

class SubbertoneAudioProcessor;

/**
 * The scope: the input, the harmonics and the sub output in 3D (OpenGL), with its readouts drawn over them.
 *
 * LINES: once something is learned, a switch at the top left. On, while the playhead is in a learned passage (or a
 * learned sound plays), the scope shows that passage's learned lines in place of the traces, drawn as LEARN's view
 * draws them (LearnPlot, LearnLiveLayer): the line the sub follows and the sub, the other lines found with their
 * ratios, what the live tracker hears, the playhead and where the audio no longer matches. A passage up to 15 s long
 * shows whole; a longer one a page of 10 s at a time, turned as the playhead nears its end. Elsewhere, and with
 * nothing learned, the traces show as before. Display only; the switch is saved with the session (old sessions: off).
 *
 * Everything is painted over the OpenGL view through its context, so a repaint here never reaches the editor's
 * window. While the lines show, only what changes is repainted: the readouts when they change, and the playhead and
 * the newest dots (LearnLiveLayer); the lines themselves are buffered and drawn again only when the page turns.
 */
class WaveformVisualizer : public juce::Component, public juce::Timer, public juce::OpenGLRenderer
{
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaveformVisualizer)

public:
    explicit WaveformVisualizer(SubbertoneAudioProcessor& audioProcessor);
    ~WaveformVisualizer() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

    /** LEARN's status, what is learned and (while LINES may show) the live tracker's trail, from the editor 20 times a
        second while LEARN's view is closed. */
    void updateLines(const subbertone::learn::Status& status, const std::shared_ptr<const subbertone::learn::Snapshot>& snapshot,
                     const std::vector<subbertone::learn::TrailPoint>& trail);

    /** Whether the editor needs to read the trail for updateLines(): LINES is on and something is learned. */
    bool wantsLearnTrail() const noexcept { return m_linesOn && m_linesButton.isVisible(); }

    /** The learned lines show now in place of the traces (for tests). */
    bool areLinesShowing() const noexcept { return m_linesVisible; }

    /** The LINES switch (for tests). */
    juce::Button& getLinesButton() noexcept { return m_linesButton; }

    /** For tests: the region the lines show (0: none), the span shown in its seconds, how much of it is marked as no
        longer matching (seconds), and the live tracker's dots on show. */
    std::uint32_t getLinesRegion() const noexcept { return m_linesVisible ? m_linesRegion : 0u; }
    juce::Range<double> getLinesSpan() const;
    double getLinesMismatchSeconds() const;
    int getLinesDotCount() const noexcept { return static_cast<int>(m_linesDots.size()); }

    /** Hidden (LEARN's view shows in its place), it stops animating; its OpenGL context is let go meanwhile. */
    void visibilityChanged() override;

    void mouseDown(const juce::MouseEvent& event) override;
    
    // OpenGL callbacks
    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
    
    void setSignalText(const juce::String& text, bool aboveThreshold);

    /** The editor's LEARN glow, on the scope's own frame (transparent: the plain frame). Nothing the editor paints
        over the OpenGL view would show, so the scope paints it itself. */
    void setFrameGlow(juce::Colour colour);

    // Visibility toggles
    // Read by the OpenGL thread, written on the message thread; persisted in the plugin state.
    std::atomic<bool> m_showInput { true };
    std::atomic<bool> m_showOutput { true };
    std::atomic<bool> m_showHarmonicResidual { true };
    
private:
    class LinesLane;

    void drawWaveform3D(const std::vector<std::vector<float>>& history, const juce::Colour& color, float yOffset, bool isInput);
    void drawPerspectiveGrid();
    void drawLegendRow(juce::Graphics& g, int centreY, const juce::String& name, juce::Colour colour, bool on);
    void drawPitchSource(juce::Graphics& g, float right, float centreY);
    void updateIdleState();

    // LINES
    void setLinesOn(bool on);
    void setLinesVisible(bool visible);
    juce::Rectangle<int> readoutArea() const;
    juce::Rectangle<int> levelArea() const;
    void repaintReadoutsIfChanged();
    void repaintFrame();

    juce::TextButton m_linesButton;
    std::unique_ptr<LinesLane> m_linesLane;
    std::unique_ptr<LearnLiveLayer> m_linesLive;
    bool m_linesOn = false;                    // the switch
    bool m_linesVisible = false;               // the lines show now (message thread) ...
    std::atomic<bool> m_linesShowing { false }; // ... as the OpenGL thread reads it: it draws no traces meanwhile
    std::uint32_t m_linesRegion = 0;           // the region shown, or last played (0: none)
    double m_linesSeenMs = 0.0;                // when playback was last seen in it
    double m_lastPlayhead = 0.0;
    bool m_lastPlayheadKnown = false;
    juce::String m_linesTitle;                 // the passage shown, beside the switch
    std::vector<LearnLiveLayer::Dot> m_linesDots;
    std::vector<LearnLiveLayer::Band> m_linesBands;
    juce::int64 m_readoutKey = -1;             // what the readouts showed when last painted (lines showing)

    // Idle screen: after a moment of silence the traces fade out and the Sweet
    // Justice logo is sketched in. Opacity is written on the message thread and
    // read by the GL thread.
    std::unique_ptr<LogoOutline> m_logo;
    std::atomic<float> m_logoOpacity { 0.0f };
    std::atomic<double> m_logoStartSeconds { 0.0 };
    double m_quietSinceSeconds = -1.0;
    float m_traceAlpha = 1.0f; // GL thread only

    SubbertoneAudioProcessor& m_audioProcessor;
    juce::OpenGLContext m_openGLContext;
    
    // Waveform data with history for trails
    static constexpr int c_historySize = 32;

    int m_historyWritePos = 0;

    std::vector<std::vector<float>> m_inputHistory;
    std::vector<std::vector<float>> m_outputHistory;
    std::vector<std::vector<float>> m_harmonicResidualHistory;

    std::vector<float> m_inputBuffer;
    std::vector<float> m_outputBuffer;
    std::vector<float> m_harmonicResidualBuffer;
    
    juce::SharedResourcePointer<Theme::Fonts> m_fonts;

    const juce::Colour m_bgColor { Theme::Colours::scope };
    const juce::Colour m_gridColor { Theme::Colours::grid };
    const juce::Colour m_inputColor { Theme::Colours::input };
    const juce::Colour m_outputColor { Theme::Colours::output };
    const juce::Colour m_harmonicResidualColor { Theme::Colours::harmonics };

    juce::String m_signalText { "IN  -inf dB" };

    bool m_signalAboveThreshold = false;
    std::atomic<juce::uint32> m_frameGlow { 0 };   // ARGB; set on the message thread, painted with the GL frame
    
    // Animation
    float m_timeValue = 0.0f;
    float m_cameraZ = -8.0f;
    float m_rotationX = 0.5f;  // More dramatic angle
    float m_rotationY = 0.0f;
    float m_targetRotationY = 0.0f;
    float m_targetCameraZ = -8.0f;
};

