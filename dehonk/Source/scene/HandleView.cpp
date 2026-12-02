#include "HandleView.h"
#include "ToyPalette.h"

#include <algorithm>

namespace dehonk::scene
{

juce::String HandleView::getTooltip()
{
    const int at = hotHandle();
    if (at == thresholdHandle)
        return "Threshold: De-Honk acts only while the mix is louder than this. Drag it up or down. "
               + thresholdHelp() + " At the bottom De-Honk always acts. Shift moves it finely; a double-click puts it back.";
    if (at == maxCutHandle)
        return "Max Cut: the deepest any one cut may go; neighbouring cuts can overlap slightly. "
               "Drag the dashed line up or down, from 3 to 12 dB. A double-click puts it back.";
    if (at == 0)
        return "The bottom of " + juce::String (names::range[0]) + ". Drag it left or right, down to 20 Hz. Under 58 Hz no cut goes deeper than 3 dB, whatever Max Cut says. "
               "A double-click puts it back.";
    if (at == kNumAllEdges - 1)
        return "The top of " + juce::String (names::range[kNumRanges - 1]) + ". Drag it left or right. A double-click puts it back.";
    if (at > 0 && at < kNumAllEdges)
        return "The edge between two ranges. Drag it left or right. A double-click puts it back.";
    return juce::SettableTooltipClient::getTooltip();
}

//==============================================================================
float HandleView::capAt (const BandViewState& s, float hz) noexcept
{
    float cap = s.maxCutDb;
    // (A range that is switched off cuts nothing: the line passes over it at Max Cut.)
    for (int r = 0; r < kNumRanges; ++r)
        if (s.rangeOn[r] && hz >= s.edgeHz[r] && hz < s.edgeHz[r + 1])
            cap = s.rangeCapDb[r];
    return s.rangeOn[0] && lowReach (s) && hz < kLowCapBelowHz && hz >= s.edgeHz[0] ? juce::jmin (cap, s.lowCapDb) : cap;
}

std::vector<HandleView::CapRun> HandleView::capRuns (const BandViewState& s, float left, float right) const
{
    // The places where the depth may change: every edge, and the frequency the low limit ends at.
    std::vector<float> at { left, right };
    for (int e = 0; e < kNumAllEdges; ++e)
        at.push_back (juce::jlimit (left, right, xForHz (s.edgeHz[e])));
    if (lowReach (s))
        at.push_back (juce::jlimit (left, right, xForHz (kLowCapBelowHz)));
    std::sort (at.begin(), at.end());

    std::vector<CapRun> runs;
    for (size_t i = 0; i + 1 < at.size(); ++i)
    {
        if (at[i + 1] - at[i] < 0.5f)
            continue;
        const float db = capAt (s, hzForX (0.5f * (at[i] + at[i + 1])));
        if (! runs.empty() && std::abs (runs.back().db - db) < 0.005f)
            runs.back().x1 = at[i + 1];
        else
            runs.push_back ({ at[i], at[i + 1], db });
    }
    return runs;
}

juce::String HandleView::hearingText (const BandViewState& s)
{
    if (s.diff)
        return "hearing: untreated";
    if (! s.soloHonk)
        return {};
    if (s.soloRange >= 0 && s.soloRange <= kSnapRange)
        return "hearing: delta, " + rangeLabel (s.soloRange) + " only";
    return "hearing: delta (removed only)";
}

//==============================================================================
const HandleView::Shaped& HandleView::shaped (const juce::String& text, Face face, float size) const
{
    for (const auto& s : shapedTexts)
        if (s.face == face && juce::approximatelyEqual (s.size, size) && s.text == text)
            return s;

    // The readings ("cut 3.4 dB") change all the time: keep the store small by dropping the oldest.
    if (shapedTexts.size() >= 48)
        shapedTexts.erase (shapedTexts.begin(), shapedTexts.begin() + 16);

    Shaped s;
    s.text = text;
    s.face = face;
    s.size = size;
    const auto font = face == nameFace ? fonts->name (size) : face == valueFace ? fonts->value (size) : fonts->body (size);
    s.glyphs.addLineOfText (font, text, 0.0f, 0.0f);
    s.width = juce::GlyphArrangement::getStringWidth (font, text);
    s.centreToBaseline = (font.getAscent() - font.getDescent()) * 0.5f;
    s.height = font.getHeight();
    shapedTexts.push_back (std::move (s));
    return shapedTexts.back();
}

void HandleView::drawShaped (juce::Graphics& g, const Shaped& s, juce::Rectangle<float> area, bool centred)
{
    const float x = centred ? area.getCentreX() - s.width * 0.5f : area.getX();
    s.glyphs.draw (g, juce::AffineTransform::translation (x, area.getCentreY() + s.centreToBaseline));
}

juce::Rectangle<float> HandleView::chip (juce::Graphics& g, const juce::String& text, juce::Point<float> anchor, juce::Colour fill, bool fromLeft) const
{
    const auto& s = shaped (text, valueFace, 10.5f);
    const float w = s.width + 16.0f, h = s.height + 8.0f;
    const juce::Rectangle<float> r (fromLeft ? anchor.x : anchor.x - w, anchor.y, w, h);
    g.setColour (fill);
    g.fillRoundedRectangle (r, h * 0.5f);
    g.setColour (toy::ink);
    g.drawRoundedRectangle (r, h * 0.5f, toy::outline);
    drawShaped (g, s, r, true);
    return r;
}

//==============================================================================
void HandleView::setHovered (int handle)
{
    if (handle == hovered)
        return;
    hovered = handle;
    repaint();
}

void HandleView::mouseMove (const juce::MouseEvent& e)
{
    const int handle = handleAt (e.position);
    setHovered (handle);
    setMouseCursor (handle == noHandle ? cursorOffHandles (e.position)
                    : handle < kNumAllEdges ? juce::MouseCursor (juce::MouseCursor::LeftRightResizeCursor)
                                            : juce::MouseCursor (juce::MouseCursor::UpDownResizeCursor));
    pointerMoved (e.position, handle);
}

void HandleView::mouseExit (const juce::MouseEvent&)
{
    if (dragging == noHandle)
    {
        setHovered (noHandle);
        setMouseCursor (juce::MouseCursor::NormalCursor);
    }
    pointerMoved ({ -1.0f, -1.0f }, noHandle);
}

void HandleView::mouseDown (const juce::MouseEvent& e)
{
    if (e.mods.isPopupMenu())
        return;
    draggedSinceDown = false;
    dragging = handleAt (e.position);
    // A handle is moved from where it was: by how far the pointer has gone since the press, not
    // to the pointer. With Shift (or cmd/ctrl) held it moves a tenth as far.
    dragFrom = e.position;
    dragValue = dragging != noHandle ? handleValue (dragging) : 0.0f;
    if (dragging != noHandle && onHandleDragStarted != nullptr)
        onHandleDragStarted (dragging);
    repaint();
}

void HandleView::mouseDrag (const juce::MouseEvent& e)
{
    // A press that has not moved changes nothing (a double-click must not nudge the handle first).
    if (! draggedSinceDown && e.getDistanceFromDragStart() < 2)
        return;
    draggedSinceDown = true;
    if (dragging == noHandle || onHandleDragged == nullptr)
        return;

    // Each stretch of the drag is added to where the handle had got to, at the rate in force
    // for that stretch, so pressing or letting go of the modifier half-way does not make it jump.
    const bool fine = e.mods.isShiftDown() || e.mods.isCommandDown();
    const auto moved = (e.position - dragFrom) * (fine ? 0.1f : 1.0f);
    dragFrom = e.position;
    if (dragging < kNumAllEdges)
    {
        // Along a logarithmic axis: the same distance is the same ratio wherever it starts.
        const float x = xForHz (dragValue) + moved.x;
        dragValue = juce::jlimit (edgeLowestHz (dragging), edgeHighestHz (dragging), hzForX (x));
        onHandleDragged (dragging, dragValue);
    }
    else if (dragging == thresholdHandle)
    {
        dragValue = juce::jlimit (thresholdFloorDb, 0.0f, dragValue + thresholdFloorDb * moved.y / juce::jmax (1.0f, thresholdRangeHeight()));
        onHandleDragged (dragging, std::round (dragValue * 10.0f) / 10.0f);
    }
    else if (dragging == maxCutHandle)
    {
        dragValue = juce::jlimit (maxCutMinDb, maxCutMaxDb, dragValue + moved.y / juce::jmax (0.01f, maxCutHeightPerDb()));
        onHandleDragged (dragging, std::round (dragValue * 10.0f) / 10.0f);
    }
}

void HandleView::mouseUp (const juce::MouseEvent& e)
{
    const bool wasOnHandle = dragging != noHandle;
    if (wasOnHandle && onHandleDragEnded != nullptr)
        onHandleDragEnded (dragging);
    dragging = noHandle;
    hovered = -2;       // so the highlight is set again for where the pointer is now
    const bool inside = getLocalBounds().toFloat().contains (e.position);
    setHovered (inside ? handleAt (e.position) : (int) noHandle);
    setMouseCursor (hovered == noHandle ? (inside ? cursorOffHandles (e.position) : juce::MouseCursor (juce::MouseCursor::NormalCursor))
                    : hovered < kNumAllEdges ? juce::MouseCursor (juce::MouseCursor::LeftRightResizeCursor)
                                             : juce::MouseCursor (juce::MouseCursor::UpDownResizeCursor));
    pointerMoved (inside ? e.position : juce::Point<float> (-1.0f, -1.0f), hovered);
    if (! wasOnHandle && ! draggedSinceDown && inside && ! e.mods.isPopupMenu() && e.getNumberOfClicks() < 2)
        clickedOffHandles (e.position);
}

void HandleView::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int handle = handleAt (e.position);
    if (handle != noHandle && onHandleReset != nullptr)
        onHandleReset (handle);
}

} // namespace dehonk::scene
