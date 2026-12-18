#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <map>
#include "BinaryData.h"

// The panel's rendered artwork. The panel and every control were modelled and rendered (art/ holds the scripts);
// the plug-in draws the background picture, then for each control the frame or patch for its state.
// manifest.json, written by the render, says where everything sits, in panel units (1040 x 640).
struct Skin {
    struct Strip { juce::Image image; int frames = 1, frameW = 0, frameH = 0; float sizeUnits = 0; };
    struct Control { juce::Rectangle<float> rect, hit; std::map<juce::String, juce::Rectangle<int>> states; bool baseOn = false, leftOn = true; };

    juce::Image background, atlas;
    Strip small, levelOuter, levelInner; Strip cog;
    std::map<juce::String, Control> controls;
    std::map<juce::String, juce::Point<float>> knobAt;
    juce::Rectangle<float> lcd, presetLcd;
    bool ok = false;

    // The About card: a small framed plate rendered from the panel's own scene (art/jx_about.py), its keys up, with each key
    // held down as a patch. about.json has every rect in card units: the keys, the licence window, the lines of live text.
    struct Card {
        juce::Image background, atlas; std::map<juce::String, Control> controls;
        juce::Rectangle<float> size, window, version, built, status; float corner = 0; bool ok = false;
        float pxPerUnit() const { return size.getWidth() > 0 ? (float) background.getWidth() / size.getWidth() : 1.0f; }
        const Control& control(const juce::String& id) const { static Control none; auto it = controls.find(id); return it == controls.end() ? none : it->second; }
        // One key's patch laid pixel for pixel into a picture of the card at the artwork's own size.
        void placeState(juce::Graphics& g, const juce::String& id, const juce::String& state) const {
            const auto& c = control(id); auto it = c.states.find(state); if (it == c.states.end()) return;
            const float k = pxPerUnit(); const auto s = it->second;
            g.drawImage(atlas, juce::roundToInt(c.rect.getX() * k), juce::roundToInt(c.rect.getY() * k), s.getWidth(), s.getHeight(), s.getX(), s.getY(), s.getWidth(), s.getHeight());
        }
    };
    Card about;

    static const Skin& get() { static Skin s; return s; }

    bool has(const juce::String& id) const { return controls.find(id) != controls.end(); }
    const Control& control(const juce::String& id) const { static Control none; auto it = controls.find(id); return it == controls.end() ? none : it->second; }
    juce::Point<float> knob(const juce::String& id) const { auto it = knobAt.find(id); return it == knobAt.end() ? juce::Point<float>() : it->second; }

    // Draw one control's patch for a state over the background, in a graphics context already scaled to panel units.
    void drawState(juce::Graphics& g, const juce::String& id, const juce::String& state) const {
        const auto& c = control(id); auto it = c.states.find(state); if (it == c.states.end()) return;
        g.drawImage(atlas.getClippedImage(it->second), c.rect);
    }
    // The artwork's pixels per panel unit.
    float pxPerUnit() const { return (float) background.getWidth() / 1040.0f; }
    // The same two, laid pixel for pixel into a picture of the whole panel at the artwork's own size (nothing is resampled).
    void placeState(juce::Graphics& g, const juce::String& id, const juce::String& state) const {
        const auto& c = control(id); auto it = c.states.find(state); if (it == c.states.end()) return;
        const float k = pxPerUnit(); const auto s = it->second;
        g.drawImage(atlas, juce::roundToInt(c.rect.getX() * k), juce::roundToInt(c.rect.getY() * k), s.getWidth(), s.getHeight(), s.getX(), s.getY(), s.getWidth(), s.getHeight());
    }
    void placeFrame(juce::Graphics& g, const Strip& s, juce::Point<float> centre, float position) const {
        if (s.image.isNull()) return;
        const int f = juce::jlimit(0, s.frames - 1, juce::roundToInt(position * (float) (s.frames - 1))); const float k = pxPerUnit();
        g.drawImage(s.image, juce::roundToInt(centre.x * k - (float) s.frameW * 0.5f), juce::roundToInt(centre.y * k - (float) s.frameH * 0.5f), s.frameW, s.frameH, 0, f * s.frameH, s.frameW, s.frameH);
    }
    // Draw frame `position` (0 to 1) of a knob strip centred on a point, in panel units.
    static void drawFrame(juce::Graphics& g, const Strip& s, juce::Point<float> centre, float position) {
        if (s.image.isNull()) return;
        const int f = juce::jlimit(0, s.frames - 1, juce::roundToInt(position * (float) (s.frames - 1)));
        g.drawImage(s.image.getClippedImage({ 0, f * s.frameH, s.frameW, s.frameH }), juce::Rectangle<float>(s.sizeUnits, s.sizeUnits).withCentre(centre));
    }

private:
    static juce::Image image(const juce::String& file) {
        int size = 0; const auto name = file.replaceCharacter('.', '_').replaceCharacter('-', '_');
        if (auto* data = BinaryData::getNamedResource(name.toRawUTF8(), size)) return juce::ImageFileFormat::loadFrom(data, (size_t) size);
        return {};
    }
    static juce::Rectangle<float> rectOf(const juce::var& v) { return v.isArray() && v.size() >= 4 ? juce::Rectangle<float>((float) v[0], (float) v[1], (float) v[2], (float) v[3]) : juce::Rectangle<float>(); }
    static Strip strip(const juce::var& v) {
        Strip s; if (!v.isObject()) return s;
        s.image = image(v["file"].toString()); s.frames = juce::jmax(1, (int) v["frames"]); s.frameW = (int) v["framePx"][0]; s.frameH = (int) v["framePx"][1]; s.sizeUnits = (float) v["sizeUnits"]; return s;
    }
    Skin() {
        const auto m = juce::JSON::parse(juce::String::fromUTF8(BinaryData::manifest_json, BinaryData::manifest_jsonSize));
        if (!m.isObject()) return;
        background = image(m["background"].toString()); atlas = image(m["atlas"].toString());
        lcd = rectOf(m["lcd"]); if (m.hasProperty("presetLcd")) presetLcd = rectOf(m["presetLcd"]);
        small = strip(m["knobs"]["small"]); levelOuter = strip(m["knobs"]["levelOuter"]); levelInner = strip(m["knobs"]["levelInner"]); cog = m["knobs"].hasProperty("cog") ? strip(m["knobs"]["cog"]) : small;
        if (auto* k = m["knobAt"].getDynamicObject()) for (auto& p : k->getProperties()) knobAt[p.name.toString()] = { (float) p.value[0], (float) p.value[1] };
        if (auto* cs = m["controls"].getDynamicObject()) for (auto& p : cs->getProperties()) {
            Control c; c.rect = rectOf(p.value["rect"]); c.hit = p.value.hasProperty("hit") ? rectOf(p.value["hit"]) : c.rect;
            c.baseOn = p.value["base"].toString() == "on"; c.leftOn = p.value.hasProperty("onSide") ? p.value["onSide"].toString() != "right" : true;
            if (auto* st = p.value["states"].getDynamicObject()) for (auto& s : st->getProperties()) c.states[s.name.toString()] = rectOf(s.value).toNearestInt();
            controls[p.name.toString()] = c;
        }
        ok = background.isValid() && atlas.isValid();
        const auto a = juce::JSON::parse(juce::String::fromUTF8(BinaryData::about_json, BinaryData::about_jsonSize));
        if (a.isObject()) {
            about.background = image(a["background"].toString()); about.atlas = image(a["atlas"].toString());
            about.size = { 0.0f, 0.0f, (float) a["size"][0], (float) a["size"][1] }; about.corner = (float) a["corner"]; about.window = rectOf(a["window"]);
            about.version = rectOf(a["lines"]["version"]); about.built = rectOf(a["lines"]["built"]); about.status = rectOf(a["lines"]["status"]);
            if (auto* cs = a["controls"].getDynamicObject()) for (auto& p : cs->getProperties()) {
                Control c; c.rect = rectOf(p.value["rect"]); c.hit = p.value.hasProperty("hit") ? rectOf(p.value["hit"]) : c.rect;
                if (auto* st = p.value["states"].getDynamicObject()) for (auto& s : st->getProperties()) c.states[s.name.toString()] = rectOf(s.value).toNearestInt();
                about.controls[p.name.toString()] = c;
            }
            about.ok = about.background.isValid() && about.atlas.isValid() && ! about.size.isEmpty();
        }
    }
};
