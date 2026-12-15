#pragma once

#include <JuceHeader.h>
#include "LearnWorker.h"
#include "Theme.h"

#include <array>
#include <memory>
#include <utility>
#include <vector>

/**
 * What LEARN learned, drawn as lines on a pitch lane: the drawing that LEARN's view and the scope's LINES share.
 *
 * LearnPlot holds one region's lines and draws them in a plot area, on a log-frequency axis with octave lines on C and
 * the region's times along the bottom: the line the sub follows (teal) and the sub it makes an octave below (amber),
 * dotted where gap fill bridged them and fainter where the analysis was less sure; the other lines the analysis found,
 * faint and only where they are present, each with a tag at the right edge naming its ratio. It shows the whole region
 * or any span of it (setTimeRange()), and builds its paths only when what it shows changes (rebuild()): the component
 * that paints it is meant to be buffered.
 *
 * LearnLiveLayer goes over that component, at the same bounds, and moves with playback: the stretches that no longer
 * matched what was learned (red), what the live tracker hears (dots) and the playhead. It repaints only what moved.
 *
 * Message thread only.
 */
namespace LearnText
{
    /** "42%". */
    juce::String percent(float share);

    /** "65 Hz", "1.05 kHz". */
    juce::String hertz(double hz);

    /** Width of a line of text as drawn. */
    float width(const juce::Font& font, const juce::String& text);

    /** A line's ratio to the analysis' own line: "x1", "x1/2", "x3/2", or "x1.37" when no small fraction is close. */
    juce::String ratio(float ratio);

    /** A timeline position: "0:07.8", "12:03.5", "1:02:03.5", "-0:04.0" (before 0). */
    juce::String time(double seconds);
}

//==============================================================================
class LearnPlot
{
public:
    // A line one can follow: a candidate of the region, or the followed line if it is none of them.
    struct Line
    {
        float ratio = 1.0f;
        float score = 0.0f;
        int presenceBit = -1;    // -1: present wherever the curve has a pitch
        bool followed = false;
        juce::Path path;         // where present; the followed line is drawn from the strokes instead
        juce::String tag;
        juce::Rectangle<float> tagBounds;
        float anchorY = 0.0f;    // where the line ends at the plot's right edge
        bool hasTag = false;
    };

    explicit LearnPlot(const Theme::Fonts& fonts);

    /** The region to draw (null: none), kept alive by its snapshot. Shows all of it, with the frequency axis left as
        it was: call fitPitch() to fit it, then rebuild(). */
    void setRegion(std::shared_ptr<const subbertone::learn::Snapshot> snapshot, const subbertone::learn::Region* region);
    const subbertone::learn::Region* getRegion() const noexcept { return m_region; }
    const std::vector<Line>& getLines() const noexcept { return m_lines; }

    /** The candidates carry strengths worth showing (their tags then show them). */
    bool isScored() const noexcept { return m_scored; }

    /** Where the plot is drawn, in the painting component's coordinates. The axis labels go to its left, the times
        under it and the tags to its right. */
    void setArea(juce::Rectangle<float> area) noexcept { m_area = area; }
    juce::Rectangle<float> getArea() const noexcept { return m_area; }

    /** The span shown, in the region's seconds (by default all of it). */
    void setTimeRange(double start, double end) noexcept;
    double getStart() const noexcept { return m_start; }
    double getEnd() const noexcept { return m_end; }

    /** The frequency axis, in log2 Hz: fitted to every line of the region, or set (kept between 20 Hz and 2 kHz and at
        least three quarters of an octave). */
    void fitPitch();
    void setPitchRange(double low, double high);
    double getLow() const noexcept { return m_low; }
    double getHigh() const noexcept { return m_high; }

    float xFor(double seconds) const;
    float yFor(double log2Hz) const;

    /** Per frame of the region: its time, the analysis' own line (log2 Hz) and whether a line is present there. */
    double frameSeconds(std::size_t frame) const;
    float log2At(std::size_t frame) const { return m_log2[frame]; }
    std::size_t numFrames() const noexcept { return m_log2.size(); }
    bool presentAt(const Line& line, std::size_t frame) const;

    /** Builds the paths and places the tags for what is shown now. */
    void rebuild();

    /** The octave lines and times; the octave labels right-aligned in the axisWidth left of the plot. */
    void paintGrid(juce::Graphics& g, float axisWidth) const;

    /** The other lines (faint; `hover` brighter), then the sub and the line it follows on top, clipped to the plot. */
    void paintLines(juce::Graphics& g, int hover) const;

    /** Each line's tag right of the plot, with a leader to where the line ends. */
    void paintTags(juce::Graphics& g, int hover) const;

    /** A legend right-aligned in `area`: a swatch of each mark, then its name. Returns its width. */
    static float paintLegend(juce::Graphics& g, juce::Rectangle<float> area, const Theme::Fonts& fonts);

    static constexpr float c_tagHeight = 16.0f;
    static constexpr float c_tagGap = 3.0f;

private:
    // Where the curve is drawn fainter: by the analysis' confidence, with gap fill dotted.
    enum Category { strong, medium, weak, bridged, numCategories };

    struct Stroke
    {
        juce::Path path;
        juce::Path dots;   // a dotted stroke, made once
    };

    void clampRange();
    void layoutTags();
    void paintStrokes(juce::Graphics& g, const std::array<Stroke, numCategories>& strokes, juce::Colour colour, float thickness) const;

    const Theme::Fonts& m_fonts;

    std::shared_ptr<const subbertone::learn::Snapshot> m_snapshot;   // keeps m_region alive
    const subbertone::learn::Region* m_region = nullptr;
    std::vector<float> m_log2;                                       // per frame: log2 Hz of the analysis' own line
    std::vector<Line> m_lines;
    bool m_scored = false;
    std::array<Stroke, numCategories> m_followed, m_sub;

    juce::Rectangle<float> m_area;
    double m_start = 0.0, m_end = 1.0;                               // seconds shown
    double m_regionStart = 0.0, m_regionEnd = 1.0;                   // seconds the region spans
    double m_axisOrigin = 0.0;                                       // where the time axis counts from
    double m_low = std::log2(30.0), m_high = std::log2(1000.0);      // log2 Hz shown
};

//==============================================================================
/** Over a component that paints a LearnPlot, at the same bounds: the stretches that fell back to live tracking, what
    the live tracker hears, and the playhead. It takes no mouse clicks: they go to the component underneath.

    It repaints only what moved since it was last set: the playhead where it was and where it is, the dots that came and
    went, and where the stretches grew or shrank. A change of the plot's own (another region, span, zoom or size)
    repaints the component underneath, and this layer with it. When the trail holds less than two passes (short host
    blocks: it keeps a point a block), its oldest dots go at every update, far from the playhead; repainted at once, they
    would stretch every update's repaint from there to the playhead (on macOS the one rectangle around both is drawn).
    So they stay on show a little longer and go together, every c_tailUpdates updates. */
class LearnLiveLayer final : public juce::Component
{
public:
    struct Dot
    {
        double seconds = 0.0;
        float log2Hz = 0.0f;
        bool latest = true;   // of the latest pass (the one before is drawn fainter)
    };

    using Band = std::pair<double, double>;   // seconds, [start, end)

    explicit LearnLiveLayer(const LearnPlot& plot);

    /** What to show for the plot's region and span: the live tracker's dots of the latest pass and the one before
        (from the trail, oldest first), and the stretches that no longer match (from the region's live record). */
    static void collect(const LearnPlot& plot, const std::vector<subbertone::learn::TrailPoint>& trail,
                        const subbertone::learn::Status& status, std::vector<Dot>& dots, std::vector<Band>& bands);

    /** playheadKnown: the host gave the playhead's position, playheadSeconds (which may lie before 0). */
    void set(std::vector<Dot> dots, std::vector<Band> bands, bool playheadKnown, double playheadSeconds, bool playing);

    /** How long the stretches that no longer match last, in seconds. */
    double getBandSeconds() const;

    void paint(juce::Graphics& g) override;

private:
    static bool same(const Dot& a, const Dot& b) noexcept;
    void repaintChanges(std::vector<Dot>& dots, const std::vector<Band>& bands, bool playheadKnown, double playheadSeconds,
                        bool playing);
    bool repaintDotChanges(std::vector<Dot>& dots);
    juce::Rectangle<int> dotsArea(const std::vector<Dot>& list, std::size_t from, std::size_t to) const;
    juce::Rectangle<int> playheadArea(bool known, double seconds) const;

    static constexpr int c_tailUpdates = 10;   // the trail's oldest dots go together, at most this many updates late

    const LearnPlot& m_plot;
    std::vector<Dot> m_dots;
    std::vector<Band> m_bands;
    bool m_playheadKnown = false;
    double m_playhead = 0.0;
    bool m_playing = false;
    bool m_shows = false;      // a region was on show when last set
    int m_tailUpdates = 0;     // updates for which dots gone from the trail's end have stayed on show
};
