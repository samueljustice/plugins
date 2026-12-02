// The band view: the working picture of what De-Honk is doing, band by band. Where the pond is
// the fun reading, this is the exact one: the spectrum going in, what is taken out of each band,
// where the ranges' edges are, the programme level against the threshold, and Snap. The edges,
// the Threshold and Max Cut are set here by dragging them.
// Its frequency axis is the same as the pond's, so the two line up when stacked.
#pragma once

#include <JuceHeader.h>

#include "../../dsp/DeHonkCore.h"
#include "../Theme.h"
#include "HandleView.h"

#include <array>
#include <functional>
#include <vector>

namespace dehonk::scene
{

class BandView : public HandleView
{
public:
    BandView();

    /** Call at the display rate with the latest state and the time since the last call. The view
        smooths the levels and holds the cuts itself, and repaints. */
    void update (const BandViewState&, double seconds);

    /** The range being worked on alone: 0 to kNumRanges - 1, kSnapRange, -1 none. The others are
        drawn paler. */
    void setFocus (int range);

    /** A height that suits a given width. */
    static int heightForWidth (int width) noexcept { return juce::jlimit (112, 170, width / 7); }

    /** The rectangle the bands are plotted in, in this component's coordinates. The frequency
        axis runs across its width. */
    juce::Rectangle<float> plotArea() const noexcept { return plot(); }

    void paint (juce::Graphics&) override;

private:
    juce::Rectangle<float> plot() const noexcept;
    juce::Rectangle<float> lane() const noexcept;
    juce::Rectangle<float> levels() const noexcept;
    juce::Rectangle<float> meter() const noexcept;
    float xForHz (float hz) const noexcept override;
    float hzForX (float x) const noexcept override;
    float yForLevel (float db) const noexcept;
    float yForMaxCut() const noexcept;
    int handleAt (juce::Point<float>) const noexcept override;
    float handleValue (int handle) const noexcept override;
    float thresholdRangeHeight() const noexcept override { return levels().getHeight(); }
    float maxCutHeightPerDb() const noexcept override;
    bool inFocus (int range) const noexcept { return focus < 0 || focus == range; }

    juce::Rectangle<float> snapTab() const noexcept;      // Snap's tab, hanging at the top of the bars
    using BackdropKey = std::array<float, kNumAllEdges + kNumRanges + 10>;
    void renderBackdrop (float scale);
    void paintMoving (juce::Graphics&);     // everything that is not in the backdrop

    juce::Image backdrop;                   // what stays put, at the screen's own scale
    juce::Image picture;                    // the backdrop with everything else drawn over it, made at each paint
    BackdropKey backdropKey {};
    juce::RectangleList<int> nameAreas;     // where the names are, so the Max Cut line can step round them
    struct Name { juce::String text; juce::Rectangle<float> area; float alpha = 1.0f; };
    std::vector<Name> names;                // the ranges' names, placed with the backdrop and drawn over the bars
    bool over = false;                      // the mix is over the Threshold (see paint)
    BandViewState state;
    float level[kMaxBands] {};      // smoothed input level, dB
    float cut[kMaxBands] {};        // held cut, dB
    float clickHeld = 0.0f, programme = -120.0f;
    int focus = -1;
};

} // namespace dehonk::scene
