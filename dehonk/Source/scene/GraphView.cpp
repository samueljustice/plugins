#include "GraphView.h"
#include "OutputResponse.h"
#include "ToyPalette.h"

#include "../../dsp/DeHonkResponse.h"

namespace dehonk::scene
{

namespace
{
    constexpr float lowHz = InputSpectrum::lowHz, highHz = InputSpectrum::highHz;
    constexpr float alwaysAtOrBelowDb = -59.9f;   // the Threshold at the bottom: always acting
    constexpr float cutScaleDb = 12.0f;           // the cut scale runs from 0 down to the largest Max Cut
    constexpr float laneAt = 0.5f;                // how much of the plot's height the cut's lane takes; the mix has the rest
    constexpr float cutTop = 24.0f;               // from the top of the plot down to 0 dB of cut: room for the ranges' names
    constexpr float cutFoot = 5.0f;               // room under the 12 dB line
    constexpr float snapLowHz = kSnapLowHz, snapHighHz = kSnapHighHz;
    constexpr float snapTabHeight = 15.0f;        // Snap's tab, hanging under the line between the lanes
    constexpr int gutterLeft = 64, gutterRight = 32, gutterBottom = 17, inset = 8, legendRow = 24;

    // The frequency axis: logarithmic, but any octaves below the first of these and above the
    // second, where there is nothing to cut, take only `eased` of the width of the others, so
    // that the dips are drawn as wide as the picture allows. (Cuts reach down to the bottom of
    // the axis, so nothing is eased there; the bands that are analysed end a little over 8 kHz.)
    constexpr float easeLowHz = 20.0f, easeHighHz = 8000.0f, eased = 0.5f;

    /** How far along the axis a frequency lies, in (eased) octaves from its low end. */
    float axisUnits (float hz) noexcept
    {
        hz = juce::jmax (1.0f, hz);
        const float low = eased * std::log2 (easeLowHz / lowHz);
        if (hz < easeLowHz)
            return eased * std::log2 (hz / lowHz);
        if (hz <= easeHighHz)
            return low + std::log2 (hz / easeLowHz);
        return low + std::log2 (easeHighHz / easeLowHz) + eased * std::log2 (hz / easeHighHz);
    }

    float axisHz (float units) noexcept
    {
        const float low = eased * std::log2 (easeLowHz / lowHz), mid = low + std::log2 (easeHighHz / easeLowHz);
        if (units < low)
            return lowHz * std::pow (2.0f, units / eased);
        if (units <= mid)
            return easeLowHz * std::pow (2.0f, units - low);
        return easeHighHz * std::pow (2.0f, (units - mid) / eased);
    }

    const float axisSpan = axisUnits (highHz);

    // The spectrum's own scale: sixth-octave levels, tilted up by so much an octave about 1 kHz so
    // that a full mix lies level across its lane, between these two at the bottom and the top. It
    // shows the mix's shape, and is not marked in decibels.
    constexpr float tiltDbPerOctave = 1.5f;
    constexpr float specLowDb = -66.0f, specHighDb = -2.0f;

    // The deepest the cut has been lately: held this long, then let go at this rate.
    constexpr float holdForSeconds = 1.0f, holdFallDbPerSecond = 16.0f;

    struct Rgb { int r, g, b; };
    Rgb rgb (juce::Colour c) noexcept { return { c.getRed(), c.getGreen(), c.getBlue() }; }

    inline void blendPixel (juce::uint8* px, Rgb c, int a256) noexcept
    {
        px[juce::PixelARGB::indexR] = (juce::uint8) (px[juce::PixelARGB::indexR] + (((c.r - px[juce::PixelARGB::indexR]) * a256) >> 8));
        px[juce::PixelARGB::indexG] = (juce::uint8) (px[juce::PixelARGB::indexG] + (((c.g - px[juce::PixelARGB::indexG]) * a256) >> 8));
        px[juce::PixelARGB::indexB] = (juce::uint8) (px[juce::PixelARGB::indexB] + (((c.b - px[juce::PixelARGB::indexB]) * a256) >> 8));
    }

    /** The picture's pixels, written straight into. Everything here stays inside the plot's
        rows, and the rows drawn over in each column are noted, so that they can be put back
        before the next picture. */
    struct Surface
    {
        juce::uint8* data;
        int stride, top, bottom;        // rows that may be drawn into: top <= y < bottom
        int x0;                         // the plot's first column
        int* drawnTop;                  // per column of the plot
        int* drawnBottom;

        void blend (int x, int y, Rgb c, int a256) const noexcept
        {
            blendPixel (data + (size_t) y * (size_t) stride + (size_t) x * 4, c, a256);
        }

        /** One column filled from ya down to yb, its two ends smoothed. */
        void span (int x, float ya, float yb, Rgb c, float alpha) const noexcept
        {
            ya = juce::jmax (ya, (float) top);
            yb = juce::jmin (yb, (float) bottom);
            if (yb <= ya)
                return;
            const int r0 = (int) ya, r1 = juce::jmin (bottom - 1, (int) std::ceil (yb) - 1);
            drawnTop[x - x0] = juce::jmin (drawnTop[x - x0], r0);
            drawnBottom[x - x0] = juce::jmax (drawnBottom[x - x0], r1 + 1);
            if (r0 >= r1)
            {
                blend (x, r0, c, (int) (alpha * (yb - ya) * 256.0f));
                return;
            }
            blend (x, r0, c, (int) (alpha * ((float) (r0 + 1) - ya) * 256.0f));
            const int full = (int) (alpha * 256.0f);
            for (int r = r0 + 1; r < r1; ++r)
                blend (x, r, c, full);
            blend (x, r1, c, (int) (alpha * (yb - (float) r1) * 256.0f));
        }

        /** A line through y[0..n), one value to a column of the plot, `thick` pixels thick.
            Columns with `skip` set are left out. */
        void line (const float* y, const unsigned char* skip, int n, float thick, Rgb c, float alpha) const noexcept
        {
            for (int i = 0; i < n; ++i)
            {
                if (skip != nullptr && skip[i] != 0)
                    continue;
                const float before = i > 0 && (skip == nullptr || skip[i - 1] == 0) ? 0.5f * (y[i - 1] + y[i]) : y[i];
                const float after = i + 1 < n && (skip == nullptr || skip[i + 1] == 0) ? 0.5f * (y[i] + y[i + 1]) : y[i];
                const float lo = juce::jmin (before, after, y[i]), hi = juce::jmax (before, after, y[i]);
                const float slope = after - before;
                const float half = 0.5f * thick * juce::jmin (3.0f, std::sqrt (1.0f + slope * slope));
                span (x0 + i, lo - half, hi + half, c, alpha);
            }
        }
    };
}

GraphView::GraphView()
{
    pointDb.fill (-120.0f);
    pointTarget.fill (-120.0f);
    // Opaque: what lies behind it is drawn into the backdrop once (see BandView).
    setOpaque (true);
    setTooltip ("What De-Honk is doing across the spectrum. Above, the cut that reaches the output now: a line hanging from 0 dB, "
                "each dip in its range's colour, with a pale shape behind it for the deepest it has been in the last second or so. "
                "Below, in blue, the mix going out (its shape only: it is not on the cut's scale), and in red under a dashed line what the cut takes out of it. "
                "Click a range to work on it alone. While Delta is on, a click on a range plays only what that range removes: "
                "click it again, or outside the ranges, for all of it. "
                "Drag the handles between the ranges, the Threshold (the flag on the level bar at the left) "
                "and Max Cut (the dashed line, which steps where a range has a limit of its own): Shift moves one finely, a double-click puts it back.");
}

void GraphView::setFocus (int range)
{
    range = juce::jlimit (-1, (int) kSnapRange, range);
    if (range != focus)
    {
        focus = range;
        ask (getLocalBounds());
    }
}

void GraphView::visibilityChanged()
{
    // Out of sight (the window is showing the pond) it keeps nothing: its pictures are let go, and
    // made again when it is next shown.
    if (isVisible())
        return;
    plain = picture = juce::Image();
    layoutScale = 0.0f;
    col = {};
    curvesReady = dressed = false;
    pictureStale = true;
    pointDb.fill (-120.0f);
    pointTarget.fill (-120.0f);
    std::fill (std::begin (cut), std::end (cut), 0.0f);
    snapHeld = guardHeld = deepest = deepestShown = 0.0f;
    under = false;
    // Whatever input was written before it is shown again is old: the count is noted then, and
    // only what arrives after it is analysed.
    primed = false;
}

GraphView::Timing GraphView::timing (bool reset)
{
    Timing t = stats;
    if (t.paints > 0)
    {
        t.paintMs /= t.paints;
        t.pixelsMs /= t.paints;
        t.windowMs /= t.paints;
        t.overMs /= t.paints;
    }
    if (t.updates > 0) t.updateMs /= t.updates;
    if (reset)
        stats = {};
    return t;
}

//==============================================================================
juce::Rectangle<int> GraphView::plot() const noexcept
{
    // Inside the card: a row along the top for the key to the picture (and the window's switch
    // between its two views, which lies over its right-hand end), a column on the left for the
    // level bar and the Threshold's grip, one on the right for the cut scale, a row along the
    // bottom for the frequency marks.
    return getLocalBounds().reduced (inset).withTrimmedLeft (gutterLeft).withTrimmedRight (gutterRight).withTrimmedBottom (gutterBottom).withTrimmedTop (legendRow);
}

juce::Rectangle<float> GraphView::meter() const noexcept
{
    // The gutter on the left, from the card inwards: the level bar's marks, the bar, and the
    // Threshold's flag between the bar and the plot. The bar stands beside the mix's lane only:
    // it is the mix's level, and nothing on it lines up with the cut's scale.
    const auto p = plot().toFloat();
    return { p.getX() - (float) gutterLeft + 22.0f, laneY(), 12.0f, p.getBottom() - laneY() };
}

float GraphView::xForHz (float hz) const noexcept
{
    const auto p = plot();
    return (float) p.getX() + (float) p.getWidth() * axisUnits (hz) / axisSpan;
}

float GraphView::hzForX (float x) const noexcept
{
    const auto p = plot();
    return axisHz (axisSpan * (x - (float) p.getX()) / (float) juce::jmax (1, p.getWidth()));
}

float GraphView::yForLevel (float db) const noexcept
{
    const auto bar = meter();
    return bar.getBottom() - bar.getHeight() * juce::jlimit (0.0f, 1.0f, (db - thresholdFloorDb) / -thresholdFloorDb);
}

float GraphView::laneY() const noexcept
{
    const auto p = plot().toFloat();
    return p.getY() + std::round (p.getHeight() * laneAt);
}

float GraphView::maxCutHeightPerDb() const noexcept
{
    return juce::jmax (1.0f, laneY() - cutFoot - ((float) plot().getY() + cutTop)) / cutScaleDb;
}

float GraphView::yForCut (float db) const noexcept
{
    return (float) plot().getY() + cutTop + db * maxCutHeightPerDb();
}

juce::String GraphView::thresholdHelp() const
{
    return "The bar at the left, beside the mix, is the level of the whole mix in dBFS, which is what the Threshold is compared with: "
           "it turns red once the mix is over the Threshold.";
}

float GraphView::handleValue (int handle) const noexcept
{
    return handle == thresholdHandle ? state.thresholdDb : handle == maxCutHandle ? state.maxCutDb
         : handle >= 0 && handle < kNumAllEdges ? state.edgeHz[handle] : 0.0f;
}

int GraphView::handleAt (juce::Point<float> at) const noexcept
{
    const auto p = plot().toFloat();
    const float yThreshold = yForLevel (state.thresholdDb);

    // 1. An edge's round handle at the top of its line.
    for (int e = 0; e < kNumAllEdges; ++e)
        if (at.getDistanceFrom ({ xForHz (state.edgeHz[e]), p.getY() + 2.0f }) < 9.0f)
            return e;

    // 2. The Threshold's grip beside the level bar (anywhere in the gutter near its height).
    if (at.x < p.getX() && at.x >= meter().getX() - 3.0f && std::abs (at.y - yThreshold) < 9.0f)
        return thresholdHandle;

    if (! p.expanded (0.0f, 6.0f).contains (at))
        return noHandle;

    // 3. Max Cut's line across the cut's lane.
    if (std::abs (at.y - yForCut (state.maxCutDb)) < 5.0f)
        return maxCutHandle;

    // 4. An edge anywhere along its line.
    int best = noHandle;
    float bestD = 6.0f;
    for (int e = 0; e < kNumAllEdges; ++e)
    {
        const float d = std::abs (at.x - xForHz (state.edgeHz[e]));
        if (d < bestD) { bestD = d; best = e; }
    }
    return best;
}

juce::Rectangle<float> GraphView::snapTab() const noexcept
{
    const float x0 = xForHz (snapLowHz), x1 = xForHz (snapHighHz);
    return { x0, laneY(), x1 - x0, snapTabHeight };
}

int GraphView::rangeAt (juce::Point<float> at) const noexcept
{
    if (! plot().toFloat().contains (at))
        return -2;
    if (snapTab().contains (at))
        return kSnapRange;
    const float hz = hzForX (at.x);
    for (int r = 0; r < kNumRanges; ++r)
        if (hz >= state.edgeHz[r] && hz < state.edgeHz[r + 1])
            return r;
    return -1;
}

void GraphView::pointerMoved (juce::Point<float> at, int handle)
{
    // While Delta is on, the range under the pointer is marked: a click there plays it alone.
    const int now = handle == noHandle ? rangeAt (at) : -2;
    if (now == hoverRange)
        return;
    hoverRange = now;
    if (state.soloHonk)
        ask (movingArea());
}

juce::MouseCursor GraphView::cursorOffHandles (juce::Point<float> at) const
{
    return rangeAt (at) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor;
}

void GraphView::clickedOffHandles (juce::Point<float> at)
{
    const int range = rangeAt (at);
    if (range >= -1 && onRangeClicked != nullptr)
        onRangeClicked (range);
}

juce::Rectangle<int> GraphView::movingArea() const noexcept
{
    // Everything that changes from one picture to the next: the plot, the level bar beside it and
    // the handles that stand a little proud of its top.
    return getLocalBounds().reduced (2, 0).withTop (plot().getY() - 7).withBottom (plot().getBottom() + 2);
}

//==============================================================================
void GraphView::update (const BandViewState& s, double seconds)
{
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    const float dt = (float) juce::jlimit (0.0, 0.25, seconds);

    // Does anything that is drawn from the state itself differ?
    bool changed = s.hasFrame != state.hasFrame || s.soloHonk != state.soloHonk || s.diff != state.diff
                   || ! juce::exactlyEqual (s.thresholdDb, state.thresholdDb) || ! juce::exactlyEqual (s.maxCutDb, state.maxCutDb)
                   || ! juce::exactlyEqual (s.mix, state.mix) || s.channelsApart != state.channelsApart
                   || s.frame.keyed != state.frame.keyed || ! juce::exactlyEqual (s.lowCapDb, state.lowCapDb);
    const bool responseChanged = ! juce::exactlyEqual (s.mix, state.mix);
    // (The range that is lit is part of the backdrop: Delta going on or off, or to another range, changes it.)
    bool backdropChanged = s.bypass != state.bypass || s.snapOn != state.snapOn
                           || (s.soloHonk ? s.soloRange : kSoloAll) != (state.soloHonk ? state.soloRange : kSoloAll);
    for (int e = 0; e < kNumAllEdges; ++e)
        backdropChanged = backdropChanged || ! juce::exactlyEqual (s.edgeHz[e], state.edgeHz[e]);
    for (int r = 0; r < kNumRanges; ++r)
    {
        backdropChanged = backdropChanged || s.rangeOn[r] != state.rangeOn[r];
        changed = changed || ! juce::exactlyEqual (s.rangeCapDb[r], state.rangeCapDb[r]);
    }
    if (s.frame.keyed)
        for (int k = 0; k < kMaxBands && ! changed; ++k)
            changed = (s.frame.dialogue[k] > 0.3f) != (state.frame.dialogue[k] > 0.3f);
    state = s;
    moving = false;

    // The spectrum: taken again whenever a sixtieth of a second or so of new input has arrived;
    // each point goes up quickly and falls back slowly. With nothing arriving, it falls away.
    sinceInput += dt;
    sinceAnalysis += dt;
    const double fs = sampleRate != nullptr ? sampleRate() : 0.0;
    if (readInput != nullptr && fs > 8000.0)
    {
        if (! juce::exactlyEqual (fs, spectrum.preparedFor()))
        {
            spectrum.prepare (fs);
            samples.assign ((size_t) spectrum.samplesNeeded(), 0.0f);
        }
        if (sinceAnalysis > 0.012 || ! primed)
        {
            const auto written = readInput (samples.data(), (int) samples.size());
            if (! primed)
            {
                // Just shown: whatever is there is from before, and is not looked at.
                primed = true;
                inputSeen = inputFreshFrom = written;
                lastInputMs = t0;
            }
            else if (written != inputSeen)
            {
                // After a gap (the host had stopped, or the window was away) what was there
                // before it is old too. Old sound is taken as silence.
                if (t0 - lastInputMs > 150.0)
                    inputFreshFrom = inputSeen;
                const auto fresh = written - juce::jmin (written, inputFreshFrom);
                const size_t old = samples.size() - (size_t) juce::jmin ((std::uint64_t) samples.size(), fresh);
                std::fill (samples.begin(), samples.begin() + (std::ptrdiff_t) old, 0.0f);
                inputSeen = written;
                lastInputMs = t0;
                sinceInput = sinceAnalysis = 0.0;
                spectrum.analyse (samples.data(), pointTarget.data());
            }
        }
    }
    if (sinceInput > 0.15)
        pointTarget.fill (-120.0f);
    {
        // (A point counts as moving only where it can be seen: from a little under the foot of the lane.)
        const float up = 1.0f - std::exp (-dt / 0.035f), fall = 22.0f * dt;
        for (size_t i = 0; i < pointDb.size(); ++i)
        {
            const float target = juce::jmax (-120.0f, pointTarget[i]), was = pointDb[i];
            pointDb[i] = target > was ? was + (target - was) * up : juce::jmax (target, was - fall);
            if (std::abs (target - pointDb[i]) < 0.05f)
                pointDb[i] = target;
            moving = moving || (! juce::exactlyEqual (was, pointDb[i]) && juce::jmax (was, pointDb[i]) > specLowDb - 10.0f);
        }
    }

    // The cuts follow the frames smoothly, so that the curve moves at every refresh of the screen
    // and not only when a frame arrives.
    const bool live = s.hasFrame && ! s.bypass;
    const float step = 1.0f - std::exp (-dt / 0.022f);
    const int n = juce::jlimit (0, kMaxBands, s.frame.numBands);
    for (int k = 0; k < kMaxBands; ++k)
    {
        const float target = live && k < n ? s.frame.cutDb[k] : 0.0f;
        const float next = std::abs (target - cut[k]) < 0.01f ? target : cut[k] + (target - cut[k]) * step;
        moving = moving || ! juce::exactlyEqual (next, cut[k]);
        cut[k] = next;
    }
    const float click = live && s.snapOn ? s.frame.snapCutDb : 0.0f;
    const float snapWas = snapHeld;
    snapHeld = click > snapHeld ? click : juce::jmax (0.0f, snapHeld - 30.0f * dt);
    moving = moving || ! juce::exactlyEqual (snapWas, snapHeld);

    // The level bar, and the lamps and the reading in the corner.
    const float prog = s.hasFrame ? s.frame.programDb : -120.0f;
    programme = prog > programme ? prog : juce::jmax (prog, programme - 40.0f * dt);
    const bool overWas = over;
    over = s.hasFrame && s.frame.activity > (over ? 0.005f : 0.03f);
    // The bar is drawn again once the level has moved by a fraction of a pixel from where it was drawn.
    const float levelNow = juce::jmax (thresholdFloorDb - 3.0f, programme);
    const bool levelBar = over != overWas || std::abs (levelNow - levelShown) > 0.02f;
    if (levelBar)
        levelShown = levelNow;
    const float guard = live ? s.frame.guard : 0.0f, guardWas = guardHeld;
    guardHeld = guard > guardHeld ? guard : juce::jmax (0.0f, guardHeld - 2.0f * dt);
    bool readings = (guardWas > 0.15f) != (guardHeld > 0.15f);

    if (layoutScale <= 0.0f)
    {
        curvesReady = false;        // not laid out yet: the first picture works them out
        ask (getLocalBounds());
    }
    else
    {
        if (moving || holding || backdropChanged || responseChanged || ! curvesReady)
            workOutCurves (dt);

        // The reading is the deepest point of the curve as it is drawn in this same picture, in
        // steps of half a decibel; it keeps a step until the curve has left it by a little more
        // than half of one, so that it does not flicker between two.
        const float step05 = std::round (deepest * 2.0f) * 0.5f;
        if (! juce::exactlyEqual (step05, deepestShown) && (std::abs (deepest - deepestShown) > 0.3f || deepest < 0.02f))
        {
            deepestShown = step05;
            readings = true;
        }
        // Not cutting because the mix is under the Threshold: said in place of "cut 0.0 dB".
        const bool underNow = live && ! over && deepestShown < 0.25f && programme > -90.0f && s.thresholdDb > alwaysAtOrBelowDb;
        readings = readings || underNow != under;
        under = underNow;

        // One rectangle for the window to take again, whatever has moved in it.
        if (backdropChanged)
            ask (getLocalBounds());
        else if (moving || holding || changed || levelBar || readings)
            ask (movingArea());
    }

    const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
    stats.updateMs += ms;
    stats.updateWorstMs = juce::jmax (stats.updateWorstMs, ms);
    ++stats.updates;
}

void GraphView::ask (juce::Rectangle<int> area)
{
    area = area.getIntersection (getLocalBounds());
    if (area.isEmpty())
        return;
    if (askedToRepaint != nullptr)
        askedToRepaint->push_back (area);
    repaint (area);
}

//==============================================================================
GraphView::BackdropKey GraphView::keyFor (float scale) const noexcept
{
    BackdropKey key {};
    size_t i = 0;
    key[i++] = state.bypass ? 1.0f : 0.0f;
    key[i++] = (float) getWidth();
    key[i++] = (float) getHeight();
    key[i++] = scale;
    key[i++] = (float) getX();
    key[i++] = (float) getY();
    key[i++] = getParentComponent() != nullptr ? (float) getParentWidth() : 0.0f;
    key[i++] = getParentComponent() != nullptr ? (float) getParentHeight() : 0.0f;
    return key;
}

GraphView::Dress GraphView::dressNow() const noexcept
{
    Dress d;
    for (int e = 0; e < kNumAllEdges; ++e)
        d.edgeHz[(size_t) e] = state.edgeHz[e];
    for (int r = 0; r < kNumRanges; ++r)
        d.on[(size_t) r] = state.rangeOn[r];
    d.on[(size_t) kSnapRange] = state.snapOn;
    d.lit = lit();
    return d;
}

void GraphView::renderBase (float scale)
{
    // Everything outside the plot, which stays put whatever the ranges are doing: the window's
    // background behind the view, the card, the key along the top, the marks of the three scales
    // and the level bar's well. Made again only when the size, the scale, the place in the window
    // or Bypass changes. The plot itself is drawn by dress().
    const int w = juce::jmax (1, juce::roundToInt ((float) getWidth() * scale)), h = juce::jmax (1, juce::roundToInt ((float) getHeight() * scale));
    if (plain.getWidth() != w || plain.getHeight() != h)
    {
        plain = juce::Image (juce::Image::ARGB, w, h, true, juce::SoftwareImageType());
        // The picture goes to the window at every refresh. On the Mac a native image is handed
        // over as it is; one of JUCE's own would be copied whole each time.
       #if JUCE_MAC
        picture = juce::Image (juce::Image::ARGB, w, h, false, juce::NativeImageType());
       #else
        picture = juce::Image (juce::Image::ARGB, w, h, false, juce::SoftwareImageType());
       #endif
    }
    else
        plain.clear (plain.getBounds());

    const auto card = getLocalBounds().toFloat().reduced (toy::outline * 0.5f);
    const auto p = plot().toFloat();
    const bool asleep = state.bypass;
    {
        juce::Graphics g (plain);
        g.addTransform (juce::AffineTransform::scale (scale));

        if (auto* parent = getParentComponent())
        {
            juce::Graphics::ScopedSaveState behind (g);
            g.setOrigin (-getPosition());
            parent->paint (g);
        }
        else
            g.fillAll (toy::cream);

        g.setColour (toy::paper);
        g.fillRoundedRectangle (card, toy::cardCorner);

        // Frequency marks under the plot; the first and the last are kept inside its width.
        for (const auto& mark : { std::pair<float, const char*> { 20.0f, "20" }, { 50.0f, "50" }, { 100.0f, "100" }, { 200.0f, "200" }, { 500.0f, "500" },
                                  { 1000.0f, "1k" }, { 2000.0f, "2k" }, { 5000.0f, "5k" }, { 10000.0f, "10k" }, { 20000.0f, "20k" } })
        {
            const float x = xForHz (mark.first);
            const auto& text = shaped (mark.second, bodyFace, 9.5f);
            g.setColour (toy::ink.withAlpha (0.25f));
            g.fillRect (juce::Rectangle<float> (x - 0.5f, p.getBottom(), 1.0f, 4.0f));
            g.setColour (toy::ink.withAlpha (0.7f));
            const float left = juce::jlimit (p.getX(), p.getRight() - text.width, x - text.width * 0.5f);
            drawShaped (g, text, juce::Rectangle<float> (left, p.getBottom() + 4.0f, text.width, 11.0f), false);
        }

        // The cut's scale, to the right of its lane.
        for (const auto& mark : { std::pair<float, const char*> { 0.0f, "0 dB" }, { 3.0f, "-3" }, { 6.0f, "-6" }, { 9.0f, "-9" }, { 12.0f, "-12" } })
        {
            const float y = yForCut (mark.first);
            g.setColour (toy::ink.withAlpha (0.25f));
            g.fillRect (juce::Rectangle<float> (p.getRight(), y - 0.5f, 3.0f, 1.0f));
            g.setColour (toy::ink.withAlpha (0.7f));
            drawShaped (g, shaped (mark.second, bodyFace, 9.0f), juce::Rectangle<float> (p.getRight() + 5.0f, y - 6.0f, (float) gutterRight - 6.0f, 12.0f), false);
        }

        // The key to the picture, along the top.
        {
            float x = p.getX() + 2.0f;
            const float y = (float) inset + 1.0f, rowHeight = 14.0f;
            auto entry = [&] (const char* name, int kind)
            {
                const auto& text = shaped (name, nameFace, 8.5f);
                const juce::Rectangle<float> swatch (x, y + rowHeight * 0.5f - 4.0f, 12.0f, 8.0f);
                if (kind == 0)
                {
                    g.setColour (asleep ? toy::grey : toy::water);
                    g.fillRoundedRectangle (swatch, 2.5f);
                }
                else if (kind == 1)
                {
                    // Red under a dashed line, as in the picture.
                    g.setColour (toy::jacketRed.withAlpha (asleep ? 0.35f : 1.0f));
                    g.fillRect (swatch.withTrimmedTop (1.5f));
                    g.setColour (toy::ink.withAlpha (asleep ? 0.4f : 1.0f));
                    for (float dx : { 0.0f, 4.5f, 9.0f })
                        g.fillRect (juce::Rectangle<float> (swatch.getX() + dx, swatch.getY() + 0.5f, 3.0f, 1.0f));
                }
                else if (kind == 2)
                {
                    g.setColour (toy::ink);
                    g.fillRect (swatch.withSizeKeepingCentre (12.0f, toy::outline));
                }
                else
                {
                    // A pale shape hanging from the line.
                    g.setColour (toy::ink.withAlpha (0.16f));
                    g.fillRect (swatch.withTrimmedTop (1.0f));
                    g.setColour (toy::ink.withAlpha (0.45f));
                    g.fillRect (swatch.withHeight (1.0f));
                }
                g.setColour (toy::ink.withAlpha (0.7f));
                drawShaped (g, text, juce::Rectangle<float> (x + 17.0f, y, text.width, rowHeight), false);
                x += 17.0f + text.width + 16.0f;
            };
            entry ("the cut now", 2);
            entry ("deepest lately", 3);
            entry ("the mix, shape only", 0);
            entry ("taken out", 1);
        }

        // The level bar: its well, its own scale in dBFS to its left, and its name.
        {
            const auto well = meter();
            g.setColour (toy::skyPale);
            g.fillRoundedRectangle (well, 6.0f);
            g.setColour (toy::ink);
            g.drawRoundedRectangle (well, 6.0f, toy::outline);
            for (const auto& mark : { std::pair<float, const char*> { 0.0f, "0" }, { -12.0f, "-12" }, { -24.0f, "-24" }, { -36.0f, "-36" }, { -48.0f, "-48" } })
            {
                const float y = yForLevel (mark.first);
                g.setColour (toy::ink.withAlpha (0.35f));
                g.fillRect (juce::Rectangle<float> (well.getX() - 4.0f, y - 0.5f, 3.0f, 1.0f));
                const auto& text = shaped (mark.second, bodyFace, 8.5f);
                g.setColour (toy::ink.withAlpha (0.7f));
                drawShaped (g, text, juce::Rectangle<float> (well.getX() - 6.0f - text.width, juce::jmax (card.getY() + 2.0f, y - 6.0f), text.width, 12.0f), false);
            }
            g.setColour (toy::ink.withAlpha (0.6f));
            const auto& text = shaped ("level", nameFace, 8.5f);
            drawShaped (g, text, juce::Rectangle<float> (juce::jmax (card.getX() + 3.0f, well.getCentreX() - text.width * 0.5f), p.getBottom() + 4.0f, text.width, 11.0f), false);
        }

        g.setColour (toy::ink);
        g.drawRect (p.expanded (toy::outline), toy::outline);      // the frame lies just outside the plot
        g.drawRoundedRectangle (card, toy::cardCorner, toy::outline);
    }
    dressed = false;
    pictureStale = true;
}

void GraphView::drawPlotGround (juce::Graphics& g) const
{
    // The plot with nothing in it: paper, the frequency grid through both lanes, and the cut's
    // scale across its own lane only.
    const auto p = plot().toFloat();
    g.setColour (toy::paper);
    g.fillRect (p);

    // A faint rule at every step, a clearer one where there is a mark.
    for (float decade = 10.0f; decade < highHz; decade *= 10.0f)
        for (int i = 1; i < 10; ++i)
        {
            const float hz = decade * (float) i;
            if (hz <= lowHz || hz >= highHz)
                continue;
            g.setColour (toy::ink.withAlpha (i == 1 || i == 2 || i == 5 ? 0.14f : 0.055f));
            g.fillRect (juce::Rectangle<float> (xForHz (hz) - 0.5f, p.getY(), 1.0f, p.getHeight()));
        }

    // 0 dB of cut, and a light rule every 3 dB under it.
    for (float db : { 3.0f, 6.0f, 9.0f, 12.0f })
    {
        g.setColour (toy::ink.withAlpha (0.11f));
        g.fillRect (juce::Rectangle<float> (p.getX(), yForCut (db) - 0.5f, p.getWidth(), 1.0f));
    }
    g.setColour (toy::ink.withAlpha (0.3f));
    g.fillRect (juce::Rectangle<float> (p.getX(), yForCut (0.0f) - 0.5f, p.getWidth(), 1.0f));
}

void GraphView::dress (float scale, int fromColumn, int toColumn)
{
    // The plot's columns from one to another, in the backdrop the pictures are put together from:
    // the empty plot, each range's stretch in its colour over it and its name, and the line
    // between the two lanes. When an edge is dragged only the columns it has passed over are
    // done again.
    const auto pd = plot().toFloat() * scale;
    const int px0 = juce::roundToInt (pd.getX()), px1 = juce::roundToInt (pd.getRight()), py0 = juce::roundToInt (pd.getY()), py1 = juce::roundToInt (pd.getBottom());
    fromColumn = juce::jlimit (px0, px1, fromColumn);
    toColumn = juce::jlimit (px0, px1, toColumn);
    if (toColumn <= fromColumn || py1 <= py0)
        return;
    const juce::Rectangle<int> area (fromColumn, py0, toColumn - fromColumn, py1 - py0);     // in the image's pixels

    const auto p = plot().toFloat();
    const bool asleep = state.bypass;
    juce::Graphics g (plain);
    g.reduceClipRegion (area);
    g.addTransform (juce::AffineTransform::scale (scale));
    drawPlotGround (g);

    // Each range's stretch, in its colour. The ranges that are not lit are paler.
    for (int r = 0; r < kNumRanges; ++r)
    {
        const float x0 = xForHz (state.edgeHz[r]), x1 = xForHz (state.edgeHz[r + 1]);
        if (x1 <= x0)
            continue;
        const bool on = state.rangeOn[r] && ! asleep;
        g.setColour ((on ? toy::range (r) : toy::grey).withAlpha ((on ? 0.30f : 0.14f) * (inFocus (r) ? 1.0f : 0.35f)));
        g.fillRect (juce::Rectangle<float> (x0, p.getY(), x1 - x0, p.getHeight()));
    }

    for (int r = 0; r < kNumRanges; ++r)
    {
        const float x0 = xForHz (state.edgeHz[r]), x1 = xForHz (state.edgeHz[r + 1]), indent = 12.0f;
        const auto& text = shaped (rangeLabel (r), nameFace, 9.5f);
        if (text.width > x1 - x0 - indent - 2.0f)
            continue;
        g.setColour (toy::ink.withAlpha ((state.rangeOn[r] && ! asleep ? 0.85f : 0.35f) * (inFocus (r) ? 1.0f : 0.5f)));
        drawShaped (g, text, juce::Rectangle<float> (x0 + indent, p.getY() + 4.0f, text.width, 12.0f), false);
    }

    // The line between the cut's lane and the mix's.
    g.setColour (toy::ink.withAlpha (0.55f));
    g.fillRect (juce::Rectangle<float> (p.getX(), laneY() - 0.5f, p.getWidth(), 1.0f));

    // Snap's tab: its band lies across other ranges, so it has no stretch of its own. It hangs
    // under that line, over the band of the mix that Snap listens to.
    {
        const auto tab = snapTab();
        const bool on = state.snapOn && ! asleep, mine = inFocus (kSnapRange);
        juce::Path shape;
        shape.addRoundedRectangle (tab.getX(), tab.getY(), tab.getWidth(), tab.getHeight(), 5.0f, 5.0f, false, false, true, true);
        g.setColour ((on ? toy::click : toy::grey.interpolatedWith (toy::paper, 0.4f)).withAlpha (mine ? 0.95f : 0.4f));
        g.fillPath (shape);
        g.setColour (toy::ink.withAlpha ((on ? 0.8f : 0.4f) * (mine ? 1.0f : 0.5f)));
        g.strokePath (shape, juce::PathStrokeType (1.0f));
        const auto& text = shaped (rangeLabel (kSnapRange), nameFace, 9.0f);
        if (text.width < tab.getWidth() - 4.0f)
        {
            g.setColour (toy::ink.withAlpha ((on ? 0.9f : 0.45f) * (mine ? 1.0f : 0.55f)));
            drawShaped (g, text, tab.withTrimmedBottom (1.0f), true);
        }
    }

    // The plot's frame.
    g.setColour (toy::ink);
    g.drawRect (p.expanded (toy::outline), toy::outline);      // the frame lies just outside the plot
}

void GraphView::dressWhatChanged (float scale)
{
    const auto now = dressNow();
    const auto p = plot();
    const auto column = [scale] (float x) { return juce::roundToInt (x * scale); };
    if (! dressed || now.on != dressedFor.on || now.lit != dressedFor.lit)
    {
        dress (scale, column ((float) p.getX()), column ((float) p.getRight()));
        pictureStale = true;
    }
    else if (now.edgeHz != dressedFor.edgeHz)
    {
        // An edge has moved: the stretch between the edge before it and where it has got to (or
        // was), and the start of the range after it, where that range's name is.
        float x0 = (float) p.getRight(), x1 = (float) p.getX();
        for (int e = 0; e < kNumAllEdges; ++e)
            if (! juce::exactlyEqual (now.edgeHz[(size_t) e], dressedFor.edgeHz[(size_t) e]))
            {
                const float was = xForHz (dressedFor.edgeHz[(size_t) e]), is = xForHz (now.edgeHz[(size_t) e]);
                const float before = e > 0 ? juce::jmin (xForHz (dressedFor.edgeHz[(size_t) e - 1]), xForHz (now.edgeHz[(size_t) e - 1])) : juce::jmin (was, is);
                x0 = juce::jmin (x0, before - 2.0f, was - 2.0f, is - 2.0f);
                x1 = juce::jmax (x1, juce::jmax (was, is) + 72.0f);
            }
        const int from = juce::jlimit (col.x0, col.x1, column (x0)), to = juce::jlimit (col.x0, col.x1, column (x1));
        dress (scale, from, to);
        // Those columns of the picture are put back whole from the new backdrop.
        if (! pictureStale && (int) col.first.size() == col.x1 - col.x0)
            for (int c = from - col.x0; c < to - col.x0; ++c)
            {
                col.drawnTop[0][(size_t) c] = col.y0;
                col.drawnBottom[0][(size_t) c] = col.y1;
            }
        else
            pictureStale = true;
    }
    dressed = true;
    dressedFor = now;

    // How strongly the mix's colour is laid on in each column: paler outside the range that is lit.
    const bool asleep = state.bypass;
    const int strong = asleep ? 192 : 128, pale = asleep ? 102 : 51;
    const int only = lit();
    const float f0 = only < 0 ? lowHz : only < kNumRanges ? state.edgeHz[only] : snapLowHz;
    const float f1 = only < 0 ? highHz : only < kNumRanges ? state.edgeHz[only + 1] : snapHighHz;
    for (size_t i = 0; i < col.fillAlpha.size(); ++i)
        col.fillAlpha[i] = only < 0 || (col.hz[i] >= f0 && col.hz[i] < f1) ? strong : pale;
}

bool GraphView::layOutColumns (float scale)
{
    // The plot in the picture's pixels, and for each of its columns what does not change from one
    // picture to the next: its frequency, as the bells and Snap's band see it, and its range.
    const auto p = plot().toFloat() * scale;
    const int x0 = juce::roundToInt (p.getX()), x1 = juce::roundToInt (p.getRight()), y0 = juce::roundToInt (p.getY()), y1 = juce::roundToInt (p.getBottom());
    const double fs = sampleRate != nullptr && sampleRate() > 8000.0 ? sampleRate() : 48000.0;
    std::array<float, kNumAllEdges> edges {};
    for (int e = 0; e < kNumAllEdges; ++e)
        edges[(size_t) e] = state.edgeHz[e];
    const bool same = juce::exactlyEqual (scale, layoutScale) && x0 == col.x0 && x1 == col.x1 && y0 == col.y0 && y1 == col.y1 && juce::exactlyEqual (fs, col.fs);
    if (same && edges == columnEdges)
        return false;

    const int n = juce::jmax (1, x1 - x0);
    if (! same)
    {
        const bool resized = n != (int) col.hz.size();
        layoutScale = scale;
        col.x0 = x0; col.x1 = x0 + n; col.y0 = y0; col.y1 = juce::jmax (y0 + 1, y1);
        col.yLane = juce::jlimit (col.y0, col.y1, juce::roundToInt (laneY() * scale));
        col.fs = fs;
        const Tuning tune;
        for (auto* v : { &col.hz, &col.tilt, &col.snapRe, &col.snapIm, &col.point, &col.hRe, &col.hIm, &col.in, &col.bell, &col.total,
                         &col.yIn, &col.yOut, &col.yBell, &col.yCut, &col.yHold })
            v->resize ((size_t) n);
        col.warp.resize ((size_t) n);
        col.range.resize ((size_t) n);
        col.skip.resize ((size_t) n);
        col.fillAlpha.assign ((size_t) n, 0);
        col.first.resize ((size_t) n);
        col.firstShown.resize ((size_t) n);
        for (int k = 0; k < 2; ++k)
        {
            col.drawnTop[k].assign ((size_t) n, 0);
            col.drawnBottom[k].assign ((size_t) n, 0);
        }
        if (resized)
        {
            col.hold.assign ((size_t) n, 0.0f);
            col.holdAge.assign ((size_t) n, 0.0f);
            col.heldBySnap.assign ((size_t) n, 0);
        }
        const float pointsPerOctave = (float) (InputSpectrum::numPoints - 1) / std::log2 (highHz / lowHz);
        for (int c = 0; c < n; ++c)
        {
            const double hz = (double) axisHz (axisSpan * ((float) c + 0.5f) / (float) n);
            col.hz[(size_t) c] = (float) hz;
            col.warp[(size_t) c] = response::warped (hz, fs);
            col.tilt[(size_t) c] = tiltDbPerOctave * (float) std::log2 (hz / 1000.0);
            col.point[(size_t) c] = juce::jlimit (0.0f, (float) (InputSpectrum::numPoints - 1), pointsPerOctave * (float) std::log2 (hz / (double) lowHz));
            const auto band = response::snapBand (hz, fs, tune.clickLowHz, tune.clickHighHz);
            col.snapRe[(size_t) c] = (float) band.real();
            col.snapIm[(size_t) c] = (float) band.imag();
        }
        pictureStale = true;
        curvesReady = false;
    }

    // A dip takes the colour of the range it is in; beyond the outermost edges, of the nearest.
    columnEdges = edges;
    for (int c = 0; c < n; ++c)
    {
        const float hz = col.hz[(size_t) c];
        int range = hz < edges[0] ? 0 : kNumRanges - 1;
        for (int r = 0; r < kNumRanges; ++r)
            if (hz >= edges[(size_t) r] && hz < edges[(size_t) r + 1])
                range = r;
        col.range[(size_t) c] = (unsigned char) range;
    }
    return ! same;
}

void GraphView::workOutCurves (float seconds)
{
    const int n = (int) col.hz.size();
    if (n <= 0 || layoutScale <= 0.0f)
        return;
    const float scale = layoutScale;
    const bool asleep = state.bypass;

    // The mix: the points' levels carried to every column along a smooth curve.
    for (int c = 0; c < n; ++c)
    {
        const float u = col.point[(size_t) c];
        const int i = juce::jlimit (0, InputSpectrum::numPoints - 2, (int) u);
        const float t = u - (float) i;
        const float p0 = pointDb[(size_t) juce::jmax (0, i - 1)], p1 = pointDb[(size_t) i], p2 = pointDb[(size_t) i + 1],
                    p3 = pointDb[(size_t) juce::jmin (InputSpectrum::numPoints - 1, i + 2)];
        const float db = p1 + 0.5f * t * (p2 - p0 + t * (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3 + t * (3.0f * (p1 - p2) + p3 - p0)));
        col.in[(size_t) c] = db + col.tilt[(size_t) c];
    }

    // The cut as it reaches the output. The bells are in series, so their responses multiply:
    // each open bell's is worked out at the columns near it, as a complex number, and gathered.
    // Snap's follows them. Mix then adds the untreated sound back, in time with the treated:
    // what comes out is 1 - mix + mix * H, and its size is what is drawn.
    const float mix = asleep ? 0.0f : juce::jlimit (0.0f, 1.0f, state.mix);
    std::fill (col.hRe.begin(), col.hRe.end(), 1.0f);
    std::fill (col.hIm.begin(), col.hIm.end(), 0.0f);
    bool anyBell = false;
    if (mix > 0.0f)
    {
        const Tuning tune;
        // A bell is an upper range's, with that range's Q, where the core has it so: its band lies
        // between the edges of an upper range that is switched on.
        const auto inUpperRange = [this] (float hz)
        {
            for (int u = 0; u < kNumUpper; ++u)
                if (state.rangeOn[kNumModules + u] && hz >= state.edgeHz[kNumEdges - 1 + u] && hz < state.edgeHz[kNumEdges + u])
                    return true;
            return false;
        };
        const int bands = juce::jlimit (0, kMaxBands, state.frame.numBands);
        for (int k = 0; k < bands; ++k)
        {
            if (! response::bellOpen (k, cut[k]))
                continue;
            anyBell = true;
            // (The frame's cut already has every limit taken off: Max Cut, a range's own, the one under 58 Hz.)
            const double depth = (double) juce::jmin (cut[k], cutScaleDb), hz = (double) state.frame.bandHz[k];
            const double q = response::bellQ (k, tune, inUpperRange (state.frame.bandHz[k]));
            const double centre = response::warped (hz, col.fs);
            const double a = std::exp (-depth * (std::log (10.0) / 40.0));
            // (Beyond an octave and a half or so either side a bell does next to nothing.)
            const int from = juce::jlimit (0, n - 1, (int) ((float) n * axisUnits ((float) hz * 0.33f) / axisSpan));
            const int to = juce::jlimit (0, n - 1, (int) ((float) n * axisUnits ((float) hz * 3.0f) / axisSpan));
            for (int c = from; c <= to; ++c)
            {
                const size_t i = (size_t) c;
                const auto h = output::Response { col.hRe[i], col.hIm[i] } * output::bell (col.warp[i] / centre, a, q);
                col.hRe[i] = h.re;
                col.hIm[i] = h.im;
            }
        }
    }
    const bool snapping = snapHeld > 0.05f && mix > 0.0f;
    const float snapAmount = snapping ? 1.0f - std::exp (-snapHeld * 0.11512925f) : 0.0f;

    // Where each curve lies in the picture, and the deepest the cut has been lately.
    const float base = yForCut (0.0f) * scale, perDb = maxCutHeightPerDb() * scale;
    const float specTop = (float) col.yLane + 3.0f * scale, specBottom = (float) col.y1;
    const float perSpecDb = (specBottom - specTop) / (specHighDb - specLowDb);
    holding = false;
    deepest = 0.0f;
    for (int c = 0; c < n; ++c)
    {
        const size_t i = (size_t) c;
        const output::Response bells { col.hRe[i], col.hIm[i] };
        const bool flat = ! anyBell || (juce::exactlyEqual (bells.re, 1.0f) && juce::exactlyEqual (bells.im, 0.0f));
        const float bell = flat ? 0.0f : output::reductionDb (bells, mix);
        const float total = snapping ? output::reductionDb (bells * output::snap (col.snapRe[i], col.snapIm[i], snapAmount), mix) : bell;
        col.bell[i] = juce::jmin (bell, total);
        col.total[i] = total;
        deepest = juce::jmax (deepest, total);
        if (total >= col.hold[i])
        {
            col.hold[i] = total;
            col.holdAge[i] = 0.0f;
            col.heldBySnap[i] = total - col.bell[i] > col.bell[i] ? 1 : 0;
        }
        else
        {
            col.holdAge[i] += seconds;
            if (col.holdAge[i] > holdForSeconds)
                col.hold[i] = juce::jmax (total, col.hold[i] - holdFallDbPerSecond * seconds);
        }
        holding = holding || col.hold[i] - total > 0.01f;

        col.yBell[i] = base + col.bell[i] * perDb;
        col.yCut[i] = base + total * perDb;
        col.yHold[i] = base + (asleep ? total : col.hold[i]) * perDb;
        col.yIn[i] = juce::jlimit (specTop, specBottom, specBottom - (col.in[i] - specLowDb) * perSpecDb);
        col.yOut[i] = juce::jlimit (specTop, specBottom, specBottom - (col.in[i] - total - specLowDb) * perSpecDb);
    }
    curvesReady = true;
}

void GraphView::compose()
{
    const float scale = layoutScale;
    const int width = picture.getWidth(), height = picture.getHeight();
    const int n = (int) col.hz.size(), rows = col.y1 - col.y0, laneRow = col.yLane - col.y0;
    const bool asleep = state.bypass;
    const juce::Image::BitmapData a (plain, juce::Image::BitmapData::readOnly);
    juce::Image::BitmapData out (picture, juce::Image::BitmapData::readWrite);
    const size_t rowBytes = (size_t) width * 4;
    const size_t left = (size_t) col.x0 * 4;
    const Rgb fill = rgb (asleep ? toy::grey : toy::water);

    // In each column the mix going out fills the rows of its lane from its level down, with the
    // mix's colour laid over the backdrop.
    for (int c = 0; c < n; ++c)
        col.first[(size_t) c] = juce::jlimit (laneRow, rows, (int) std::ceil (col.yOut[(size_t) c]) - col.y0);

    if (pictureStale)
    {
        // The whole picture again: the backdrop, and the mix's colour over it in its lane.
        for (int y = 0; y < height; ++y)
            std::memcpy (out.getLinePointer (y), a.getLinePointer (y), rowBytes);
        for (int r = laneRow; r < rows; ++r)
        {
            auto* dst = out.getLinePointer (col.y0 + r) + left;
            for (int c = 0; c < n; ++c)
                if (r >= col.first[(size_t) c])
                    blendPixel (dst + (size_t) c * 4, fill, col.fillAlpha[(size_t) c]);
        }
        pictureStale = false;
    }
    else
    {
        // Only what has moved: in each column, the rows between where the mix's level was and
        // where it is now, and the rows the lines and the dips were drawn over last time.
        const auto restore = [&] (int c, int top, int bottom)
        {
            top = juce::jmax (top, col.y0);
            bottom = juce::jmin (bottom, col.y1);
            const int split = col.y0 + col.first[(size_t) c];       // from here down the column is filled
            const size_t at = left + (size_t) c * 4;
            const int alpha = col.fillAlpha[(size_t) c];
            for (int y = top; y < bottom; ++y)
            {
                auto* dst = out.getLinePointer (y) + at;
                std::memcpy (dst, a.getLinePointer (y) + at, 4);
                if (y >= split)
                    blendPixel (dst, fill, alpha);
            }
        };
        for (int c = 0; c < n; ++c)
        {
            const size_t i = (size_t) c;
            if (col.firstShown[i] != col.first[i])
                restore (c, col.y0 + juce::jmin (col.firstShown[i], col.first[i]), col.y0 + juce::jmax (col.firstShown[i], col.first[i]));
            for (int k = 0; k < 2; ++k)
                if (col.drawnBottom[k][i] > col.drawnTop[k][i])
                    restore (c, col.drawnTop[k][i], col.drawnBottom[k][i]);
        }
    }
    for (int k = 0; k < 2; ++k)
    {
        std::fill (col.drawnTop[k].begin(), col.drawnTop[k].end(), col.y1);
        std::fill (col.drawnBottom[k].begin(), col.drawnBottom[k].end(), col.y0);
    }
    col.firstShown = col.first;

    // The row the level itself falls in is part filled.
    for (int c = 0; c < n; ++c)
    {
        const size_t i = (size_t) c;
        const int r = col.first[i] - 1;
        if (r < laneRow || r >= rows)
            continue;
        const int cover = juce::jmin (256, (int) (((float) (col.first[i] + col.y0) - col.yOut[i]) * 256.0f));
        if (cover <= 0)
            continue;
        blendPixel (out.getLinePointer (col.y0 + r) + left + i * 4, fill, (col.fillAlpha[i] * cover) >> 8);
        col.drawnTop[0][i] = juce::jmin (col.drawnTop[0][i], col.y0 + r);
        col.drawnBottom[0][i] = juce::jmax (col.drawnBottom[0][i], col.y0 + r + 1);
    }

    // Over that, straight into the pixels. In the mix's lane: what the cut takes out, in red
    // under a dashed line where the mix was before the cut, and the mix's own line. In the cut's
    // lane: a pale shape for the deepest lately, the dips in their ranges' colours, and the cut's line.
    const Surface mix { out.data, out.lineStride, col.yLane, col.y1, col.x0, col.drawnTop[0].data(), col.drawnBottom[0].data() };
    const Surface cuts { out.data, out.lineStride, col.y0, col.yLane, col.x0, col.drawnTop[1].data(), col.drawnBottom[1].data() };
    const float base = yForCut (0.0f) * scale;
    const Rgb red = rgb (toy::jacketRed), ink = rgb (toy::ink), snapColour = rgb (toy::click.darker (0.22f)), mixLine = rgb (asleep ? toy::grey.darker (0.25f) : toy::water.darker (0.32f));
    Rgb dipColour[kNumRanges];
    for (int r = 0; r < kNumRanges; ++r)
        dipColour[r] = rgb (toy::range (r));
    if (! asleep)
    {
        const float showHeldFrom = 0.25f * maxCutHeightPerDb() * scale;     // the held shape shows only where it is deeper than the cut now
        const int dash = juce::jmax (2, juce::roundToInt (3.0f * scale));
        for (int c = 0; c < n; ++c)
        {
            const size_t i = (size_t) c;
            const int range = col.range[i];
            const bool snapMost = col.total[i] - col.bell[i] > col.bell[i];
            const float taken = col.yOut[i] - col.yIn[i];
            if (taken > 0.25f)
                mix.span (col.x0 + c, col.yIn[i], col.yOut[i], red, inFocus (snapMost ? (int) kSnapRange : range) ? 0.85f : 0.3f);
            if (col.yHold[i] - col.yCut[i] > showHeldFrom)
            {
                const bool snaps = col.heldBySnap[i] != 0;
                cuts.span (col.x0 + c, base, col.yHold[i], snaps ? snapColour : dipColour[range], inFocus (snaps ? (int) kSnapRange : range) ? 0.38f : 0.15f);
            }
            if (col.bell[i] > 0.02f)
                cuts.span (col.x0 + c, base, col.yBell[i], dipColour[range], inFocus (range) ? 0.92f : 0.35f);
            if (col.yCut[i] - col.yBell[i] > 0.1f)
                cuts.span (col.x0 + c, col.yBell[i], col.yCut[i], snapColour, inFocus (kSnapRange) ? 0.92f : 0.35f);
            col.skip[i] = taken > 0.6f * scale && (c / dash) % 2 == 0 ? 0 : 1;
        }
        mix.line (col.yIn.data(), col.skip.data(), n, 1.0f * scale, ink, 0.8f);
    }
    // The mix's line stops where there is nothing (it would lie along the bottom).
    for (int c = 0; c < n; ++c)
        col.skip[(size_t) c] = col.yOut[(size_t) c] >= (float) col.y1 - 0.75f ? 1 : 0;
    mix.line (col.yOut.data(), col.skip.data(), n, 1.0f * scale, mixLine, 0.9f);
    cuts.line (col.yCut.data(), nullptr, n, toy::outline * scale, ink, asleep ? 0.35f : 0.95f);
}

//==============================================================================
void GraphView::paint (juce::Graphics& g)
{
    const double t0 = juce::Time::getMillisecondCounterHiRes();
    const float scale = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    const auto key = keyFor (scale);
    if (! plain.isValid() || key != backdropKey)
    {
        backdropKey = key;
        renderBase (scale);
    }
    layOutColumns (scale);
    dressWhatChanged (scale);
    if (! curvesReady)
        workOutCurves (0.0f);
    compose();
    const double t1 = juce::Time::getMillisecondCounterHiRes();

    g.setOpacity (1.0f);
    g.setImageResamplingQuality (juce::Graphics::lowResamplingQuality);
    g.drawImageTransformed (picture, juce::AffineTransform::scale ((float) getWidth() / (float) picture.getWidth(),
                                                                   (float) getHeight() / (float) picture.getHeight()));
    const double t2 = juce::Time::getMillisecondCounterHiRes();
    paintOver (g);

    const double t3 = juce::Time::getMillisecondCounterHiRes(), ms = t3 - t0;
    stats.pixelsMs += t1 - t0;
    stats.windowMs += t2 - t1;
    stats.overMs += t3 - t2;
    stats.paintMs += ms;
    stats.paintWorstMs = juce::jmax (stats.paintWorstMs, ms);
    ++stats.paints;
}

void GraphView::paintOver (juce::Graphics& g)
{
    // The few things that lie over the curves, drawn on the window itself: the marks for the
    // dialogue, the edges and their handles, Max Cut's line, the level and the Threshold's flag,
    // and the readings.
    const auto p = plot().toFloat();
    const bool asleep = state.bypass;
    const int hot = hotHandle();
    const float base = yForCut (0.0f);

    // The bands being left to the dialogue: a lavender mark on the 0 dB line over each.
    if (state.hasFrame && state.frame.keyed && ! asleep)
    {
        juce::RectangleList<float> marks;
        const float half = std::pow (2.0f, 1.0f / 24.0f);
        const int n = juce::jlimit (0, kMaxBands, state.frame.numBands);
        for (int k = 0; k < n; ++k)
            if (state.frame.dialogue[k] > 0.3f)
            {
                const float x0 = xForHz (state.frame.bandHz[k] / half), x1 = xForHz (state.frame.bandHz[k] * half);
                marks.addWithoutMerging ({ x0 + 0.5f, base - 5.5f, juce::jmax (1.0f, x1 - x0 - 1.0f), 4.0f });
            }
        g.setColour (toy::lavender.darker (0.2f));
        g.fillRectList (marks);
    }

    // Max Cut: a dashed line across the cut's lane at the depth no one cut passes, with a grip at
    // its right-hand end. It is dragged up and down. Where a range has a limit of its own (its own
    // Max Cut, an upper range's share of Max Cut, the 3 dB under 58 Hz) the line steps to it, with
    // a faint upright joining the two depths.
    const float yCap = yForCut (state.maxCutDb);
    {
        const bool hotCap = hot == maxCutHandle;
        g.setColour (toy::ink.withAlpha (asleep ? 0.3f : (hotCap ? 1.0f : 0.6f)));
        const float thick = hotCap ? 1.6f : 1.0f;
        juce::RectangleList<float> dashes, joins;
        const auto runs = capRuns (state, p.getX(), p.getRight() - 20.0f);
        for (size_t i = 0; i < runs.size(); ++i)
        {
            const float y = yForCut (runs[i].db);
            // (The dashes keep their places along the plot, whatever depth a run is at.)
            for (float x = p.getX() + 7.0f * std::ceil ((runs[i].x0 - p.getX()) / 7.0f); x < runs[i].x1; x += 7.0f)
                dashes.addWithoutMerging ({ x, y - thick * 0.5f, juce::jmin (4.0f, runs[i].x1 - x), thick });
            if (i > 0)
            {
                const float before = yForCut (runs[i - 1].db);
                joins.addWithoutMerging ({ runs[i].x0 - 0.5f, juce::jmin (before, y), 1.0f, std::abs (before - y) });
            }
        }
        g.fillRectList (dashes);
        g.setColour (toy::ink.withAlpha (asleep ? 0.15f : 0.3f));
        g.fillRectList (joins);
        // The limit under 58 Hz says what it is, where there is room for it.
        if (lowCapShows (state))
        {
            const float x0 = xForHz (state.edgeHz[0]), x1 = xForHz (kLowCapBelowHz), y = yForCut (state.lowCapDb);
            for (const auto& words : { juce::String (state.lowCapDb, 0) + " dB under 58 Hz", juce::String (state.lowCapDb, 0) + " dB" })
            {
                const auto& text = shaped (words, bodyFace, 8.5f);
                if (text.width < x1 - x0 - 8.0f)
                {
                    g.setColour (toy::ink.withAlpha (asleep ? 0.35f : 0.75f));
                    drawShaped (g, text, juce::Rectangle<float> (x0 + 5.0f, y + 2.0f, text.width, 11.0f), false);
                    break;
                }
            }
        }
        g.setColour (toy::ink.withAlpha (asleep ? 0.3f : (hotCap ? 1.0f : 0.6f)));
        const auto grip = juce::Rectangle<float> (18.0f, hotCap ? 11.0f : 9.0f).withCentre ({ p.getRight() - 11.0f, yCap });
        g.setColour (hotCap ? toy::sunYellow : toy::paper);
        g.fillRoundedRectangle (grip, grip.getHeight() * 0.5f);
        g.setColour (toy::ink);
        g.drawRoundedRectangle (grip, grip.getHeight() * 0.5f, toy::outline);
        for (float dx : { -3.0f, 0.0f, 3.0f })
            g.fillRect (juce::Rectangle<float> (grip.getCentreX() + dx - 0.5f, grip.getCentreY() - 2.0f, 1.0f, 4.0f));
    }

    // While Delta is on, the range under the pointer is marked, and says what a click on it does.
    const bool canSolo = state.soloHonk && ! state.diff && ! asleep;
    if (canSolo && hot == noHandle && hoverRange >= 0)
    {
        const bool snap = hoverRange == kSnapRange;
        const auto area = snap ? snapTab() : juce::Rectangle<float> (xForHz (state.edgeHz[hoverRange]), p.getY(),
                                                                     xForHz (state.edgeHz[hoverRange + 1]) - xForHz (state.edgeHz[hoverRange]), p.getHeight());
        g.setColour (toy::sunYellow.withAlpha (snap ? 0.45f : 0.16f));
        g.fillRect (area);
        g.setColour (toy::ink.withAlpha (0.8f));
        g.fillRect (area.withHeight (2.0f));
        const auto words = state.soloRange == hoverRange ? juce::String ("click: all of the delta") : "click: hear only " + rangeLabel (hoverRange);
        const float w = shaped (words, valueFace, 10.5f).width + 16.0f;
        chip (g, words, { juce::jlimit (p.getX() + 4.0f, juce::jmax (p.getX() + 4.0f, p.getRight() - w - 4.0f), area.getX() + 6.0f),
                          snap ? area.getBottom() + 4.0f : p.getY() + 20.0f }, toy::paper, true);
    }

    // The edges: a line with a round handle at the top.
    for (int e = 0; e < kNumAllEdges; ++e)
    {
        const float x = xForHz (state.edgeHz[e]);
        const bool hotEdge = e == hot;
        g.setColour (toy::ink.withAlpha (hotEdge ? 1.0f : 0.55f));
        g.fillRect (juce::Rectangle<float> (x - (hotEdge ? 0.8f : 0.5f), p.getY(), hotEdge ? 1.6f : 1.0f, p.getHeight()));
        const float r = hotEdge ? 6.0f : 4.5f;
        g.setColour (hotEdge ? toy::sunYellow : toy::paper);
        g.fillEllipse (x - r, p.getY() - r + 2.0f, r * 2.0f, r * 2.0f);
        g.setColour (toy::ink);
        g.drawEllipse (x - r, p.getY() - r + 2.0f, r * 2.0f, r * 2.0f, toy::outline);
    }

    // The level of the whole mix, with the Threshold's flag on it. Yellow below the Threshold,
    // red once De-Honk is acting. The flag carries the Threshold's value, on the bar's own scale.
    const bool always = state.thresholdDb <= alwaysAtOrBelowDb;
    const bool acting = over && ! asleep;
    const float yThreshold = yForLevel (state.thresholdDb);
    const bool hotThreshold = hot == thresholdHandle;
    {
        const auto well = meter();      // the well itself is in the backdrop
        const auto bar = well.reduced (toy::outline * 0.5f);
        const float top = yForLevel (levelShown);
        if (bar.getBottom() - top > 1.0f)
        {
            g.setColour (asleep ? toy::grey : (acting ? toy::jacketRed : toy::sunYellow));
            g.fillRoundedRectangle (bar.withTop (juce::jmin (juce::jmax (top, bar.getY()), bar.getBottom() - 11.0f)), 5.4f);
        }

        const float half = hotThreshold ? 7.5f : 6.5f;
        const float gy = juce::jlimit (well.getY() + 1.0f, well.getBottom() - 1.0f, yThreshold);
        const float fy = juce::jlimit (well.getY() - 5.0f + half, well.getBottom() + 1.0f - half, gy);     // the flag's body stays beside the bar
        const float x0 = well.getRight() + 1.5f, x1 = p.getX() - 2.0f;
        juce::Path flag;
        flag.startNewSubPath (x0, gy);
        flag.lineTo (x0 + 5.5f, fy - half);
        flag.lineTo (x1 - 2.5f, fy - half);
        flag.quadraticTo (x1, fy - half, x1, fy - half + 2.5f);
        flag.lineTo (x1, fy + half - 2.5f);
        flag.quadraticTo (x1, fy + half, x1 - 2.5f, fy + half);
        flag.lineTo (x0 + 5.5f, fy + half);
        flag.closeSubPath();
        g.setColour (hotThreshold ? toy::sunYellow : (acting ? toy::jacketRed : toy::orange));
        g.fillPath (flag);
        g.setColour (toy::ink);
        g.strokePath (flag, juce::PathStrokeType (toy::outline, juce::PathStrokeType::curved));
        g.fillRect (juce::Rectangle<float> (well.getX(), gy - 0.6f, well.getWidth(), 1.2f));
        const auto& value = shaped (always ? juce::String ("any") : juce::String (juce::roundToInt (state.thresholdDb)), valueFace, 8.5f);
        drawShaped (g, value, juce::Rectangle<float> (x0 + 4.5f, fy - half, x1 - x0 - 5.0f, half * 2.0f), true);
    }

    // What a hot handle is set to.
    if (hot == thresholdHandle)
    {
        const auto text = always ? juce::String ("threshold: always") : "threshold " + juce::String (state.thresholdDb, 1) + " dBFS";
        chip (g, text, { p.getX() + 8.0f, juce::jlimit (laneY() + 4.0f, p.getBottom() - 26.0f, yThreshold - 11.0f) }, toy::sunYellow, true);
    }
    else if (hot == maxCutHandle)
    {
        chip (g, "max cut " + juce::String (state.maxCutDb, 1) + " dB", { p.getRight() - 26.0f, yCap + 28.0f > laneY() ? yCap - 27.0f : yCap + 6.0f }, toy::sunYellow);
    }
    else if (hot >= 0 && hot < kNumAllEdges)
    {
        const float hz = state.edgeHz[hot], x = xForHz (hz);
        const auto text = hz >= 1000.0f ? juce::String (hz / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (hz)) + " Hz";
        const float w = shaped (text, valueFace, 10.5f).width + 16.0f;
        chip (g, text, { juce::jlimit (p.getX() + w + 2.0f, p.getRight() - 2.0f, x + w + 8.0f), p.getY() + 20.0f }, toy::sunYellow);
    }

    // In the bottom right-hand corner: what is being heard, or why nothing is cut, or the deepest
    // point of the curve as drawn (with Mix under 100%, said to be at that Mix). To its left,
    // while they apply: that the cuts shown are the deepest channel's, and lamps for the impact
    // guard and the dialogue key.
    juce::Point<float> at (p.getRight() - 6.0f, p.getBottom() - 26.0f);
    juce::Rectangle<float> placed;
    if (asleep)
        placed = chip (g, "bypassed", at, toy::grey);
    else if (state.diff || state.soloHonk)
        placed = chip (g, hearingText (state), at, toy::sunYellow);
    else if (under)
        placed = chip (g, "under threshold", at, toy::paper);
    else
    {
        auto text = "cut " + juce::String (deepestShown, 1) + " dB";
        if (state.mix < 0.995f)
            text << " at mix " << juce::roundToInt (state.mix * 100.0f) << "%";
        placed = chip (g, text, at, deepestShown > 0.4f ? toy::pink : toy::paper);
    }
    if (! asleep)
    {
        auto lamp = [&] (const char* text, juce::Colour colour)
        {
            at.x = placed.getX() - 6.0f;
            if (at.x - (shaped (text, valueFace, 10.5f).width + 16.0f) > p.getX() + 6.0f)
                placed = chip (g, text, at, colour);
        };
        if (state.channelsApart)
            lamp ("deepest channel", toy::paper);
        if (guardHeld > 0.15f)
            lamp ("impact guard", toy::sunYellow);
        if (state.hasFrame && state.frame.keyed)
            lamp ("dialogue key", toy::lavender);
    }
}

} // namespace dehonk::scene
