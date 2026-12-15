#include "LearnLines.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    namespace learn = subbertone::learn;

    // The frequency axis
    constexpr double c_lowestShownHz = 20.0, c_highestShownHz = 2000.0;
    constexpr double c_minSpanOctaves = 0.75;
    constexpr double c_fitMarginOctaves = 0.3;
    constexpr double c_minFitOctaves = 2.0;
    constexpr double c_c0Hz = 16.351597831287414;   // the octave lines are on C

    constexpr float c_strongConfidence = 0.35f, c_mediumConfidence = 0.15f;
    constexpr std::array<float, 4> c_categoryAlpha { 1.0f, 0.65f, 0.4f, 0.9f };   // strong, medium, weak, bridged

    bool sameRatio(float a, float b)
    {
        return a > 0.0f && b > 0.0f && std::abs(std::log(a / b)) < 1.0e-3f;
    }

    int categoryOf(const learn::Frame& a, const learn::Frame& b)
    {
        if (((a.flags | b.flags) & learn::Frame::bridged) != 0)
            return 3;   // bridged

        const float confidence = std::min(a.confidence, b.confidence);
        return confidence >= c_strongConfidence ? 0 : confidence >= c_mediumConfidence ? 1 : 2;
    }

    // The time grid: the shortest step that keeps labels this far apart.
    double timeStep(double span, float width)
    {
        static constexpr double steps[] { 0.1, 0.2, 0.5, 1.0, 2.0, 5.0, 10.0, 15.0, 30.0, 60.0, 120.0, 300.0, 600.0 };

        for (const double step : steps)
            if (step / std::max(1.0e-9, span) * static_cast<double>(width) >= 84.0)
                return step;

        return steps[std::size(steps) - 1];
    }

    // Adds a polyline to a path, leaving out points within half a pixel of the last one kept (a minute of frames is far
    // more than the lane is wide), but never the corner of a step.
    class Polyline
    {
    public:
        explicit Polyline(juce::Path& path) : m_path(path) {}

        void start(juce::Point<float> p)
        {
            end();
            m_path.startNewSubPath(p);
            m_last = p;
            m_open = true;
        }

        void to(juce::Point<float> p)
        {
            if (std::abs(p.x - m_last.x) < 0.5f && std::abs(p.y - m_last.y) < 0.5f)
            {
                m_pending = p;
                m_hasPending = true;
                return;
            }

            if (m_hasPending)
                m_path.lineTo(m_pending);

            m_path.lineTo(p);
            m_last = p;
            m_hasPending = false;
        }

        void end()
        {
            if (m_open && m_hasPending)
                m_path.lineTo(m_pending);

            m_hasPending = false;
            m_open = false;
        }

    private:
        juce::Path& m_path;
        juce::Point<float> m_last, m_pending;
        bool m_hasPending = false;
        bool m_open = false;
    };
}

//==============================================================================
juce::String LearnText::percent(float share)
{
    return juce::String(juce::roundToInt(juce::jlimit(0.0f, 1.0f, share) * 100.0f)) + "%";
}

juce::String LearnText::hertz(double hz)
{
    return hz >= 1000.0 ? juce::String(hz / 1000.0, 2) + " kHz" : juce::String(juce::roundToInt(hz)) + " Hz";
}

float LearnText::width(const juce::Font& font, const juce::String& text)
{
    // (A trailing space, taken off again, keeps a final ligature from measuring short.)
    return juce::GlyphArrangement::getStringWidth(font, text + " ") - juce::GlyphArrangement::getStringWidth(font, " ");
}

juce::String LearnText::ratio(float ratio)
{
    if (! (ratio > 0.0f) || ! std::isfinite(ratio))
        return "x?";

    // The simplest fraction within 15 cents, so "x5/2" reads as what it is.
    for (int q = 1; q <= 8; ++q)
    {
        const int p = juce::roundToInt(ratio * static_cast<float>(q));

        if (p < 1)
            continue;

        const double cents = 1200.0 * std::log2(static_cast<double>(ratio) * q / p);

        if (std::abs(cents) <= 15.0)
            return "x" + juce::String(p) + (q > 1 ? "/" + juce::String(q) : juce::String());
    }

    return "x" + juce::String(ratio, ratio < 1.0f ? 3 : 2);
}

juce::String LearnText::time(double seconds)
{
    // Rounded first, then signed: a host may report times before 0 (a count-in, bars before bar 1), and nothing that
    // rounds to 0:00.0 gets a minus.
    auto tenths = static_cast<juce::int64>(std::llround(std::isfinite(seconds) ? seconds * 10.0 : 0.0));
    juce::String text;

    if (tenths < 0)
    {
        text << "-";
        tenths = -tenths;
    }

    const auto whole = tenths / 10;
    const auto minutes = whole / 60;

    if (minutes >= 60)
        text << juce::String(minutes / 60) << ":" << juce::String(minutes % 60).paddedLeft('0', 2);
    else
        text << juce::String(minutes);

    text << ":" << juce::String(whole % 60).paddedLeft('0', 2) << "." << juce::String(tenths % 10);
    return text;
}

//==============================================================================
LearnPlot::LearnPlot(const Theme::Fonts& fonts)
    : m_fonts(fonts)
{
}

void LearnPlot::setRegion(std::shared_ptr<const learn::Snapshot> snapshot, const learn::Region* region)
{
    m_snapshot = std::move(snapshot);
    m_region = region;
    m_lines.clear();
    m_log2.clear();
    m_scored = false;

    if (m_region == nullptr)
        return;

    m_regionStart = m_region->followStartSeconds();
    m_regionEnd = std::max(m_regionStart + 1.0e-3, m_region->followEndSeconds());
    m_start = m_regionStart;
    m_end = m_regionEnd;
    m_axisOrigin = m_region->isBySound() ? m_start : 0.0;   // a sound's time counts from its start

    m_log2.resize(m_region->frames.size(), 0.0f);
    const float ln2 = std::log(2.0f);

    for (std::size_t f = 0; f < m_log2.size(); ++f)
        m_log2[f] = m_region->frames[f].logLineHz / ln2;

    // The lines one can follow: every candidate, and the followed line if it is none of them. A Tonal region's
    // candidates are not scored: their tags show no strength then.
    int scored = 0;

    for (std::size_t k = 0; k < m_region->candidates.size(); ++k)
    {
        const auto& candidate = m_region->candidates[k];
        Line line;
        line.ratio = candidate.ratio;
        line.score = candidate.score;
        line.followed = sameRatio(candidate.ratio, m_region->lineRatio);
        line.presenceBit = line.followed ? -1 : static_cast<int>(k);
        scored += candidate.score > 0.0f ? 1 : 0;
        m_lines.push_back(line);
    }

    if (std::none_of(m_lines.begin(), m_lines.end(), [](const Line& line) { return line.followed; }))
    {
        Line line;
        line.ratio = m_region->lineRatio;
        line.followed = true;
        m_lines.push_back(line);
    }

    m_scored = scored >= 2;

    for (auto& line : m_lines)
    {
        const bool own = sameRatio(line.ratio, 1.0f);
        line.tag = own ? juce::String("AUTO") : LearnText::ratio(line.ratio);

        if (m_scored && line.score > 0.0f)
            line.tag << " " << LearnText::percent(line.score);
    }
}

void LearnPlot::setTimeRange(double start, double end) noexcept
{
    m_start = start;
    m_end = std::max(start + 1.0e-3, end);
}

//==============================================================================
float LearnPlot::xFor(double seconds) const
{
    return m_area.getX() + static_cast<float>((seconds - m_start) / (m_end - m_start)) * m_area.getWidth();
}

float LearnPlot::yFor(double log2Hz) const
{
    return m_area.getBottom() - static_cast<float>((log2Hz - m_low) / (m_high - m_low)) * m_area.getHeight();
}

double LearnPlot::frameSeconds(std::size_t frame) const
{
    return m_region->frameTime(frame) + m_region->alignmentSeconds;
}

bool LearnPlot::presentAt(const Line& line, std::size_t frame) const
{
    if (frame >= m_region->frames.size() || ! m_region->frames[frame].isVoiced())
        return false;

    return line.presenceBit < 0
        || (frame < m_region->presence.size() && ((m_region->presence[frame] >> line.presenceBit) & 1) != 0);
}

void LearnPlot::fitPitch()
{
    double low = std::numeric_limits<double>::max();
    double high = std::numeric_limits<double>::lowest();

    for (std::size_t f = 0; m_region != nullptr && f < m_log2.size(); ++f)
    {
        for (const auto& line : m_lines)
        {
            if (! presentAt(line, f))
                continue;

            const double value = static_cast<double>(m_log2[f]) + std::log2(static_cast<double>(line.ratio));
            high = std::max(high, value);
            low = std::min(low, line.followed ? value - 1.0 : value);   // the sub is an octave below
        }
    }

    if (low > high)
    {
        low = std::log2(40.0);
        high = std::log2(640.0);
    }

    low -= c_fitMarginOctaves;
    high += c_fitMarginOctaves;

    if (high - low < c_minFitOctaves)
    {
        const double middle = 0.5 * (low + high);
        low = middle - 0.5 * c_minFitOctaves;
        high = middle + 0.5 * c_minFitOctaves;
    }

    m_low = low;
    m_high = high;
    clampRange();
}

void LearnPlot::setPitchRange(double low, double high)
{
    m_low = low;
    m_high = high;
    clampRange();
}

void LearnPlot::clampRange()
{
    const double lowest = std::log2(c_lowestShownHz);
    const double highest = std::log2(c_highestShownHz);
    const double span = juce::jlimit(c_minSpanOctaves, highest - lowest, m_high - m_low);

    m_low = juce::jlimit(lowest, highest - span, m_low);
    m_high = m_low + span;
}

//==============================================================================
void LearnPlot::rebuild()
{
    for (auto& stroke : m_followed)
        stroke = {};

    for (auto& stroke : m_sub)
        stroke = {};

    for (auto& line : m_lines)
    {
        line.path.clear();
        line.hasTag = false;
    }

    const auto plot = m_area;

    if (m_region == nullptr || plot.getWidth() <= 1.0f || plot.getHeight() <= 1.0f)
        return;

    const auto& frames = m_region->frames;
    const double followedOffset = std::log2(static_cast<double>(m_region->lineRatio));
    auto point = [this](std::size_t f, double offset)
    {
        return juce::Point<float>(xFor(frameSeconds(f)), yFor(static_cast<double>(m_log2[f]) + offset));
    };

    // The frames drawn: all of them when the whole region shows, else those in the span shown and one either side.
    std::size_t first = 0, last = frames.size();
    const bool partial = m_start > m_regionStart || m_end < m_regionEnd;

    if (partial)
    {
        const auto frameAt = [this](double seconds)
        {
            return (seconds - m_region->alignmentSeconds - m_region->firstFrameSeconds) / learn::c_frameSeconds;
        };
        const auto clampFrame = [&frames](double index)
        {
            return static_cast<std::size_t>(juce::jlimit(0.0, static_cast<double>(frames.size()), index));
        };

        first = clampFrame(std::floor(frameAt(m_start)) - 1.0);
        last = clampFrame(std::ceil(frameAt(m_end)) + 2.0);
    }

    // The followed line and its sub, split where the confidence or the gap fill changes how they are drawn.
    {
        std::array<Polyline, numCategories> line { Polyline(m_followed[0].path), Polyline(m_followed[1].path),
                                                   Polyline(m_followed[2].path), Polyline(m_followed[3].path) };
        std::array<Polyline, numCategories> sub { Polyline(m_sub[0].path), Polyline(m_sub[1].path),
                                                  Polyline(m_sub[2].path), Polyline(m_sub[3].path) };
        int previous = -1;

        for (std::size_t f = first; f + 1 < last; ++f)
        {
            if (! frames[f].isVoiced() || ! frames[f + 1].isVoiced())
            {
                if (previous >= 0)
                {
                    line[static_cast<std::size_t>(previous)].end();
                    sub[static_cast<std::size_t>(previous)].end();
                }

                previous = -1;
                continue;
            }

            const int category = categoryOf(frames[f], frames[f + 1]);
            const auto c = static_cast<std::size_t>(category);

            if (category != previous)
            {
                if (previous >= 0)
                {
                    line[static_cast<std::size_t>(previous)].end();
                    sub[static_cast<std::size_t>(previous)].end();
                }

                line[c].start(point(f, followedOffset));
                sub[c].start(point(f, followedOffset - 1.0));
            }

            line[c].to(point(f + 1, followedOffset));
            sub[c].to(point(f + 1, followedOffset - 1.0));
            previous = category;
        }

        for (auto& polyline : line)
            polyline.end();

        for (auto& polyline : sub)
            polyline.end();
    }

    for (auto* strokes : { &m_followed, &m_sub })
    {
        auto& gapFill = (*strokes)[bridged];

        if (! gapFill.path.isEmpty())
        {
            const float thickness = strokes == &m_followed ? 2.0f : 1.5f;
            const float dashes[] { 0.01f, thickness * 2.4f };
            juce::PathStrokeType(thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)
                .createDashedStroke(gapFill.dots, gapFill.path, dashes, 2);
        }
    }

    // The other lines, where present, and every line's tag at the right edge, next to where it ends.
    for (auto& line : m_lines)
    {
        const double offset = std::log2(static_cast<double>(line.ratio));
        std::size_t end = last;

        if (! line.followed)
        {
            Polyline polyline(line.path);
            bool open = false;

            for (std::size_t f = first; f + 1 < last; ++f)
            {
                if (! presentAt(line, f) || ! presentAt(line, f + 1))
                {
                    polyline.end();
                    open = false;
                    continue;
                }

                if (! open)
                    polyline.start(point(f, offset));

                polyline.to(point(f + 1, offset));
                open = true;
            }

            polyline.end();
        }

        // Where it ends: its last frame drawn, up to the right edge.
        for (std::size_t f = last; f-- > first;)
        {
            if (presentAt(line, f) && (! partial || frameSeconds(f) <= m_end))
            {
                end = f;
                break;
            }
        }

        if (end == last)
            continue;

        line.anchorY = juce::jlimit(plot.getY(), plot.getBottom(), yFor(static_cast<double>(m_log2[end]) + offset));
        const float width = LearnText::width(m_fonts.body(10.5f), line.tag) + 16.0f;
        line.tagBounds = { plot.getRight() + 12.0f, line.anchorY - 0.5f * c_tagHeight, width, c_tagHeight };
        line.hasTag = true;
    }

    layoutTags();
}

// Tags stack where their lines end, pushed apart so none covers another, all inside the plot's height.
void LearnPlot::layoutTags()
{
    std::vector<Line*> tags;

    for (auto& line : m_lines)
        if (line.hasTag)
            tags.push_back(&line);

    std::stable_sort(tags.begin(), tags.end(), [](const Line* a, const Line* b) { return a->tagBounds.getY() < b->tagBounds.getY(); });

    float next = m_area.getY();

    for (auto* line : tags)
    {
        line->tagBounds.setY(std::max(line->tagBounds.getY(), next));
        next = line->tagBounds.getBottom() + c_tagGap;
    }

    float limit = m_area.getBottom();

    for (auto it = tags.rbegin(); it != tags.rend(); ++it)
    {
        auto& bounds = (*it)->tagBounds;
        bounds.setY(std::min(bounds.getY(), limit - c_tagHeight));
        limit = bounds.getY() - c_tagGap;
    }
}

//==============================================================================
void LearnPlot::paintStrokes(juce::Graphics& g, const std::array<Stroke, numCategories>& strokes, juce::Colour colour, float thickness) const
{
    for (std::size_t c = 0; c < strokes.size(); ++c)
    {
        const auto& stroke = strokes[c];
        g.setColour(colour.withAlpha(c_categoryAlpha[c]));

        if (c == bridged)
            g.fillPath(stroke.dots);
        else if (! stroke.path.isEmpty())
            g.strokePath(stroke.path, juce::PathStrokeType(thickness, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
}

void LearnPlot::paintLines(juce::Graphics& g, int hover) const
{
    using namespace Theme::Colours;

    juce::Graphics::ScopedSaveState state(g);
    g.reduceClipRegion(m_area.expanded(2.0f, 1.0f).getSmallestIntegerContainer());

    // The other lines, faint, where they are present.
    for (std::size_t i = 0; i < m_lines.size(); ++i)
    {
        const auto& line = m_lines[i];

        if (line.followed || line.path.isEmpty())
            continue;

        const bool hot = static_cast<int>(i) == hover;
        g.setColour(hot ? text.withAlpha(0.8f) : textDim.withAlpha(0.34f));
        g.strokePath(line.path, juce::PathStrokeType(hot ? 1.6f : 1.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // The sub, then the line it follows on top.
    paintStrokes(g, m_sub, output, 1.5f);
    paintStrokes(g, m_followed, input, 2.0f);
}

void LearnPlot::paintGrid(juce::Graphics& g, float axisWidth) const
{
    using namespace Theme::Colours;

    const auto plot = m_area;
    const auto font = m_fonts.label(9.5f);
    g.setFont(font);

    // Octave lines on C, each named with its frequency.
    for (int octave = 0; octave <= 8; ++octave)
    {
        const double level = std::log2(c_c0Hz) + octave;

        if (level < m_low || level > m_high)
            continue;

        const float y = std::round(yFor(level));
        g.setColour(grid);
        g.fillRect(juce::Rectangle<float>(plot.getX(), y, plot.getWidth(), 1.0f));
        g.setColour(textFaint);
        g.drawText("C" + juce::String(octave) + "  " + LearnText::hertz(std::exp2(level)),
                   juce::Rectangle<float>(plot.getX() - axisWidth + 4.0f, y - 8.0f, axisWidth - 14.0f, 16.0f),
                   juce::Justification::centredRight, false);
    }

    // Time: the region's own timeline positions.
    const double step = timeStep(m_end - m_start, plot.getWidth());
    const auto firstStep = static_cast<juce::int64>(std::ceil(m_start / step - 1.0e-9));

    for (auto k = firstStep;; ++k)
    {
        const double t = static_cast<double>(k) * step;

        if (t > m_end + 1.0e-9)
            break;

        const float x = std::round(xFor(t));
        g.setColour(grid.withAlpha(0.6f));
        g.fillRect(juce::Rectangle<float>(x, plot.getY(), 1.0f, plot.getHeight()));
        g.setColour(textFaint);
        g.drawText(LearnText::time(t - m_axisOrigin), juce::Rectangle<float>(x - 40.0f, plot.getBottom() + 4.0f, 80.0f, 14.0f),
                   juce::Justification::centred, false);
    }
}

void LearnPlot::paintTags(juce::Graphics& g, int hover) const
{
    using namespace Theme::Colours;

    const auto font = m_fonts.body(10.5f);
    g.setFont(font);

    for (std::size_t i = 0; i < m_lines.size(); ++i)
    {
        const auto& line = m_lines[i];

        if (! line.hasTag)
            continue;

        const bool hot = static_cast<int>(i) == hover && ! line.followed;
        const auto& r = line.tagBounds;
        const float radius = r.getHeight() * 0.5f;

        // A leader from where the line ends to its tag.
        g.setColour((line.followed ? input : textDim).withAlpha(hot ? 0.7f : 0.35f));
        g.drawLine(m_area.getRight() + 2.0f, line.anchorY, r.getX(), r.getCentreY(), 1.0f);

        // A chip, as the harmonic strip's readout.
        g.setColour(background.withAlpha(0.94f));
        g.fillRoundedRectangle(r, radius);

        if (line.followed)
        {
            g.setColour(input.withAlpha(0.18f));
            g.fillRoundedRectangle(r, radius);
        }

        g.setColour(line.followed ? input.withAlpha(0.8f) : hot ? textDim : outline);
        g.drawRoundedRectangle(r.reduced(0.5f), radius, 1.0f);
        g.setColour(line.followed || hot ? text : textDim);
        g.drawText(line.tag, r, juce::Justification::centred, false);
    }
}

float LearnPlot::paintLegend(juce::Graphics& g, juce::Rectangle<float> area, const Theme::Fonts& fonts)
{
    using namespace Theme::Colours;

    // Right-aligned, like the harmonic strip's hint: a swatch of each mark, then its name.
    const auto font = fonts.label(9.5f);
    const std::array<const char*, 5> names { "LINE", "SUB", "OTHER LINES", "LIVE TRACKER", "NO MATCH" };
    constexpr float swatch = 14.0f, gap = 6.0f, spacing = 18.0f;
    float x = area.getRight();
    const float y = area.getCentreY();

    g.setFont(font);

    for (auto i = names.size(); i-- > 0;)
    {
        const float width = LearnText::width(font, names[i]);
        x -= width;
        g.setColour(textFaint);
        g.drawText(names[i], juce::Rectangle<float>(x, area.getY(), width + 2.0f, area.getHeight()), juce::Justification::centredLeft, false);
        x -= gap + swatch;

        const auto s = juce::Rectangle<float>(x, y - 4.0f, swatch, 8.0f);

        switch (i)
        {
            case 0: g.setColour(input); g.fillRoundedRectangle(s.withSizeKeepingCentre(swatch, 2.0f), 1.0f); break;
            case 1: g.setColour(output); g.fillRoundedRectangle(s.withSizeKeepingCentre(swatch, 1.5f), 0.75f); break;
            case 2: g.setColour(textDim.withAlpha(0.5f)); g.fillRect(s.withSizeKeepingCentre(swatch, 1.2f)); break;
            case 3:
                g.setColour(text.withAlpha(0.8f));
                for (int d = 0; d < 3; ++d)
                    g.fillRect(juce::Rectangle<float>(2.2f, 2.2f).withCentre({ s.getX() + 2.0f + 5.0f * static_cast<float>(d), y + (d == 1 ? -1.5f : 0.5f) }));
                break;
            default:
                g.setColour(bad.withAlpha(0.22f));
                g.fillRect(s.withSizeKeepingCentre(swatch - 4.0f, 8.0f));
                g.setColour(bad.withAlpha(0.8f));
                g.fillRect(s.withSizeKeepingCentre(swatch - 4.0f, 8.0f).removeFromBottom(2.0f));
                break;
        }

        x -= spacing;
    }

    return area.getRight() - x;
}

//==============================================================================
LearnLiveLayer::LearnLiveLayer(const LearnPlot& plot)
    : m_plot(plot)
{
    setInterceptsMouseClicks(false, false);
    setOpaque(false);
}

void LearnLiveLayer::collect(const LearnPlot& plot, const std::vector<learn::TrailPoint>& trail, const learn::Status& status,
                             std::vector<Dot>& dots, std::vector<Band>& bands)
{
    dots.clear();
    bands.clear();

    const auto* region = plot.getRegion();

    if (region == nullptr)
        return;

    // Newest first: the latest pass, then the one before (fainter). Going back in time, a pass starts where the
    // position jumps forward (the wrap, or a locate).
    const double start = plot.getStart(), end = plot.getEnd();
    double later = std::numeric_limits<double>::max();
    int pass = 0;

    for (auto it = trail.rbegin(); it != trail.rend(); ++it)
    {
        if (it->seconds > later + 0.02 && ++pass > 1)
            break;

        later = it->seconds;

        if (it->detectorHz > 0.0f && it->seconds >= start && it->seconds <= end)
            dots.push_back({ it->seconds, std::log2(it->detectorHz), pass == 0 });
    }

    // Fallback stretches: those of the pass under way, and where it has not got to yet, those of the pass before.
    const auto& live = *region->live;
    const auto hops = static_cast<std::uint32_t>(region->numHops());
    const double hop = static_cast<double>(region->hopSamples) / region->learnedRate;
    const double origin = region->followStartSeconds();
    const double playhead = status.playheadSeconds;   // when status.playheadKnown

    const auto read = [&](const auto& firsts, const auto& ends, int count, double from)
    {
        count = juce::jlimit(0, learn::RegionLive::c_maxStretches, count);

        for (std::size_t i = 0; i < static_cast<std::size_t>(count); ++i)
        {
            // Written by the audio thread meanwhile: a stretch may be read half updated, so keep it inside the region.
            const auto firstHop = std::min(hops, firsts[i].load(std::memory_order_relaxed));
            const auto endHop = std::min(hops, ends[i].load(std::memory_order_relaxed));
            const double to = origin + static_cast<double>(endHop) * hop;

            if (endHop > firstHop && to > from)
                bands.emplace_back(std::max(from, origin + static_cast<double>(firstHop) * hop), to);
        }
    };

    read(live.stretchFirst, live.stretchEnd, live.numStretches.load(std::memory_order_relaxed), origin);

    if (status.playheadKnown && region->covers(playhead))
        read(live.lastStretchFirst, live.lastStretchEnd, live.lastNumStretches.load(std::memory_order_relaxed), playhead);
}

void LearnLiveLayer::set(std::vector<Dot> dots, std::vector<Band> bands, bool playheadKnown, double playheadSeconds, bool playing)
{
    // With no region on show there is nothing to draw, however the playhead moves.
    const bool shows = m_plot.getRegion() != nullptr;

    if (shows != m_shows)
    {
        repaint();
        m_tailUpdates = 0;
    }
    else if (shows)
    {
        repaintChanges(dots, bands, playheadKnown, playheadSeconds, playing);
    }

    m_dots = std::move(dots);
    m_bands = std::move(bands);
    m_playheadKnown = playheadKnown;
    m_playhead = playheadSeconds;
    m_playing = playing;
    m_shows = shows;
}

double LearnLiveLayer::getBandSeconds() const
{
    double total = 0.0;

    for (const auto& band : m_bands)
        total += band.second - band.first;

    return total;
}

void LearnLiveLayer::paint(juce::Graphics& g)
{
    using namespace Theme::Colours;

    if (m_plot.getRegion() == nullptr)
        return;

    const auto plot = m_plot.getArea();
    g.reduceClipRegion(plot.expanded(1.0f).getSmallestIntegerContainer());

    // Only what reaches the area being drawn (most repaints here are a few pixels wide): the rest costs nothing.
    const auto clip = g.getClipBounds().toFloat().expanded(3.0f);

    for (const auto& [from, to] : m_bands)
    {
        const float x0 = m_plot.xFor(from), width = std::max(1.0f, m_plot.xFor(to) - x0);

        if (x0 > clip.getRight() || x0 + width < clip.getX())
            continue;

        g.setColour(bad.withAlpha(0.11f));
        g.fillRect(juce::Rectangle<float>(x0, plot.getY(), width, plot.getHeight()));
        g.setColour(bad.withAlpha(0.8f));
        g.fillRect(juce::Rectangle<float>(x0, plot.getBottom() - 2.0f, width, 2.0f));
    }

    juce::Path latest, older;

    for (const auto& dot : m_dots)
    {
        const float x = m_plot.xFor(dot.seconds);
        const float y = m_plot.yFor(static_cast<double>(dot.log2Hz));

        if (y >= plot.getY() && y <= plot.getBottom() && clip.contains(x, y))
            (dot.latest ? latest : older).addRectangle(x - 1.1f, y - 1.1f, 2.2f, 2.2f);
    }

    g.setColour(text.withAlpha(0.26f));
    g.fillPath(older);
    g.setColour(text.withAlpha(0.8f));
    g.fillPath(latest);

    if (m_playheadKnown && m_playhead >= m_plot.getStart() && m_playhead <= m_plot.getEnd())
    {
        const float x = m_plot.xFor(m_playhead);
        const auto colour = text.withAlpha(m_playing ? 0.75f : 0.35f);
        g.setColour(colour);
        g.fillRect(juce::Rectangle<float>(x - 0.5f, plot.getY(), 1.0f, plot.getHeight()));

        juce::Path marker;
        marker.addTriangle(x - 4.0f, plot.getY(), x + 4.0f, plot.getY(), x, plot.getY() + 5.0f);
        g.fillPath(marker);
    }
}

bool LearnLiveLayer::same(const Dot& a, const Dot& b) noexcept
{
    return juce::exactlyEqual(a.seconds, b.seconds) && juce::exactlyEqual(a.log2Hz, b.log2Hz) && a.latest == b.latest;
}

// dots: the new ones, which may gain the oldest of last time (see the class notes).
void LearnLiveLayer::repaintChanges(std::vector<Dot>& dots, const std::vector<Band>& bands, bool playheadKnown, double playheadSeconds,
                                    bool playing)
{
    // The playhead, where it was and where it is.
    if (playheadKnown != m_playheadKnown || ! juce::exactlyEqual(playheadSeconds, m_playhead) || playing != m_playing)
    {
        repaint(playheadArea(m_playheadKnown, m_playhead));
        repaint(playheadArea(playheadKnown, playheadSeconds));
    }

    // The dots. Anything but some new at the front and some gone from the back (a new pass, whose dots of the pass
    // before all turn fainter) repaints the plot.
    if (! repaintDotChanges(dots))
    {
        repaint(m_plot.getArea().expanded(2.0f).getSmallestIntegerContainer());
        return;
    }

    // The stretches: where a band's ends moved, and the bands that came or went.
    double from = std::numeric_limits<double>::max(), to = std::numeric_limits<double>::lowest();
    const auto span = [&from, &to](double a, double b)
    {
        from = std::min({ from, a, b });
        to = std::max({ to, a, b });
    };
    const auto common = std::min(bands.size(), m_bands.size());

    for (std::size_t i = 0; i < common; ++i)
    {
        if (! juce::exactlyEqual(bands[i].first, m_bands[i].first))
            span(bands[i].first, m_bands[i].first);

        if (! juce::exactlyEqual(bands[i].second, m_bands[i].second))
            span(bands[i].second, m_bands[i].second);
    }

    for (auto i = common; i < bands.size(); ++i)
        span(bands[i].first, bands[i].second);

    for (auto i = common; i < m_bands.size(); ++i)
        span(m_bands[i].first, m_bands[i].second);

    if (from <= to)
    {
        // Over the plot's height (a band fills it), at least a pixel wide, with a pixel to spare either side.
        const auto plot = m_plot.getArea();
        const float x0 = m_plot.xFor(from), x1 = m_plot.xFor(to);
        repaint(juce::Rectangle<float>::leftTopRightBottom(x0 - 2.0f, plot.getY() - 1.0f, x1 + 3.0f, plot.getBottom() + 1.0f)
                    .getSmallestIntegerContainer());
    }
}

// The dots come newest first: those before the newest of last time are new, the rest must be as they were, and
// those past the end of either list came or went at the back. Those that went stay on show (they are added to dots)
// until c_tailUpdates updates have passed. False if the rest are not as they were.
bool LearnLiveLayer::repaintDotChanges(std::vector<Dot>& dots)
{
    if (dots.empty() || m_dots.empty())
    {
        repaint(dotsArea(dots, 0, dots.size()));
        repaint(dotsArea(m_dots, 0, m_dots.size()));
        m_tailUpdates = 0;
        return true;
    }

    std::size_t added = 0;

    while (added < dots.size() && ! same(dots[added], m_dots.front()))
        ++added;

    const auto kept = std::min(m_dots.size(), dots.size() - added);   // (0 when the newest of last time is gone)
    bool asBefore = added < dots.size();

    for (std::size_t i = 0; asBefore && i < kept; ++i)
        asBefore = same(dots[added + i], m_dots[i]);

    if (! asBefore)
    {
        m_tailUpdates = 0;
        return false;
    }

    repaint(dotsArea(dots, 0, added));
    repaint(dotsArea(dots, added + kept, dots.size()));

    if (kept < m_dots.size())
    {
        if (++m_tailUpdates < c_tailUpdates)
        {
            dots.insert(dots.end(), m_dots.begin() + static_cast<std::ptrdiff_t>(kept), m_dots.end());
        }
        else
        {
            repaint(dotsArea(m_dots, kept, m_dots.size()));
            m_tailUpdates = 0;
        }
    }

    return true;
}

// Around the dots list[from, to) that are drawn (inside the plot's height), with a pixel to spare.
juce::Rectangle<int> LearnLiveLayer::dotsArea(const std::vector<Dot>& list, std::size_t from, std::size_t to) const
{
    const auto plot = m_plot.getArea();
    juce::Rectangle<float> area;

    for (auto i = from; i < to; ++i)
    {
        const float y = m_plot.yFor(static_cast<double>(list[i].log2Hz));

        if (y < plot.getY() || y > plot.getBottom())
            continue;

        const auto dot = juce::Rectangle<float>(m_plot.xFor(list[i].seconds) - 2.0f, y - 2.0f, 4.0f, 4.0f);
        area = area.isEmpty() ? dot : area.getUnion(dot);
    }

    return area.getSmallestIntegerContainer();
}

// Where the playhead is drawn (nothing while it is not shown): its line and its marker, with a pixel to spare.
juce::Rectangle<int> LearnLiveLayer::playheadArea(bool known, double seconds) const
{
    if (! known || seconds < m_plot.getStart() || seconds > m_plot.getEnd())
        return {};

    const auto plot = m_plot.getArea();
    const float x = m_plot.xFor(seconds);
    return juce::Rectangle<float>(x - 5.0f, plot.getY() - 1.0f, 10.0f, plot.getHeight() + 2.0f).getSmallestIntegerContainer();
}
