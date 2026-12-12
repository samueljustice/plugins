#pragma once

#include <JuceHeader.h>
#include "LogoConstellation.h"
#include "LogoOutline.h"
#include "PluginProcessor.h"
#include "Theme.h"

#include <array>
#include <deque>
#include <vector>

/**
 * The output's spectrum, as the sea rolls it away and the Output EQ's graph shows it faint behind its curve: the
 * newest stretch of the output's mono sum (SwooshbucklerAudioProcessor::copyScope, at the device's rate) through one
 * windowed transform, read back as levels of 0 .. 1 (tilted +3 dB an octave so noise reads level, then -84 .. -6 dB).
 * Message thread; nothing allocates after it is made.
 */
class OutputSpectrum
{
public:
    static constexpr int c_fftOrder = 11;
    static constexpr int c_fftSize = 1 << c_fftOrder;

    /** Takes the newest output and transforms it. */
    void read(const SwooshbucklerAudioProcessor& processor);
    /** Transforms c_fftSize samples of another stream (a bus's, for the plate over it), taken at `rate`. */
    void read(const float* samples, float rate);
    /** The rate the output was read at (the device's). */
    float rate() const { return m_rate; }
    /** The loudest bin from f0 up to f1, as a level (the tilt is taken at f0). */
    float band(float f0, float f1) const;
    /** The level at one frequency, between the bins either side of it. */
    float at(float hz) const;

private:
    static float level(float magnitude, float hz);

    juce::dsp::FFT m_fft { c_fftOrder };
    juce::dsp::WindowingFunction<float> m_window { c_fftSize, juce::dsp::WindowingFunction<float>::hann };
    std::array<float, c_fftSize * 2> m_data {};
    float m_rate = 48000.0f;
};

/**
 * The sea: the hero of the window. The output spectrum rolls away from the camera as a moonlit swell (a
 * perspective mesh drawn back to front, so near waves hide far ones), and every doppler pass is a comet arcing
 * across the sky in its bus's colour, splashing the water under it. Hits fire a flash on the horizon and a ring
 * on the water; a click drops a ripple where it landed; the moon's halo warms and widens with the limiter; and
 * every so often the mark draws itself in the stars as a constellation.
 *
 * Stowaway shows in its own colour, by its Mode, and not at all while it is switched off: a Sub lifts the whole
 * swell with its level, a Wake is a trail on the water behind bus A's comet, Fly is a third comet, and Dry (which
 * does not move) is a lantern floating in the middle that glows with its level.
 *
 * In a room (Quad and wider) every comet flies where its object is in the room, seen from the ship: the front of the
 * room is out towards the horizon and the back is near the ship, so a pass going Through comes in towards the
 * camera, one going Overhead climbs high over the water, and one going Around circles. Nothing comes closer than
 * the nearest a comet ever came before, so nothing rushes at the camera. A small plan of the room sits in the
 * water's lower left corner: a lamp at each speaker that glows with its level (the tops on an inner square, the
 * LFE a square lamp under the room), the listener in the middle, and every object as a dot in its colour with a
 * short trail. At Mono and Stereo it is not drawn and the comets fly as they always have.
 *
 * The sea's foot is a plate of its frame (setFootHeight): the window puts the room strip's controls on it.
 *
 * Drawn with juce::Graphics. One frame clock: a VBlankAttachment when the window is on a screen, a 60 Hz timer
 * when it is not (the offline rigs in tools/ and Tests/ step timerCallback() by hand). It steps 30 times a second
 * at most, 20 after five seconds of quiet, and not at all while its window is hidden: it is painted on the host's
 * interface thread, which a plug-in's window shares with the host.
 *
 * The sky (its gradient and the still stars) is kept in an image and redrawn only when the view changes shape;
 * everything that moves is painted over it.
 */
class SeaVisualiser : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    SeaVisualiser(SwooshbucklerAudioProcessor& processor, const Theme::Fonts& fonts);
    ~SeaVisualiser() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void mouseDown(const juce::MouseEvent&) override;

    std::function<void()> onClick;
    /** The names over the comets are left out while something sits over the sea (the morph pad, with labels of its own). */
    void setLabelsShown(bool shown) { m_labelsShown = shown; }
    /** The morph pad is docked over the sea: the water behind it is dimmed and nothing is drawn under it. */
    void setDimmedUnder(juce::Rectangle<int> dock);
    /** Where a control of the window's own sits over the sea (the Morph button), so labels keep off it. */
    void setReservedArea(juce::Rectangle<int> area) { m_reserved = area.toFloat(); }
    /** The bottom this many pixels are the frame's plate (the room strip), and the sea shows above it. */
    void setFootHeight(int height);
    int getFootHeight() const { return m_foot; }
    /** Where the plan of the room goes (the lower left of the water), in this component's coordinates. */
    juce::Rectangle<float> roomPlanArea() const;
    /** At Mono and Stereo, a note in the plan's place saying why the room strip under it rests: its first line,
        then the rest. Empty: none (a room). */
    void setRestNote(const juce::String& note);
    const juce::String& getRestNote() const { return m_restNote; }
    /** Where that note sits (the lower left of the water), in this component's coordinates. */
    juce::Rectangle<float> restNoteArea() const;
    /** Over the plan of the room, its own tooltip; elsewhere the sea's. */
    juce::String getTooltip() override;
    /** How far the plan of the room shows: 0 at Mono and Stereo, 1 in a room (it fades in and out). For the tests. */
    float roomShown() const { return m_roomShown; }
    /** The plan's lamp for a speaker (a processing channel of the room shown), 0 dark .. 1 at full level. For the tests. */
    float lampLevel(int channel) const { return m_lamps[static_cast<size_t>(juce::jlimit(0, room::c_maxChannels - 1, channel))]; }
    /** Where an object's dot is on the plan (RigEngine::Object), in this component's coordinates, and how bright it
        is (0: not shown). For the tests. */
    juce::Point<float> planDot(int object, float* brightness = nullptr) const;
    /** Where a room position lands on the plan: x across, y up the plan to the front, a higher sound nearer the
        middle (the tops are on the inner square). Static, so the rule can be tested on its own. */
    static juce::Point<float> planPoint(juce::Rectangle<float> roomBox, float x, float y, float z);
    /** How far in the tops sit on the plan, as a share of the way to the middle. */
    static constexpr float c_planHeightIn = 0.45f;
    /** The hit's flash on the plan: where its glow is centred (this component's coordinates), its radius across and
        up the plan, and how bright it is now (0: none). Its size follows Hit Spread: a small glow at 0%, the whole
        room at 100% (a hit's two sides, a little apart, draw it wider across). For the tests. */
    struct PlanFlash { juce::Point<float> at; float radiusX = 0.0f, radiusY = 0.0f, level = 0.0f; };
    PlanFlash planFlash() const;
    /** A pass's or a throw's arrowhead on the plan: the way it points (a unit step on the screen) and how strongly it
        shows (0: none, still or too short a trail). For the tests. */
    float planHeading(int object, juce::Point<float>& direction) const;
    /** The smallest flash (Hit Spread 0%) and how far past the room's half-width it reaches at 100%. */
    static constexpr float c_flashPoint = 6.0f, c_flashRoom = 1.15f;

    /** Shows the constellation now, and (held) keeps it showing: for the offline pictures. */
    void showConstellation(bool holdOn);

    /** One frame. Public so the offline rigs can step the sea without a message loop. */
    void timerCallback() override;

    /** Which comet a flight belongs to: a bus (0 .. c_maxBuses - 1), or c_maxBuses for the thrown whooshes. */
    static int cometGroup(int flight)
    {
        return flight >= RigEngine::c_maxBuses * 2 ? RigEngine::c_maxBuses : flight / 2;
    }
    static constexpr int c_cometGroups = RigEngine::c_maxBuses + 1;
    /** The names drawn over the sea: one for each comet group, and one for Stowaway. */
    static constexpr int c_stowLabel = c_cometGroups, c_labels = c_cometGroups + 1;
    /** How far Stowaway shows in each Mode right now (0..1; all nothing while it is off or silent). For the tests. */
    float stowawayShown(int mode) const { return m_stowShown[static_cast<size_t>(juce::jlimit(0, ParamIDs::numStowModes - 1, mode))]; }

    /** Where the mark in the stars is drawn: open sky, clear of the moon and of anything over the sea. */
    juce::Rectangle<float> constellationArea() const;

    /** Moves a label down out of whatever it lands on: the readouts and buttons over the sea (keepOut), then the
        labels already placed. Returns where it goes. Static so the rule can be tested on its own. */
    static juce::Rectangle<float> clearOf(juce::Rectangle<float> area, const juce::Rectangle<float>* keepOut, int numKeepOut,
                                          const juce::Rectangle<float>* placed, int numPlaced);

private:
    static constexpr int c_bands = 80;
    static constexpr int c_rows = 34;
    static constexpr int c_trail = 17;      // points of a comet's trail, one a step (about half a second)
    static constexpr float c_rowsPerSecond = 12.0f; // how fast the waves roll away along the sea's lines (which stay put)
    static constexpr float c_stepSeconds = 1.0f / 30.0f;  // never step more often than this, however fast the screen is
    static constexpr float c_idleStepSeconds = 1.0f / 20.0f; // and after five seconds of quiet, only this often
    static constexpr float c_stepSlack = 0.004f;              // how early a step may come (a frame's rounding)

    struct P3 { float x, y, z; };

    void step(float dt);
    float rowHeight(int k, int band) const;
    void analyse();
    juce::Point<float> project(P3 p) const;
    void buildSky(float pixelScale);
    void buildConstellation();
    void buildConstellationHaze(float pixelScale);
    void paintWater(juce::Graphics&, float h);
    void paintComets(juce::Graphics&, float w);
    void paintStowaway(juce::Graphics&, float h);
    void paintConstellation(juce::Graphics&, float w);

    SwooshbucklerAudioProcessor& m_processor;
    const Theme::Fonts& m_fonts;

    OutputSpectrum m_spectrum;
    std::array<float, c_bands> m_smooth {};
    std::array<std::array<float, c_bands>, c_rows> m_rows {};
    int m_rowHead = 0;
    float m_rowPhase = 0.0f;   // 0..1 between two row steps: the swell rolls on smoothly

    // The wake a pass leaves in the water, one bump per band, and the ripple a click drops.
    std::array<float, c_bands> m_wake {};
    struct Ripple { float x = 0.0f, z = 0.0f, age = 1.0f; };
    std::array<Ripple, 3> m_ripples {};
    int m_rippleNext = 0;

    std::array<std::deque<P3>, RigEngine::c_maxFlights> m_trails;
    std::array<float, RigEngine::c_maxFlights> m_flightEnv {};
    std::array<float, RigEngine::c_maxFlights> m_flash {};
    std::array<float, RigEngine::c_maxFlights> m_lastX {};
    // Stowaway. Fly's two passes are comets like the buses', kept beside theirs.
    std::array<std::deque<P3>, 2> m_stowTrails;
    std::array<float, 2> m_stowEnv {}, m_stowFlash {}, m_stowLastX {};
    std::array<float, ParamIDs::numStowModes> m_stowShown {}; // its level, in the Mode it is in (the others fall away)
    static constexpr int c_wakePoints = 32;
    struct WakePoint { float x = 0.0f, z = 0.0f, strength = 0.0f; };
    std::deque<WakePoint> m_wakeTrail;                         // where bus A's comet has been over the water (Wake)
    juce::Point<float> m_stowLabelAt;                          // where Stowaway's name goes (set as it is painted)
    float m_stowLabelAlpha = 0.0f;
    /** One comet's step. In a room `object` says where it is (the comet flies there); otherwise it is null. */
    bool stepFlight(const RigEngine::FlightView&, const RigEngine::ObjectView* object, std::deque<P3>& trail, float& env, float& flash,
                    float& lastX, float dt);
    /** Where an object of the room is over the sea (its comet's head). */
    static P3 roomToSea(const RigEngine::ObjectView& object, float env);

    // The room: the width shown (the last room while the plan fades out), how far it shows, each speaker's lamp,
    // and each object's dot on the plan with a short trail.
    void stepRoom(float dt);
    void paintRoom(juce::Graphics&);
    int m_foot = 0;
    room::Width m_planWidth = room::Width::Stereo;
    juce::String m_restNote;
    void paintRestNote(juce::Graphics&);
    float m_roomShown = 0.0f;
    bool m_inRoom = false;
    std::array<float, room::c_maxChannels> m_lamps {};
    static constexpr int c_dotTrail = 14, c_headingSpan = 4; // the trail, and how much of it a heading needs
    struct Dot
    {
        std::array<P3, c_dotTrail> trail {}; // room positions, the newest at head
        int head = 0, count = 0;
        float level = 0.0f;
    };
    std::array<Dot, RigEngine::c_objects> m_dots;
    // The hit on the plan: one soft flash as a hit comes in (it rises over about 50 ms and fades over about half a
    // second, so a run of hits glows steadily rather than flickering), where the hit is, as big as Hit Spread makes it.
    struct HitGlow { P3 at {}; float spread = 0.0f, apart = 0.0f, level = 0.0f; };
    HitGlow m_hitGlow;

    // Hits: a flash on the horizon and a ring on the water.
    float m_hitFlash = 0.0f, m_hitRing = 0.0f, m_lastGate = 0.0f;
    float m_limiterGlow = 0.0f;   // the moon's halo, from the limiter's gain reduction
    float m_swell = 0.0f;         // how high the ambient swell is riding (Swell held by anything: see isSwellHeld)

    struct Star { float x, y, size, phase; };
    std::vector<Star> m_stars;    // the twinkling few; the rest are in the sky image

    // The mark in the stars: brighter stars on the logo's corners, joined by faint lines, over the faintest glow of
    // the grenade and the cherry themselves (like the haze a nebula leaves between the stars).
    struct ConstellationStar { juce::Point<float> at; float size, phase, weight; bool cherry; };
    juce::Image m_constellationHaze;                         // made with the sky, at the sky's scale
    std::vector<ConstellationStar> m_constellation;          // normalised, centred, y-up
    std::vector<LogoConstellation::Line> m_constellationLines;
    juce::Rectangle<float> m_constellationBounds;            // of the stars, in the same coordinates
    float m_constellationOpacity = 0.0f, m_constellationTime = 0.0f, m_constellationLeft = 0.0f, m_constellationNext = 20.0f;
    bool m_constellationHeld = false;
    int m_takesSeen = -1;
    juce::Random m_random { 1337 };

    std::unique_ptr<LogoOutline> m_logo;
    juce::Image m_sky;            // the gradient and the still stars, redrawn only when the view changes shape
    float m_skyScale = 0.0f;
    double m_time = 0.0;
    float m_quietSeconds = 0.0f;
    float m_sinceStep = 0.0f;     // time gathered up since the last step: the sea's own rate, not the screen's
    bool m_labelsShown = true;
    /** The iron frame round the water (its foot included), its edges and bolts. */
    void paintFrame(juce::Graphics& g);
    juce::Rectangle<float> m_reserved, m_dock;
    juce::Rectangle<float> m_titleBox, m_recBox;

    juce::VBlankAttachment m_vblank;
    double m_lastVBlank = 0.0;
    juce::uint32 m_vblankSeenMs = 0;
    bool m_timerIsWatch = false;  // the timer has been put down to its watchdog rate (so it is not reset every frame)

    // The comets' names, kept rather than built in paint, and when they were last made up.
    std::array<juce::String, c_labels> m_busLabels;
    double m_busLabelsAt = -1.0;
    void refreshBusLabels();

    static constexpr float c_frame = 4.0f, c_gusset = 18.0f; // the frame's band, and the leg of its corner plates
    juce::Path m_ironFrame, m_frameInner; // the iron frame around the sea and its inner edge (built in resized)

    // Projection, refreshed in paint
    float m_focal = 1.0f, m_horizon = 0.0f, m_cx = 0.0f, m_zNear = 0.85f, m_zStep = 0.12f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SeaVisualiser)
};
