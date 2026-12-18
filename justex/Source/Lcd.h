#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <cstring>
#include <cstdio>

// A dot-matrix panel drawn dot by dot. Everything is plotted into a small grid of dots (W x H); each dot then
// moves towards on or off at the speed a real panel's crystals do, and the grid is painted as one image.
// Nothing is repainted when no dot changed. A panel says what it shows in plot().
template <int W, int H> class DotPanel : public juce::Component, public juce::SettableTooltipClient {
public:
    DotPanel() { setOpaque(false); lit.fill(0.0f); target.fill(0); }
    virtual void plot() = 0;
    float faint = 0.0f;   // 0 = full backlight and contrast; towards 1 the panel dims, as it does when the batteries go

    // Plot the state and move the dots. Returns true when the picture changed.
    bool step(float seconds) {
        target.fill(0); plot();
        const float up = juce::jmin(1.0f, seconds / 0.045f), down = juce::jmin(1.0f, seconds / 0.09f);
        bool changed = false;
        for (int i = 0; i < W * H; ++i) {
            const float t = (float) target[(size_t) i], v = lit[(size_t) i];
            if (v == t) continue;
            float nv = v + (t > v ? up : -down);
            nv = t > v ? juce::jmin(nv, t) : juce::jmax(nv, t);
            lit[(size_t) i] = nv; changed = true;
        }
        return changed;
    }

    void paint(juce::Graphics& g) override {
        auto r = getLocalBounds().toFloat();
        // the lit panel: lit from its left edge, as these are, so it falls away evenly to the right
        g.setGradientFill(juce::ColourGradient(juce::Colour(0xfff4aa34), r.getX(), 0, juce::Colour(0xffdc8e1a), r.getRight(), 0, false));
        g.fillRect(r);
        g.setColour(juce::Colour(0x0d3a2810)); g.fillRect(r);   // the unlit dots' tint carries to the edge, so the grid has no outline
        const int k = juce::jlimit(3, 6, juce::roundToInt(g.getInternalContext().getPhysicalPixelScaleFactor() * r.getWidth() / (float) (W + 6)));
        if (img.isNull() || img.getWidth() != W * k) img = juce::Image(juce::Image::ARGB, W * k, H * k, true);
        {
            juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
            const int dot = k > 2 ? k - 1 : k;   // leave the gap between dots when there is room for it
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x) {
                    const float v = lit[(size_t) (y * W + x)];
                    // a dot that is off is still faintly there
                    const juce::uint8 a = (juce::uint8) juce::roundToInt(255.0f * (0.075f + 0.925f * v));
                    const juce::PixelARGB px((juce::uint8) a, (juce::uint8) (0x3a * a / 255), (juce::uint8) (0x28 * a / 255), (juce::uint8) (0x10 * a / 255));
                    const juce::uint8 ga = (juce::uint8) juce::roundToInt(255.0f * 0.42f * v);   // between dots: the dark shows through a little less
                    const juce::PixelARGB gap(ga, (juce::uint8) (0x3a * ga / 255), (juce::uint8) (0x28 * ga / 255), (juce::uint8) (0x10 * ga / 255));
                    for (int yy = 0; yy < k; ++yy) {
                        auto* row = (juce::PixelARGB*) bd.getPixelPointer(x * k, y * k + yy);
                        for (int xx = 0; xx < k; ++xx) row[xx] = (xx < dot && yy < dot) ? px : gap;
                    }
                }
        }
        const float pad = r.getWidth() * 3.0f / (float) (W + 6);
        g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality);
        g.setOpacity(1.0f - 0.45f * faint);   // weaker crystals
        g.drawImage(img, r.reduced(pad), juce::RectanglePlacement::stretchToFit);
        if (faint > 0.0f) { g.setColour(juce::Colours::black.withAlpha(faint)); g.fillRect(r); }   // weaker lamp
        // no glass shine. The window's upper and left walls shade the panel, deeper where it is small
        const float d = juce::jmin(r.getHeight() * 0.22f, r.getWidth() * 0.06f);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x70140800), 0, r.getY(), juce::Colour(0x00140800), 0, r.getY() + d, false)); g.fillRect(r);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x50140800), r.getX(), 0, juce::Colour(0x00140800), r.getX() + d * 0.7f, 0, false)); g.fillRect(r);
        g.setGradientFill(juce::ColourGradient(juce::Colour(0x00140800), 0, r.getBottom() - d * 0.5f, juce::Colour(0x30140800), 0, r.getBottom(), false)); g.fillRect(r);
    }

protected:
    std::array<float, W * H> lit; std::array<juce::uint8, W * H> target; juce::Image img;


    void set(int x, int y, bool on = true) { if (x >= 0 && y >= 0 && x < W && y < H) target[(size_t) (y * W + x)] = on ? 1 : 0; }
    void fill(int x, int y, int w, int h, bool on = true) { for (int j = y; j < y + h; ++j) for (int i = x; i < x + w; ++i) set(i, j, on); }
    void frame(int x, int y, int w, int h) { fill(x, y, w, 1); fill(x, y + h - 1, w, 1); fill(x, y, 1, h); fill(x + w - 1, y, 1, h); }

    // 5 x 7 characters, one byte a column, bit 0 at the top
public:
    static const juce::uint8* glyph5(char c) {
        static const juce::uint8 f[][5] = {
            {0x00,0x00,0x00,0x00,0x00}, // space
            {0x3E,0x41,0x41,0x41,0x3E},{0x00,0x42,0x7F,0x40,0x00},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},
            {0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{0x01,0x71,0x09,0x05,0x03},{0x36,0x49,0x49,0x49,0x36},{0x06,0x49,0x49,0x29,0x1E}, // 0-9
            {0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},
            {0x7F,0x09,0x09,0x09,0x01},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,0x08,0x08,0x08,0x7F},{0x00,0x41,0x7F,0x41,0x00},{0x20,0x40,0x41,0x3F,0x01},
            {0x7F,0x08,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,0x02,0x0C,0x02,0x7F},{0x7F,0x04,0x08,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},
            {0x7F,0x09,0x09,0x09,0x06},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,0x09,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{0x01,0x01,0x7F,0x01,0x01},
            {0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,0x08,0x14,0x63},{0x07,0x08,0x70,0x08,0x07},
            {0x61,0x51,0x49,0x45,0x43}, // A-Z
            {0x08,0x08,0x08,0x08,0x08},{0x00,0x60,0x60,0x00,0x00},{0x08,0x08,0x3E,0x08,0x08},{0x20,0x10,0x08,0x04,0x02},{0x00,0x36,0x36,0x00,0x00}, // - . + / :
            {0x0C,0x12,0x0C,0x12,0x0C}, // infinity (as '~')
        };
        if (c >= '0' && c <= '9') return f[1 + c - '0'];
        if (c >= 'A' && c <= 'Z') return f[11 + c - 'A'];
        static const juce::uint8 pct[5] = {0x23,0x13,0x08,0x64,0x62}, star[5] = {0x14,0x08,0x3E,0x08,0x14}, lt[5] = {0x08,0x14,0x22,0x41,0x00}, gt[5] = {0x00,0x41,0x22,0x14,0x08}, bang[5] = {0x00,0x00,0x5F,0x00,0x00};
        if (c >= 'a' && c <= 'z') return f[11 + c - 'a'];
        if (c == '!') return bang; if (c == '%') return pct; if (c == '*') return star; if (c == '<') return lt; if (c == '>') return gt;
        switch (c) { case '-': return f[37]; case '.': return f[38]; case '+': return f[39]; case '/': return f[40]; case ':': return f[41]; case '~': return f[42]; default: return f[0]; }
    }
    // 3 x 5 characters, one byte a column
protected:
    static const juce::uint8* glyph3(char c) {
        static const juce::uint8 f[][3] = {
            {0,0,0},
            {0x1F,0x11,0x1F},{0x12,0x1F,0x10},{0x1D,0x15,0x17},{0x15,0x15,0x1F},{0x07,0x04,0x1F},{0x17,0x15,0x1D},{0x1F,0x15,0x1D},{0x01,0x01,0x1F},{0x1F,0x15,0x1F},{0x17,0x15,0x1F},
            {0x1E,0x05,0x1E},{0x1F,0x15,0x0A},{0x0E,0x11,0x11},{0x1F,0x11,0x0E},{0x1F,0x15,0x11},{0x1F,0x05,0x01},{0x0E,0x11,0x1D},{0x1F,0x04,0x1F},{0x11,0x1F,0x11},{0x08,0x10,0x0F},
            {0x1F,0x04,0x1B},{0x1F,0x10,0x10},{0x1F,0x02,0x1F},{0x1F,0x01,0x1E},{0x0E,0x11,0x0E},{0x1F,0x05,0x02},{0x0E,0x19,0x1E},{0x1F,0x0D,0x16},{0x12,0x15,0x09},{0x01,0x1F,0x01},
            {0x1F,0x10,0x1F},{0x0F,0x10,0x0F},{0x1F,0x0C,0x1F},{0x1B,0x04,0x1B},{0x03,0x1C,0x03},{0x19,0x15,0x13},
            {0x04,0x04,0x04},{0x00,0x10,0x00},
        };
        if (c >= '0' && c <= '9') return f[1 + c - '0'];
        if (c >= 'A' && c <= 'Z') return f[11 + c - 'A'];
        if (c == '-') return f[37]; if (c == '.') return f[38];
        return f[0];
    }
    // returns the x after the text
    int text5(int x, int y, const char* t, bool on = true, int scale = 1) {
        for (; *t; ++t) {
            const bool narrow = (*t == '.' || *t == ':') && scale > 1;
            const auto* gph = glyph5(*t);
            for (int cx = narrow ? 1 : 0; cx < (narrow ? 4 : 5); ++cx)
                for (int cy = 0; cy < 7; ++cy)
                    if (gph[cx] & (1 << cy)) fill(x + (cx - (narrow ? 1 : 0)) * scale, y + cy * scale, scale, scale, on);
            x += (narrow ? 4 : 6) * scale;
        }
        return x;
    }
    // the same letters twice as tall as they are wide: more of them fit a narrow strip
    int textTall(int x, int y, const char* t, bool on = true) {
        for (; *t; ++t) { const auto* gph = glyph5(*t); for (int cx = 0; cx < 5; ++cx) for (int cy = 0; cy < 7; ++cy) if (gph[cx] & (1 << cy)) fill(x + cx, y + cy * 2, 1, 2, on); x += 6; }
        return x;
    }
    int text3(int x, int y, const char* t, bool on = true) {
        for (; *t; ++t) {
            if (*t == 'N') { static const juce::uint8 nn[4] = { 0x1F, 0x02, 0x04, 0x1F }; for (int cx = 0; cx < 4; ++cx) for (int cy = 0; cy < 5; ++cy) if (nn[cx] & (1 << cy)) set(x + cx, y + cy, on); x += 5; continue; }   // N needs four columns
            const auto* gph = glyph3(*t); for (int cx = 0; cx < 3; ++cx) for (int cy = 0; cy < 5; ++cy) if (gph[cx] & (1 << cy)) set(x + cx, y + cy, on); x += 4;
        }
        return x;
    }

};

// The main display.
class Lcd : public DotPanel<152, 134> {
public:
    static constexpr int W = 152, H = 134;
    struct State {
        bool limiterOn = true, linked = true, peak[2] = { false, false }, thr[2] = { false, false }, ol[2] = { false, false };
        float reduction = 0.0f, bigReduction = 0.0f, maxReduction = 0.0f, level[2] = { -120.0f, -120.0f }, hold[2] = { -120.0f, -120.0f };
        std::array<float, 146> trace {};   // newest last, dB of reduction
    };
    State s;
    // the preset line at the bottom: the name, or for a moment a message (the value of the control being turned)
    juce::String presetName, message; float messageFor = 0.0f, crawl = 0.0f; bool warn = false; bool invert = false;

    Lcd() { setInterceptsMouseClicks(false, false); }
    // where a level in dBFS sits along the bar, 0 to 1; the marks are evenly spaced as printed on the scale
    static float along(float db) {
        static const float mark[] = { -72.0f, -60.0f, -40.0f, -30.0f, -20.0f, -12.0f, -6.0f, -3.0f, -1.75f, 0.0f };
        if (db <= mark[0]) return 0.0f; if (db >= 0.0f) return 1.0f;
        for (int i = 1; i < 10; ++i) if (db <= mark[i]) return ((float) (i - 1) + (db - mark[i - 1]) / (mark[i] - mark[i - 1])) / 9.0f;
        return 1.0f;
    }

    void plot() override {
        char b[32];
        // top left: limiter and link
        fill(2, 2, 39, 21);
        text5(4, 4, s.limiterOn ? "LIM ON" : "LIMOFF", false); text5(4, 13, s.linked ? "LINKED" : "SPLIT", false);
        // top right: the reduction, large
        fill(44, 2, 106, 21);
        const float red = juce::jlimit(0.0f, 99.9f, s.bigReduction);
        std::snprintf(b, sizeof b, "-%04.1f", (double) red);
        int x = text5(47, 6, b, false, 2);
        text3(x, 15, "DB", false);
        text3(112, 6, "GAIN", false); text3(112, 14, "REDUCTION", false);
        // the trace: reduction over the last four seconds, hanging from the top
        frame(2, 26, 148, 36);
        // the full height of the window is 14 dB, which is where the limiter itself runs out (Ben, 18 Dec: use all of it)
        for (int i = 0; i < 146; ++i) {
            const int h = juce::jlimit(0, 34, juce::roundToInt(s.trace[(size_t) i] / 14.0f * 34.0f));
            fill(3 + i, 27, 1, h);
        }
        for (int gx = 3; gx < 149; gx += 2) { const int y5 = 27 + 12, y10 = 27 + 24; set(gx, y5, !target[(size_t) (y5 * W + gx)]); set(gx, y10, !target[(size_t) (y10 * W + gx)]); }
        {   // the caption sits over the trace and inverts wherever the trace runs behind it, so it always reads
            std::array<juce::uint8, 146 * 7> under;
            for (int j = 0; j < 7; ++j) for (int i = 0; i < 146; ++i) under[(size_t) (j * 146 + i)] = target[(size_t) ((53 + j) * W + 3 + i)];
            fill(3, 53, 146, 7, false);
            text5(5, 53, "GAIN REDUCTION 4S"); text5(130, 53, "-14");
            for (int j = 0; j < 7; ++j) for (int i = 0; i < 146; ++i) { auto& t = target[(size_t) ((53 + j) * W + 3 + i)]; t = (juce::uint8) (t ^ under[(size_t) (j * 146 + i)]); }
        }
        // the two bars
        for (int c = 0; c < 2; ++c) {
            const int y = c == 0 ? 66 : 86;
            text5(2, y + 1, c == 0 ? "L" : "R");
            frame(11, y, 119, 9);
            const int n = 39, lit_ = juce::roundToInt(along(s.level[c]) * (float) n), hold = juce::jlimit(0, n - 1, juce::roundToInt(along(s.hold[c]) * (float) n) - 1);
            for (int i = 0; i < n; ++i) if (i < lit_ || (i == hold && s.hold[c] > -70.0f)) fill(13 + i * 3, y + 2, 2, 5);
            frame(133, y, 17, 9); if (s.ol[c]) fill(134, y + 1, 15, 7);
        }
        // the scale between them: marks evenly spaced, T is the limiter's threshold and inverts when it is reached
        static const char* names[] = { "~", "60", "40", "30", "20", "12", "6", "3", "T", "0" };
        for (int i = 0; i < 10; ++i) {
            const bool two = std::strlen(names[i]) > 1;
            const int len = two ? 7 : 5, cx = 13 + juce::roundToInt((float) i / 9.0f * 114.0f);
            const int tx = juce::jlimit(11, 130 - len, cx - len / 2);
            if (i == 8) { const bool hit = s.thr[0] || s.thr[1]; if (hit) fill(tx - 1, 76, 7, 9); else frame(tx - 1, 76, 7, 9); text5(tx, 77, "T", !hit); }
            else if (two) text3(tx, 78, names[i]);
            else text5(tx, 77, names[i]);
        }
        text5(136, 77, "OL");
        // bottom: peak tags and the deepest reduction
        fill(2, 98, 148, 19);
        for (int c = 0; c < 2; ++c) {
            const int px = c == 0 ? 5 : 47;
            if (s.peak[c]) { fill(px, 101, 40, 13, false); text5(px + 3, 104, c == 0 ? "PEAK L" : "PEAK R", true); }
            else { for (int i = 0; i < 40; ++i) { set(px + i, 101, false); set(px + i, 113, false); } for (int j = 0; j < 13; ++j) { set(px, 101 + j, false); set(px + 39, 101 + j, false); } text5(px + 3, 104, c == 0 ? "PEAK L" : "PEAK R", false); }
        }
        std::snprintf(b, sizeof b, "MAX -%04.1f", (double) juce::jlimit(0.0f, 99.9f, s.maxReduction));
        text5(92, 104, b, false);
        // the preset line
        frame(2, 120, 148, 12);
        const juce::String t = (messageFor > 0 ? message : presetName).toUpperCase();
        const int len = t.length() * 6 - 1, room = 142;
        int px = 5;
        if (len > room && messageFor <= 0) { const int over = len - room; const float cyc = std::fmod(crawl * 14.0f, (float) (over + 60)); px = 5 - juce::jlimit(0, over, (int) cyc - 20); }
        else if (messageFor > 0) px = juce::jmax(5, (W - len) / 2);
        for (const char* q = t.toRawUTF8(); *q; ++q, px += 6) if (px >= 4 && px <= 143) { const char one[2] = { *q, 0 }; text5(px, 123, one); }
        // inverted: lit letters on dark. The three big presets sit that way; Low Battery!! flashes between the two.
        if (messageFor <= 0 && (invert != (warn && std::fmod(crawl, 0.9f) < 0.45f))) for (int y = 121; y < 131; ++y) for (int x2 = 3; x2 < 149; ++x2) set(x2, y, !target[(size_t) (y * W + x2)]);
    }
};

// The click area over the main display's preset line. It draws nothing: it passes the name and messages to the display.
class PresetLine : public juce::Component, public juce::SettableTooltipClient {
public:
    explicit PresetLine(Lcd& d) : lcd(d) {}
    Lcd& lcd; juce::String name; bool warn = false, invert = false; float faint = 0.0f;
    std::function<void()> onClick;
    void say(const juce::String& m) { lcd.message = m; lcd.messageFor = 1.4f; }
    void advance(float seconds) { lcd.presetName = name; lcd.warn = warn; lcd.invert = invert; if (lcd.messageFor > 0) lcd.messageFor -= seconds; lcd.crawl += seconds; }
    bool step(float) { return false; }
    void mouseDown(const juce::MouseEvent&) override { if (onClick) onClick(); }
};
