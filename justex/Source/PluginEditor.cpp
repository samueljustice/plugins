#include "PluginEditor.h"
#include "BinaryData.h"

namespace look {
    static juce::Typeface::Ptr face() { static auto t = juce::Typeface::createSystemTypefaceFor(BinaryData::IBMPlexSansCondensedSemiBold_ttf, BinaryData::IBMPlexSansCondensedSemiBold_ttfSize); return t; }
    juce::Font label(float height) { return juce::Font(juce::FontOptions(face()).withHeight(height)).withExtraKerningFactor(0.09f); }
}
using look::ink; using look::orange;
static const juce::Colour tipInk { 0xff161617 }, tipName { 0xffc2491a };   // print on a pale label

void TextKey::paintButton(juce::Graphics& g, bool over, bool down) {
    auto b = getLocalBounds().toFloat().reduced(1.0f); const float u = b.getHeight() / 30.0f;
    g.setColour(juce::Colour(0xff050506)); g.fillRoundedRectangle(b, 5 * u);
    auto f = b.reduced(2.5f * u).translated(0, down ? u : 0.0f);
    g.setGradientFill(juce::ColourGradient(juce::Colour(isStrong ? 0xff5a2c12 : 0xff2c2c2f).brighter(over ? 0.12f : 0.0f), 0, f.getY(), juce::Colour(isStrong ? 0xff3a1b0a : 0xff19191b), 0, f.getBottom(), false)); g.fillRoundedRectangle(f, 3.5f * u);
    g.setColour(juce::Colour(0x30ffffff)); g.fillRect(f.getX() + 3 * u, f.getY() + 0.8f * u, f.getWidth() - 6 * u, 0.8f * u);
    g.setColour(isStrong ? orange.brighter(0.5f) : ink); g.setFont(look::label(12.0f * u)); g.drawText(getName().toUpperCase(), f, juce::Justification::centred, false);
}

// ---- the things JUCE would draw its own way ----
juce::TextLayout JustexLook::tipLayout(const juce::String& text) const {
    juce::AttributedString a; a.setJustification(juce::Justification::topLeft); a.setLineSpacing(2.0f * scale);
    const int colon = text.indexOfChar(':');
    if (colon > 0 && colon < 24) {   // the control's name first, in orange
        a.append(text.substring(0, colon).toUpperCase(), look::label(12.0f * scale), tipName); a.append(text.substring(colon + 1), look::label(12.5f * scale).withExtraKerningFactor(0.02f), tipInk);
    } else a.append(text, look::label(12.5f * scale).withExtraKerningFactor(0.02f), tipInk);
    juce::TextLayout l; l.createLayout(a, 250.0f * scale); return l;
}
juce::Rectangle<int> JustexLook::getTooltipBounds(const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> area) {
    const auto l = tipLayout(text); const int w = juce::roundToInt(l.getWidth() + 22 * scale), h = juce::roundToInt(l.getHeight() + 16 * scale);
    return juce::Rectangle<int>(pos.x > area.getCentreX() ? pos.x - (w + 12) : pos.x + 18, pos.y > area.getCentreY() ? pos.y - (h + 8) : pos.y + 16, w, h).constrainedWithin(area);
}
static bool bigOne(const juce::String& n);
void JustexLook::drawTooltip(juce::Graphics& g, const juce::String& text, int w, int h) {
    // A tip is one of the unit's own pale printed labels, like the strips over L and R and the caps of the TRIM keys: dark print
    // on an off-white plate, the control's name in the panel's orange.
    const juce::Rectangle<float> b(0, 0, (float) w, (float) h); const float r = 2.0f * scale;
    g.setColour(juce::Colour(0xff050506)); g.fillRoundedRectangle(b, r + scale);   // the dark seat it sits in
    const auto f = b.reduced(1.5f * scale);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xffeceae4), 0, f.getY(), juce::Colour(0xffd3d1ca), 0, f.getBottom(), false)); g.fillRoundedRectangle(f, r);
    g.setColour(juce::Colour(0x90ffffff)); g.fillRect(f.getX() + r, f.getY() + 0.6f * scale, f.getWidth() - 2 * r, juce::jmax(1.0f, 0.8f * scale));   // light along the top edge
    g.setColour(juce::Colour(0x30000000)); g.fillRect(f.getX() + r, f.getBottom() - 1.4f * scale, f.getWidth() - 2 * r, juce::jmax(1.0f, 0.8f * scale));
    tipLayout(text).draw(g, juce::Rectangle<float>(11 * scale, 8 * scale, (float) w - 22 * scale, (float) h - 16 * scale));
}
juce::Font JustexLook::getPopupMenuFont() { return look::label(12.5f * scale); }
// A slim pale bar with no track, as the panel's rules are drawn.
void JustexLook::drawScrollbar(juce::Graphics& g, juce::ScrollBar& bar, int x, int y, int w, int h, bool vertical, int thumbStart, int thumbSize, bool over, bool down) {
    if (thumbSize <= 0) return;
    const float t = juce::jmax(2.0f, 3.0f * scale);
    const auto r = vertical ? juce::Rectangle<float>((float) x + ((float) w - t) * 0.5f, (float) thumbStart, t, (float) thumbSize) : juce::Rectangle<float>((float) thumbStart, (float) y + ((float) h - t) * 0.5f, (float) thumbSize, t);
    g.setColour(bar.findColour(juce::ScrollBar::thumbColourId, true).withMultipliedAlpha(over || down ? 0.95f : 0.6f)); g.fillRoundedRectangle(r.reduced(vertical ? 0.0f : t, vertical ? t : 0.0f), t * 0.5f);
}
void JustexLook::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    g.fillAll(juce::Colour(0xff0f0f10)); g.setColour(juce::Colour(0xff3c3c40)); g.drawRect(0, 0, w, h, 1);
}
void JustexLook::getIdealPopupMenuItemSize(const juce::String& text, bool sep, int, int& w, int& h) {
    if (sep) { w = 50; h = juce::roundToInt(9 * scale); return; }
    h = juce::roundToInt(24 * scale); w = juce::roundToInt(juce::GlyphArrangement::getStringWidth(getPopupMenuFont(), text.toUpperCase()) + 56 * scale);
}
void JustexLook::drawPopupMenuItem(juce::Graphics& g, const juce::Rectangle<int>& area, bool sep, bool active, bool lit, bool ticked, bool sub, const juce::String& text, const juce::String&, const juce::Drawable*, const juce::Colour* own) {
    if (sep) { g.setColour(juce::Colour(0xff2c2c2f)); g.fillRect(area.reduced(juce::roundToInt(10 * scale), 0).withSizeKeepingCentre(area.getWidth() - juce::roundToInt(20 * scale), 1)); return; }
    if (lit && active) { g.setColour(juce::Colour(0xfff7a322)); g.fillRect(area.reduced(juce::roundToInt(3 * scale), 0)); }
    const auto c = !active ? ink.withAlpha(0.35f) : (lit ? juce::Colour(0xff1a1206) : (own != nullptr ? *own : ink));
    if (ticked) { g.setColour(lit ? c : orange); g.fillEllipse((float) area.getX() + 11 * scale, (float) area.getCentreY() - 3 * scale, 6 * scale, 6 * scale); }
    g.setColour(c); g.setFont(getPopupMenuFont()); g.drawText(text.toUpperCase(), area.withTrimmedLeft(juce::roundToInt(26 * scale)).withTrimmedRight(juce::roundToInt(12 * scale)), juce::Justification::centredLeft, false);
    if (sub) { juce::Path t; const float x = (float) area.getRight() - 14 * scale, y = (float) area.getCentreY(); t.addTriangle(x, y - 4 * scale, x, y + 4 * scale, x + 5 * scale, y); g.fillPath(t); }   // opens a further list
}
void JustexLook::drawPopupMenuSectionHeader(juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name) {
    g.setColour(orange); g.setFont(look::label(10.5f * scale)); g.drawText(name.toUpperCase(), area.withTrimmedLeft(juce::roundToInt(12 * scale)), juce::Justification::centredLeft, false);
}
void JustexLook::drawPopupMenuUpDownArrow(juce::Graphics& g, int w, int h, bool up) {   // a long list scrolls: our own arrow, not the stock one
    g.fillAll(juce::Colour(0xff0f0f10)); juce::Path p; const float cx = (float) w * 0.5f, cy = (float) h * 0.5f, a = 4.0f * scale;
    p.addTriangle(cx - a, cy + (up ? a * 0.5f : -a * 0.5f), cx + a, cy + (up ? a * 0.5f : -a * 0.5f), cx, cy + (up ? -a * 0.5f : a * 0.5f));
    g.setColour(orange); g.fillPath(p);
}
void JustexLook::drawCornerResizer(juce::Graphics& g, int w, int h, bool over, bool) {
    g.setColour(ink.withAlpha(over ? 0.5f : 0.22f));   // three short ridges, like a grip moulded into the case
    for (int i = 0; i < 3; ++i) { const float d = (float) w * (0.30f + 0.2f * (float) i); g.drawLine((float) w - d, (float) h - 3, (float) w - 3, (float) h - d, 1.2f); }
}
void JustexLook::fillTextEditorBackground(juce::Graphics& g, int w, int h, juce::TextEditor& t) { if (t.isReadOnly()) return;   /* the licence: the rendered window shows through */ g.setColour(juce::Colour(0xff060607)); g.fillRoundedRectangle(0, 0, (float) w, (float) h, 3 * scale); }
void JustexLook::drawTextEditorOutline(juce::Graphics& g, int w, int h, juce::TextEditor& t) { if (t.isReadOnly()) return;   /* the licence lies in a rendered window: no drawn frame */ g.setColour(t.hasKeyboardFocus(true) ? orange : juce::Colour(0xff3c3c40)); g.drawRoundedRectangle(0.5f, 0.5f, (float) w - 1, (float) h - 1, 3 * scale, 1.0f); }

// ---- the name box ----
NameBox::NameBox() {
    addAndMakeVisible(box); addAndMakeVisible(cancel); addAndMakeVisible(okay); setWantsKeyboardFocus(true);
    box.setColour(juce::TextEditor::textColourId, ink); box.setColour(juce::TextEditor::highlightColourId, orange.withAlpha(0.45f)); box.setColour(juce::TextEditor::highlightedTextColourId, juce::Colours::white);
    box.setColour(juce::CaretComponent::caretColourId, orange); box.setColour(juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    box.setInputRestrictions(24); box.setPopupMenuEnabled(false);
    box.onReturnKey = [this] { done(true); }; box.onEscapeKey = [this] { done(false); };
    cancel.onClick = [this] { done(false); }; okay.onClick = [this] { done(true); };
}
void NameBox::ask(const juce::String& title, const juce::String& start, const juce::String& okWord, bool wantsText, std::function<void(juce::String)> then) {
    heading = title; onDone = std::move(then); text = wantsText; okay.setName(okWord); box.setVisible(wantsText); box.setText(start, false);
    resized(); setVisible(true); toFront(true);
    if (wantsText) { box.grabKeyboardFocus(); box.selectAll(); } else grabKeyboardFocus();
}
void NameBox::done(bool ok) { setVisible(false); auto f = std::move(onDone); onDone = nullptr; if (ok && f && (!text || box.getText().trim().isNotEmpty())) f(box.getText().trim()); }
bool NameBox::keyPressed(const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey) { done(false); return true; } if (k == juce::KeyPress::returnKey) { done(true); return true; } return false; }
juce::TextLayout NameBox::headingLayout() const {
    juce::AttributedString s; s.append(heading.toUpperCase(), look::label(13.0f * scale), ink); s.setWordWrap(juce::AttributedString::byWord);
    juce::TextLayout t; t.createLayout(s, (360 - 28 - 18) * scale); return t;
}
float NameBox::headingBand() const { return juce::jmax(24.0f * scale, headingLayout().getHeight() + 8.0f * scale); }
juce::Rectangle<float> NameBox::card() const {
    return getLocalBounds().toFloat().withSizeKeepingCentre(360 * scale, (text ? 150 : 112) * scale + headingBand() - 24.0f * scale);
}
void NameBox::resized() {
    const auto p = card();
    box.applyFontToAllText(look::label(15.0f * scale).withExtraKerningFactor(0.03f)); box.setFont(look::label(15.0f * scale).withExtraKerningFactor(0.03f)); box.setIndents(juce::roundToInt(8 * scale), juce::roundToInt(7 * scale));
    box.setBounds(p.withTrimmedTop(22 * scale + headingBand()).withHeight(32 * scale).reduced(18 * scale, 0).toNearestInt());
    auto row = p.withTop(p.getBottom() - 50 * scale).withHeight(32 * scale).reduced(18 * scale, 0);
    okay.setBounds(row.removeFromRight(110 * scale).toNearestInt()); row.removeFromRight(10 * scale); cancel.setBounds(row.removeFromRight(110 * scale).toNearestInt());
}
void NameBox::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xb0000000));
    const auto p = card();
    g.setColour(juce::Colour(0xff161617)); g.fillRoundedRectangle(p, 7 * scale); g.setColour(juce::Colour(0xff3c3c40)); g.drawRoundedRectangle(p, 7 * scale, 1.2f);
    g.setColour(orange); g.fillRect(p.getX() + 18 * scale, p.getY() + 16 * scale, 2.5f * scale, 16 * scale);
    const auto t = headingLayout(); const float band = headingBand();   // a long question wraps, and the card grows to fit it
    t.draw(g, { p.getX() + 28 * scale, p.getY() + 12 * scale + (band - t.getHeight()) * 0.5f, (360 - 28 - 18) * scale, t.getHeight() });
}

// ---- the update box ----
UpdateBox::UpdateBox() {
    for (auto* b : { &skip, &later, &get }) addAndMakeVisible(*b);
    get.onClick = [this] { info.openDownloadPage(); setVisible(false); };
    later.onClick = [this] { setVisible(false); };
    skip.onClick = [this] { sammyj::UpdateCheck::skipVersion(info); setVisible(false); };
    setWantsKeyboardFocus(true); setInterceptsMouseClicks(true, true);
}
void UpdateBox::show(const sammyj::UpdateInfo& i) { info = i; resized(); setVisible(true); toFront(true); grabKeyboardFocus(); repaint(); }
juce::Rectangle<float> UpdateBox::card() const { return getLocalBounds().toFloat().withSizeKeepingCentre(470 * scale, 176 * scale); }
void UpdateBox::mouseUp(const juce::MouseEvent& e) { if (! card().contains(e.position)) setVisible(false); }   // a click outside is LATER
bool UpdateBox::keyPressed(const juce::KeyPress& k) {
    if (k == juce::KeyPress::escapeKey) { setVisible(false); return true; }
    if (k == juce::KeyPress::returnKey) { get.triggerClick(); return true; }
    return false;
}
void UpdateBox::resized() {
    const auto p = card(); const float y = p.getBottom() - 52 * scale, h = 32 * scale;
    skip.setBounds(juce::Rectangle<float>(p.getX() + 22 * scale, y, 168 * scale, h).toNearestInt());
    get.setBounds(juce::Rectangle<float>(p.getRight() - 22 * scale - 124 * scale, y, 124 * scale, h).toNearestInt());
    later.setBounds(juce::Rectangle<float>(p.getRight() - 22 * scale - 124 * scale - 10 * scale - 90 * scale, y, 90 * scale, h).toNearestInt());
}
void UpdateBox::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xb0000000));
    const auto p = card();
    g.setColour(juce::Colour(0xff161617)); g.fillRoundedRectangle(p, 7 * scale); g.setColour(juce::Colour(0xff3c3c40)); g.drawRoundedRectangle(p, 7 * scale, 1.2f);
    g.setColour(orange); g.fillRect(p.getX() + 22 * scale, p.getY() + 26 * scale, 3.0f * scale, 22 * scale);
    g.setColour(ink); g.setFont(look::label(19.0f * scale)); g.drawText("JUSTEX " + info.latestVersion + " IS AVAILABLE", p.withTrimmedLeft(36 * scale).withTrimmedTop(22 * scale).withHeight(30 * scale), juce::Justification::centredLeft, false);
    g.setColour(ink.withAlpha(0.75f)); g.setFont(look::label(15.0f * scale).withExtraKerningFactor(0.03f)); g.drawText("You have " + info.currentVersion + ".", p.withTrimmedLeft(36 * scale).withTrimmedTop(60 * scale).withHeight(24 * scale), juce::Justification::centredLeft, false);
    g.setColour(juce::Colour(0xff2c2c2f)); g.fillRect(p.getX() + 20 * scale, p.getBottom() - 70 * scale, p.getWidth() - 40 * scale, 1.0f);
}

// ---- the About box ----
namespace {
    // The repository holds several plug-ins' releases, so ask for a long page.
    const char* const releasesUrl = "https://api.github.com/repos/samueljustice/plugins/releases?per_page=100";
    const char* const tagPrefix = "justex-v";
    const char* const licenceText =
        "Justex\n"
        "Copyright (c) " COPYRIGHT_YEAR " Samuel Justice and Ben Minto\n\n"
        "Justex is an independent model of the limiter and converter of the Fostex FR-2 field recorder. "
        "It is not made by, affiliated with or endorsed by Fostex.\n\n"
        "BUILT WITH\n"
        "- JUCE (juce.com), Raw Material Software Limited, used under the JUCE licence.\n"
        "- IBM Plex Sans Condensed typeface, IBM Corp., SIL Open Font License 1.1.\n"
        "- Archivo Black typeface, The Archivo Black Project Authors, SIL Open Font License 1.1.\n\n"
        "LICENSE (MIT)\n"
        "Permission is hereby granted, free of charge, to any person obtaining a copy "
        "of this software and associated documentation files (the \"Software\"), to deal "
        "in the Software without restriction, including without limitation the rights "
        "to use, copy, modify, merge, publish, distribute, sublicense, and/or sell "
        "copies of the Software, and to permit persons to whom the Software is "
        "furnished to do so, subject to the following conditions:\n\n"
        "The above copyright notice and this permission notice shall be included in all "
        "copies or substantial portions of the Software.\n\n"
        "THE SOFTWARE IS PROVIDED \"AS IS\", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR "
        "IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, "
        "FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT.\n\n"
        "Third-party components keep their own licences (see above).";
}
int AboutBox::versionNumber(const juce::String& version) {
    const auto parts = juce::StringArray::fromTokens(version.trim(), ".", ""); int n = 0;
    for (int i = 0; i < 3; ++i) n = n * 1000 + (i < parts.size() ? juce::jlimit(0, 999, parts[i].getIntValue()) : 0);
    return n;
}
juce::String AboutBox::latestRelease(const juce::var& releases) {
    juce::String latest;
    if (const auto* list = releases.getArray()) for (const auto& r : *list) {
        const auto tag = r.getProperty("tag_name", {}).toString();
        if (!tag.startsWith(tagPrefix) || (bool) r.getProperty("prerelease", false) || (bool) r.getProperty("draft", false)) continue;
        const auto v = tag.fromFirstOccurrenceOf(tagPrefix, false, false);
        if (latest.isEmpty() || versionNumber(v) > versionNumber(latest)) latest = v;
    }
    return latest;
}
AboutBox::AboutBox() {
    for (auto* b : { &site, &mail, &check, &close }) { addAndMakeVisible(*b); b->onStateChange = [this] { repaint(); }; }
    mail.onClick = [] { juce::URL("mailto:sam@samueljustice.net").launchInDefaultBrowser(); };
    site.onClick = [] { juce::URL("https://sweetjusticesound.com").launchInDefaultBrowser(); };
    close.onClick = [this] { setVisible(false); };
    check.onClick = [this] {
        if (checker != nullptr && checker->isThreadRunning()) return;
        status("Checking for updates...", ink.withAlpha(0.6f));
        checker = std::make_unique<Checker>(juce::Component::SafePointer<AboutBox>(this)); checker->startThread();
    };
    licence.setMultiLine(true); licence.setReadOnly(true); licence.setScrollbarsShown(true); licence.setCaretVisible(false); licence.setPopupMenuEnabled(false);
    licence.setColour(juce::TextEditor::textColourId, ink.withAlpha(0.72f)); licence.setColour(juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
    licence.setColour(juce::TextEditor::outlineColourId, juce::Colours::transparentBlack); licence.setColour(juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack); licence.setColour(juce::TextEditor::shadowColourId, juce::Colours::transparentBlack);
    licence.setColour(juce::TextEditor::highlightColourId, orange.withAlpha(0.45f)); licence.setColour(juce::ScrollBar::thumbColourId, juce::Colour(0xff9c9c98));
    addAndMakeVisible(licence); setWantsKeyboardFocus(true); setVisible(false);
}
AboutBox::~AboutBox() { checker.reset(); }   // cancels a request in flight, then joins
void AboutBox::show() { resized(); setVisible(true); toFront(true); grabKeyboardFocus(); }
juce::Rectangle<float> AboutBox::card() const {   // the card's size comes with its picture
    const auto& a = Skin::get().about; const auto size = a.ok ? a.size : juce::Rectangle<float>(600.0f, 600.0f);
    return getLocalBounds().toFloat().withSizeKeepingCentre(size.getWidth() * scale, size.getHeight() * scale);
}
void AboutBox::mouseUp(const juce::MouseEvent& e) { if (!card().contains(e.position)) setVisible(false); }
bool AboutBox::keyPressed(const juce::KeyPress& k) { if (k == juce::KeyPress::escapeKey || k == juce::KeyPress::returnKey) { setVisible(false); return true; } return false; }
void AboutBox::status(const juce::String& text, juce::Colour colour) { statusText = text; statusColour = colour; repaint(); }
void AboutBox::resized() {
    const auto& a = Skin::get().about; const auto p = card();
    auto at = [&](juce::Rectangle<float> u) { return (u * scale).translated(p.getX(), p.getY()); };   // card units to here
    for (auto [id, b] : { std::pair<const char*, juce::Button*> { "site", &site }, { "mail", &mail }, { "check", &check }, { "close", &close } }) b->setBounds(at(a.control(id).hit).toNearestInt());
    const auto f = look::label(14.0f * scale).withExtraKerningFactor(0.02f); licence.applyFontToAllText(f); licence.setFont(f); licence.setText(licenceText, false);
    licence.setScrollBarThickness(juce::roundToInt(11 * scale)); licence.setIndents(juce::roundToInt(9 * scale), juce::roundToInt(6 * scale));
    licence.setBounds(at(a.window.reduced(1.0f)).toNearestInt());   // the live text lies in the card's inset window
}
// The card is a rendered picture, like the panel: its keys up, and a patch for each key held down. Those are laid into one picture
// at the artwork's own size, pixel for pixel, and that picture is scaled to the window once. What changes is drawn over it as text.
void AboutBox::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xb0000000));
    const auto& a = Skin::get().about; const auto p = card(); if (! a.ok) return;
    juce::Path edge; edge.addRoundedRectangle(p, a.corner * scale);
    juce::DropShadow(juce::Colour(0xe0000000), juce::roundToInt(26 * scale), { 0, juce::roundToInt(9 * scale) }).drawForPath(g, edge);   // it stands over the unit
    if (plate.getWidth() != a.background.getWidth() || plate.getHeight() != a.background.getHeight()) plate = juce::Image(juce::Image::RGB, a.background.getWidth(), a.background.getHeight(), true);
    {
        juce::Graphics c(plate); c.drawImageAt(a.background, 0, 0);
        for (auto [id, b] : { std::pair<const char*, const juce::Button*> { "site", &site }, { "mail", &mail }, { "check", &check }, { "close", &close } }) if (b->isDown()) a.placeState(c, id, "down");
    }
    {
        juce::Graphics::ScopedSaveState save(g); g.reduceClipRegion(edge);   // the picture is square: its corners are cut here
        g.setOpacity(1.0f); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(plate, p);   // (the shadow left its own opacity set)
    }
    auto line = [&](juce::Rectangle<float> u) { return (u * scale).translated(p.getX(), p.getY()); };
    g.setColour(ink); g.setFont(look::label(20.0f * scale)); g.drawText(juce::String("VERSION ") + JucePlugin_VersionString, line(a.version), juce::Justification::centred, false);   // the size of the print beside it
    g.setColour(ink.withAlpha(0.75f)); g.setFont(look::label(14.0f * scale).withExtraKerningFactor(0.03f));
   #ifdef BUILD_TIMESTAMP
    g.drawText(juce::String("Built: ") + BUILD_TIMESTAMP, line(a.built), juce::Justification::centred, false);
   #else
    g.drawText(juce::String("Built: ") + __DATE__ + " " + __TIME__, line(a.built), juce::Justification::centred, false);
   #endif
    if (statusText.isNotEmpty()) { g.setColour(statusColour); g.setFont(look::label(14.0f * scale).withExtraKerningFactor(0.03f)); g.drawText(statusText, line(a.status), juce::Justification::centred, false); }
}
AboutBox::Checker::~Checker() {
    // A cancel can land before the request exists and be lost, so keep cancelling until the thread has gone (normally at once).
    for (int i = 0; i < 200 && isThreadRunning(); ++i) { cancel(); waitForThreadToExit(10); }
    stopThread(1000);
}
void AboutBox::Checker::cancel() { signalThreadShouldExit(); const juce::ScopedLock sl(lock); if (stream != nullptr) stream->cancel(); }   // cancel() unblocks connect() and read() from another thread
void AboutBox::Checker::run() {
    juce::String body; int code = 0;
    {
        juce::WebInputStream s(juce::URL(releasesUrl), false);
        s.withConnectionTimeout(5000).withExtraHeaders("User-Agent: SammyJs-Justex\r\nAccept: application/vnd.github+json");
        { const juce::ScopedLock sl(lock); if (threadShouldExit()) return; stream = &s; }
        // No listener: one that aborts connect() makes JUCE (macOS) destroy the connection on this thread while cancel() may be using it.
        if (s.connect(nullptr)) { code = s.getStatusCode(); if (code == 200) body = s.readEntireStreamAsString(); }
        const juce::ScopedLock sl(lock); stream = nullptr;
    }
    if (threadShouldExit()) return;
    juce::String message; juce::Colour colour = ink.withAlpha(0.6f);
    const auto releases = code == 200 ? juce::JSON::parse(body) : juce::var();   // kept in a named local: it owns the array latestRelease() walks
    if (code != 200) message = code == 0 ? juce::String("Could not reach GitHub") : "GitHub answered " + juce::String(code);
    else if (!releases.isArray()) message = "Invalid response from server";
    else if (const auto latest = latestRelease(releases); latest.isEmpty()) message = "No releases found";
    else if (versionNumber(latest) > versionNumber(JucePlugin_VersionString)) { message = "Version " + latest + " is available"; colour = orange; }
    else message = "You have the latest version";
    juce::MessageManager::callAsync([o = owner, message, colour] { if (auto* a = o.getComponent()) a->status(message, colour); });
}

// ---- the panel ----
JustexEditor::JustexEditor(JustexProcessor& p) : juce::AudioProcessorEditor(&p), proc(p), level(*p.apvts.getParameter("levelOffset")) {
    auto& s = p.apvts;
    auto knob = [&](Knob& k, const char* id, const char* tip) { addAndMakeVisible(k); knobs.push_back({ id, &k }); sas.push_back(std::make_unique<SA>(s, id, k)); k.setTooltip(tip); k.setDoubleClickReturnValue(true, s.getParameter(id)->convertFrom0to1(s.getParameter(id)->getDefaultValue())); };
    auto watch = [this](juce::Button& b, const char* id) { b.onStateChange = [this, id] { repaintUnits(Skin::get().control(id).rect); }; };
    auto btn = [&](juce::Button& b, const char* id, const char* tip, bool key = false) { addAndMakeVisible(b); bas.push_back(std::make_unique<BA>(s, id, b)); b.setTooltip(tip); (key ? keys : switches).push_back({ id, &b }); watch(b, id); };
    setLookAndFeel(&look); tips.setLookAndFeel(&look); tips.setOpaque(false);   // rounded tip: no square corners behind it
    addAndMakeVisible(lcd);
    knob(level, "level", "LEVEL: how hard both channels are driven into the limiter. 7 is unity. Hold Shift and drag to set the right channel on its own, anywhere from 0 to 10; Shift and double-click puts it back.");
    knob(output, "output", "OUTPUT: level after everything, in dB. It does not change the sound of the limiter.");
    knob(mix, "mix", "MIX: how much of the limited sound against the untouched sound.");
    knob(attack, "attack", "ATTACK: how quickly the limiter closes. 20 ms at the centre, as the unit; 5 ms fully left, 80 ms fully right.");
    knob(release, "release", "RELEASE: how quickly the limiter lets go. 150 ms at the centre, as the unit; 40 ms fully left, 600 ms fully right.");
    knob(trimL, "trimL", "TRIM, left: input gain, -8 to +26 dB, 0 dB at the centre, with the unit's own travel. On MIC add its 19 dB: +11 to +45, the boxed figures."); knob(trimR, "trimR", "TRIM, right: input gain, -8 to +26 dB, 0 dB at the centre, with the unit's own travel. On MIC add its 19 dB: +11 to +45, the boxed figures.");
    btn(limiter, "limiter", "LIMITER: on, as the unit's switch. Off leaves only the converter, which clips at full scale.");
    btn(link, "link", "LINK: L+R is as the unit: the louder channel pulls both down. SPLIT gives each channel its own limiter.");
    btn(micL, "micL", "LINE / MIC, left. LINE takes the sound at the level it arrives. MIC adds 19 dB first, as the unit's mic input does to a line fed into it: that is where it starts to fight."); btn(micR, "micR", "LINE / MIC, right. LINE takes the sound at the level it arrives. MIC adds 19 dB first, as the unit's mic input does to a line fed into it: that is where it starts to fight.");
    btn(hpfL, "hpfL", "HPF, left: the unit's 100 Hz high-pass, before the limiter."); btn(hpfR, "hpfR", "HPF, right: the unit's 100 Hz high-pass, before the limiter.");
    btn(decrackle, "decrackle", "DE-CRACKLE: finds the spikes hard clipping leaves and redraws just those samples; everything else passes untouched. Nothing is filtered. Not on the unit.");
    if (Skin::get().has("twice")) btn(twice, "twice", "x1 / x2: on x2 the sound goes through the whole unit twice in a row: drive, clean, drive, clean. Not on the unit.");
    knob(decrackleAmount, "decrackleAmount", "AMOUNT: how much de-crackle does. At 0 only the worst spikes go. Up to 4 it takes smaller ones. From 4 to 8 the lone clicks go too. From 8 it fills the notches: smoother and darker.");
    btn(delta, "delta", "DELTA: hear only what the plug-in changed.", true);
    btn(match, "match", "MATCH: sets the output about as loud as the input, by listening to both, so settings compare fairly however hard it is driven. It is close within half a second, then keeps refining over the next twenty or so as it hears more. The key blinks while it is on.", true);
    btn(bypass, "bypass", "BYPASS: the sound untouched, still in time.", true);
    for (auto* id : { "level", "output", "mix", "attack", "release", "trimL", "trimR", "limiter", "link", "micL", "micR", "hpfL", "hpfR", "match", "delta", "bypass", "decrackle", "decrackleAmount", "twice" })
        paramWatch.push_back(std::make_unique<juce::ParameterAttachment>(*s.getParameter(id), [this, id](float) { if (isShowing() && juce::Component::isMouseButtonDownAnywhere()) say(id); }));
    addAndMakeVisible(presetLcd); presetLcd.setTooltip("PRESET: the settings in use.");
    presetLcd.onClick = [this] { presetList(); };
    addAndMakeVisible(prevKey); prevKey.setTooltip("PREVIOUS: the preset before this one."); prevKey.onClick = [this] { proc.stepPreset(-1); }; watch(prevKey, "presetPrev"); keys.push_back({ "presetPrev", &prevKey });
    addAndMakeVisible(nextKey); nextKey.setTooltip("NEXT: the preset after this one."); nextKey.onClick = [this] { proc.stepPreset(1); }; watch(nextKey, "presetNext"); keys.push_back({ "presetNext", &nextKey });
    addAndMakeVisible(menuKey); menuKey.setTooltip("PRESET MENU: load any preset, or save, rename and delete your own. About Justex is here too."); menuKey.onClick = [this] { presetMenu(); }; watch(menuKey, "presetMenu"); keys.push_back({ "presetMenu", &menuKey });
    addAndMakeVisible(wordmark);
    addChildComponent(nameBox); addChildComponent(about); addChildComponent(update);   // the update box is above everything, the About card too
    addAndMakeVisible(ab); ab.setTooltip("A / B: two sets of settings. Press to go to the other one. The light is on for B."); ab.onClick = [this] { proc.switchAB(); repaint(); }; watch(ab, "ab"); keys.push_back({ "ab", &ab });
    setResizable(true, true); getConstrainer()->setFixedAspectRatio(1040.0 / 640.0); setResizeLimits(780, 480, 2080, 1280);
    setSize(1040, 640);
    startTimerHz(30);
    // Look for a newer release, as every SammyJ plug-in does (once a day, in the background, silent if it cannot). Only in a
    // host: the tools that draw this window for a picture have no business on the network.
    if (proc.wrapperType != juce::AudioProcessor::wrapperType_Undefined)
        updateCheck = std::make_unique<sammyj::UpdateCheck>("justex", "justex-v", JucePlugin_VersionString, [this](const sammyj::UpdateInfo& i) { update.show(i); });
}

void JustexEditor::put(juce::Component& c, juce::Rectangle<float> u) { c.setBounds((u * scale).toNearestInt()); }
void JustexEditor::repaintUnits(juce::Rectangle<float> u) { repaint((u * scale).expanded(2.0f).toNearestInt()); }

void JustexEditor::resized() {
    const auto& skin = Skin::get();
    scale = (float) getWidth() / 1040.0f; look.scale = scale; nameBox.scale = scale; nameBox.setBounds(getLocalBounds()); about.scale = scale; about.setBounds(getLocalBounds()); update.scale = scale; update.setBounds(getLocalBounds());
    put(wordmark, { 62.0f, 70.0f, 128.0f, 36.0f });   // over the wordmark as it is printed on the plate
    put(lcd, skin.lcd); { const auto r = skin.lcd; const float pad = r.getWidth() * 3.0f / 158.0f, dot = (r.getWidth() - 2 * pad) / 152.0f; put(presetLcd, { r.getX() + pad, r.getY() + pad + 119.0f * dot, r.getWidth() - 2 * pad, 15.0f * dot }); }
    for (auto& [id, k] : knobs) { const float s = id == "level" ? skin.levelOuter.sizeUnits : skin.small.sizeUnits; put(*k, juce::Rectangle<float>(s, s).withCentre(skin.knob(id))); }
    for (auto& [id, b] : switches) put(*b, skin.control(id).hit);
    for (auto& [id, b] : keys) put(*b, skin.control(id).hit);
}

// The whole panel is a rendered picture. Over it go the pictures of whatever is not in its resting state.
// All of it is laid into one picture at the artwork's own size, pixel for pixel, and that one picture is scaled to the window.
// (Scaling each patch by itself put it a fraction of a pixel off the background on a 1x screen: a switch shifted when the lamp over it lit.)
void JustexEditor::paint(juce::Graphics& g) {
    const auto& skin = Skin::get();
    g.fillAll(juce::Colour(0xff0b0b0c));
    if (! skin.ok) return;
    if (plate.getWidth() != skin.background.getWidth() || plate.getHeight() != skin.background.getHeight()) plate = juce::Image(juce::Image::RGB, skin.background.getWidth(), skin.background.getHeight(), true);
    {
        juce::Graphics p(plate);
        p.reduceClipRegion((g.getClipBounds().toFloat() * (skin.pxPerUnit() / scale)).getSmallestIntegerContainer().expanded(8));   // only what is being repainted
        p.drawImageAt(skin.background, 0, 0);
        for (auto& [id, b] : switches) if (b->getToggleState() != skin.control(id).baseOn) skin.placeState(p, id, "alt");
        // the lit limiter light carries the switch beside it in its picture (the glow falls on it), so it says which way the switch is
        if (lampActive) skin.placeState(p, "active", limiter.getToggleState() == skin.control("limiter").baseOn ? "on" : "onAlt");
        if (lampPeak[0]) skin.placeState(p, "peakL", micL.getToggleState() == skin.control("micL").baseOn ? "on" : "onAlt");
        if (lampPeak[1]) skin.placeState(p, "peakR", micR.getToggleState() == skin.control("micR").baseOn ? "on" : "onAlt");
        for (auto& [id, b] : keys) {
            const bool lit = id == "ab" ? proc.isB() : (b->getToggleState() && (id != "match" || blinkOn)), down = b->isDown();
            if (id.startsWith("preset")) { if (down) skin.placeState(p, id, "down"); }
            else if (lit || down) skin.placeState(p, id, lit ? (down ? "downOn" : "upOn") : "downOff");
        }
        for (auto& [id, k] : knobs) {
            const float pos = (float) k->valueToProportionOfLength(k->getValue());
            if (id == "level") {
                skin.placeFrame(p, skin.levelOuter, skin.knob(id), pos);
                skin.placeFrame(p, skin.levelInner, skin.knob(id), juce::jlimit(0.0f, 1.0f, (float) (k->getValue() + proc.apvts.getRawParameterValue("levelOffset")->load()) / 10.0f));
            } else skin.placeFrame(p, (id == "output" || id == "mix") ? skin.cog : skin.small, skin.knob(id), pos);
        }
    }
    g.addTransform(juce::AffineTransform::scale(scale)); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(plate, juce::Rectangle<float>(0, 0, 1040, 640));
}

void JustexEditor::paintOverChildren(juce::Graphics&) {}

void JustexEditor::timerCallback() {
    const float dt = 1.0f / 30.0f;
    const float red = proc.reduction.load();
    bool lampChanged = false;
    for (int c = 0; c < 2; ++c) {
        const float db = juce::Decibels::gainToDecibels(proc.meterOut[c].load(), -120.0f);
        levelDb[c] = db > levelDb[c] ? db : juce::jmax(db, levelDb[c] - 40.0f * dt);
        if (levelDb[c] >= holdDb[c]) { holdDb[c] = levelDb[c]; holdAge[c] = 0; } else if ((holdAge[c] += dt) > 0.4f) holdDb[c] = juce::jmax(levelDb[c], holdDb[c] - 30.0f * dt);
        if (proc.clip[c].load()) peakAge[c] = 0; else peakAge[c] += dt;
        const bool pk = peakAge[c] < 0.8f; if (pk != lampPeak[c]) { lampPeak[c] = pk; repaintUnits(Skin::get().control(c == 0 ? "peakL" : "peakR").rect); }
        lcd.s.level[c] = levelDb[c]; lcd.s.hold[c] = holdDb[c]; lcd.s.peak[c] = peakAge[c] < 0.4f; lcd.s.ol[c] = peakAge[c] < 0.15f;
        lcd.s.thr[c] = juce::Decibels::gainToDecibels(proc.meterDet[c].load(), -120.0f) >= JustexProcessor::thresholdDb;
    }
    if (red >= maxRed) { maxRed = red; maxAge = 0; } else if ((maxAge += dt) > 4.0f) maxRed = juce::jmax(red, maxRed - 6.0f * dt);
    // the trace: one column every 4 s / 146
    traceMax = juce::jmax(traceMax, red); traceAcc += dt;
    while (traceAcc >= 4.0f / 146.0f) { traceAcc -= 4.0f / 146.0f; std::move(lcd.s.trace.begin() + 1, lcd.s.trace.end(), lcd.s.trace.begin()); lcd.s.trace.back() = traceMax; traceMax = red; }
    lcd.s.reduction = red; lcd.s.maxReduction = maxRed;
    // The large figure changes three times a second at most, showing the deepest reduction since it last changed: a
    // number that moved on every frame could not be read (Ben, 18 Dec). The trace beside it still shows every movement.
    bigMax = juce::jmax(bigMax, red); if ((bigAge += dt) >= 1.0f / 3.0f) { lcd.s.bigReduction = bigMax; bigMax = red; bigAge = 0.0f; }
    lcd.s.limiterOn = proc.apvts.getRawParameterValue("limiter")->load() > 0.5f; lcd.s.linked = proc.apvts.getRawParameterValue("link")->load() > 0.5f;
    if (lcd.step(dt)) lcd.repaint();
    presetLcd.name = proc.currentPreset() + (proc.presetModified() ? " *" : "");
    if (tipFor != proc.currentPreset()) { tipFor = proc.currentPreset(); presetLcd.setTooltip(tipFor.toUpperCase() + ": " + proc.presetAbout(tipFor)); }
    presetLcd.invert = bigOne(proc.currentPreset());
    {   // the Low Battery!! preset: its name flashes inverted and both displays go a quarter fainter
        const bool low = proc.currentPreset() == "Low Battery!!"; const float f = low ? 0.25f : 0.0f;
        if (presetLcd.warn != low || lcd.faint != f) { presetLcd.warn = low; lcd.faint = f; lcd.repaint(); }
    }
    presetLcd.advance(dt);
    if (presetLcd.step(dt)) presetLcd.repaint();
    // the light holds a moment so a short grab is seen, but is out at once when the limiter is switched off
    const bool limOn = proc.apvts.getRawParameterValue("limiter")->load() > 0.5f;
    activeAge = (red > 0.1f && limOn) ? 0.0f : (limOn ? activeAge + dt : 9.0f);
    const bool act = activeAge < 0.12f; if (act != lampActive) { lampActive = act; lampChanged = true; }
    if (lampChanged) repaintUnits(Skin::get().control("active").rect);
    // MATCH blinks while it is on, like a solo light on a desk
    blinkT += dt; { const bool bl = std::fmod(blinkT, 0.8f) < 0.45f; if (bl != blinkOn) { blinkOn = bl; if (match.getToggleState()) repaintUnits(Skin::get().control("match").rect); } }
    const float off = proc.apvts.getRawParameterValue("levelOffset")->load();
    if (off != lastOffset) { lastOffset = off; level.repaint(); }
}

// What a control is set to, shown on the preset strip for a moment while it is being moved.
void JustexEditor::say(const char* id) {
    const juce::String s(id); auto v = [&](const char* i) { return proc.apvts.getRawParameterValue(i)->load(); };
    auto dB = [](float d) { return (d >= 0 ? "+" : "") + juce::String(d, 1) + " DB"; };
    auto ms = [](float at12, float t) { return juce::String(juce::roundToInt(at12 * std::pow(4.0f, t))) + " MS"; };
    juce::String m;
    if (s == "level") m = "LEVEL " + juce::String(v("level"), 1);
    else if (s == "output") m = "OUT " + dB(v("output"));
    else if (s == "mix") m = "MIX " + juce::String(juce::roundToInt(v("mix"))) + " %";
    else if (s == "attack") m = "ATTACK " + ms(20.0f, v("attack"));
    else if (s == "release") m = "RELEASE " + ms(150.0f, v("release"));
    else if (s == "decrackle") m = v(id) > 0.5f ? "DE-CRACKLE ON" : "DE-CRACKLE OFF";
    else if (s == "twice") m = v(id) > 0.5f ? "X2: TWICE THROUGH" : "X1: ONCE THROUGH";
    else if (s == "decrackleAmount") m = "AMOUNT " + juce::String(v(id), 1);
    else if (s == "trimL" || s == "trimR") m = (s == "trimL" ? "L " : "R ") + dB(fr2::trimDb(v(id), true) + (v(s == "trimL" ? "micL" : "micR") > 0.5f ? 19.0f : 0.0f));   // as the engine is driven: TRIM, plus MIC's 19 dB
    else if (s == "limiter") m = v(id) > 0.5f ? "LIMITER ON" : "LIMITER OFF";
    else if (s == "link") m = v(id) > 0.5f ? "LINK L+R" : "LINK SPLIT";
    else if (s == "micL" || s == "micR") m = juce::String(s == "micL" ? "L " : "R ") + (v(id) > 0.5f ? "MIC" : "LINE");
    else if (s == "hpfL" || s == "hpfR") m = juce::String(s == "hpfL" ? "L " : "R ") + (v(id) > 0.5f ? "HPF ON" : "HPF OFF");
    else m = s.toUpperCase() + (v(id) > 0.5f ? " ON" : " OFF");
    presetLcd.say(m);
}

static juce::StringArray allPresets(JustexProcessor& p) { return p.orderedPresets(); }
static bool bigOne(const juce::String& n) {   // shown lit on dark (Ben, 18 and 19 Dec)
    return n == "Bigganizer" || n == "Bigganizer Ltd" || n == "Smashanizer" || n == "Slamanizer" || n == "Brickanizer" || n == "Sausaganizer";
}

// The list that opens from the display is drawn as the display is: the same dots and letters on the same amber.
// The preset in use has an arrow, the six big ones are lit on dark, and Low Battery!! flashes as it does above.
namespace {
    const juce::Colour lcdDark(0xff3a2810), lcdAmber(0xfff0a22c);
    class LcdItem : public juce::PopupMenu::CustomComponent, private juce::Timer {
    public:
        LcdItem(const juce::String& n, bool cur, float dotSize, int minW) : name(n.toUpperCase()), current(cur), inverted(bigOne(n)), flash(n == "Low Battery!!"), d(dotSize), minWidth(minW) { if (flash) startTimerHz(12); }
        void getIdealSize(int& w, int& h) override { h = juce::roundToInt(11.0f * d); w = juce::jmax(minWidth, juce::roundToInt((float) (name.length() * 6 + 16) * d)); }
        void paint(juce::Graphics& g) override {
            const bool blink = flash && std::fmod(juce::Time::getMillisecondCounterHiRes() / 1000.0, 0.9) < 0.45, dark = inverted != blink;
            const auto r = getLocalBounds().toFloat();
            if (dark) { g.setColour(lcdDark); g.fillRect(r.reduced(2.0f * d, 0.5f * d)); }
            const auto inkC = dark ? lcdAmber : lcdDark; g.setColour(inkC);
            auto put = [&](char c, float x) { const auto* gph = Lcd::glyph5(c); for (int cx = 0; cx < 5; ++cx) for (int cy = 0; cy < 7; ++cy) if (gph[cx] & (1 << cy)) g.fillRect(x + (float) cx * d, 2.0f * d + (float) cy * d, 0.84f * d, 0.84f * d); };
            if (current) put('>', 3.0f * d);
            float x = 11.0f * d; for (const char* q = name.toRawUTF8(); *q; ++q, x += 6.0f * d) put(*q, x);
            if (isItemHighlighted()) { g.setColour(inkC); g.drawRect(dark ? r.reduced(3.0f * d, 1.5f * d) : r.reduced(1.0f * d, 0.0f), juce::jmax(1.0f, d)); }   // the pointer is on it: a frame, as the display boxes things
        }
    private:
        void timerCallback() override { repaint(); }
        juce::String name; bool current, inverted, flash; float d; int minWidth;
    };
}
void LcdMenuLook::drawPopupMenuBackground(juce::Graphics& g, int w, int h) {
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4aa34), 0, 0, juce::Colour(0xffdc8e1a), (float) w, 0, false)); g.fillRect(0, 0, w, h);
    g.setColour(juce::Colour(0xff17120a)); g.drawRect(0, 0, w, h, juce::jmax(1, juce::roundToInt(2 * scale)));
}
void JustexEditor::presetList() {
    juce::PopupMenu m; m.setLookAndFeel(&lcdLook); lcdLook.scale = scale;
    const auto all = allPresets(proc); const auto cur = proc.currentPreset(); int id = 1;
    const float dot = (float) lcd.getWidth() / 158.0f;
    for (auto& n : all) m.addCustomItem(id++, std::make_unique<LcdItem>(n, n == cur, dot, presetLcd.getWidth()), nullptr, n);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(presetLcd).withMinimumWidth(presetLcd.getWidth()), [this, all](int r) { if (r > 0) proc.loadPreset(all[r - 1]); });
}

// The display's list as a picture, for the snapshot tool: popups cannot be drawn without a screen.
juce::Image JustexEditor::listPicture(float sc) {
    const auto all = allPresets(proc); const auto cur = proc.currentPreset(); const float dot = sc * (float) lcd.getWidth() / 158.0f; lcdLook.scale = scale * sc;
    const int b = lcdLook.getPopupMenuBorderSize(); int w = 0, h = 0, y = b; std::vector<std::unique_ptr<LcdItem>> items;
    for (auto& n : all) { items.push_back(std::make_unique<LcdItem>(n, n == cur, dot, juce::roundToInt(sc * (float) presetLcd.getWidth()))); int iw, ih; items.back()->getIdealSize(iw, ih); w = juce::jmax(w, iw); h += ih; }
    juce::Image img(juce::Image::ARGB, w + 2 * b, h + 2 * b, true); juce::Graphics g(img); lcdLook.drawPopupMenuBackground(g, img.getWidth(), img.getHeight());
    for (auto& it : items) { int iw, ih; it->getIdealSize(iw, ih); it->setBounds(b, y, w, ih); juce::Graphics::ScopedSaveState ss(g); g.setOrigin(b, y); it->paint(g); y += ih; }
    return img;
}

void JustexEditor::presetMenu() {
    juce::PopupMenu m; m.setLookAndFeel(&look);
    const auto cur = proc.currentPreset(); const bool mine = !proc.isFactory(cur) && proc.userPresets().contains(cur);
    const auto all = allPresets(proc);
    { juce::PopupMenu sub; sub.setLookAndFeel(&look); int id = 100; for (auto& n : all) { juce::PopupMenu::Item it(n); it.itemID = id++; it.isTicked = n == cur; if (bigOne(n)) it.colour = orange; sub.addItem(it); } m.addSubMenu("Load", sub); m.addSeparator(); }
    m.addItem(1, "Save", mine && proc.presetModified());
    m.addItem(2, "Save as a new preset");
    m.addItem(3, "Rename", mine);
    m.addItem(4, "Delete", mine);
    m.addSeparator();
    m.addItem(5, "Put it back as saved", proc.presetModified());
    m.addItem(6, "Show the preset folder");
    m.addSeparator();
    m.addItem(7, "About Justex");
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(menuKey), [this, cur, all](int r) {
        if (r >= 100) { if (r - 100 < all.size()) proc.loadPreset(all[r - 100]); }
        else if (r == 1) proc.saveUserPreset(cur);
        else if (r == 2) nameBox.ask("Save as a new preset", proc.isFactory(cur) ? juce::String("My ") + cur.toLowerCase() : cur, "Save", true, [this](juce::String n) {
            if (proc.isFactory(n)) { presetLcd.say("NAME IS TAKEN"); return; }
            if (proc.userPresets().contains(n)) nameBox.ask("Replace the preset called " + n + "?", {}, "Replace", false, [this, n](juce::String) { if (!proc.saveUserPreset(n)) presetLcd.say("NOT SAVED"); });
            else if (!proc.saveUserPreset(n)) presetLcd.say("NOT SAVED");
        });
        else if (r == 3) nameBox.ask("Rename the preset", cur, "Rename", true, [this, cur](juce::String n) { if (!proc.renameUserPreset(cur, n)) presetLcd.say("NAME IS TAKEN"); });
        else if (r == 4) nameBox.ask("Delete the preset called " + cur + "? It goes to the bin.", {}, "Delete", false, [this, cur](juce::String) { proc.deleteUserPreset(cur); });
        else if (r == 5) proc.loadPreset(cur);
        else if (r == 7) about.show();
        else if (r == 6) { JustexProcessor::presetFolder().createDirectory(); JustexProcessor::presetFolder().revealToUser(); }
    });
}
