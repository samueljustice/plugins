#pragma once

#include <array>
#include <cmath>
#include <cstdint>
#include <vector>

/**
 * Weld: two-band saturation of the source plus the generated sub.
 *
 *   per channel, host rate:
 *     src --+--> Seam bell --> Split --+--> low  (clean, carries the whole sub) --> delay N ----------------+
 *     sub --+   (the sub has its own   |                                                                    |
 *               Seam and Split, once)  +--> low feed (source + Sub Glue x sub)                              |
 *                                            --> up --> GLOW --> level match --> HEAT (low band) --> EDGE   |
 *                                            --> FLARE or WARM --> minus up(feed)                           |
 *                                            --> down --> dev_low ---------------- x w --------------------+--> x Level Low --+
 *                                      (the same for the high band) ---------------------------------------------> x Level High -+--> x Trim
 *
 *   w = sin^2(pi/2 * Amount)
 *
 * Only the difference between the saturated and the clean feed passes the oversampling filters, so the clean
 * band is an exact integer delay and clean and saturated are sample-aligned by construction: Amount 0 is
 * exactly the Seam-plus-Split sum of source plus sub, delayed N.
 *
 * The stages always run at 176.4 to 192 kHz (4x up to 50 kHz, 2x up to 100 kHz, 1x above), so the sound is
 * the same at every host rate. N is fixed by the rate alone (27 samples at 48 kHz, 43 at 44.1 kHz, 7 at
 * 96 kHz, 0 at 192 kHz) and does not depend on any setting.
 *
 * GLOW is the character stage. Its clip levels follow the signal's own size over about 15 ms, so a quiet and
 * a loud passage get about the same density of harmonics. The level match after it brings the saturated
 * layer back to the size of the signal that went in, so at moderate levels Amount changes density and the
 * loudness stays within about 1 dB. SQUEEZE (on by default) bends that match to 0.8 dB per dB, so a run-up's build
 * is held in a little. HEAT (on by default) is a fixed ceiling at -12 dBFS on the low band after the match: a low
 * band louder than that is flattened, which adds rasp and holds loud material in. On loud material the two
 * together make Amount 100 quieter than Amount 0 (about 6 dB on a steady signal peaking near -2 dBFS, about
 * 3 dB of it from HEAT and 1 dB from SQUEEZE). EDGE is a ceiling at 0 dBFS
 * per band that only acts on peaks the level match lets through.
 *
 * The character comes last and is a two-way switch. FLARE (the default) is the heavy one: the layer's peaks pass,
 * high-band peaks over -9 dBFS are thrown further out (by at most full scale, so the output stays bounded on any
 * input), and the top is a little brighter. WARM is the soft one: each band is rounded off under -9 dBFS, the top
 * is a little darker, and a small lift (0.6 dB) makes up the level the rounding takes off, so the two sit at about
 * the same loudness and the switch changes character only. Switching crossfades
 * over about 25 ms; both sides are memoryless, so there is no click and nothing to reset. The character is part
 * of GLOW's layer and does nothing while GLOW is off.
 *
 * No allocation, lock or wait after prepare(); no JUCE types. Non-finite input is treated as silence.
 */
class WeldProcessor
{
public:
    static constexpr int c_low = 0;
    static constexpr int c_high = 1;

    // The two characters of the saturated layer (see Parameters::character).
    enum class Character { flare, warm };

    struct Parameters
    {
        double amount = 0.35;                       // 0..1: 0 = the clean split, 1 = all saturated
        double splitHz = 400.0;                     // 40..8000 Hz
        int slope = 12;                             // 6, 12 or 24 dB per octave
        double seamDb = 0.0;                        // -6..+6 dB bell at Split
        double subGlue = 1.0;                       // 0..1: how much of the sub the stages see
        double trimDb = 0.0;                        // -24..+12 dB on the module's output
        bool glowOn = true;
        std::array<double, 2> glowPushDb { 48.0, 48.0 };   // 0..48 dB  [low, high]
        std::array<double, 2> glowBias { 100.0, 100.0 };   // 0..100 %
        bool edgeOn = true;
        bool edgeFirm = true;
        std::array<double, 2> edgePushDb { 0.0, 0.0 };     // 0..24 dB
        std::array<double, 2> edgeShape { 1.0, 1.0 };      // 0..1
        std::array<double, 2> levelDb { 0.0, 0.0 };        // -16..+16 dB per band

        // HEAT, 0..1: a fixed ceiling at -12 dBFS on the low band, after the level match. A low band louder than
        // that is flattened there, so its rumble gives way to the band above, the sound turns rougher and brighter
        // and loud material is held in (a few dB quieter); a quieter low band keeps GLOW's even density. 0 is the layer without it.
        double heat = 1.0;
        // SQUEEZE, 0..1: the saturated layer's level follows the input's at 0.8 dB per dB (at 1) instead of one
        // to one, equal to it at -20 dBFS rms, louder below and quieter above, and flat below -44 dBFS. The same
        // gain goes to both bands, so their balance is kept. 0 is the exact one-to-one level match.
        double squeeze = 1.0;

        // FLARE or WARM: what happens to the layer's peaks after the level match, and how bright its top is.
        // FLARE (the default) is the heavy one: peaks pass, hot peaks are thrown further out, the top is a little
        // brighter. WARM is the soft one: peaks are rounded off under a fixed ceiling, the top is a little
        // darker, with a 0.6 dB lift so both sit at about the same loudness. A switch crossfades over about 25 ms.
        // Only GLOW's layer has a character: with GLOW off the switch does nothing.
        Character character = Character::flare;
    };

    // GLOW, exposed so the tools can measure the stage on its own (and build the level map).
    struct GlowConstants
    {
        double g = 1.0, invG = 1.0;
        double ha = 1.0, hb = 1.0, sa = 0.1, sb = 0.1, invQ = 1.0;
        double a0 = 0.0, d0 = 0.0;
    };

    struct Glow
    {
        double q = 0.0;      // slow mean of the floored input
        double d = 0.0;      // slow mean of the ceilinged output
        double held = -30.0; // held log of the normalised slow state (level match)
        void reset(const GlowConstants& c) { q = c.a0; d = c.d0; held = -30.0; }
    };

    static GlowConstants glowConstants(double pushDb, double bias);
    static double glowFollowCoeff(double innerRate);

    // One sample of GLOW; returns the stage's output (at the input's scale). Not level matched.
    static double glowStep(const GlowConstants& k, Glow& s, double follow, double x);

    // The stage's slow state, normalised and in log form: what the level map reads.
    static double glowState(const GlowConstants& k, const Glow& s);

    // The level map: make-up (dB) for the stage's steady loss at a given (held) state.
    static double levelMapDb(double state);

    void prepare(double sampleRate, int maxChannels, int maxBlockSize);   // allocates; not on the audio thread
    void reset();
    void setParameters(const Parameters& p);                               // once per block, audio thread

    // In place. sub may be null (no generated sub); otherwise it is mono and is added to every channel.
    void process(float* const* channels, int numChannels, const float* sub, int numSamples);

    int getLatencySamples() const { return m_latency; }
    int getOversamplingFactor() const { return m_factor; }

    // Diagnostics: the slow trim of the level match, in dB, per band (channel 0).
    double getTrimDb(int band) const;

    // Metering, for a display of how much each band is being shaped. process() adds, per band and over every
    // channel, the power of what the saturated layer adds (Amount included) and of the clean band; takeShaping()
    // returns sqrt(added / clean) per band since the last call (0 when there was nothing) and starts again.
    // Reading the meter changes nothing in the sound.
    void takeShaping(double& low, double& high);

private:
    //==========================================================================================================
    // Critically damped two-pole glide: no corners for jumps or block-wise automation, never overshoots.
    struct Glide
    {
        double fast = 0.0;
        double value = 0.0;
        double target = 0.0;
        double coeff = 1.0;
        bool moving = false;

        void setTime(double seconds, double rate);
        void snap(double v);
        void setTarget(double v);

        double next()
        {
            if (moving)
            {
                fast += coeff * (target - fast);
                value += coeff * (fast - value);

                if (std::abs(target - value) < 1.0e-12 && std::abs(target - fast) < 1.0e-12)
                    snap(target);
            }

            return value;
        }
    };

    // Most recent samples first, always contiguous (each sample is written twice).
    struct History
    {
        std::vector<double> buffer;
        int length = 1;
        int position = 0;

        void prepare(int lengthSamples);
        void reset();

        void push(double v)
        {
            position = (position == 0 ? length : position) - 1;
            buffer[static_cast<size_t>(position)] = v;
            buffer[static_cast<size_t>(position + length)] = v;
        }

        const double* recent() const { return buffer.data() + position; }   // recent()[m] = m samples ago
    };

    // One 2x linear-phase halfband stage (up and down share the taps). Round trip: 2 * centre samples at
    // the higher rate.
    struct HalfbandDesign
    {
        int half = 2;                 // K: 4K - 1 taps, centre 2K - 1
        std::vector<double> taps;     // the 2K nonzero off-centre taps (down); up uses twice these

        void design(double lowRate, double passbandHz);
        int centre() const { return 2 * half - 1; }
    };

    struct Upsampler
    {
        History history;
        void prepare(const HalfbandDesign& d) { history.prepare(2 * d.half); }
        void reset() { history.reset(); }
        void process(const HalfbandDesign& d, double x, double& first, double& second);
    };

    struct Downsampler
    {
        History even;
        History odd;
        void prepare(const HalfbandDesign& d) { even.prepare(2 * d.half); odd.prepare(d.half + 1); }
        void reset() { even.reset(); odd.reset(); }
        double process(const HalfbandDesign& d, double first, double second);
    };

    // Trapezoidal one-pole low-pass; high = input - low.
    struct OnePole
    {
        double s = 0.0;
        double lowpass(double x, double G) { const double v = (x - s) * G; const double y = v + s; s = y + v; return y; }
    };

    // Trapezoidal state-variable filter (Butterworth Q for the 24 dB slope, any Q for the Seam bell).
    struct Svf
    {
        double ic1 = 0.0;
        double ic2 = 0.0;
        void run(double x, double a1, double a2, double a3, double& low, double& band);
    };

    // The band split (and the Seam bell before it) of one signal.
    struct Splitter
    {
        Svf seam;
        OnePole lp1, lp2, hp1, hp2;
        Svf lr1, lr2, hr1, hr2;
        void reset() { *this = Splitter(); }
    };

    struct SplitCoefficients
    {
        double G = 0.0;                     // one-pole
        double a1 = 0.0, a2 = 0.0, a3 = 0.0; // Butterworth SVF
        double k = 1.0 / 0.7071067811865476;
        double seamA1 = 0.0, seamA2 = 0.0, seamA3 = 0.0, seamK = 0.0, seamGain = 1.0; // bell
        bool seamOn = false;
    };

    void computeSplit(double hz, double seamDb);
    void split(Splitter& s, double x, double& low, double& high) const;

    struct LevelTrim
    {
        double pin = 0.0, pout = 0.0, dcIn = 0.0;
        double psq = 0.0;            // faster power of the same input, for SQUEEZE
        double trimDb = 0.0;
        double gain = 1.0;
    };

    struct EdgeFirm
    {
        // Sliding minimum (monotonic deque) over 0.16 ms, then a 0.07 ms moving average.
        std::vector<double> values;
        std::vector<std::int64_t> stamps;
        int head = 0, count = 0, capacity = 1, window = 1;
        std::int64_t now = 0;
        std::vector<double> box;
        int boxLength = 1, boxPosition = 0;
        double boxSum = 0.0;
        double eA = 0.0, eB = 0.0;
        double smooth = 1.0;         // FIRM off follower
        void prepare(int minWindow, int avgWindow);
        void reset();
        double slidingMin(double v);
        double average(double v);
    };

    struct Band
    {
        Upsampler upA, upB;
        Downsampler downA, downB;
        History pad;                 // makes the round trip a whole number of host samples
        History cleanDelay;          // the clean band, delayed N host samples
        Glow glow;
        LevelTrim trim;
        EdgeFirm edge;
        OnePole shelf;
    };

    struct Channel
    {
        Splitter splitter;
        std::array<Band, 2> bands;
        double squeezeGain = 1.0;    // SQUEEZE, shared by both bands so their balance is kept
    };

    void prepareBand(Band& b);
    void resetBand(Band& b, int band);
    double saturateOne(Band& b, int band, double x, double squeezeGain);   // one oversampled sample: GLOW, match,
                                                                            // HEAT, EDGE; returns sat - x
    double renderBand(Band& b, int band, double feed, double squeezeGain);  // one host sample of the feed -> dev
    void updateGlowConstants(int band);
    void updateCharacter();                                                 // top lift and WARM's level lift
    void updateTrim(Channel& channel);

    //==========================================================================================================
    double m_sampleRate = 48000.0;
    double m_innerRate = 192000.0;
    int m_factor = 4;
    int m_stages = 2;
    int m_padSamples = 0;
    int m_latency = 0;
    int m_maxChannels = 0;
    int m_maxBlock = 0;

    HalfbandDesign m_designA;   // host -> 2x
    HalfbandDesign m_designB;   // 2x -> 4x

    std::vector<Channel> m_channels;
    Splitter m_subSplitter;

    Parameters m_params;
    bool m_firstBlock = true;

    std::array<double, 2> m_meterAdded { 0.0, 0.0 };   // see takeShaping()
    std::array<double, 2> m_meterClean { 0.0, 0.0 };

    // Smoothed controls (host rate)
    Glide m_amount, m_trim, m_subGlue, m_heat, m_squeeze;
    Glide m_character;               // 0 = FLARE, 1 = WARM; in between only while a switch crossfades
    double m_heatNow = 0.0;          // m_heat's value for the current host sample
    double m_warmNow = 0.0;          // m_character's value for the current host sample
    double m_warmLift = 1.0;         // WARM's level lift at m_warmNow (linear)
    std::array<Glide, 2> m_level;
    std::array<Glide, 2> m_glowPush;   // dB
    std::array<Glide, 2> m_glowBias;
    std::array<Glide, 2> m_edgePush;   // dB
    std::array<Glide, 2> m_edgeShape;

    // Split glide, in log frequency, coefficients refreshed every c_coeffInterval samples
    double m_splitLog = std::log(400.0);
    double m_splitLogTarget = std::log(400.0);
    double m_splitCoeff = 0.0;
    double m_seamDb = 0.0;
    double m_seamDbCurrent = 0.0;
    int m_coeffCountdown = 0;
    SplitCoefficients m_split;

    std::array<GlowConstants, 2> m_glowK;
    std::array<double, 2> m_shelfGain { 0.0, 0.0 };
    double m_shelfG = 0.0;
    std::array<double, 2> m_edgeGain { 1.0, 1.0 };     // 10^(push/20)
    std::array<double, 2> m_edgeMakeup { 1.0, 1.0 };   // S(1) / S(push gain)
    std::array<double, 2> m_shape { 1.0, 1.0 };

    // Per-rate constants of the inner stages
    double m_glowFollow = 0.0;     // 11.2 Hz slow state
    double m_heldRelease = 0.0;    // 150 ms
    double m_matchPower = 0.0;     // 300 ms
    double m_matchDc = 0.0;        // 11.2 Hz high-pass of the match's input measure
    double m_squeezePower = 0.0;   // SQUEEZE's power follower
    double m_trimSlewDb = 0.0;     // 6 dB per second, per inner sample
    double m_edgeA = 0.0, m_edgeB = 0.0;           // 0.13 / 0.51 ms
    double m_smoothFall = 0.0, m_smoothRise = 0.0; // 0.50 / 0.95 ms
};
