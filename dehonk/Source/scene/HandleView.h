// What the band view and the graph share: the things in the picture that are set by dragging them
// (the seven range edges, the Threshold and Max Cut), with one way of dragging for both, and the
// small pieces of text both draw (shaped once and kept).
#pragma once

#include <JuceHeader.h>

#include "../../dsp/DeHonkCore.h"
#include "../RangeNames.h"
#include "../Theme.h"

#include <functional>
#include <vector>

namespace dehonk::scene
{

/** Every edge: the five of the four modules, then the upper edges of the two upper ranges. Range
    r (0 to kNumRanges - 1) spans edge r to edge r + 1. */
inline constexpr int kNumAllEdges = kNumRanges + 1;
/** In the pictures a range is 0 to kNumRanges - 1 and Snap is kSnapRange (the core's kSoloSnap). */
inline constexpr int kSnapRange = kNumRanges;
/** Snap's band, for where its tab is drawn. */
inline constexpr float kSnapLowHz = 1800.0f, kSnapHighHz = 4000.0f;
/** Under this frequency (the lowest bell of the full Q) no cut goes deeper than BandViewState::lowCapDb. */
inline constexpr float kLowCapBelowHz = 58.27f;

inline float edgeLowestHz (int e) noexcept  { return e == 0 ? kEdgeLowestHz : e < kNumEdges ? kEdgeMinHz[e] : kUpperEdgeMinHz[e - kNumEdges]; }
inline float edgeHighestHz (int e) noexcept { return e < kNumEdges ? kEdgeMaxHz[e] : kUpperEdgeMaxHz[e - kNumEdges]; }

/** A range's name as the pictures write it: lowercase. */
inline juce::String rangeLabel (int range) { return juce::String (range >= kNumRanges ? names::snap : names::range[juce::jmax (0, range)]).toLowerCase(); }

/** What either picture is told at each refresh. */
struct BandViewState
{
    DisplayFrame frame;                         // latest detector frame
    bool hasFrame = false;                      // false until audio has run
    bool rangeOn[kNumRanges] {};                // the four modules, then the two upper ranges
    bool snapOn = false;
    float edgeHz[kNumAllEdges] {};              // edges as the core is using them
    float thresholdDb = -16.0f;
    float maxCutDb = 6.0f;                      // the Max Cut control
    float rangeCapDb[kNumRanges] { 6.0f, 6.0f, 6.0f, 6.0f, 4.0f, 4.0f };   // the deepest a cut may go in each range as it is set now
                                                //   (its own Max Cut, or what Max Cut comes to for it)
    float lowCapDb = 3.0f;                      // ... and under kLowCapBelowHz, whatever the range says
    int soloRange = kSoloAll;                   // with soloHonk: only this range's cuts are heard (0 to kNumRanges - 1, kSnapRange), or all
    bool soloHonk = false, diff = false, bypass = false;
    float mix = 1.0f;                           // 0..1: how much of the treated sound goes out (Mix)
    bool channelsApart = false;                 // the channels are not cut alike (Link is not Linked): the cuts are the deepest channel's
};

class HandleView : public juce::Component,
                   public juce::SettableTooltipClient
{
public:
    /** What can be taken hold of in the picture: the seven range edges (0 to 6), the Threshold and
        Max Cut. */
    enum Handle { edge0 = 0, thresholdHandle = kNumAllEdges, maxCutHandle, numHandles, noHandle = -1 };

    /** Dragging a handle. The host begins and ends the parameter gesture, and sets the parameter
        from onHandleDragged (the view asks for a value: Hz for an edge, dBFS for the Threshold, dB
        for Max Cut; the host applies its limits, and the new value comes back through update()).
        onHandleReset is a double-click: put it back to its default. */
    std::function<void (int handle)> onHandleDragStarted, onHandleDragEnded, onHandleReset;
    std::function<void (int handle, float value)> onHandleDragged;

    /** Says what is under the pointer: a handle's own help, or the picture's. */
    juce::String getTooltip() override;

    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

protected:
    static constexpr float thresholdFloorDb = -60.0f;       // the Threshold's own range
    static constexpr float maxCutMinDb = 3.0f, maxCutMaxDb = 12.0f;

    /** The handle at a point, or noHandle. */
    virtual int handleAt (juce::Point<float>) const noexcept = 0;
    /** Where a handle is now: Hz for an edge, dBFS for the Threshold, dB for Max Cut. */
    virtual float handleValue (int handle) const noexcept = 0;
    /** The picture's frequency axis. */
    virtual float xForHz (float hz) const noexcept = 0;
    virtual float hzForX (float x) const noexcept = 0;
    /** The height, in the picture, of the Threshold's whole range and of one decibel of Max Cut. */
    virtual float thresholdRangeHeight() const noexcept = 0;
    /** A few words for where a handle is in this picture, for its help. */
    virtual juce::String thresholdHelp() const { return "The bar at the left is the level of the whole mix, which is what the Threshold is compared with: "
                                                        "it turns red once the mix is over the line."; }
    virtual float maxCutHeightPerDb() const noexcept = 0;
    /** The pointer to show where there is no handle. */
    virtual juce::MouseCursor cursorOffHandles (juce::Point<float>) const { return juce::MouseCursor::NormalCursor; }
    /** A press and release, without a drag, where there is no handle. */
    virtual void clickedOffHandles (juce::Point<float>) {}
    /** The pointer has moved to here (off the picture: a point outside it), over this handle or none. */
    virtual void pointerMoved (juce::Point<float>, int /*handle*/) {}

    void setHovered (int handle);
    /** The handle that is held, or else the one under the pointer. */
    int hotHandle() const noexcept { return dragging != noHandle ? dragging : hovered; }

    // Text is shaped once and kept: laying out a line of text costs far more than drawing it, and
    // the same few lines are drawn at every picture.
    enum Face { nameFace, valueFace, bodyFace };
    struct Shaped
    {
        juce::String text;
        Face face = nameFace;
        float size = 0.0f, width = 0.0f, centreToBaseline = 0.0f, height = 0.0f;
        juce::GlyphArrangement glyphs;      // laid out from x = 0 on the baseline y = 0
    };
    const Shaped& shaped (const juce::String& text, Face face, float size) const;
    static void drawShaped (juce::Graphics&, const Shaped&, juce::Rectangle<float> area, bool centred);
    /** A chip of text: a rounded pill with an ink outline. `anchor` is its top right corner, or its
        top left one with `fromLeft`. Returns the chip's rectangle. */
    juce::Rectangle<float> chip (juce::Graphics&, const juce::String& text, juce::Point<float> anchor, juce::Colour fill, bool fromLeft = false) const;

    /** The deepest a cut may go at a frequency as things are set (see BandViewState::rangeCapDb,
        lowCapDb): Max Cut where there is no range. */
    static float capAt (const BandViewState&, float hz) noexcept;
    /** Whether Woof reaches under the bells it has always had, so that the limit under
        kLowCapBelowHz applies and is shown. */
    static bool lowReach (const BandViewState& s) noexcept { return s.edgeHz[0] < kEdgeMinHz[0] - 0.01f; }
    /** Whether that limit is in force and shows as a step in the line. */
    static bool lowCapShows (const BandViewState& s) noexcept
    {
        return s.rangeOn[0] && lowReach (s) && s.lowCapDb < capAt (s, kLowCapBelowHz * 1.01f) - 0.05f;
    }
    /** The line of the deepest a cut may go, across the picture: runs of one depth from x0 to x1,
        left to right. Where a range's own limit differs from Max Cut, or the limit under
        kLowCapBelowHz applies, the line steps. */
    struct CapRun { float x0, x1, db; };
    std::vector<CapRun> capRuns (const BandViewState&, float left, float right) const;
    /** What is being heard, for the corner of the picture: empty unless Delta or Compare is on. */
    static juce::String hearingText (const BandViewState&);

    juce::SharedResourcePointer<Theme::Fonts> fonts;
    int hovered = noHandle, dragging = noHandle;

private:
    mutable std::vector<Shaped> shapedTexts;
    juce::Point<float> dragFrom;            // where the pointer was at the last step of a drag
    float dragValue = 0.0f;                 // what the handle being dragged has got to, before rounding
    bool draggedSinceDown = false;
};

} // namespace dehonk::scene
