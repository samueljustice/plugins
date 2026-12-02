// The graph: one picture of what De-Honk is doing across the whole spectrum, in place of the pond
// and the band view. It has two lanes over one frequency axis, 20 Hz to 20 kHz (the octaves above
// 8 kHz, where no cut is made, take half the width of the others). The upper lane
// is the cut: a line hanging from 0 dB on a scale of its own, the true response that reaches the
// output (the filters at work, with Mix taken into account), each dip in its range's colour. The
// lower lane is the mix going out as a filled curve, with what the cut takes out of it marked
// above it. The range edges, the Threshold and Max Cut are set here by dragging them, as in the
// band view, and a click on a range selects it (or, while Delta is on, plays only what that range
// removes). Snap, whose band lies across other ranges, is a small tab hanging under the line
// between the two lanes.
//
// The curves are drawn into an image at the screen's own scale, straight into its pixels, and
// that image is handed to the window. From one picture to the next only what has moved is done
// again in the image: where the filled spectrum has risen or fallen, and the few pixels the lines
// and the dips covered, put back from a backdrop made in advance. The window is then asked to
// take the plot again as one rectangle (many small ones cost the system far more to handle).
#pragma once

#include <JuceHeader.h>

#include "HandleView.h"
#include "InputSpectrum.h"

#include <array>
#include <functional>
#include <vector>

namespace dehonk::scene
{

class GraphView : public HandleView
{
public:
    GraphView();

    /** Call at the display rate with the latest state and the time since the last call. The view
        follows the levels and the cuts smoothly from one frame to the next, and repaints what moves. */
    void update (const BandViewState&, double seconds);

    /** The range being worked on alone: 0 to kNumRanges - 1, kSnapRange, -1 none. The others are
        drawn paler. (While Delta is on with one range chosen, that one is lit in its place.) */
    void setFocus (int range);

    /** A click on a range's stretch of the graph (0 to kNumRanges - 1), on Snap's tab (kSnapRange),
        or on the graph outside them all (-1). */
    std::function<void (int range)> onRangeClicked;

    /** Where the spectrum comes from: the newest samples of the mix going in (see
        DeHonkAudioProcessor::readInputTail) and the rate they are at. Without them the graph shows
        the cuts alone. */
    std::function<std::uint64_t (float* dest, int numSamples)> readInput;
    std::function<double()> sampleRate;

    /** Whether the last update moved anything in the picture (or something is still coming to
        rest). While it does, the picture wants its full rate. */
    bool isMoving() const noexcept { return moving || holding; }

    void paint (juce::Graphics&) override;
    void visibilityChanged() override;

    /** What the last pictures cost, for checks: averages and the worst, in milliseconds, since the
        last call with `reset` true. `update` is following the frames and taking the spectrum;
        `paint` is drawing the picture and putting it on the window. */
    struct Timing { double paintMs = 0, paintWorstMs = 0, updateMs = 0, updateWorstMs = 0; int paints = 0, updates = 0;
                    double pixelsMs = 0, windowMs = 0, overMs = 0; };   // the parts of a paint: the picture's pixels, handing it to the window, what is drawn over it
    Timing timing (bool reset);

    /** For checks: where set, every part of itself the view asks to have drawn again is added to it. */
    std::vector<juce::Rectangle<int>>* askedToRepaint = nullptr;

private:
    static constexpr int numRanges = kNumRanges + 1;        // the six ranges and Snap

    juce::Rectangle<int> plot() const noexcept;
    juce::Rectangle<float> meter() const noexcept;
    float xForHz (float hz) const noexcept override;
    float hzForX (float x) const noexcept override;
    float yForLevel (float db) const noexcept;
    float yForCut (float db) const noexcept;
    int handleAt (juce::Point<float>) const noexcept override;
    float handleValue (int handle) const noexcept override;
    float thresholdRangeHeight() const noexcept override { return meter().getHeight(); }
    juce::String thresholdHelp() const override;
    float laneY() const noexcept;                           // where the cut's lane ends and the mix's begins
    float maxCutHeightPerDb() const noexcept override;
    juce::MouseCursor cursorOffHandles (juce::Point<float>) const override;
    void clickedOffHandles (juce::Point<float>) override;
    void pointerMoved (juce::Point<float>, int handle) override;
    int rangeAt (juce::Point<float>) const noexcept;
    juce::Rectangle<float> snapTab() const noexcept;        // Snap's tab, under the line between the lanes
    /** The one range that is lit, the rest drawn paler: the one Delta is playing alone, or else
        the one selected; -1 for all of them. */
    int lit() const noexcept { return state.soloHonk && state.soloRange >= 0 ? state.soloRange : focus; }
    bool inFocus (int range) const noexcept { return lit() < 0 || lit() == range; }

    using BackdropKey = std::array<float, 8>;
    BackdropKey keyFor (float scale) const noexcept;
    struct Dress        // what the ranges' stretches in the backdrops are drawn from
    {
        std::array<float, kNumAllEdges> edgeHz {};
        std::array<bool, numRanges> on {};
        int lit = -1;
    };
    Dress dressNow() const noexcept;
    void renderBase (float scale);
    void drawPlotGround (juce::Graphics&) const;
    void dress (float scale, int fromColumn, int toColumn);
    void dressWhatChanged (float scale);
    bool layOutColumns (float scale);
    void workOutCurves (float seconds);
    void compose();
    void paintOver (juce::Graphics&);
    juce::Rectangle<int> movingArea() const noexcept;
    void ask (juce::Rectangle<int>);

    // The picture.
    juce::Image plain;                      // the backdrop: the card, the grids, the marks, the ranges' stretches and their names
    Dress dressedFor;
    bool dressed = false;
    juce::Image picture;
    BackdropKey backdropKey {};
    float layoutScale = 0.0f;               // the scale the columns are laid out for (0: not yet)
    bool pictureStale = true;               // the backdrop has changed: every row of the picture is made again
    bool curvesReady = false;

    // One entry for each column of the plot's pixels.
    struct Columns
    {
        int x0 = 0, x1 = 0, y0 = 0, y1 = 0;                 // the plot, in the picture's pixels
        double fs = 0.0;
        std::vector<double> warp;                           // each column's frequency as the bells see it
        std::vector<float> hz, tilt, snapRe, snapIm;
        std::vector<float> point;                           // where the column lies among the spectrum's points
        std::vector<float> hRe, hIm;                        // the bells' response together, as a complex number
        std::vector<float> in, bell, total, hold, holdAge;  // dB: the mix; what the bells take out at the output, and with Snap; the deepest lately
        std::vector<float> yIn, yOut, yBell, yCut, yHold;   // the picture's pixels
        std::vector<unsigned char> range, skip, heldBySnap;
        std::vector<int> fillAlpha;                         // how strongly the mix's colour is laid on, 0..256
        std::vector<int> first, firstShown;                 // the first filled row: wanted, and as the picture has it
        std::vector<int> drawnTop[2], drawnBottom[2];       // the rows drawn over in the last picture: about the mix, about the cut
        int yLane = 0;                                      // the first row of the mix's lane
    };
    Columns col;
    std::array<float, kNumAllEdges> columnEdges {};

    // What is shown, following what arrives.
    BandViewState state;
    InputSpectrum spectrum;
    std::vector<float> samples;
    std::array<float, InputSpectrum::numPoints> pointDb {}, pointTarget {};
    std::uint64_t inputSeen = 0, inputFreshFrom = 0;    // what has been taken of the input; what was written before the second is old
    bool primed = false;                    // the input's count has been noted since the view was last shown
    double lastInputMs = 0.0;
    double sinceInput = 1.0, sinceAnalysis = 1.0;
    float cut[kMaxBands] {};                // each band's cut, following the frames
    float snapHeld = 0.0f, programme = -120.0f, levelShown = -120.0f, guardHeld = 0.0f, deepest = 0.0f, deepestShown = 0.0f;
    bool over = false, under = false, moving = true, holding = false;
    int focus = -1;
    int hoverRange = -2;                    // the range under the pointer (-1 the plot outside them, -2 none)
    Timing stats;
};

} // namespace dehonk::scene
