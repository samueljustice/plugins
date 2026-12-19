#pragma once
#include "PluginProcessor.h"
#include "Lcd.h"
#include "Skin.h"
#include "SammyJUpdateCheck.h"

// The panel, drawn in a 1040 x 640 space and scaled to the window.
namespace look {
    const juce::Colour ink(0xffe9e6dc), orange(0xfff26a2b), plate(0xff161617), casing(0xff222224);
    juce::Font label(float height);
}

// The controls draw nothing themselves: the panel paints each one's rendered picture for its state (Skin.h).
// They are here for the mouse, the keyboard, the host and the tooltips.
class Knob : public juce::Slider {
public:
    Knob() : juce::Slider(juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox) {
        setRotaryParameters(juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    }
    void paint(juce::Graphics&) override {}
    bool hitTest(int x, int y) override { const float dx = (float) x - (float) getWidth() * 0.5f, dy = (float) y - (float) getHeight() * 0.5f, r = (float) getWidth() * grip; return dx * dx + dy * dy <= r * r; }
    float grip = 0.36f;   // the knob itself is this share of the picture's width; the rest is its shadow
};

class LevelKnob : public Knob {   // drag: both channels. shift-drag: the right channel against the left.
public:
    LevelKnob(juce::RangedAudioParameter& offsetParam) : offset(offsetParam) { grip = 0.44f; }
    void mouseDown(const juce::MouseEvent& e) override { shift = e.mods.isShiftDown(); if (shift) { start = offset.convertFrom0to1(offset.getValue()); offset.beginChangeGesture(); } else Knob::mouseDown(e); }
    void mouseDrag(const juce::MouseEvent& e) override {
        if (!shift) { Knob::mouseDrag(e); return; }
        const float lv = (float) getValue();   // the right channel can go anywhere on the scale, as the unit's inner knob can
        const float v = juce::jlimit(-lv, 10.0f - lv, start + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) * 0.04f);
        offset.setValueNotifyingHost(offset.convertTo0to1(v)); repaint();
    }
    void mouseUp(const juce::MouseEvent& e) override { if (shift) offset.endChangeGesture(); else Knob::mouseUp(e); shift = false; }
    void mouseDoubleClick(const juce::MouseEvent& e) override { if (e.mods.isShiftDown()) { offset.setValueNotifyingHost(offset.getDefaultValue()); repaint(); } else Knob::mouseDoubleClick(e); }
private:
    juce::RangedAudioParameter& offset; bool shift = false; float start = 0.0f;
};

class Switch : public juce::Button {   // a slide switch, or a key: latching or not
public:
    Switch(bool latching = true) : juce::Button({}) { setClickingTogglesState(latching); }
    void paintButton(juce::Graphics&, bool, bool) override {}
};

class TextKey : public juce::Button {   // a key with its word on it, for the name box
public:
    TextKey(const juce::String& word, bool strong) : juce::Button(word), isStrong(strong) {}
    void paintButton(juce::Graphics&, bool, bool) override;
    bool isStrong;
};

// Everything JUCE would otherwise draw its own way: tooltips, menus, the text box, the resize corner.
class JustexLook : public juce::LookAndFeel_V4 {
public:
    float scale = 1.0f;
    juce::Rectangle<int> getTooltipBounds(const juce::String&, juce::Point<int>, juce::Rectangle<int>) override;
    void drawTooltip(juce::Graphics&, const juce::String&, int, int) override;
    void drawPopupMenuBackground(juce::Graphics&, int, int) override;
    void drawPopupMenuItem(juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&, const juce::Drawable*, const juce::Colour*) override;
    void drawPopupMenuSectionHeader(juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    void getIdealPopupMenuItemSize(const juce::String&, bool, int, int&, int&) override;
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
    juce::Font getPopupMenuFont() override;
    int getPopupMenuBorderSize() override { return juce::roundToInt(5 * scale); }
    void drawPopupMenuUpDownArrow(juce::Graphics&, int, int, bool) override;
    void drawCornerResizer(juce::Graphics&, int, int, bool, bool) override;
    void fillTextEditorBackground(juce::Graphics&, int, int, juce::TextEditor&) override;
    void drawTextEditorOutline(juce::Graphics&, int, int, juce::TextEditor&) override;
private:
    juce::TextLayout tipLayout(const juce::String&) const;
};
// The look of the list that opens from the display: the display's own amber.
class LcdMenuLook : public JustexLook {
public:
    void drawPopupMenuBackground(juce::Graphics&, int, int) override;
    int getPopupMenuBorderSize() override { return juce::roundToInt(4 * scale); }
};

// A box over the panel that asks for a name, or asks to confirm.
class NameBox : public juce::Component {
public:
    NameBox();
    void ask(const juce::String& title, const juce::String& start, const juce::String& okWord, bool wantsText, std::function<void(juce::String)> then);
    void paint(juce::Graphics&) override;
    void resized() override;
    bool keyPressed(const juce::KeyPress&) override;
    void mouseDown(const juce::MouseEvent&) override {}
    float scale = 1.0f;
private:
    void done(bool ok);
    juce::TextLayout headingLayout() const;   // the question, wrapped to the card's width
    float headingBand() const;                // the height the question needs (one line: 24)
    juce::Rectangle<float> card() const;      // grows downwards for a long question
    juce::String heading; juce::TextEditor box; TextKey cancel { "Cancel", false }, okay { "Save", true }; std::function<void(juce::String)> onDone; bool text = true;
};

// The About box, over the panel like the name box. It matches the other SammyJs plug-ins: name, version, who made it,
// the website link, a check for a newer version, and the licence. Click outside the card or on Close to put it away.
// The check runs on its own thread and can be cancelled, so closing the plug-in never waits on a slow network.
class AboutBox : public juce::Component {
public:
    AboutBox(); ~AboutBox() override;
    void show();
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    void status(const juce::String& text, juce::Colour colour);
    static int versionNumber(const juce::String& version);          // "1.10.2" as one number to compare
    static juce::String latestRelease(const juce::var& releases);    // the newest Justex in a GitHub releases listing
    float scale = 1.0f;
private:
    class Checker : public juce::Thread {
    public:
        explicit Checker(juce::Component::SafePointer<AboutBox> o) : juce::Thread("Justex update check"), owner(o) {}
        ~Checker() override;
        void run() override; void cancel();
    private:
        juce::Component::SafePointer<AboutBox> owner; juce::CriticalSection lock; juce::WebInputStream* stream = nullptr;   // stream is guarded by lock
    };
    juce::Rectangle<float> card() const;
    Switch site { false }, mail { false }, check { false }, close { false };   // rendered keys, their words printed on them: the card's picture has them up, a patch has each one down
    juce::Image plate;   // the card in its present state, at the artwork's own size
    juce::TextEditor licence; juce::String statusText; juce::Colour statusColour;
    std::unique_ptr<Checker> checker;
};

// "A new version is available", over the panel, as the other SammyJ plug-ins show it. The shared checker looks once a day
// when the window opens and says nothing if it cannot reach the list. DOWNLOAD opens sammyjplugins.com, LATER closes it
// (as do Escape and a click outside), SKIP THIS VERSION closes it and never offers that version again.
class UpdateBox : public juce::Component {
public:
    UpdateBox();
    void show(const sammyj::UpdateInfo&);
    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseUp(const juce::MouseEvent&) override;
    bool keyPressed(const juce::KeyPress&) override;
    float scale = 1.0f;
private:
    juce::Rectangle<float> card() const;
    sammyj::UpdateInfo info; TextKey skip { "Skip this version", false }, later { "Later", false }, get { "Download", true };
};

// The wordmark on the panel is a link: a click opens the maker's site in the browser.
struct WordmarkLink : juce::Component, juce::SettableTooltipClient {
    WordmarkLink() { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTooltip("JUSTEX: opens sweetjusticesound.com in your browser."); }
    void mouseUp(const juce::MouseEvent& e) override { if (! e.mouseWasDraggedSinceMouseDown() && contains(e.getPosition())) juce::URL("https://sweetjusticesound.com").launchInDefaultBrowser(); }
};
class JustexEditor : public juce::AudioProcessorEditor, private juce::Timer {
public:
    juce::Image listPicture(float scale);   // the display's preset list, drawn off screen
    explicit JustexEditor(JustexProcessor&);
    ~JustexEditor() override { updateCheck.reset();   /* stop the check before anything it calls back into goes away */ stopTimer(); tips.setLookAndFeel(nullptr); setLookAndFeel(nullptr); }
    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void showAbout() { about.show(); }
    void showUpdate(const sammyj::UpdateInfo& i) { update.show(i); }   // also from the preset menu
    void tick() { timerCallback(); }   // one display frame; the snapshot tool drives this itself
private:
    void timerCallback() override;
    JustexProcessor& proc;
    JustexLook look; LcdMenuLook lcdLook;
    juce::TooltipWindow tips { this, 1500 };   // a tip comes up after a second and a half of resting on a control
    PresetLine presetLcd { lcd }; Switch prevKey { false }, nextKey { false }, menuKey { false }; WordmarkLink wordmark; NameBox nameBox; AboutBox about; UpdateBox update; std::unique_ptr<sammyj::UpdateCheck> updateCheck;
    void presetList(); void presetMenu(); void say(const char* id);
    float bigMax = 0.0f, bigAge = 0.0f;   // the large reduction figure: deepest since it last changed, and how long ago that was
    juce::String tipFor;   // the preset the name's tooltip was last written for
    Lcd lcd;
    LevelKnob level; Knob output, mix, attack, release, trimL, trimR, decrackleAmount;
    Switch limiter, link, micL, micR, hpfL, hpfR, decrackle, twice;
    Switch ab { false }, delta, match, bypass;
    void put(juce::Component&, juce::Rectangle<float> units); void repaintUnits(juce::Rectangle<float> units);
    std::vector<std::pair<juce::String, juce::Button*>> switches, keys; std::vector<std::pair<juce::String, Knob*>> knobs;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment; using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::vector<std::unique_ptr<SA>> sas; std::vector<std::unique_ptr<BA>> bas; std::vector<std::unique_ptr<juce::ParameterAttachment>> paramWatch;
    float scale = 1.0f;
    // what the lamps and the display show, smoothed here
    float levelDb[2] = { -120, -120 }, holdDb[2] = { -120, -120 }, holdAge[2] = { 0, 0 }, peakAge[2] = { 9, 9 }, maxRed = 0, maxAge = 0, activeGlow = 0, traceAcc = 0, traceMax = 0, lastOffset = 0;
    juce::Image plate;   // the whole panel in its present state, at the artwork's own size
    bool lampPeak[2] = { false, false }, lampActive = false; float activeAge = 9.0f, blinkT = 0.0f; bool blinkOn = true;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(JustexEditor)
};
