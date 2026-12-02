// De-Honk DSP core. See DeHonkCore.h and dehonk/SPEC.md section 3.
//
// Signal flow, per channel:
//
//   in ──┬─► lookahead delay ─► a few narrow notches ─► mode/mix/trim ─► out
//        │                              ▲
//        └─► low-pass, decimate to ~8 kHz ─► 1/12-octave band-pass bank ─► band powers
//        │     (E1 to E7, and the twelve bands below E1 while Woof reaches under 45 Hz)
//        └─► low-pass, decimate to ~24 kHz ─► the bands from C7 to C9, while an upper range is on
//                                                                            │
//       notch positions and depths ◄─ honk detector (every 4 decimated samples)
//                      ▲
//                      └─ impact guard: keeps the cuts out of a broadband impact while it sounds
//
// The analysis runs at a low sample rate whatever the session rate is. Only the delay,
// the anti-alias low-pass and the notches that are open run at full rate.
//
// Surround: every channel but an LFE is analysed and filtered as above. An LFE only goes
// through the delay, so it stays in time with the rest, and through Trim and the output modes.
// Linked, every other channel gets the same notches, so the image does not move.
//
// With a dialogue sidechain the key goes through the same low-pass, decimator and band bank as a
// channel, and each band's power is compared with the power the detector is working from.
//
// The cut is deliberately narrow. A wide cut takes a slice of everything in the mix out, and
// what is removed sounds like noise. A notch an eighth of an octave wide placed on the peak
// leaves the detail either side.
#include "DeHonkCore.h"
#include "DeHonkResponse.h"   // only for the checks below that its constants are the ones used here

#include <algorithm>
#include <cmath>
#include <cstring>
#include <vector>

#if defined(__SSE__) || defined(_M_X64) || defined(_M_IX86)
 #include <xmmintrin.h>
 #define DEHONK_X86 1
#endif

namespace dehonk
{
namespace
{
constexpr int kNumBands = 73;            // the main bank: E1 (41.2 Hz) to E7 (2637 Hz), by its own index
constexpr int kLowBands = kLegacyFirstBand;         // the twelve below them, E0 (20.6 Hz) to D#1, in a bank of their own
constexpr int kMainBands = kLowBands + kNumBands;   // what the main detector holds, E0 to E7
constexpr int kAllBands = 105;           // every band, E0 to C9 (8372 Hz): a band's index in this is its number
constexpr int kUpperBankFirst = 80;      // C7 (2093 Hz): from here up the upper detector reads the upper bank
constexpr int kUpperBankBands = kAllBands - kUpperBankFirst;
constexpr int kUpperBankPad = 28;        // ... rounded up to a multiple of four
constexpr int kUpperFirst = 63;          // G5 (784 Hz): the first band the upper detector holds
constexpr int kUpperBands = kAllBands - kUpperFirst;
constexpr int kDetBands = 88;            // the most bands one detector holds
constexpr int kFitFirst = 6, kFitLast = 70;         // the bands of the main bank the dialogue's gain is fitted on
constexpr int kLegacyFirstFilter = kLowBands + 6;   // 58.3 Hz: the lowest bell unless Woof's edge is under kEdgeMinHz[0]
constexpr int kLegacyLastFilter = kLowBands + 70;   // 2349 Hz: the highest bell of the four modules
constexpr int kSubGuardTop = kLowBands + 12;        // 82.4 Hz: Woof's notches under this are eased for a sub hit while the low bands are in use
constexpr int kNumFilters = 101;         // one bell per band from E0 to G#8 (6645 Hz)
constexpr float kLegacyLowHz = 41.2034f; // the centre of the main bank's first band
constexpr int kDetectEvery = 8;          // decimated samples per detector tick (1 ms)
constexpr int kMaxChunk = 256;           // most samples handled in one go
constexpr int kLanes = 4;                // channels low-passed side by side
constexpr int kBankBands = 76;           // kNumBands rounded up to a multiple of four
constexpr double kPi = 3.14159265358979323846;
constexpr float kLn10Over10 = 0.23025851f;
constexpr float kFullScaleSineOffsetDb = 3.0103f;   // mean square of a full-scale sine is -3 dB
constexpr float kSilenceDb = -90.0f;     // loudest band below this: nothing to detect
constexpr float kNotchOpenDb = 0.1f;     // a notch shallower than this is closed
constexpr float kAlwaysBelowDb = -59.95f; // a threshold at the bottom of its range means always act
constexpr float kCeilingMaxDb = 18.0f;    // the most Params::maxCutDb is taken as
constexpr int kGuardLagSteps = 8;         // the impact guard's memory of where each band was
constexpr int kKeyLanes = 2;              // channels of a dialogue sidechain that are listened to
constexpr int kNumGroups = 4;             // front, centre, surround, height
constexpr int kDialogueTrimEvery = 8;     // detector ticks between two looks at the sidechain's level against the mix
constexpr float kChanceFactor = 1.0f;     // see Impl::dlgChance
constexpr double kChanceSlope = 4.0;
constexpr int kNumKeyDelays = 8;          // delays between key and mix that the fit tries
constexpr float kKeyDelaysMs[kNumKeyDelays] = { 0.0f, 3.0f, 6.0f, 10.0f, 15.0f, 20.0f, 30.0f, 45.0f };
constexpr int kNumAllEdges = kNumEdges + kNumUpper;
constexpr int kNumSoloSlots = 2;

static_assert (kAllBands <= kMaxBands && kLegacyNumBands == kNumBands);
static_assert (kMainBands <= kDetBands && kUpperBands <= kDetBands);
static_assert (response::kFirstFilterBand == 0 && response::kLastFilterBand == kNumFilters - 1
               && response::kFirstFullQBand == kLegacyFirstFilter && response::kNotchOpenDb == kNotchOpenDb);
static_assert (kBankBands >= kNumBands && kBankBands % 4 == 0);
static_assert (kUpperBankPad >= kUpperBankBands && kUpperBankPad % 4 == 0 && kLowBands % 4 == 0);
static_assert (kMaxChannels % kLanes == 0);

/** Flush denormals to zero for the duration of process(). */
struct DenormalGuard
{
   #if DEHONK_X86
    unsigned int saved;
    DenormalGuard() noexcept : saved (_mm_getcsr()) { _mm_setcsr (saved | 0x8040u); }
    ~DenormalGuard() noexcept { _mm_setcsr (saved); }
   #elif defined(__aarch64__)
    std::uint64_t saved;
    DenormalGuard() noexcept
    {
        __asm__ __volatile__ ("mrs %0, fpcr" : "=r" (saved));
        const std::uint64_t flushed = saved | (1ull << 24);
        __asm__ __volatile__ ("msr fpcr, %0" : : "r" (flushed));
    }
    ~DenormalGuard() noexcept { __asm__ __volatile__ ("msr fpcr, %0" : : "r" (saved)); }
   #else
    DenormalGuard() noexcept {}
   #endif
};

/** Exact comparison, on purpose: has the caller handed in a different value from last time. */
inline bool changed (float a, float b) noexcept { return std::memcmp (&a, &b, sizeof (float)) != 0; }

inline float smoothstep (float t) noexcept
{
    t = std::clamp (t, 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

inline float onePoleCoef (double timeSeconds, double rate) noexcept
{
    return (float) (1.0 - std::exp (-1.0 / std::max (1.0e-6, timeSeconds * rate)));
}

/** Direct-form-1 biquad section of the anti-alias low-pass. */
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    void setLowpass (double fc, double q, double fs) noexcept
    {
        const double w = 2.0 * kPi * fc / fs, cs = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double a0 = 1.0 + al;
        b0 = (float) ((1.0 - cs) * 0.5 / a0);
        b1 = (float) ((1.0 - cs) / a0);
        b2 = b0;
        a1 = (float) (-2.0 * cs / a0);
        a2 = (float) ((1.0 - al) / a0);
    }
};

struct BiquadState { float x1 = 0, x2 = 0, y1 = 0, y2 = 0; };

inline void setHighpass (Biquad& q, double fc, double fs) noexcept
{
    const double w = 2.0 * kPi * std::min (fc, 0.45 * fs) / fs, cs = std::cos (w), al = std::sin (w) / std::sqrt (2.0);
    const double a0 = 1.0 + al;
    q.b0 = (float) ((1.0 + cs) * 0.5 / a0);
    q.b1 = (float) (-(1.0 + cs) / a0);
    q.b2 = q.b0;
    q.a1 = (float) (-2.0 * cs / a0);
    q.a2 = (float) ((1.0 - al) / a0);
}

inline float tickBiquad (const Biquad& q, BiquadState& z, float x) noexcept
{
    const float y = q.b0 * x + q.b1 * z.x1 + q.b2 * z.x2 - q.a1 * z.y1 - q.a2 * z.y2;
    z.x2 = z.x1; z.x1 = x; z.y2 = z.y1; z.y1 = y;
    return y;
}

/** A band: second-order high-pass then second-order low-pass. */
struct Band
{
    Biquad hp, lp;
    void set (double lo, double hi, double fs) noexcept
    {
        setHighpass (hp, lo, fs);
        lp.setLowpass (std::min (hi, 0.45 * fs), std::sqrt (0.5), fs);
    }
};
struct BandState
{
    BiquadState hp, lp;
    float tick (const Band& b, float x) noexcept { return tickBiquad (b.lp, lp, tickBiquad (b.hp, hp, x)); }
};

/** How sharply a band is spiking: its instant peak against its own running level, in dB. */
struct SpikeMeter
{
    float fast = 0.0f, slow = 0.0f;
    float tick (float v, float fastRelease, float slowCoef) noexcept
    {
        const float a = std::abs (v);
        fast = a > fast ? a : fast + fastRelease * (a - fast);
        slow += slowCoef * (a - slow);
        return fast / (slow + 1.0e-7f);        // ratio; the caller takes the log
    }
};

/** The power gain of a biquad section at one frequency. */
inline double biquadPower (const Biquad& q, double hz, double fs) noexcept
{
    const double w = 2.0 * kPi * hz / fs, c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2.0 * w), s2 = std::sin (2.0 * w);
    const double nr = (double) q.b0 + (double) q.b1 * c1 + (double) q.b2 * c2, ni = -((double) q.b1 * s1 + (double) q.b2 * s2);
    const double dr = 1.0 + (double) q.a1 * c1 + (double) q.a2 * c2, di = -((double) q.a1 * s1 + (double) q.a2 * s2);
    return (nr * nr + ni * ni) / (dr * dr + di * di + 1.0e-30);
}

/** A band-pass bank like the main one (two sections per band, then each band's power), for any
    number of bands that is a multiple of four: the twelve low bands and the upper bank. */
struct BankCoefs
{
    float a1[kUpperBankPad] {}, a2[kUpperBankPad] {}, a3[kUpperBankPad] {}, k[kUpperBankPad] {}, env[kUpperBankPad] {};

    /** Band `i` passes lo to hi (Hz) at the rate fa, its power smoothed over envSeconds. */
    void set (int i, double lo, double hi, double fa, double envSeconds) noexcept
    {
        const double twoSections = std::sqrt (std::sqrt (2.0) - 1.0);
        const double top = 0.47 * fa;
        const double gl = std::tan (kPi * std::min (lo, top * 0.94) / fa);
        const double gh = std::tan (kPi * std::min (hi, top) / fa);
        const double g = std::sqrt (gl * gh), kk = (gh - gl) / (g * twoSections);
        const double c = 1.0 / (1.0 + g * (g + kk));
        a1[i] = (float) c;
        a2[i] = (float) (g * c);
        a3[i] = (float) (g * g * c);
        k[i] = (float) kk;
        env[i] = onePoleCoef (envSeconds, fa);
    }
};

struct BankState
{
    float s1a[kUpperBankPad] {}, s2a[kUpperBankPad] {}, s1b[kUpperBankPad] {}, s2b[kUpperBankPad] {}, power[kUpperBankPad] {};
};

inline void runBank (const BankCoefs& co, BankState& st, const float* __restrict xs, int m, int numBands) noexcept
{
    const float* __restrict ka1 = co.a1;
    const float* __restrict ka2 = co.a2;
    const float* __restrict ka3 = co.a3;
    const float* __restrict kk = co.k;
    const float* __restrict ke = co.env;
    float* __restrict a1 = st.s1a;
    float* __restrict a2 = st.s2a;
    float* __restrict b1 = st.s1b;
    float* __restrict b2 = st.s2b;
    float* __restrict pw = st.power;

    for (int i = 0; i < m; ++i)
    {
        const float x = xs[i];
        for (int k = 0; k < numBands; ++k)
        {
            const float ca1 = ka1[k], ca2 = ka2[k], ca3 = ka3[k], ck = kk[k];

            float v3 = x - a2[k];
            float v1 = ca1 * a1[k] + ca2 * v3;
            float v2 = a2[k] + ca2 * a1[k] + ca3 * v3;
            a1[k] = 2.0f * v1 - a1[k];
            a2[k] = 2.0f * v2 - a2[k];
            const float y1 = ck * v1;

            v3 = y1 - b2[k];
            v1 = ca1 * b1[k] + ca2 * v3;
            v2 = b2[k] + ca2 * b1[k] + ca3 * v3;
            b1[k] = 2.0f * v1 - b1[k];
            b2[k] = 2.0f * v2 - b2[k];
            const float y2 = ck * v1;

            pw[k] += ke[k] * (y2 * y2 - pw[k]);
        }
    }
}

/** The impact guard's state for one detector slot. See Impl::guardTick(). */
struct Guard
{
    float past[kGuardLagSteps][kDetBands] {};   // the band powers at the last few snapshots, a ring
    float avg[kDetBands] {};                    // where each band was: its short average, a lag ago
    float base[kDetBands] {};                   // the same when the impact landed: what was there before it
    float over[kDetBands] {};                   // 0..1 per band: how far the impact has taken the band over
                                                //   (times Params::impactGuard and how far the guard is up)
    bool easing = false;                        // some of `over` is not zero
    int pastPos = 0, sinceSnap = 0, holdLeft = 0;
    int sinceLanded = 1 << 20;                  // ticks since something last landed
    bool watching = false;                      // waiting to see whether what landed dies away
    bool rose = false;                          // the level has gone up since the landing
    bool learning = false;                      // no notch was open when it landed: there is nothing to keep
                                                //   as it was, so the detector goes on learning where the peaks are
    bool confirmed = false;                     // it did: an impact, held until it is over
    float level = 0.0f;                         // the level of the bands the guard listens to, smoothed
    float peak = 0.0f;                          // the highest it has been since the landing
    float before = 0.0f;                        // what it was before the landing
    float duty = 0.0f;                          // the share of the last few seconds the guard was up
    float env = 0.0f;                           // 0..1: how far the guard is up
    float held = 0.0f;                          // env times Params::impactGuard
};

/** One detector: a run of neighbouring bands, the modules that share them out, and everything
    that is decided on them. There are two. The main one holds E0 to E7 and the four modules; it
    works on the 73 bands from E1 up (gLo to gHi) exactly as the core always has, and takes in
    the twelve below them (lo = 0) only while Woof reaches under kEdgeMinHz[0]. The upper one holds
    G5 to C9 and the two upper ranges, and runs only while one of them is on. A band's index in a
    detector is its number less `base`. */
struct Det
{
    int base = 0, n = 0;
    int lo = 0, hi = 0;                 // the bands in use at this tick
    int gLo = 0, gHi = 0;               // the bands the whole-range measures are taken over
    int numModules = 0, firstRange = 0; // module m of this detector is range firstRange + m
    bool upper = false;
    int guardFirst = 0;                 // the guard counts bands from here
    int lumpReach = 3;                  // the floor under the steady spectrum: its reach, and the margin over it
    float lumpMargin = 1.0f;
    float smoothC = 0.02f, riseC = 0.001f, fallC = 0.0025f;   // the steady level's smoothing, rise and fall

    float bandF[kDetBands] {};
    float refW[kDetBands][kDetBands] {};
    int refLo[kDetBands] {}, refHi[kDetBands] {};   // first and last band with a non-zero weight
    bool refValid[kDetBands] {};
    float focusW[kDetBands] {};
    float runLow[kDetBands] {};                      // nothing below this counts towards the band's reference
    int moduleOfBand[kDetBands] {};                  // -1: in no module
    float attackCk[kDetBands] {}, releaseCk[kDetBands] {};   // per band: its range's own if that is unlocked
    float persistCk[kDetBands] {};                   // per band (the upper detector): how fast Det::persist moves
    float ceilK[kDetBands] {};                       // per band: the Max Cut in force for its range
    float ceilLag[kDetBands] {};                     // ... and how far over that it still is, for a band that has just come
                                                     //   from a range with more: it comes down over a few ms, not at once
    float ceilFrom[kDetBands] {};                    // the Max Cut such a band had where it came from (0: it did not just come)
    bool ceilLagging = false;
    int spacingK[kDetBands] {};                      // per band: how close another notch may sit, in bands

    float cut[kMaxChannels][kDetBands] {};          // smoothed requested cut, dB, >= 0
    float slowPower[kMaxChannels][kDetBands] {};    // band power averaged over tune.peakTimeMs
    float slowWanted[kMaxChannels][kDetBands] {};   // wanted cut averaged the same way
    bool evict[kDetBands] {};                       // set by keepPeaks: let go of this band quickly
    float quickC[kDetBands] {};                     // set by keepPeaks: this band lets go at this rate, if it is quicker than Release (0: it is not)
    bool earned[kMaxChannels][kDetBands] {};        // the notch on this band has settled: Release applies in full
    std::uint16_t chosenFor[kMaxChannels][kDetBands] {};   // ticks in a row keepPeaks has chosen this band
    float peakPower[kMaxChannels][kDetBands] {};    // the strongest the band has been lately while its notch was chosen (its slow average)
    // The steady level (Detection::steady; the upper detector always), per detector slot. A slot
    // that was not run at the last tick starts again from its slow average (slowPower) if that was
    // brought up to date at the last tick, else from the band powers now.
    float steadyPow[kMaxChannels][kDetBands] {};    // band power smoothed over steadySmoothMs
    float steadyDb[kMaxChannels][kDetBands] {};     // the steady level, dB as wantedCuts reads levels
    std::uint32_t steadyStamp[kMaxChannels] {};     // the tick it was last run at
    std::uint32_t slowStamp[kMaxChannels] {};       // the tick keepPeaks last brought slowPower up to date at
    float outGain[kMaxChannels][kDetBands] {};      // what the notches and the frame get of each channel's cuts:
                                                    //   actGain, less what the impact guard eases off that band
    Guard guards[kMaxChannels];
    bool wasKept[kMaxChannels][kDetBands] {};       // the bands keepPeaks chose at the last tick
    float dlgEnv[kMaxChannels][kDetBands] {};       // 0..1 per detector and band: how far the band is the dialogue's
    bool dlgActive[kMaxChannels] {};                // some of it is not zero
    float dlgTaken[kMaxChannels][kDetBands] {};     // the same as the detector's own state has taken it in so far
    bool dlgTaking[kMaxChannels] {};                // some of that is not zero
    // Under 58.3 Hz (the main detector, while Woof reaches down there) and in the upper ranges:
    // 0..1 per band, how far a hit has taken the band over what has been standing in it. See
    // Impl::subTick().
    float subOver[kMaxChannels][kDetBands] {};
    bool subEasing[kMaxChannels] {};
    // The main detector's watch on the whole of the bottom (20 to 80 Hz), per slot: the level at
    // the last few snapshots, where it was, what it was when a hit landed, and how long is left.
    float subPast[kMaxChannels][kGuardLagSteps] {};
    float subAvg[kMaxChannels] {}, subBase[kMaxChannels] {}, subPeak[kMaxChannels] {}, subWide[kMaxChannels] {};
    int subPos[kMaxChannels] {}, subSince[kMaxChannels] {}, subHold[kMaxChannels] {};
    // The upper detector: the share of the last few seconds each band stood clear of its
    // surroundings (see Tuning::upperPersist*), and each band's power followed over upperOnsetMs.
    float persist[kMaxChannels][kDetBands] {};
    float onsetPow[kMaxChannels][kDetBands] {};
    // A bank that has just been started is run for a while before what it reads is used. The
    // upper detector runs through that time without asking for anything (warm counts its ticks,
    // 0 when it is over), and its steady level is the mean of what it has read so far. The low
    // bands join the main detector when theirs is over, and take their steady level straight
    // from the bank at that tick (seedLo to seedHi - 1, for that one tick).
    int warm = 0;
    int seedLo = 0, seedHi = 0;

    /** Everything that is decided, forgotten. */
    void clear() noexcept
    {
        std::memset (cut, 0, sizeof (cut));
        std::memset (slowPower, 0, sizeof (slowPower));
        std::memset (slowWanted, 0, sizeof (slowWanted));
        std::memset (evict, 0, sizeof (evict));
        std::memset (quickC, 0, sizeof (quickC));
        std::memset (earned, 0, sizeof (earned));
        std::memset (chosenFor, 0, sizeof (chosenFor));
        std::memset (peakPower, 0, sizeof (peakPower));
        std::memset (steadyStamp, 0, sizeof (steadyStamp));
        std::memset (slowStamp, 0, sizeof (slowStamp));
        for (auto& ch : outGain)
            for (auto& g : ch)
                g = 1.0f;
        for (auto& g : guards)
            g = {};
        std::memset (wasKept, 0, sizeof (wasKept));
        std::memset (dlgEnv, 0, sizeof (dlgEnv));
        std::memset (dlgActive, 0, sizeof (dlgActive));
        std::memset (dlgTaken, 0, sizeof (dlgTaken));
        std::memset (dlgTaking, 0, sizeof (dlgTaking));
        std::memset (subOver, 0, sizeof (subOver));
        std::memset (subEasing, 0, sizeof (subEasing));
        std::memset (subPast, 0, sizeof (subPast));
        std::memset (subAvg, 0, sizeof (subAvg));
        std::memset (subBase, 0, sizeof (subBase));
        std::memset (subPeak, 0, sizeof (subPeak));
        std::memset (subWide, 0, sizeof (subWide));
        std::memset (subPos, 0, sizeof (subPos));
        std::memset (subSince, 0, sizeof (subSince));
        std::memset (subHold, 0, sizeof (subHold));
        std::memset (persist, 0, sizeof (persist));
        std::memset (onsetPow, 0, sizeof (onsetPow));
        std::memset (ceilLag, 0, sizeof (ceilLag));
        std::memset (ceilFrom, 0, sizeof (ceilFrom));
        ceilLagging = false;
        warm = 0;
        seedLo = seedHi = 0;
    }

    /** The same for bands first to last - 1 only (the low bands as they come into use). */
    void clearBands (int first, int last) noexcept
    {
        for (int c = 0; c < kMaxChannels; ++c)
            for (int k = first; k < last; ++k)
            {
                cut[c][k] = slowPower[c][k] = slowWanted[c][k] = peakPower[c][k] = 0.0f;
                steadyPow[c][k] = 0.0f;
                steadyDb[c][k] = -200.0f;
                earned[c][k] = wasKept[c][k] = false;
                chosenFor[c][k] = 0;
                outGain[c][k] = 1.0f;
                dlgEnv[c][k] = dlgTaken[c][k] = 0.0f;
                subOver[c][k] = persist[c][k] = onsetPow[c][k] = 0.0f;
                auto& g = guards[c];
                for (auto& snapshot : g.past)
                    snapshot[k] = 0.0f;
                g.avg[k] = g.base[k] = g.over[k] = 0.0f;
            }
        for (int k = first; k < last; ++k)
        {
            evict[k] = false;
            quickC[k] = 0.0f;
        }
    }
};

} // namespace

struct Core::Impl
{
    //============================================================================== setup
    double fs = 48000.0;
    int channels = 2;
    int decim = 6;               // full-rate samples per analysis sample
    double fa = 8000.0;          // analysis rate
    int tickPeriod = 24;         // full-rate samples per detector tick
    bool prepared = false;

    Params params;
    Tuning tune;
    bool dirtyAll = true;        // tuning or sample rate changed
    float lastSharpness = -1, lastSpeed = -1, lastRelease = -1;
    int activeChannels = 2;      // channels in the current process() call
    int numAnalysed = 1;         // of those, the ones that are not an LFE ...
    int analysed[kMaxChannels] {};   // ... and their indices, in order
    int lead = 0;                // the first of them: holds the shared detector state when linked
    bool lfeIn = false;          // an LFE is among the channels in this call
    bool lfeNow[kMaxChannels] {};    // which of this call's channels are played as an LFE

    // Layout, from prepare().
    bool isLfe[kMaxChannels] {};
    float foldL[kMaxChannels] {}, foldR[kMaxChannels] {};   // stereo fold-down weights
    float foldMono[kMaxChannels] {};                       // the same folded on to one channel
    bool lastModuleOn[kNumModules] {};
    float lastEdgeHz[kNumEdges] {};
    bool lastUpperOn[kNumUpper] {};
    float lastUpperEdgeHz[kNumUpper] {};

    float bandF[kNumBands] {};                   // the main bank's centres, by its own index
    float allF[kAllBands] {};                    // every band's centre

    // The low bands and the upper bank, each run only while it is needed (see tick()). A bank
    // that has just been started reads too low until its filters have settled, so it is run for
    // a while first (lowWarmLeft, Det::warm): the low bands are in the main detector (lowIn) only
    // after that, and the upper detector asks for nothing until then.
    bool lowWanted = false, lowRun = false, lowOpen = false, lowIn = false, lastLowIn = false;
    int lowWarmLeft = 0, lowWarmTicks = 300, upperWarmTicks = 150, upperWarmSkip = 20;
    bool upperWanted = false, upperRun = false, upperOpen = false;
    // The level of the whole bottom (20 to 80 Hz) of each channel, for the sub guard: see subTick().
    Band subBand;
    BandState subBandSt[kMaxChannels];
    float subPow[kMaxChannels] {};
    float subPowC = 0.01f;
    BankCoefs lowCo, upCo;
    BankState lowSt[kMaxChannels], upSt[kMaxChannels], keyUpSt[kKeyLanes];
    float upComp[kUpperBankPad] {};              // what the upper bank's low-pass takes off each band, put back (as power)
    float lowComp[kLowBands] {};                 // a low band's power as a twelfth of an octave of it would be
    int decimU = 2;                              // full-rate samples per sample of the upper bank
    double faU = 24000.0;
    bool useAaU = true;
    int aaUSections = 2;                         // two (4th order) when one sample in two is kept, four (8th) when fewer are
    Biquad aaU[4];
    BiquadState aaUZ[kMaxChannels][4], keyAaU[kKeyLanes][4];
    int upPhase = 0;
    float dlgDU[kUpperBankPad] {};               // the dialogue's power in the upper bank's bands: the most of any channel
    float dlgDcU[kMaxChannels][kUpperBankPad] {};   // ... and in each channel

    //============================================================================== analysis
    Biquad aa[4];
    float aaZ[kMaxChannels / kLanes][4][4][kLanes] {};   // low-pass state: group of kLanes channels, section, (x1, x2, y1, y2), lane
    bool useAa = true;

    // band-pass bank coefficients (analysis rate), shared by channels
    // (kBankBands of them: the ones past kNumBands are all zero and do nothing)
    // (Each of these starts on a 16-byte boundary, and a channel's row is a multiple of 16 bytes
    // long, so that no four bands the bank takes together lie across two cache lines.)
    alignas (16) float bpA1[kBankBands] {};
    alignas (16) float bpA2[kBankBands] {};
    alignas (16) float bpA3[kBankBands] {};
    alignas (16) float bpK[kBankBands] {};
    alignas (16) float envC[kBankBands] {};
    // two cascaded sections per band, per channel
    alignas (16) float s1a[kMaxChannels][kBankBands] {};
    alignas (16) float s2a[kMaxChannels][kBankBands] {};
    alignas (16) float s1b[kMaxChannels][kBankBands] {};
    alignas (16) float s2b[kMaxChannels][kBankBands] {};
    alignas (16) float power[kMaxChannels][kBankBands] {};
    float programPower[kMaxChannels] {};          // mean square of the analysis signal, ~50 ms
    float foldPowerL = 0.0f, foldPowerR = 0.0f;   // the same for the two sides of the stereo fold-down
                                                  //   (more than two channels only)
    float decimated[kMaxChannels][kMaxChunk] {};  // each channel's analysis samples in the current chunk
    int numDecimated = 0;
    float zeros[kMaxChunk] {};                    // what the low-pass reads for lanes with no channel
    float spareBand[kBankBands] {};               // written and never read
    float programC = 0.01f;
    float keyPower = 0.0f, keyC = 0.001f;         // the sidechain: mean square of its loudest channel, ~50 ms
    bool keyPresent = false;                      // this block came with a sidechain

    // Dialogue sidechain: the key's own analysis (as a channel's), and what the detectors make of it.
    BiquadState keyAa[kKeyLanes][4];
    float keyS1a[kKeyLanes][kBankBands] {}, keyS2a[kKeyLanes][kBankBands] {};
    float keyS1b[kKeyLanes][kBankBands] {}, keyS2b[kKeyLanes][kBankBands] {};
    float keyPow[kKeyLanes][kBankBands] {};
    float keyDecimated[kKeyLanes][kMaxChunk] {};
    bool dlgRunning = false;                      // the key is being analysed in this call
    int dlgLanes = 0;
    bool dlgOnNow = false;                        // ... and the detectors are listening to it
    bool dlgAny = false;                          // or some band is still being handed back
    float dlgAmount = 1.0f;
    float dlgD[kNumBands] {};                     // the dialogue's power per band as it stands in the mix: the most of any channel
    float dlgDc[kMaxChannels][kNumBands] {};      // ... and in each channel (kept only when the channels do not all share)
    bool dlgPerChannel = false;
    // How loud the dialogue is in each channel: the key is looked for in the channel band by band.
    // Each band's output of the bank is kept for the chunk, the key's with its quadrature (the
    // band-pass's own low-pass output, a quarter of a cycle behind at the centre), and their
    // products are averaged. What the two share is then the same whatever small delay lies
    // between them, and does not depend on what else is in the band.
    float bankY[kMaxChannels][kDetectEvery][kBankBands] {};
    float keyY[kKeyLanes][kDetectEvery][kBankBands] {}, keyQ[kKeyLanes][kDetectEvery][kBankBands] {};
    float accR[kMaxChannels][kKeyLanes][kBankBands] {}, accI[kMaxChannels][kKeyLanes][kBankBands] {};   // sums since the last tick
    float accM[kMaxChannels][kBankBands] {}, accK[kKeyLanes][kBankBands] {};
    int accCount = 0;
    float crossR[kMaxChannels][kKeyLanes][kBankBands] {}, crossI[kMaxChannels][kKeyLanes][kBankBands] {};   // averaged over dialogueGainMs
    float slowM[kMaxChannels][kKeyLanes][kBankBands] {}, slowK[kKeyLanes][kBankBands] {};
    float dlgChance[kBankBands] {};               // the share of K x M two unrelated signals have in common by chance, per band
    float dlgKept[kNumKeyDelays][kBankBands] {};  // the share (as power) of what key and mix have in common that is
                                                  //   still found with the key this far out of time, per band
    float dlgGsq[kMaxChannels][kKeyLanes] {};     // the gain (as power) that fits the key to each channel, as measured
    float dlgGeff[kMaxChannels][kKeyLanes] {};    // ... and as used: 1 until the key has been found in the mix
    float dlgFit = 0.0f;                          // 0..1: the key has been found in some channel
    float dlgKeyTop[kKeyLanes] {};                // the loudest each key channel has been lately
    float dlgOverTime = 0.0f;                     // seconds the key has been most of the mix
    bool dlgOver = false;
    float dlgSnapGainSq = 1.0f;                   // the dialogue's gain (as power) in what Snap listens to
    float dlgGainMost = 1.0f;                     // the most of dlgGeff over the channels
    bool dlgPinned = false;                       // the gain is at an end of its range
    bool dlgMatched[kMaxChannels][kKeyLanes] {};  // the key has been found in this channel
    float dlgGood[kMaxChannels][kKeyLanes] {};    // the gain it was last found at
    bool dlgHearing[kKeyLanes] {};                // this key channel is playing now
    int dlgHeard[kKeyLanes] {};                   // ticks it has played for, in all
    int dlgCalCount = 0;
    bool dlgShown = false;                        // the frame has some of it in
    float dlgLo = 0.126f, dlgInvSpan = 2.67f, dlgAttackC = 0.06f, dlgReleaseC = 0.004f, dlgSpread = 0.5f;
    float dlgGsqMin = 1.0e-4f, dlgGsqMax = 15.8f, dlgAvgC = 0.002f, dlgGainC = 0.03f, dlgFitUpC = 0.03f, dlgFitDownC = 0.008f;
    float dlgMatchRatio = 1.5f, dlgOverShare = 0.8f, dlgOverSeconds = 1.5f, dlgTickSeconds = 0.001f;
    float washSlow = 0.0f;
    float programDb = -120.0f;                    // after attack and release

    int decimPhase = 0;
    int decimatedSinceTick = 0;
    int samplesToTick = 24;

    //============================================================================== detector
    Det main, upper;
    float edge[kNumAllEdges] {};                    // edges as used: clamped and in order (the modules', then the upper ranges')
    float attackC = 0.1f, releaseC = 0.01f;         // from Speed and Release
    double attackSeconds = 0.014;                   // the attack Speed gives
    bool lastLocked[kNumRanges] {};
    float lastRangeAttack[kNumRanges] {}, lastRangeRelease[kNumRanges] {};
    bool lastAmountLocked[kNumRanges] {};
    float lastRangeSharpness[kNumRanges] {};
    float rDepth[kNumRanges] {}, rSharpness[kNumRanges] {};   // each range's Depth and Focus as in force: its own, or everyone's
    float ceilR[kNumRanges] {};                     // each range's Max Cut as in force: it moves over a few ms
    int groupOf[kMaxChannels] {};                   // 0..kNumGroups-1, for LinkMode::grouped
    float levelAttackC = 0.1f, levelReleaseC = 0.01f, peakC = 0.01f;
    std::uint32_t tickCount = 1;
    float steadySmoothC = 0.02f, steadyRiseC = 0.001f, steadyFallC = 0.0025f, steadyMarginDb = 1.0f;
    int steadyReach = 3;
    float upperSmoothC = 0.05f, upperRiseC = 0.007f, upperFallC = 0.012f;
    float persistLo = 0.2f, persistInvSpan = 3.33f, onsetC = 0.12f;
    float lowCeil = 3.0f;                           // Tuning::lowMaxCutDb as used
    int earnTicks = 250;
    float moveC = 0.01f, unsettledC = 0.02f, closeC = 0.02f, movedShare = 0.5f, peakFade = 0.999f;
    float actGain = 0.0f;                           // how far over the Threshold, as it reaches the notches
    float ceilingNow = 6.0f;                        // Params::maxCutDb as in force: it moves over a few ms
    float ceilingC = 0.05f;
    bool ceilingSnap = true;
    float guardAmountNow = 1.0f;                    // Params::impactGuard as in force: it moves the same way

    // Impact guard. See guardTick(). One detector when the channels are linked (kept in the lead
    // channel's slot), one per channel when they are not, like the notches themselves.
    int guardSnapEvery = 6, guardHoldTicks = 0, guardConfirmTicks = 0, guardRefractoryTicks = 0;
    float guardRatio = 4.0f, guardFloor = 0.003f, guardAvgC = 0.06f, guardFallen = 0.25f, guardBack = 1.6f;
    float guardCeiling = 8.0f, guardLevelC = 0.04f;
    float guardLiftC = 0.2f, guardReturnStep = 0.008f, guardDutyC = 0.00025f;
    float guardOverLo = 2.0f, guardOverSpan = 6.0f, guardEaseFallC = 0.02f, guardEaseShare = 1.0f;
    bool staticOn = false;
    float staticCut[kAllBands] {};

    //============================================================================== correction
    float fG[kNumFilters] {};                        // tan(pi f / fs)
    float fA1Flat[kNumFilters] {};                   // a1 at 0 dB
    double invQ = 1.0 / 9.0, invQUpper = 1.0 / 9.0;
    double fInvQ[kNumFilters] {};                    // 1 / Q of each bell: the same from 58.3 Hz up, more below
    float fCeil[kNumFilters] {};                     // the Max Cut in force for the range each bell is in
    bool fUpper[kNumFilters] {};                     // the bell is an upper range's at this tick
    float fQBlend[kNumFilters] {};                   // 0 = the Q of the four modules, 1 = the upper ranges': a bell that
                                                     //   changes hands moves from one to the other over fQStep ticks
    float fQStep = 0.02f;
    bool fQMoving = false;
    int filtRange[kNumFilters] {};                   // the range each bell last belonged to (-1: none yet)
    // The bells that can be open: those of the four modules as they always were, and the ones
    // below and above them only while the low bands or the upper ranges are in use (and for
    // a couple of ticks after, so that each is shut properly).
    int filtFrom = kLegacyFirstFilter, filtTo = kLegacyLastFilter + 1;
    int filtWideLow = 0, filtWideHigh = 0;
    bool ceilDirty = true;
    float ceilSeen[kNumRanges + 1] {};
    struct Filt
    {
        float ic1 = 0, ic2 = 0;
        float a1 = 0, m1 = 0;                        // current
        float a1Target = 0, m1Target = 0;
        float dA1 = 0, dM1 = 0;                      // per-sample ramp
        bool active = false;
    };
    Filt filt[kMaxChannels][kNumFilters];
    // The notch coefficients worked out in the current tick, by filter, so that channels asking
    // for the same depth share the work.
    bool targetKnown[kNumFilters] {};
    // Set at each tick with more than two channels: notch j is the same on every treated channel.
    // Good for the channel count it was worked out for (sharedFlagsChannels) until the next tick.
    bool filterShared[kNumFilters] {};
    int sharedFlagsChannels = -1;
    float targetCut[kNumFilters] {}, targetA1[kNumFilters] {}, targetM1[kNumFilters] {};

    //============================================================================== delay, output
    std::vector<float> ring[kMaxChannels];
    float dry[kMaxChannels][kMaxChunk] {};       // the delayed input of the current chunk
    float wetBuf[kMaxChannels][kMaxChunk] {};    // the treated signal of the current chunk (more than two channels)
    float spareLane[kMaxChannels][kMaxChunk] {}; // what Snap's unused lanes work on
    int ringMask = 0, ringWrite = 0;
    int delayNow = 0, delayNext = 0, fadeLeft = 0, fadeLength = 480;   // lookahead changes cross-fade
    float gainWet = 1.0f, gainDry = 0.0f;
    float gainLfe = 1.0f;                        // an LFE's gain: Trim, nothing in Solo Honk, as it is in Diff and Bypass
    float loudWet = 0.0f, loudDry = 0.0f, diffMatchDb = 0.0f;   // running mean squares over diffMatchSeconds, and the offset they call for
    float diffGainFrom = 1.0f, diffGainTo = 1.0f;  // the gain Diff applies, at the start and the end of the current chunk
    // Diff's cross-fade: 0 = not in Diff, 1 = in Diff. Each time Diff is switched it sets off along a
    // cubic from where it is, at the speed it has, to arrive at rest diffFadeLength samples later,
    // so there is no corner in it even when Diff is switched again half-way.
    float diffFade = 0.0f, diffFadeSlope = 0.0f;   // where it is, and how fast it is moving (per sample)
    float diffFadeGoal = 0.0f;                     // 0 or 1
    float diffFadeStart = 0.0f, diffFadeStartSlope = 0.0f;   // where this stretch set off from, and how fast (per stretch)
    int diffFadeAt = 0, diffFadeLength = 3840;     // samples into this stretch (diffFadeLength: it has arrived)
    float pitchClass[12] {};
    bool snapGains = true;
    bool soloSnap = true;                            // nothing has been played since reset(): a range's Delta starts at once
    bool guardStates = false;                        // see repairStates()
    float modeC = 0.01f;

    // Delta of one range (Params::soloRange). A slot is one range's bells run on the untreated
    // signal on their own, with states of their own and the coefficients the same bells have in
    // the chain. Two slots, so that going from one range to another cross-fades between the two.
    struct SoloSlot
    {
        int range = kSoloAll;
        float w = 0.0f;                              // how much of what is played is this slot's
        float ic1[kMaxChannels][kNumFilters] {}, ic2[kMaxChannels][kNumFilters] {};
        BandState click[kMaxChannels];
        float out[kMaxChannels][kMaxChunk] {};       // the untreated signal with this range's cuts alone, this chunk
    };
    SoloSlot solo[kNumSoloSlots];
    int soloTo = -1;                                 // the slot being played, or faded to (-1: none, every range together)
    int soloFadeLeft = 0, soloFadeLength = 1440;

    //============================================================================== click module
    // A click is a spike in the 2.5 kHz region that the bands either side do not share. A drum
    // hit spikes everywhere at once and is left alone; a level-driven dynamic EQ could not tell
    // the two apart, nor a loud sustained sound from a pop.
    Band clickBand, lowerBand, upperBand;
    BandState clickDet, lowerDet[2], upperDet[2];    // detector, on the mono sum; the neighbours are
                                                     // filtered twice so the click itself does not leak in
    BandState clickPath[kMaxChannels];               // the band taken out of each channel
    // Snap and the dialogue: the key through Snap's own band, delayed as the channels are.
    std::vector<float> keyRing;
    BandState keyClickDet;
    float snapMixPow = 0.0f, snapKeyPow = 0.0f, snapDlgAtkC = 0.02f, snapDlgRelC = 0.0004f;
    float snapDlgPeak = 0.0f;                        // the most Snap was held off since the last frame
    SpikeMeter clickSpike, lowerSpike, upperSpike;
    float clickFastRel = 0.01f, clickSlowC = 0.001f, clickAttackC = 0.2f, clickReleaseC = 0.01f;
    float clickGain = 0.0f;                          // 0 = nothing removed, 1 = whole band removed
    float clickPeakCutDb = 0.0f;                     // deepest since the last frame
    bool clickWasOn = false;
    int clickWarmUp = 0;                             // samples left before a freshly started detector is trusted

    DisplayFrame frame;
    std::uint32_t frameCount = 0;

    //==============================================================================
    void prepare (double sampleRate, int numChannels, const ChannelLayout& layout)
    {
        fs = sampleRate;
        channels = std::clamp (numChannels, 1, kMaxChannels);
        setLayout (layout);
        decim = std::max (1, (int) std::floor (fs / 8000.0));
        fa = fs / decim;
        tickPeriod = decim * kDetectEvery;
        useAa = decim > 1;

        // 8th-order Butterworth low-pass at 2.8 kHz ahead of the decimator.
        static constexpr double qs[4] = { 0.50979558, 0.60134489, 0.89997622, 2.56291545 };
        const double fc = std::min (2800.0, 0.35 * fa);
        for (int i = 0; i < 4; ++i)
            aa[i].setLowpass (fc, qs[i], fs);

        // Two identical band-pass sections per band: together -3 dB at +-1/24 octave. The edges
        // are pre-warped as well as the centre, or the bands narrow towards the top.
        const double half = std::pow (2.0, 0.5 / kBandsPerOctave);
        const double twoSections = std::sqrt (std::sqrt (2.0) - 1.0);
        for (int k = 0; k < kNumBands; ++k)
        {
            const double f = (double) kLegacyLowHz * std::pow (2.0, (double) k / kBandsPerOctave);
            bandF[k] = (float) f;
            const double top = 0.47 * fa;
            const double gl = std::tan (kPi * std::min (f / half, top * 0.94) / fa);
            const double gh = std::tan (kPi * std::min (f * half, top) / fa);
            const double g = std::sqrt (gl * gh), kk = (gh - gl) / (g * twoSections);
            const double a1 = 1.0 / (1.0 + g * (g + kk));
            bpA1[k] = (float) a1;
            bpA2[k] = (float) (g * a1);
            bpA3[k] = (float) (g * g * a1);
            bpK[k] = (float) kk;
            envC[k] = onePoleCoef (std::clamp (2.0 / f, 0.004, 0.05), fa);
        }
        for (int i = 0; i < kAllBands; ++i)
            allF[i] = (float) ((double) kLegacyLowHz * std::pow (2.0, (double) (i - kLowBands) / kBandsPerOctave));

        // The twelve low bands, at the same rate. Each is as wide in Hz as the band at 58.3 Hz
        // (the lowest that has always had a bell), not a twelfth of an octave: a band a twelfth
        // of an octave wide at 20 Hz would take three times as long to settle.
        {
            const double width = (double) allF[kLegacyFirstFilter] * (half - 1.0 / half);
            for (int i = 0; i < kLowBands; ++i)
            {
                const double f = (double) allF[i];
                lowCo.set (i, f - 0.5 * width, f + 0.5 * width, fa, std::clamp (2.0 / f, 0.004, 0.05));
                // A band this wide takes in more of a broad sound than a twelfth of an octave
                // would: its power is read as the share a twelfth of an octave has of it, so that
                // sub-bass that is simply there does not stand over the bands above it for being
                // measured wider. (A single low tone then reads that much lower than it is.)
                lowComp[i] = (float) (f / (double) allF[kLegacyFirstFilter]);
            }
        }

        // The upper bank: C7 to C9 at about 24 kHz, behind a Butterworth low-pass. What that takes
        // off the top bands is put back band by band. Keeping one sample in two (44.1 and 48 kHz)
        // the low-pass sits close to half the full rate, and a 4th-order one already leaves what
        // would fold on to the bells 32 dB down or more. Keeping fewer (88.2 kHz and up) it does
        // not (20 dB), so there it is 8th-order (36 dB or more).
        decimU = std::max (1, (int) std::floor (fs / 22000.0));
        faU = fs / decimU;
        useAaU = decimU > 1;
        aaUSections = decimU > 2 ? 4 : 2;
        {
            static constexpr double q4[2] = { 0.54119610, 1.30656296 };
            static constexpr double q8[4] = { 0.50979558, 0.60134489, 0.89997622, 2.56291545 };
            const double fcU = std::min (10000.0, 0.42 * faU);
            for (int i = 0; i < aaUSections; ++i)
                aaU[i].setLowpass (fcU, aaUSections == 4 ? q8[i] : q4[i], fs);
            for (int j = 0; j < kUpperBankPad; ++j)
            {
                upComp[j] = 0.0f;
                if (j >= kUpperBankBands)
                    continue;
                const double f = (double) allF[kUpperBankFirst + j];
                upCo.set (j, f / half, f * half, faU, std::clamp (2.0 / f, 0.004, 0.05));
                double passed = 1.0;
                for (int i = 0; i < aaUSections; ++i)
                    passed *= biquadPower (aaU[i], f, fs);
                upComp[j] = useAaU ? (float) (1.0 / std::max (0.05, passed)) : 1.0f;
            }
        }
        // The whole of the bottom, for the sub guard: 20 to 80 Hz at the analysis rate.
        subBand.set (20.0, 80.0, fa);

        main.base = 0;
        main.n = kMainBands;
        main.gLo = kLowBands;
        main.gHi = kMainBands;
        main.lo = kLowBands;
        main.hi = kMainBands;
        main.numModules = kNumModules;
        main.firstRange = 0;
        main.upper = false;
        upper.base = kUpperFirst;
        upper.n = kUpperBands;
        upper.gLo = upper.lo = 0;
        upper.gHi = upper.hi = kUpperBands;
        upper.numModules = kNumUpper;
        upper.firstRange = kNumModules;
        upper.upper = true;
        for (int k = 0; k < main.n; ++k)
            main.bandF[k] = allF[main.base + k];
        for (int k = 0; k < upper.n; ++k)
            upper.bandF[k] = allF[upper.base + k];

        programC = onePoleCoef (0.05, fa);
        keyC = onePoleCoef (0.05, fs);

        for (int j = 0; j < kNumFilters; ++j)
        {
            fG[j] = (float) std::tan (kPi * allF[j] / fs);
            filtRange[j] = -1;
        }

        const int maxDelay = (int) std::ceil (kMaxLookaheadMs * 0.001 * fs) + 2;
        int size = 1;
        while (size < maxDelay + kMaxChunk)
            size <<= 1;
        for (auto& r : ring)
            r.assign ((size_t) size, 0.0f);
        keyRing.assign ((size_t) size, 0.0f);
        ringMask = size - 1;

        modeC = onePoleCoef (0.005, fs);
        fadeLength = std::max (1, (int) std::lround (0.010 * fs));

        frame.numBands = kAllBands;
        for (int k = 0; k < kAllBands; ++k)
            frame.bandHz[k] = allF[k];

        lowWanted = lowRun = lowOpen = lowIn = lastLowIn = false;
        lowWarmLeft = 0;
        upperWanted = upperRun = upperOpen = false;
        dirtyAll = true;
        prepared = true;
        updateDerived();
        forgetKeyGain();
        reset();
    }

    /** The stereo fold-down that the programme level is measured on with more than two channels.
        The usual one: left and right fronts at full level, the centre and everything off to one
        side at -3 dB (0.7071) to that side, anything else on the centre line at -6 dB (0.5) to
        both, the LFE left out, and no normalisation, so it reads what a meter on the folded-down
        stereo would read. Coherent content in several channels adds as it would in the fold-down. */
    void setLayout (const ChannelLayout& layout) noexcept
    {
        int lfeCount = 0;
        for (int c = 0; c < channels; ++c)
            lfeCount += layout.position[c] == Position::lfe ? 1 : 0;
        for (int c = 0; c < kMaxChannels; ++c)
        {
            Position pos = c < channels ? layout.position[c] : Position::unknown;
            if (pos == Position::lfe && lfeCount >= channels)
                pos = Position::unknown;     // all LFE makes no sense: treat them as ordinary channels
            if (pos == Position::unknown && c == 0) pos = Position::leftFront;
            if (pos == Position::unknown && c == 1) pos = Position::rightFront;
            isLfe[c] = pos == Position::lfe;
            constexpr float h = 0.70710678f;
            float l = 0.0f, r = 0.0f;
            switch (pos)
            {
                case Position::leftFront:   l = 1.0f; break;
                case Position::rightFront:  r = 1.0f; break;
                case Position::centre:      l = r = h; break;
                case Position::leftOther:   l = h; break;
                case Position::rightOther:  r = h; break;
                case Position::lfe:         break;
                case Position::unknown:
                case Position::middleOther: l = r = 0.5f; break;
            }
            foldL[c] = l;
            foldR[c] = r;
            foldMono[c] = 0.5f * (l + r);

            Group grp = c < channels ? layout.group[c] : Group::automatic;
            if (grp == Group::automatic)
                grp = (pos == Position::leftFront || pos == Position::rightFront || pos == Position::unknown) ? Group::front
                    : (pos == Position::centre ? Group::centre : Group::surround);
            groupOf[c] = std::clamp ((int) grp - 1, 0, kNumGroups - 1);
        }
    }

    void reset() noexcept
    {
        foldPowerL = foldPowerR = 0.0f;
        std::memset (aaZ, 0, sizeof (aaZ));
        for (int c = 0; c < kMaxChannels; ++c)
        {
            programPower[c] = 0.0f;
            for (int k = 0; k < kBankBands; ++k)
                s1a[c][k] = s2a[c][k] = s1b[c][k] = s2b[c][k] = power[c][k] = 0.0f;
            for (int j = 0; j < kNumFilters; ++j)
            {
                auto& f = filt[c][j];
                f = {};
                f.a1 = f.a1Target = fA1Flat[j];
            }
            std::fill (ring[c].begin(), ring[c].end(), 0.0f);
        }
        main.clear();
        upper.clear();
        clearLowBank();
        clearUpperBank();
        lowOpen = upperOpen = false;
        // What follows reset() starts as a prepared core starts: the banks from nothing, and
        // warmed up again before they are used.
        lowRun = lowIn = upperRun = false;
        lowWarmLeft = 0;
        for (int j = 0; j < kNumFilters; ++j)
            fQBlend[j] = fUpper[j] ? 1.0f : 0.0f;
        fQMoving = false;
        resetClick();
        tickCount = 1;
        actGain = 0.0f;
        ceilingSnap = true;
        frame.guard = frame.upperGuard = frame.lowGuard = 0.0f;
        sharedFlagsChannels = -1;
        loudWet = loudDry = diffMatchDb = 0.0f;
        diffGainFrom = diffGainTo = 1.0f;
        diffFade = diffFadeSlope = diffFadeGoal = 0.0f;
        diffFadeAt = diffFadeLength;
        keyPower = washSlow = 0.0f;
        clearKeyAnalysis();
        dlgRunning = dlgOnNow = dlgAny = false;
        frame.keyMatch = 0.0f;
        frame.keyOver = false;
        frame.snapDialogue = 0.0f;
        std::memset (dlgD, 0, sizeof (dlgD));
        std::memset (dlgDU, 0, sizeof (dlgDU));
        for (int k = 0; k < kMaxBands; ++k)
            frame.dialogue[k] = 0.0f;
        frame.dialogueTrimDb = 0.0f;
        dlgShown = false;
        for (auto& n : pitchClass) n = 0.0f;
        programDb = -120.0f;
        ringWrite = 0;
        decimPhase = 0;
        upPhase = 0;
        decimatedSinceTick = 0;
        samplesToTick = tickPeriod;
        snapGains = true;
        soloSnap = true;
        for (auto& slot : solo)
            clearSolo (slot);
        soloTo = -1;
        soloFadeLeft = 0;
        for (int k = 0; k < kAllBands; ++k)
        {
            frame.levelDb[k] = -120.0f;
            frame.cutDb[k] = 0.0f;
        }
        frame.totalCutDb = 0.0f;
        frame.programDb = -120.0f;
        frame.activity = 0.0f;
        for (auto& m : frame.moduleCutDb)
            m = 0.0f;
        for (auto& m : frame.upperCutDb)
            m = 0.0f;
        frame.snapCutDb = 0.0f;
        frame.diffOffsetDb = 0.0f;
        fadeLeft = 0;
        ++frameCount;
    }

    void clearLowBank() noexcept
    {
        for (auto& st : lowSt)
            st = {};
        for (auto& st : subBandSt)
            st = {};
        for (auto& v : subPow)
            v = 0.0f;
    }

    void clearUpperBank() noexcept
    {
        for (auto& st : upSt)
            st = {};
        for (auto& st : keyUpSt)
            st = {};
        for (auto& ch : aaUZ)
            for (auto& z : ch)
                z = {};
        for (auto& ch : keyAaU)
            for (auto& z : ch)
                z = {};
    }

    void clearSolo (SoloSlot& slot) noexcept
    {
        slot.range = kSoloAll;
        slot.w = 0.0f;
        std::memset (slot.ic1, 0, sizeof (slot.ic1));
        std::memset (slot.ic2, 0, sizeof (slot.ic2));
        for (auto& b : slot.click)
            b = {};
    }

    /** The gain the key was found at is not audio that has gone by but how the session is
        routed, so it is kept through reset() and through the key being switched; only prepare()
        starts it again. */
    void forgetKeyGain() noexcept
    {
        for (auto& ch : dlgGsq)  for (auto& g : ch) g = 1.0f;
        for (auto& ch : dlgGeff) for (auto& g : ch) g = 1.0f;
        for (auto& ch : dlgGood) for (auto& g : ch) g = 1.0f;
        dlgFit = 0.0f;
        dlgSnapGainSq = dlgGainMost = 1.0f;
        dlgPinned = false;
    }

    void clearKeyAnalysis() noexcept
    {
        for (auto& lane : keyAa)
            for (auto& z : lane)
                z = {};
        std::memset (keyS1a, 0, sizeof (keyS1a));
        std::memset (keyS2a, 0, sizeof (keyS2a));
        std::memset (keyS1b, 0, sizeof (keyS1b));
        std::memset (keyS2b, 0, sizeof (keyS2b));
        std::memset (keyPow, 0, sizeof (keyPow));
        std::memset (accR, 0, sizeof (accR));
        std::memset (accI, 0, sizeof (accI));
        std::memset (accM, 0, sizeof (accM));
        std::memset (accK, 0, sizeof (accK));
        std::memset (crossR, 0, sizeof (crossR));
        std::memset (crossI, 0, sizeof (crossI));
        std::memset (slowM, 0, sizeof (slowM));
        std::memset (slowK, 0, sizeof (slowK));
        accCount = 0;
        for (auto& v : dlgKeyTop) v = 0.0f;
        dlgOverTime = 0.0f;
        dlgOver = false;
        std::memset (dlgMatched, 0, sizeof (dlgMatched));
        std::memset (dlgHearing, 0, sizeof (dlgHearing));
        std::memset (dlgHeard, 0, sizeof (dlgHeard));
        dlgCalCount = 0;
        std::fill (keyRing.begin(), keyRing.end(), 0.0f);
        keyClickDet = {};
        snapMixPow = snapKeyPow = snapDlgPeak = 0.0f;
    }

    //============================================================================== derived values
    /** Band kf of detector `from` has become band kt of detector `to` (see updateDerived()). */
    static void handBand (Det& from, int kf, Det& to, int kt) noexcept
    {
        for (int c = 0; c < kMaxChannels; ++c)
        {
            if (! (from.cut[c][kf] > 0.0f))
                continue;
            to.cut[c][kt] = std::max (to.cut[c][kt], from.cut[c][kf]);
            to.slowWanted[c][kt] = std::max (to.slowWanted[c][kt], from.slowWanted[c][kf]);
            to.earned[c][kt] = from.earned[c][kf];
            to.wasKept[c][kt] = from.wasKept[c][kf];
            to.chosenFor[c][kt] = from.chosenFor[c][kf];
            to.peakPower[c][kt] = from.peakPower[c][kf];
            to.persist[c][kt] = 1.0f;       // it had its notch: it does not have to earn it again
            from.cut[c][kf] = from.slowWanted[c][kf] = from.peakPower[c][kf] = 0.0f;
            from.earned[c][kf] = from.wasKept[c][kf] = false;
            from.chosenFor[c][kf] = 0;
        }
        to.ceilFrom[kt] = from.ceilK[kf];
    }

    /** Recomputes whatever depends on parameters that changed. Cheap; called at each tick. */
    void updateDerived() noexcept
    {
        bool focusChanged = dirtyAll || lowIn != lastLowIn;
        for (int m = 0; m < kNumModules; ++m)
            focusChanged = focusChanged || params.moduleOn[m] != lastModuleOn[m];
        for (int e = 0; e < kNumEdges; ++e)
            focusChanged = focusChanged || changed (params.edgeHz[e], lastEdgeHz[e]);
        for (int u = 0; u < kNumUpper; ++u)
            focusChanged = focusChanged || params.upperOn[u] != lastUpperOn[u] || changed (params.upperEdgeHz[u], lastUpperEdgeHz[u]);

        if (focusChanged)
        {
            ceilDirty = true;
            lastLowIn = lowIn;
            int mainWas[kDetBands], upperWas[kDetBands];
            std::memcpy (mainWas, main.moduleOfBand, sizeof (mainWas));
            std::memcpy (upperWas, upper.moduleOfBand, sizeof (upperWas));
            for (int m = 0; m < kNumModules; ++m)
                lastModuleOn[m] = params.moduleOn[m];
            for (int e = 0; e < kNumEdges; ++e)
            {
                lastEdgeHz[e] = params.edgeHz[e];
                edge[e] = std::clamp (params.edgeHz[e], e == 0 ? kEdgeLowestHz : kEdgeMinHz[e], kEdgeMaxHz[e]);
                if (e > 0)
                    edge[e] = std::max (edge[e], edge[e - 1] * 1.1f);
            }
            for (int u = 0; u < kNumUpper; ++u)
            {
                lastUpperOn[u] = params.upperOn[u];
                lastUpperEdgeHz[u] = params.upperEdgeHz[u];
                const int e = kNumEdges + u;
                edge[e] = std::max (std::clamp (params.upperEdgeHz[u], kUpperEdgeMinHz[u], kUpperEdgeMaxHz[u]), edge[e - 1] * 1.1f);
            }

            // A module works strictly inside its own edges, whatever its neighbours are doing.
            // What a module is compared with does not depend on the others either: Woof sees
            // everything, the rest never see the bass. Under 58.3 Hz there is a bell only while
            // Woof reaches under kEdgeMinHz[0]; Woof is then compared with nothing more than a
            // little under its own edge, so that what it does from 58.3 Hz up does not jump as
            // the edge crosses kEdgeMinHz[0].
            main.lo = lowIn ? 0 : kLowBands;
            for (int k = 0; k < main.n; ++k)
            {
                main.moduleOfBand[k] = -1;
                main.focusW[k] = 0.0f;
                main.runLow[k] = 0.0f;
                if (k > kLegacyLastFilter || (k < kLegacyFirstFilter && ! (lowWanted && lowIn)) || k < main.lo)
                    continue;
                // Under 58.3 Hz a bell is wider in octaves than the ones above (see buildFilters):
                // a band is in Woof only if its bell lies as far inside Woof's edge as one of the
                // usual width sitting right on the edge would.
                float reach = main.bandF[k];
                if (k < kLegacyFirstFilter)
                {
                    const float q = std::max (0.5f, tune.bellQ);
                    const float qHere = std::max (std::max (0.5f, tune.lowBellMinQ), q * main.bandF[k] / main.bandF[kLegacyFirstFilter]);
                    reach = main.bandF[k] * (1.0f - 0.5f / qHere) / (1.0f - 0.5f / q);
                }
                for (int m = 0; m < kNumModules; ++m)
                    if (params.moduleOn[m] && (m == Woof ? reach : main.bandF[k]) >= edge[m] && main.bandF[k] < edge[m + 1])
                    {
                        main.moduleOfBand[k] = m;
                        main.focusW[k] = 1.0f;
                        main.runLow[k] = m == Woof ? (lowIn ? 0.92f * std::min (edge[0], kEdgeMinHz[0]) : 0.0f) : edge[std::max (1, m - 1)];
                    }
            }
            // The upper ranges see everything the upper detector holds.
            for (int k = 0; k < upper.n; ++k)
            {
                upper.moduleOfBand[k] = -1;
                upper.focusW[k] = 0.0f;
                upper.runLow[k] = 0.0f;
                if (upper.base + k >= kNumFilters)
                    continue;
                for (int u = 0; u < kNumUpper; ++u)
                    if (params.upperOn[u] && upper.bandF[k] >= edge[kNumEdges - 1 + u] && upper.bandF[k] < edge[kNumEdges + u])
                    {
                        upper.moduleOfBand[k] = u;
                        upper.focusW[k] = 1.0f;
                    }
            }
            // Which range each bell belongs to (one that has just left its range keeps it while it lets go).
            for (int j = 0; j < kNumFilters; ++j)
            {
                fUpper[j] = false;
                if (j < main.n && main.moduleOfBand[j] >= 0)
                    filtRange[j] = main.moduleOfBand[j];
                else if (j >= upper.base && upper.moduleOfBand[j - upper.base] >= 0)
                {
                    filtRange[j] = kNumModules + upper.moduleOfBand[j - upper.base];
                    fUpper[j] = true;
                }
            }
            fQMoving = true;
            // A band that has changed range, or left its range, comes to the Max Cut that now
            // holds for it over a few milliseconds, as Max Cut itself moves (see Det::ceilLag).
            if (! dirtyAll)
            {
                for (int k = 0; k < main.n; ++k)
                    if (mainWas[k] >= 0 && mainWas[k] != main.moduleOfBand[k])
                        main.ceilFrom[k] = main.ceilK[k];
                for (int k = 0; k < upper.n; ++k)
                    if (upperWas[k] >= 0 && upperWas[k] != upper.moduleOfBand[k])
                        upper.ceilFrom[k] = upper.ceilK[k];
            }
            // A band that passes from Bark to the first upper range, or back, as the edge between
            // them is moved: its notch goes with it. What the detector that had it knew of it is
            // handed to the one that has it now, so the notch carries on from where it is, and it
            // moves to the new range's Max Cut over a few milliseconds (see Det::ceilLag).
            if (upperRun && ! dirtyAll)
                for (int j = upper.base; j < main.n && j < kNumFilters; ++j)
                {
                    const int ku = j - upper.base;
                    if (mainWas[j] >= 0 && main.moduleOfBand[j] < 0 && upperWas[ku] < 0 && upper.moduleOfBand[ku] >= 0)
                        handBand (main, j, upper, ku);
                    else if (upperWas[ku] >= 0 && upper.moduleOfBand[ku] < 0 && mainWas[j] < 0 && main.moduleOfBand[j] >= 0)
                        handBand (upper, ku, main, j);
                }
        }

        // Each range's Depth and Focus: its own while its amount is unlocked, everyone's otherwise.
        bool sharpnessChanged = focusChanged || changed (params.sharpness, lastSharpness);
        for (int r = 0; r < kNumRanges; ++r)
        {
            const bool locked = params.rangeAmountLocked[r];
            rDepth[r] = locked ? params.depth : params.rangeDepth[r];
            rSharpness[r] = locked ? params.sharpness : params.rangeSharpness[r];
            sharpnessChanged = sharpnessChanged || locked != lastAmountLocked[r] || (! locked && changed (params.rangeSharpness[r], lastRangeSharpness[r]));
            lastAmountLocked[r] = locked;
            lastRangeSharpness[r] = params.rangeSharpness[r];
        }

        if (sharpnessChanged)
        {
            // The reference for a band is the level of its surroundings: a ring around the band
            // that leaves out the band's own neighbourhood, so that a feature up to `inner` wide
            // stands clear of it. For every module but Woof the bass is left out
            // altogether: the bass is always louder than the low mids, and that must neither
            // hide honk nor count as it.
            lastSharpness = params.sharpness;
            for (Det* dp : { &main, &upper })
            {
                Det& D = *dp;
                // The weight depends only on the distance between two bands, and on the band's range's Focus.
                float ringWeight[kNumModules][kDetBands];
                for (int m = 0; m < D.numModules; ++m)
                {
                    float innerOct = tune.broadWidthOctaves
                                   * std::pow (tune.narrowWidthOctaves / tune.broadWidthOctaves, std::clamp (rSharpness[D.firstRange + m], 0.0f, 1.0f));
                    if (D.upper)
                        innerOct *= std::clamp (tune.upperWidthScale, 0.05f, 4.0f);     // locked or not
                    const float sigmaIn = std::max (0.4f, innerOct * (float) kBandsPerOctave / 2.3548f);
                    const float sigmaOut = sigmaIn * std::max (1.2f, tune.surroundRatio);
                    for (int d = 0; d < D.n; ++d)
                    {
                        const float dd = (float) d * (float) d;
                        ringWeight[m][d] = std::max (0.0f, std::exp (-0.5f * dd / (sigmaOut * sigmaOut)) - std::exp (-0.5f * dd / (sigmaIn * sigmaIn)));
                    }
                }

                for (int k = 0; k < D.n; ++k)
                {
                    const float contextLow = D.runLow[k] * 0.97f;
                    const float* rw = ringWeight[std::max (0, D.moduleOfBand[k])];
                    float sum = 0.0f;
                    D.refLo[k] = D.hi;
                    D.refHi[k] = -1;
                    for (int j = 0; j < D.n; ++j)
                        D.refW[k][j] = 0.0f;
                    for (int j = D.lo; j < D.hi; ++j)
                    {
                        const float w = (D.focusW[k] <= 0.0f || D.bandF[j] < contextLow) ? 0.0f : rw[std::abs (j - k)];
                        D.refW[k][j] = w;
                        sum += w;
                        if (w > 0.0f)
                        {
                            D.refLo[k] = std::min (D.refLo[k], j);
                            D.refHi[k] = j;
                        }
                    }
                    D.refValid[k] = sum > 1.0e-3f;
                    for (int j = D.lo; j < D.hi; ++j)
                        D.refW[k][j] = D.refValid[k] ? D.refW[k][j] / sum : 0.0f;
                }
            }
        }

        bool timingChanged = focusChanged;
        for (int r = 0; r < kNumRanges; ++r)
            timingChanged = timingChanged || params.rangeTimingLocked[r] != lastLocked[r]
                         || changed (params.rangeAttackMs[r], lastRangeAttack[r]) || changed (params.rangeReleaseMs[r], lastRangeRelease[r]);

        if (dirtyAll || changed (params.speed, lastSpeed))
        {
            timingChanged = true;
            lastSpeed = params.speed;
            const float s = std::clamp (params.speed, 0.0f, 1.0f);
            const double tickRate = fs / tickPeriod;
            attackSeconds = 0.001 * tune.attackSlowMs * std::pow (tune.attackFastMs / tune.attackSlowMs, s);
            attackC = onePoleCoef (0.001 * tune.attackSlowMs * std::pow (tune.attackFastMs / tune.attackSlowMs, s), tickRate);
        }

        if (dirtyAll || changed (params.releaseMs, lastRelease))
        {
            timingChanged = true;
            lastRelease = params.releaseMs;
            releaseC = onePoleCoef (0.001 * (double) std::clamp (params.releaseMs, 10.0f, 5000.0f), fs / tickPeriod);
        }

        if (timingChanged)
        {
            // A range whose timing is unlocked goes in and lets go at its own rates; every other
            // band at the ones Speed and Release give.
            const double tickRate = fs / tickPeriod;
            float rangeAttack[kNumRanges], rangeRelease[kNumRanges];
            double rangeAttackSeconds[kNumRanges];
            for (int r = 0; r < kNumRanges; ++r)
            {
                lastLocked[r] = params.rangeTimingLocked[r];
                lastRangeAttack[r] = params.rangeAttackMs[r];
                lastRangeRelease[r] = params.rangeReleaseMs[r];
                rangeAttackSeconds[r] = lastLocked[r] ? attackSeconds : 0.001 * (double) std::clamp (params.rangeAttackMs[r], 0.5f, 1000.0f);
                rangeAttack[r] = lastLocked[r] ? attackC : onePoleCoef (0.001 * (double) std::clamp (params.rangeAttackMs[r], 0.5f, 1000.0f), tickRate);
                rangeRelease[r] = lastLocked[r] ? releaseC : onePoleCoef (0.001 * (double) std::clamp (params.rangeReleaseMs[r], 10.0f, 5000.0f), tickRate);
            }
            for (Det* dp : { &main, &upper })
            {
                Det& D = *dp;
                for (int k = 0; k < D.n; ++k)
                {
                    const int m = D.moduleOfBand[k];
                    D.attackCk[k] = m >= 0 ? rangeAttack[D.firstRange + m] : attackC;
                    D.releaseCk[k] = m >= 0 ? rangeRelease[D.firstRange + m] : releaseC;
                }
            }
            // An upper range's notch has to be earned over seconds (Tuning::upperPersistSeconds), and
            // that time goes with the range's attack: at the attack Speed gives in the middle of
            // its travel it is as set, shorter with a faster attack and longer with a slower one
            // (an eighth to four times).
            {
                const double middle = 0.001 * std::sqrt ((double) std::max (0.01f, tune.attackSlowMs) * (double) std::max (0.01f, tune.attackFastMs));
                for (int k = 0; k < upper.n; ++k)
                {
                    const int m = upper.moduleOfBand[k];
                    const double ratio = m >= 0 ? std::clamp (rangeAttackSeconds[kNumModules + m] / middle, 0.125, 4.0) : 1.0;
                    upper.persistCk[k] = onePoleCoef (ratio * (double) std::clamp (tune.upperPersistSeconds, 0.05f, 60.0f), tickRate);
                }
            }
            // Under 58.3 Hz a notch goes in more slowly, as far as its bell is wider in octaves.
            for (int k = 0; k < kLegacyFirstFilter; ++k)
            {
                const int m = main.moduleOfBand[k];
                const double scale = std::clamp ((double) (main.bandF[kLegacyFirstFilter] / main.bandF[k]), 1.0, (double) std::max (1.0f, tune.lowAttackMaxScale));
                main.attackCk[k] = onePoleCoef (scale * (m >= 0 ? rangeAttackSeconds[m] : attackSeconds), tickRate);
            }
        }

        if (dirtyAll || focusChanged)
        {
            // How close two notches may sit: a quarter of an octave, and under 58.3 Hz as much
            // more as the bells are wider.
            const int spacing = std::max (1, (int) std::lround (tune.notchSpacingOctaves * (float) kBandsPerOctave));
            for (int k = 0; k < kDetBands; ++k)
            {
                upper.spacingK[k] = spacing;
                main.spacingK[k] = k < kLegacyFirstFilter ? std::max (spacing, (int) std::lround ((float) spacing * main.bandF[kLegacyFirstFilter] / std::max (1.0f, main.bandF[k])))
                                                          : spacing;
            }
        }

        if (dirtyAll)
        {
            const double tickRate = fs / tickPeriod;
            levelAttackC = onePoleCoef (0.001 * tune.levelAttackMs, tickRate);
            levelReleaseC = onePoleCoef (0.001 * tune.levelReleaseMs, tickRate);
            peakC = onePoleCoef (0.001 * tune.peakTimeMs, tickRate);
            ceilingC = onePoleCoef (0.015, tickRate);

            moveC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.moveReleaseMs), tickRate);
            unsettledC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.unsettledReleaseMs), tickRate);
            earnTicks = std::clamp ((int) std::lround (0.001 * tune.earnMs * tickRate), 0, 60000);
            closeC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.thresholdCloseMs), tickRate);
            movedShare = std::exp (-kLn10Over10 * std::clamp (tune.movedWithinDb, 0.0f, 60.0f));
            peakFade = (float) std::exp (-1.0 / (1.0 * tickRate));      // what "as strong as it was" looks back over: a second
            steadySmoothC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.steadySmoothMs), tickRate);
            steadyRiseC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.steadyRiseMs), tickRate);
            steadyFallC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.steadyFallMs), tickRate);
            steadyReach = std::clamp ((int) std::lround (tune.steadyLumpBands), 0, 24);
            steadyMarginDb = tune.steadyLumpMarginDb;
            upperSmoothC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.upperSmoothMs), tickRate);
            upperRiseC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.upperRiseMs), tickRate);
            upperFallC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.upperFallMs), tickRate);
            main.lumpReach = steadyReach;
            main.lumpMargin = steadyMarginDb;
            main.smoothC = steadySmoothC;
            main.riseC = steadyRiseC;
            main.fallC = steadyFallC;
            soloFadeLength = std::max (1, (int) std::lround (0.001 * (double) std::clamp (tune.soloFadeMs, 0.0f, 1000.0f) * fs));
            persistLo = std::clamp (tune.upperPersistStart, 0.0f, 0.98f);
            persistInvSpan = 1.0f / std::max (0.01f, std::clamp (tune.upperPersistFull, 0.0f, 1.0f) - persistLo);
            onsetC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.upperOnsetMs), tickRate);
            subPowC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.subGuardMs), fa);
            lowCeil = std::clamp (tune.lowMaxCutDb, 0.0f, kCeilingMaxDb);
            lowWarmTicks = std::max (1, (int) std::lround (0.300 * tickRate));
            upperWarmTicks = std::max (2, (int) std::lround (0.150 * tickRate));
            upperWarmSkip = std::max (1, (int) std::lround (0.020 * tickRate));
            fQStep = (float) (1.0 / std::max (1.0, 0.050 * tickRate));
            ceilDirty = true;

            guardSnapEvery = std::max (1, (int) std::lround (0.001 * std::max (1.0f, tune.guardLagMs) * tickRate / kGuardLagSteps));
            guardRatio = std::exp (kLn10Over10 * std::clamp (tune.guardRiseDb, 0.5f, 40.0f));
            guardFloor = std::exp (kLn10Over10 * std::clamp (tune.guardFloorDb, -80.0f, 0.0f));
            guardCeiling = std::exp (kLn10Over10 * (std::clamp (tune.guardCeilingDb, -40.0f, 40.0f) - kFullScaleSineOffsetDb));
            guardAvgC = onePoleCoef (0.001 * std::max (1.0f, tune.guardAverageMs), tickRate / guardSnapEvery);
            guardLevelC = onePoleCoef (0.001 * std::max (1.0f, tune.guardLevelMs), tickRate);
            guardHoldTicks = std::max (1, (int) std::lround (0.001 * tune.guardHoldMs * tickRate));
            guardConfirmTicks = std::clamp ((int) std::lround (0.001 * tune.guardConfirmMs * tickRate), 1, guardHoldTicks);
            guardRefractoryTicks = std::max (1, (int) std::lround (0.001 * tune.guardRefractoryMs * tickRate));
            guardFallen = std::exp (-kLn10Over10 * std::clamp (tune.guardDecayDb, 0.0f, 40.0f));
            guardBack = std::exp (kLn10Over10 * std::clamp (tune.guardBackDb, 0.0f, 40.0f));
            guardLiftC = onePoleCoef (0.001 * std::max (0.5f, tune.guardLiftMs), tickRate);
            guardReturnStep = (float) (1.0 / std::max (1.0, 0.001 * tune.guardReturnMs * tickRate));
            guardDutyC = onePoleCoef ((double) std::max (0.25f, tune.guardDutySeconds), tickRate);
            guardOverLo = std::exp (kLn10Over10 * std::clamp (tune.guardOverStartDb, 0.0f, 40.0f));
            guardOverSpan = std::max (1.0e-3f, std::exp (kLn10Over10 * std::clamp (tune.guardOverFullDb, 0.0f, 60.0f)) - guardOverLo);
            guardEaseShare = std::clamp (tune.guardEase, 0.0f, 1.0f);
            guardEaseFallC = onePoleCoef (0.001 * std::max (1.0f, tune.guardEaseFallMs), tickRate);
            main.guardFirst = main.gLo;
            while (main.guardFirst < main.gHi - 8 && main.bandF[main.guardFirst] < tune.guardLowHz)
                ++main.guardFirst;
            upper.guardFirst = 0;

            {
                const float full = std::clamp (tune.dialogueFullDb, -40.0f, 20.0f);
                const float start = std::min (std::clamp (tune.dialogueStartDb, -60.0f, 20.0f), full - 0.1f);
                dlgLo = std::exp (kLn10Over10 * start);
                dlgInvSpan = 1.0f / (std::exp (kLn10Over10 * full) - dlgLo);
                dlgSpread = std::clamp (tune.dialogueSpread, 0.0f, 1.0f);
                dlgAttackC = onePoleCoef (0.001 * std::max (1.0f, tune.dialogueAttackMs), tickRate);
                dlgReleaseC = onePoleCoef (0.001 * std::max (1.0f, tune.dialogueReleaseMs), tickRate);
                dlgGsqMax = std::exp (kLn10Over10 * std::clamp (tune.dialogueTrimMaxDb, 0.0f, 40.0f));
                dlgGsqMin = std::exp (kLn10Over10 * std::clamp (tune.dialogueTrimMinDb, -80.0f, 0.0f));
                const double avg = 0.001 * (double) std::clamp (tune.dialogueGainMs, 50.0f, 5000.0f);
                dlgAvgC = onePoleCoef (avg, tickRate);
                dlgGainC = onePoleCoef (0.3 * avg, tickRate / kDialogueTrimEvery);
                dlgFitUpC = onePoleCoef (0.5 * avg, tickRate / kDialogueTrimEvery);
                dlgFitDownC = onePoleCoef (3.0 * avg, tickRate / kDialogueTrimEvery);
                dlgMatchRatio = std::max (0.0f, tune.dialogueMatchRatio);
                dlgOverShare = std::clamp (tune.dialogueOverShare, 0.1f, 1.0f);
                dlgOverSeconds = std::max (0.05f, tune.dialogueOverSeconds);
                dlgTickSeconds = (float) (1.0 / tickRate);
                // Two unrelated signals in one band still move together a little over a finite
                // time: by 1 / (1 + the averaging time x the band's width x a constant) of the
                // product of their powers (measured with unrelated noise on mix and key).
                for (int k = 0; k < kBankBands; ++k)
                    dlgChance[k] = k < kNumBands ? kChanceFactor / (1.0f + (float) (kChanceSlope * avg * 0.0578 * (double) bandF[k])) : 0.0f;
                // A key that is a little out of time with the mix: a band's two filter sections
                // remember for about as long as the band is narrow, so the higher the band the
                // less of what the two share is found. (1 + x) e^-x in amplitude, x = pi x one
                // section's width x the delay.
                for (int t = 0; t < kNumKeyDelays; ++t)
                    for (int k = 0; k < kBankBands; ++k)
                    {
                        const double x = kPi * 0.0898 * (double) bandF[std::min (k, kNumBands - 1)] * 0.001 * (double) kKeyDelaysMs[t];
                        const double kept = (1.0 + x) * std::exp (-x);
                        dlgKept[t][k] = (float) (kept * kept);
                    }
                snapDlgAtkC = onePoleCoef (0.001 * (double) std::max (0.05f, tune.snapDialogueAttackMs), fs);
                snapDlgRelC = onePoleCoef (0.001 * (double) std::max (1.0f, tune.snapDialogueReleaseMs), fs);
            }
            diffFadeLength = std::max (1, (int) std::lround (0.001 * (double) std::clamp (tune.diffFadeMs, 0.0f, 2000.0f) * fs));

            const double lo = std::max (200.0, (double) tune.clickLowHz), hi = std::max (lo * 1.2, (double) tune.clickHighHz);
            clickBand.set (lo, hi, fs);
            lowerBand.set (lo / 4.5, lo / 1.8, fs);
            upperBand.set (hi * 1.6, hi * 3.0, fs);
            clickFastRel = onePoleCoef (0.002, fs);
            clickSlowC = onePoleCoef (0.001 * std::max (1.0f, tune.clickBodyMs), fs);
            clickAttackC = onePoleCoef (0.0001, fs);
            clickReleaseC = onePoleCoef (0.001 * std::max (0.5f, tune.clickReleaseMs), fs);
            buildFilters();
            for (int c = 0; c < kMaxChannels; ++c)
                for (int j = 0; j < kNumFilters; ++j)
                    if (! filt[c][j].active)
                        filt[c][j].a1 = filt[c][j].a1Target = fA1Flat[j];
        }

        // The upper detector's steady level: its own times, or Steady's where those are longer.
        {
            const bool steady = params.detection == Detection::steady;
            upper.lumpReach = std::clamp ((int) std::lround (tune.upperLumpBands), 0, 24);
            upper.lumpMargin = tune.upperLumpMarginDb;
            upper.smoothC = steady ? std::min (upperSmoothC, steadySmoothC) : upperSmoothC;
            upper.riseC = steady ? std::min (upperRiseC, steadyRiseC) : upperRiseC;
            upper.fallC = steady ? std::min (upperFallC, steadyFallC) : upperFallC;
        }

        dirtyAll = false;
    }

    void buildFilters() noexcept
    {
        invQ = 1.0 / std::max (0.5, (double) tune.bellQ);
        invQUpper = 1.0 / std::max (0.5, (double) tune.upperBellQ);
        for (int j = 0; j < kNumFilters; ++j)
        {
            // Under 58.3 Hz the Q falls with the frequency: the bell stays as wide in Hz.
            fInvQ[j] = j >= kLegacyFirstFilter ? invQ
                                               : std::min (1.0 / std::max (0.5, (double) tune.lowBellMinQ), invQ * (double) allF[kLegacyFirstFilter] / (double) allF[j]);
            const double g = (double) fG[j];
            fA1Flat[j] = (float) (1.0 / (1.0 + g * (g + fInvQ[j])));
        }
    }

    //============================================================================== analysis
    // The analysis is done in two passes per chunk. The anti-alias low-pass runs on every channel
    // at once, four channels to a vector (it is the same filter on each), and keeps one sample in
    // `decim`. The band bank then takes each treated channel's analysis samples in turn. Each
    // channel gets exactly the arithmetic it would get on its own, so mono and stereo are
    // unchanged by this and a 7.1.4 costs far less than six stereo instances.

    /** Low-passes `n` full-rate samples of channels 0 to nch - 1 from offset `done`, and writes
        each channel's analysis samples to decimated[c] (numDecimated of them) and its programme
        power. `phase` is the decimation phase at the start of the chunk. An LFE goes through the
        low-pass with the rest, as that is cheaper than leaving its lane out, but nothing reads it. */
    void antiAlias (float* const* io, int done, int n, int nch, int phase) noexcept
    {
        static_assert (kMaxChannels == 3 * kLanes);
        switch ((nch + kLanes - 1) / kLanes)
        {
            case 1:  antiAliasGroups<1> (io, done, n, nch, phase); break;
            case 2:  antiAliasGroups<2> (io, done, n, nch, phase); break;
            default: antiAliasGroups<3> (io, done, n, nch, phase); break;
        }
    }

    /** antiAlias() for G groups of kLanes channels. All of them go through each sample together,
        so the groups' filters overlap in time instead of waiting on one another. */
    template <int G>
    void antiAliasGroups (float* const* io, int done, int n, int nch, int phase) noexcept
    {
        constexpr int W = G * kLanes;
        float z[4][4][W];           // section, (x1, x2, y1, y2), lane
        for (int g = 0; g < G; ++g)
            for (int st = 0; st < 4; ++st)
                for (int v = 0; v < 4; ++v)
                    for (int l = 0; l < kLanes; ++l)
                        z[st][v][g * kLanes + l] = aaZ[g][st][v][l];
        const float* in[W];
        for (int l = 0; l < W; ++l)
            in[l] = l < nch ? io[l] + done : zeros;     // lanes past the last channel read silence
        float pp[W];
        for (int l = 0; l < W; ++l)
            pp[l] = programPower[l];

        int ph = phase, m = 0;
        for (int i = 0; i < n; ++i)
        {
            float x[W];
            for (int l = 0; l < W; ++l)
            {
                x[l] = in[l][i];
                if (! (std::abs (x[l]) < 1.0e8f))     // false for NaN and infinity: keep them out of the analysis
                    x[l] = 0.0f;
            }
            if (useAa)
            {
                for (int st = 0; st < 4; ++st)
                {
                    const auto& q = aa[st];
                    float* zx1 = z[st][0]; float* zx2 = z[st][1]; float* zy1 = z[st][2]; float* zy2 = z[st][3];
                    for (int l = 0; l < W; ++l)
                    {
                        const float y = q.b0 * x[l] + q.b1 * zx1[l] + q.b2 * zx2[l] - q.a1 * zy1[l] - q.a2 * zy2[l];
                        zx2[l] = zx1[l]; zx1[l] = x[l]; zy2[l] = zy1[l]; zy1[l] = y;
                        x[l] = y;
                    }
                }
            }

            if (ph == 0)
            {
                for (int l = 0; l < W; ++l)
                {
                    pp[l] += programC * (x[l] * x[l] - pp[l]);
                    decimated[l][m] = x[l];
                }
                ++m;
            }

            if (++ph >= decim)
                ph = 0;
        }

        for (int g = 0; g < G; ++g)
            for (int st = 0; st < 4; ++st)
                for (int v = 0; v < 4; ++v)
                    for (int l = 0; l < kLanes; ++l)
                        aaZ[g][st][v][l] = z[st][v][g * kLanes + l];
        for (int l = 0; l < W; ++l)
            programPower[l] = pp[l];
        numDecimated = m;
    }

    /** Runs channel c's analysis samples from this chunk through every band. The bands do not
        depend on one another, so the inner loop vectorises; the bank is padded to a multiple of
        the vector width with bands that do nothing. */
    void bandBank (int c, int m) noexcept
    {
        bandBankOn (s1a[c], s2a[c], s1b[c], s2b[c], power[c], decimated[c], m);
    }

    /** The same on any set of states: a channel's, or the dialogue sidechain's. */
    void bandBankOn (float* __restrict a1, float* __restrict a2, float* __restrict b1, float* __restrict b2,
                     float* __restrict pw, const float* __restrict xs, int m) noexcept
    {
        const float* __restrict ka1 = bpA1;
        const float* __restrict ka2 = bpA2;
        const float* __restrict ka3 = bpA3;
        const float* __restrict kk = bpK;
        const float* __restrict ke = envC;

        for (int i = 0; i < m; ++i)
        {
            const float x = xs[i];
            for (int k = 0; k < kBankBands; ++k)
            {
                const float ca1 = ka1[k], ca2 = ka2[k], ca3 = ka3[k], ck = kk[k];

                float v3 = x - a2[k];
                float v1 = ca1 * a1[k] + ca2 * v3;
                float v2 = a2[k] + ca2 * a1[k] + ca3 * v3;
                a1[k] = 2.0f * v1 - a1[k];
                a2[k] = 2.0f * v2 - a2[k];
                const float y1 = ck * v1;

                v3 = y1 - b2[k];
                v1 = ca1 * b1[k] + ca2 * v3;
                v2 = b2[k] + ca2 * b1[k] + ca3 * v3;
                b1[k] = 2.0f * v1 - b1[k];
                b2[k] = 2.0f * v2 - b2[k];
                const float y2 = ck * v1;

                pw[k] += ke[k] * (y2 * y2 - pw[k]);
            }
        }
    }

    /** bandBankOn(), keeping every band's output for the chunk in ys (m rows), and in qs, if it
        is given, the output a quarter of a cycle behind. The same arithmetic for pw. */
    void bandBankKeep (float* __restrict a1, float* __restrict a2, float* __restrict b1, float* __restrict b2,
                       float* __restrict pw, const float* __restrict xs, int m,
                       float (* __restrict ys)[kBankBands], float (* __restrict qs)[kBankBands]) noexcept
    {
        const float* __restrict ka1 = bpA1;
        const float* __restrict ka2 = bpA2;
        const float* __restrict ka3 = bpA3;
        const float* __restrict kk = bpK;
        const float* __restrict ke = envC;

        for (int i = 0; i < m; ++i)
        {
            const float x = xs[i];
            float* __restrict yo = ys[i];
            float* __restrict qo = qs != nullptr ? qs[i] : spareBand;
            for (int k = 0; k < kBankBands; ++k)
            {
                const float ca1 = ka1[k], ca2 = ka2[k], ca3 = ka3[k], ck = kk[k];

                float v3 = x - a2[k];
                float v1 = ca1 * a1[k] + ca2 * v3;
                float v2 = a2[k] + ca2 * a1[k] + ca3 * v3;
                a1[k] = 2.0f * v1 - a1[k];
                a2[k] = 2.0f * v2 - a2[k];
                const float y1 = ck * v1;

                v3 = y1 - b2[k];
                v1 = ca1 * b1[k] + ca2 * v3;
                v2 = b2[k] + ca2 * b1[k] + ca3 * v3;
                b1[k] = 2.0f * v1 - b1[k];
                b2[k] = 2.0f * v2 - b2[k];
                const float y2 = ck * v1;

                pw[k] += ke[k] * (y2 * y2 - pw[k]);
                yo[k] = y2;
                qo[k] = ck * v2;
            }
        }
    }

    /** What each analysed channel and each key channel had in common in this chunk, band by band. */
    void keyProducts (int m) noexcept
    {
        for (int l = 0; l < dlgLanes; ++l)
        {
            float* __restrict kAcc = accK[l];
            for (int i = 0; i < m; ++i)
            {
                const float* __restrict ky = keyY[l][i];
                for (int k = 0; k < kBankBands; ++k)
                    kAcc[k] += ky[k] * ky[k];
            }
        }
        for (int a = 0; a < numAnalysed; ++a)
        {
            const int c = analysed[a];
            float* __restrict mAcc = accM[c];
            for (int i = 0; i < m; ++i)
            {
                const float* __restrict y = bankY[c][i];
                for (int k = 0; k < kBankBands; ++k)
                    mAcc[k] += y[k] * y[k];
            }
            for (int l = 0; l < dlgLanes; ++l)
            {
                float* __restrict r = accR[c][l];
                float* __restrict q = accI[c][l];
                for (int i = 0; i < m; ++i)
                {
                    const float* __restrict y = bankY[c][i];
                    const float* __restrict ky = keyY[l][i];
                    const float* __restrict kq = keyQ[l][i];
                    for (int k = 0; k < kBankBands; ++k)
                    {
                        r[k] += y[k] * ky[k];
                        q[k] += y[k] * kq[k];
                    }
                }
            }
        }
        accCount += m;
    }

    /** With more than two channels: the programme level of the stereo fold-down, from the
        analysis samples every channel recorded in this chunk. */
    void foldDown() noexcept
    {
        for (int i = 0; i < numDecimated; ++i)
        {
            float l = 0.0f, r = 0.0f;
            for (int a = 0; a < numAnalysed; ++a)
            {
                const int c = analysed[a];
                l += foldL[c] * decimated[c][i];
                r += foldR[c] * decimated[c][i];
            }
            foldPowerL += programC * (l * l - foldPowerL);
            foldPowerR += programC * (r * r - foldPowerR);
        }
    }
    //============================================================================== detector
    /** Band powers in, wanted cut per band out (dB, >= 0, before time smoothing). With `steady`
        (Detection::steady: each band's steady level, dB), the excess is taken on that and must
        also clear the floor drawn under it; the parent rule and the silence test still read p. */
    void wantedCuts (const Det& D, const float* p, float* out, const float* steady = nullptr, const float* lowSteady = nullptr,
                     const float* persist = nullptr, float* proud = nullptr) const noexcept
    {
        // (The upper detector: `persist` is the share of the last few seconds each band stood
        // clear, which scales what is asked for, and `proud` is written with whether it does now.)
        if (proud != nullptr)
            std::fill (proud + D.lo, proud + D.hi, 0.0f);
        const int lo = D.lo, hi = D.hi;
        float level[kDetBands], flat[kDetBands], comp[kDetBands];
        float steadyLevel[kDetBands], lumpFloor[kDetBands];
        float slowLevel[kDetBands], slowComp[kDetBands];

        float loudest = -200.0f;
        for (int k = lo; k < hi; ++k)
            level[k] = 10.0f * std::log10 (p[k] + 1.0e-14f) + kFullScaleSineOffsetDb;
        for (int k = D.gLo; k < D.gHi; ++k)
            loudest = std::max (loudest, level[k]);

        if (loudest < kSilenceDb)
        {
            std::fill (out + lo, out + hi, 0.0f);
            return;
        }

        // Empty bands must not drag the tilt fit or the parent test around.
        const float floorDb = loudest - 70.0f;
        for (int k = lo; k < hi; ++k)
            level[k] = std::max (level[k], floorDb);

        // What the excess over the surroundings is taken on: the levels now, or the steady levels.
        const float* lv = level;
        if (steady != nullptr)
        {
            for (int k = lo; k < hi; ++k)
                steadyLevel[k] = std::max (steady[k], floorDb);
            lv = steadyLevel;
            // The floor under the steady spectrum: each band no higher than the mean of the two
            // bands m away, for m = 1 up to steadyReach in turn. A peak narrower than the reach is
            // cut off by it; a lift as wide as the reach or wider is left in the floor.
            std::memcpy (lumpFloor + lo, steadyLevel + lo, sizeof (float) * (size_t) (hi - lo));
            float before[kDetBands];
            for (int m = 1; m <= D.lumpReach; ++m)
            {
                std::memcpy (before + lo, lumpFloor + lo, sizeof (float) * (size_t) (hi - lo));
                for (int k = lo + m; k + m < hi; ++k)
                    lumpFloor[k] = std::min (before[k], 0.5f * (before[k - m] + before[k + m]));
            }
        }

        // Overall tilt: a mix falls away with frequency, and that slope is not honk.
        float slope = 0.0f, intercept = 0.0f;
        if (tune.detrend)
        {
            float n = 0.0f, meanK = 0.0f, meanL = 0.0f;
            for (int k = lo; k < hi; ++k)
                if (D.refValid[k]) { n += 1.0f; meanK += (float) (k - lo); meanL += lv[k]; }
            if (n >= 6.0f)
            {
                meanK /= n; meanL /= n;
                float sxy = 0.0f, sxx = 0.0f;
                for (int k = lo; k < hi; ++k)
                    if (D.refValid[k])
                    {
                        const float dk = (float) (k - lo) - meanK;
                        sxy += dk * (lv[k] - meanL);
                        sxx += dk * dk;
                    }
                slope = std::clamp (sxy / sxx, -6.0f / (float) kBandsPerOctave, 0.0f);   // dB per band; at most 6 dB per octave
                intercept = meanL - slope * meanK;
            }
        }

        const float alpha = std::clamp (tune.referenceExponent, 0.1f, 1.0f);
        // The bands under 58.3 Hz are always judged on steady levels (lowSteady, when Detection
        // is Fast): each against its surroundings' steady levels, so that sub-bass has to stay
        // for about a second before it is taken for build-up. A hit down there is over by then.
        if (lowSteady != nullptr)
            for (int k = lo; k < hi; ++k)
            {
                slowLevel[k] = std::max (lowSteady[k], floorDb);
                slowComp[k] = std::exp (alpha * kLn10Over10 * slowLevel[k]);
            }
        if (alpha >= 1.0f && ! tune.detrend && steady == nullptr)
        {
            // The usual case: the reference is an average of power, and the levels came from the
            // powers, so there is nothing to convert back.
            const float floorPower = std::exp (kLn10Over10 * floorDb);
            for (int k = lo; k < hi; ++k)
            {
                flat[k] = level[k];
                comp[k] = std::max (floorPower, 2.0f * (p[k] + 1.0e-14f));   // 2 = the 3.01 dB sine offset
            }
        }
        else
        {
            for (int k = lo; k < hi; ++k)
            {
                flat[k] = lv[k] - (intercept + slope * (float) (k - lo));
                comp[k] = std::exp (alpha * kLn10Over10 * flat[k]);
            }
        }

        const float deadZone = D.upper ? tune.upperDeadZoneDb : tune.deadZoneDb, knee = std::max (0.01f, tune.kneeDb);
        float slopeOfModule[kNumModules];      // each range's own Depth, or everyone's
        for (int m = 0; m < D.numModules; ++m)
            slopeOfModule[m] = std::clamp (rDepth[D.firstRange + m], 0.0f, 1.0f) * tune.depthSlope;
        const float parentSpan = std::max (0.1f, tune.parentFullDb - tune.parentStartDb);
        const float parentRule = D.upper ? tune.upperParentRule : tune.parentRule;

        for (int k = lo; k < hi; ++k)
        {
            const float slopeOfCut = D.moduleOfBand[k] >= 0 ? slopeOfModule[D.moduleOfBand[k]] : 0.0f;
            const float ceiling = D.ceilK[k];
            if (D.focusW[k] <= 0.0f || slopeOfCut <= 0.0f || ! D.refValid[k])
            {
                out[k] = 0.0f;
                continue;
            }

            // Four running sums, so the additions do not wait on one another.
            float r0 = 0.0f, r1 = 0.0f, r2 = 0.0f, r3 = 0.0f;
            const float* w = D.refW[k];
            int j = D.refLo[k];
            const int end = D.refHi[k] + 1;
            const bool lowBand = ! D.upper && k < kLegacyFirstFilter;
            float excess;
            if (lowBand && lowSteady != nullptr)
            {
                float r = 0.0f;
                for (; j < end; ++j)
                    r += w[j] * slowComp[j];
                excess = slowLevel[k] - (10.0f / alpha) * std::log10 (r + 1.0e-20f);
            }
            else
            {
                for (; j + 4 <= end; j += 4)
                {
                    r0 += w[j] * comp[j];
                    r1 += w[j + 1] * comp[j + 1];
                    r2 += w[j + 2] * comp[j + 2];
                    r3 += w[j + 3] * comp[j + 3];
                }
                for (; j < end; ++j)
                    r0 += w[j] * comp[j];
                const float ref = (r0 + r1) + (r2 + r3);
                excess = flat[k] - (10.0f / alpha) * std::log10 (ref + 1.0e-20f);
            }
            // (Not under 58.3 Hz: the bands there are wide enough to overlap, so that any peak
            // looks as wide as the floor reaches.)
            if (steady != nullptr && D.lumpReach > 0 && ! lowBand)
                excess = std::min (excess, steadyLevel[k] - lumpFloor[k] + D.lumpMargin);

            // Soft knee around the dead zone.
            const float x = excess - deadZone;
            float over;
            if (x <= -0.5f * knee)      over = 0.0f;
            else if (x >= 0.5f * knee)  over = x;
            else                        over = (x + 0.5f * knee) * (x + 0.5f * knee) / (2.0f * knee);

            // Parent rule: added harmonics always sit above something stronger at a subharmonic.
            // A band that is the lowest strong thing around (a fundamental) is left alone.
            float eligible = 1.0f;
            // Bands in the lowest octave of the analysis have no band an octave below to look at;
            // they are taken as eligible.
            if (parentRule > 0.0f && k - D.gLo >= kBandsPerOctave)
            {
                static constexpr int below[] = { 12, 19, 24, 28 };     // octave, twelfth, two octaves, 5th harmonic
                float parent = -200.0f;
                for (int b : below)
                    if (k - b >= D.gLo)
                        parent = std::max (parent, level[k - b]);
                const float e = std::clamp ((parent - level[k] - tune.parentStartDb) / parentSpan, 0.0f, 1.0f);
                eligible = 1.0f - std::clamp (parentRule, 0.0f, 1.0f) * (1.0f - e);
            }

            out[k] = std::min (ceiling, slopeOfCut * over * eligible * D.focusW[k]);
            if (persist != nullptr)
            {
                proud[k] = std::min (1.0f, 2.0f * over);       // fully proud from about the dead zone up
                out[k] *= smoothstep ((persist[k] - persistLo) * persistInvSpan);
            }
        }
    }

    void smoothCuts (Det& D, int c, const float* wanted) noexcept
    {
        const int lo = D.lo, hi = D.hi;
        auto& guards = D.guards;
        auto& cut = D.cut;
        const float* attackCk = D.attackCk;
        const float* releaseCk = D.releaseCk;
        const bool* evict = D.evict;
        const float* quickC = D.quickC;
        if (D.dlgActive[c] || D.dlgTaking[c])
        {
            // How far the state below has taken in what the dialogue takes off: the same step,
            // at the same rate, as each band's cut is about to make.
            const float rate = guards[c].held > 0.0f ? 1.0f - guards[c].held : 1.0f;
            bool any = false;
            for (int k = lo; k < hi; ++k)
            {
                const float down = evict[k] ? std::max (attackCk[k], releaseCk[k]) : std::max (releaseCk[k], quickC[k]);
                const float coef = wanted[k] > cut[c][k] ? attackCk[k] : down;
                float& h = D.dlgTaken[c][k];
                h += rate * coef * (D.dlgEnv[c][k] - h);
                if (! (h >= 1.0e-4f) && D.dlgEnv[c][k] <= 0.0f)
                    h = 0.0f;
                any = any || h > 0.0f;
            }
            D.dlgTaking[c] = any;
        }
        if (guards[c].held > 0.0f)
        {
            // An impact is sounding: the detector's own state moves only as far as the guard
            // lets it. No notch grows into the impact, and what was decided before it is still
            // there after it.
            const float rate = 1.0f - guards[c].held;
            for (int k = lo; k < hi; ++k)
            {
                float& s = cut[c][k];
                const float down = evict[k] ? std::max (attackCk[k], releaseCk[k]) : std::max (releaseCk[k], quickC[k]);
                const float coef = wanted[k] > s ? attackCk[k] : down;
                s += rate * coef * (wanted[k] - s);
                if (! (s >= 1.0e-4f))
                    s = 0.0f;
                s = std::min (s, D.ceilK[k]);
            }
            return;
        }
        for (int k = lo; k < hi; ++k)
        {
            float& s = cut[c][k];
            const float down = evict[k] ? std::max (attackCk[k], releaseCk[k]) : std::max (releaseCk[k], quickC[k]);
            const float coef = wanted[k] > s ? attackCk[k] : down;
            s += coef * (wanted[k] - s);
            if (! (s >= 1.0e-4f))       // also catches NaN
                s = 0.0f;
            s = std::min (s, D.ceilK[k]);   // only bites while Max Cut is being turned down
        }
    }

    /** The impact guard's detector, once per tick, on the band powers detector `c` works from
        (what every channel shares when they are linked, a channel's own when they are not).

        An impact (an explosion, a hit, a slam) comes up across the whole spectrum at once. A note,
        a chord or a resonance comes up in a few bands. So: count the bands that stand guardRiseDb
        or more above where they were. "Where it was" is the band's own short average, taken a lag
        ago so that the rise itself is not in it (about 50 to 250 ms back), and never less than a
        floor set by the level of the whole range, so that an empty band does not count for having
        gone from nothing to next to nothing. When at least guardShare of the bands have risen
        together, something has landed, and the guard comes up, quickly.

        While it is up, the detector's own state is held: no notch grows into the impact, and
        what was decided before it is still there after it. A notch that is already open is
        eased off as far as the impact stands over what was there before it landed, in the
        notch's own band or across the whole range, whichever is more (not at all up to
        guardOverStartDb over, fully from guardOverFullDb). A notch under an impact that has
        taken its band over would be cutting the impact, and what it was put there for cannot
        be heard under it; one on a band where the old sound still leads, under a hit that is
        no louder than the passage, stays as it is and goes on doing its job. As the impact
        dies away the notches come back with it, so nothing is switched.

        Meanwhile the level of the guard's bands is watched (averaged over guardLevelMs). An
        impact dies away: once the level is guardDecayDb under the highest it reached, it was
        one, and the guard stays up until guardHoldMs after the landing. If the level has not
        fallen by guardConfirmMs (a cut-in, a chord, a wall of sound starting), it was an entry,
        and the guard lets go then. Either way it lets go as soon as the level is back within
        guardBackDb of what was there before, and in a straight line over guardReturnMs.

        It cannot switch the plug-in off through a busy passage. The average a band is compared
        with catches up with a new level in a couple of hundred milliseconds, so a passage that
        is loud all the time raises nothing; a hit inside it is over as soon as the level is back
        to the passage's own, and touches only the bands it stood out in; nothing new can land
        for guardRefractoryMs after a landing; and the share
        of the last few seconds the guard was up is kept: past two thirds of guardDutyLimit each
        new landing holds for less, and at the limit for nothing. Nothing counts while the
        programme is under the Threshold, where there is no cut to keep out. Needs no lookahead:
        it uses the analysis bands that are there anyway. */
    void guardTick (Det& D, int c, const float* p, bool acting) noexcept
    {
        const int lo = D.lo, hi = D.hi, guardFirstBand = D.guardFirst, guardEnd = D.gHi;
        auto& g = D.guards[c];
        const auto& cut = D.cut;
        float total = 0.0f;
        for (int k = guardFirstBand; k < guardEnd; ++k)
            total += g.avg[k];
        const float floor = total * guardFloor + 1.0e-12f;
        int risen = 0;
        float now = 0.0f;
        for (int k = guardFirstBand; k < guardEnd; ++k)
        {
            const float v = std::min (p[k], guardCeiling);
            now += v;
            risen += v > guardRatio * std::max (g.avg[k], floor) ? 1 : 0;
        }
        if (! (now >= 0.0f))        // NaN
            now = 0.0f;
        g.level += guardLevelC * (now - g.level);
        g.sinceLanded = std::min (g.sinceLanded + 1, 1 << 20);

        const float share = (float) risen / (float) (guardEnd - guardFirstBand);
        const float limit = std::clamp (tune.guardDutyLimit, 0.05f, 1.0f);
        const float room = std::clamp ((limit - g.duty) / (limit / 3.0f), 0.0f, 1.0f);
        if (acting && share >= tune.guardShare && room > 0.0f && g.sinceLanded > guardRefractoryTicks)
        {
            if (g.env <= 0.0f)
            {
                // What was there before it. (Something landing while the guard is still up for
                // the last one is measured against what was there before that one.)
                std::memcpy (g.base, g.avg, sizeof (g.base));
                bool open = false;
                for (int k = lo; k < hi; ++k)
                {
                    g.base[k] = std::max (g.base[k], floor);
                    open = open || cut[c][k] >= kNotchOpenDb;
                }
                g.before = total;
                g.learning = ! open;
            }
            g.sinceLanded = 0;
            g.watching = true;
            g.confirmed = false;
            g.rose = false;
            g.peak = g.level;
            g.holdLeft = std::max (g.holdLeft, (int) ((float) guardConfirmTicks * room));
        }
        if (g.watching)
        {
            g.peak = std::max (g.peak, g.level);
            if (g.level < g.peak * guardFallen)
            {
                // It is dying away: an impact. Held until it is over, at most guardHoldMs from the landing.
                g.watching = false;
                g.confirmed = true;
                g.holdLeft = std::max (g.holdLeft, (int) ((float) guardHoldTicks * room) - g.sinceLanded);
            }
            else if (g.sinceLanded >= guardConfirmTicks)
                g.watching = false;     // an entry: the hold runs out now
        }
        if (g.watching || g.confirmed)
        {
            if (g.level >= g.before * guardBack)
                g.rose = true;
            else if (g.rose)
            {
                g.watching = g.confirmed = false;   // back to what was there before: it is over
                g.holdLeft = 0;
            }
        }
        if (g.holdLeft == 0)
            g.confirmed = false;

        if (++g.sinceSnap >= guardSnapEvery)
        {
            g.sinceSnap = 0;
            float* oldest = g.past[g.pastPos];
            for (int k = lo; k < hi; ++k)
            {
                g.avg[k] += guardAvgC * (oldest[k] - g.avg[k]);
                oldest[k] = std::min (p[k], guardCeiling);
            }
            g.pastPos = (g.pastPos + 1) % kGuardLagSteps;
        }

        if (g.holdLeft > 0)
        {
            --g.holdLeft;
            g.env += guardLiftC * (1.0f - g.env);
            if (g.env > 0.999f) g.env = 1.0f;
        }
        else
            g.env -= guardReturnStep;
        if (! (g.env > 0.0f)) g.env = 0.0f;     // also catches NaN
        g.duty += guardDutyC * (g.env - g.duty);

        g.held = staticOn ? 0.0f : guardAmountNow * g.env;

        // How far the impact has taken over: each band, and the whole range (see above).
        if (g.held > 0.0f || g.easing)
        {
            bool any = false;
            const float whole = std::clamp ((now - guardOverLo * g.before) / (guardOverSpan * g.before + 1.0e-20f), 0.0f, 1.0f);
            for (int k = lo; k < hi; ++k)
            {
                float target = 0.0f;
                if (g.held > 0.0f)
                    target = g.held * std::max (whole, std::clamp ((std::min (p[k], guardCeiling) - guardOverLo * g.base[k]) / (guardOverSpan * g.base[k]), 0.0f, 1.0f));
                float& e = g.over[k];
                // Up at once (the guard itself comes up smoothly), back down over guardEaseFallMs.
                e = target > e ? target : e + guardEaseFallC * (target - e);
                if (! (e >= 1.0e-3f) && target <= 0.0f)
                    e = 0.0f;
                any = any || e > 0.0f;
            }
            g.easing = any;
        }
    }

    /** Decides where the notches go. `wanted` says how much each band should come down (the
        area is too strong there); `p` is the band powers it was worked out from. A notch is put
        only on a peak: a band that has stood above its neighbours either side for a while. The
        few most prominent peaks are kept, a set distance apart, and everything else is left
        alone, so the cut is a few notches and not a slab. A notch already open in channel `c`
        is preferred, so that it does not hop between neighbours. */
    void keepPeaks (Det& D, int c, float* wanted, const float* p) noexcept
    {
        const int lo = D.lo, hi = D.hi;
        auto& guards = D.guards;
        auto& cut = D.cut;
        auto& wasKept = D.wasKept;
        auto& earned = D.earned;
        auto& chosenFor = D.chosenFor;
        auto& peakPower = D.peakPower;
        const int* moduleOfBand = D.moduleOfBand;
        const int* spacingK = D.spacingK;
        bool* evict = D.evict;
        float* quickC = D.quickC;
        // Where a notch goes is decided on slow averages, so that it stays put while the fast
        // detector flickers. How deep it is follows the fast detector.
        float* slow = D.slowPower[c];
        float* slowW = D.slowWanted[c];
        // An impact is not a peak to learn: while the guard is up the slow averages stand still,
        // so that the notches that were open are still the chosen ones after it. With none open
        // when it landed (the usual start of a loud passage) there is nothing to keep, and
        // learning goes on, so that the first notch is not kept waiting longer than the guard.
        const float slowC = guards[c].held > 0.0f && ! guards[c].learning ? peakC * (1.0f - guards[c].held) : peakC;
        for (int k = lo; k < hi; ++k)
        {
            slow[k] += slowC * (p[k] - slow[k]);
            slowW[k] += slowC * (wanted[k] - slowW[k]);
            if (! (slowW[k] >= 1.0e-4f))
                slowW[k] = 0.0f;
        }
        D.slowStamp[c] = tickCount;

        // Prominence: the band against the bands 1/6 to 1/3 octave either side of it.
        const int nearB = std::max (1, kBandsPerOctave / 6), farB = std::max (nearB, kBandsPerOctave / 3);
        float score[kDetBands];
        for (int k = lo; k < hi; ++k)
        {
            score[k] = 0.0f;
            if (slowW[k] <= 0.25f)
                continue;
            float below = 0.0f, above = 0.0f;
            int nb = 0, na = 0;
            for (int d = nearB; d <= farB; ++d)
            {
                if (k - d >= lo)        { below += slow[k - d]; ++nb; }
                if (k + d < hi)         { above += slow[k + d]; ++na; }
            }
            // (The lowest of the low bands have nothing far enough below them: they are set
            // against what is above alone.)
            if (na == 0 || (nb == 0 && k >= D.gLo))
                continue;
            const float around = nb == 0 ? above / (float) na : 0.5f * (below / (float) nb + above / (float) na);
            const float prominence = 10.0f * std::log10 ((slow[k] + 1.0e-20f) / (around + 1.0e-20f));
            // An open notch is preferred. With the hand-over, of two notches passing a peak
            // between them only the one that holds it now is: both are open.
            const bool mine = tune.handOver ? (wasKept[c][k] && cut[c][k] > 0.0f) : cut[c][k] > 0.5f;
            if (prominence >= tune.peakMinDb)
                score[k] = prominence + (mine ? tune.notchHoldDb : 0.0f);
            else if (mine && prominence >= tune.peakMinDb - tune.notchHoldDb)
                score[k] = 0.01f + std::max (0.0f, prominence);     // an open notch may linger a little
        }

        float kept[kDetBands] {};
        bool chosen[kDetBands] {};
        const float floorShare = tune.handOver ? std::clamp (tune.depthFloor, 0.0f, 1.0f) : 0.7f;
        const int perModule = std::clamp ((int) std::lround (tune.notchesPerModule), 1, 8);
        int used[kNumModules] {};

        for (int n = 0; n < perModule * D.numModules; ++n)
        {
            int best = -1;
            float bestScore = 0.0f;
            for (int k = lo; k < hi; ++k)
                if (score[k] > bestScore && moduleOfBand[k] >= 0 && used[moduleOfBand[k]] < perModule)
                    { bestScore = score[k]; best = k; }
            if (best < 0)
                break;
            ++used[moduleOfBand[best]];
            // How deep follows the fast detector. (Before the hand-over it was held up by the slow
            // average as well, which kept a notch open a quarter of a second after its peak had gone.)
            kept[best] = std::max (wanted[best], floorShare * slowW[best]);
            chosen[best] = true;
            for (int k = std::max (lo, best - spacingK[best] + 1); k <= std::min (hi - 1, best + spacingK[best] - 1); ++k)
                score[k] = 0.0f;
        }

        if (tune.handOver)
        {
            // A notch near a chosen band that is not chosen itself. The chosen one grows only as
            // this one lets go: the two never add up to more than the one that is wanted, and
            // nothing hops. How fast this one lets go depends on why it lost its place:
            //   its peak has moved next door (the chosen neighbour is about as strong as this band
            //   was while it was chosen, within movedWithinDb, and this band is now that far under
            //   the neighbour): at moveC, or at Release if that is quicker. The peak is no longer
            //   here, and a cut left behind on a band that is not a peak is a cut on the wrong thing;
            //   the peak is still here but a band next door is a little stronger for the moment (a
            //   bump two bands wide, a note between two bands): at Release, so the two cross over
            //   slowly and the cut stays where it is;
            //   its peak has faded where it was: at Release, if the notch had settled (been chosen
            //   for earnMs in a row). One that never settled, as on noise, goes at moveC too.
            // And a module never has more open than it may: of those over the number, the
            // shallowest go quickly.
            int lingering[kNumModules] {};
            for (int k = lo; k < hi; ++k)
            {
                evict[k] = false;
                quickC[k] = 0.0f;
                if (chosen[k])
                {
                    const float earnAt = std::min (std::clamp (rDepth[D.firstRange + moduleOfBand[k]], 0.0f, 1.0f) * tune.depthSlope * std::max (0.0f, tune.earnProudDb - (D.upper ? tune.upperDeadZoneDb : tune.deadZoneDb)),
                                                   0.75f * D.ceilK[k]);
                    // Settling: chosen, and as deep as a peak earnProudDb above its surroundings is
                    // cut, for earnMs in a row. (On plain noise the bands take turns to stand out
                    // and are chosen too, but shallowly.)
                    chosenFor[c][k] = cut[c][k] >= earnAt ? (std::uint16_t) std::min (60000, chosenFor[c][k] + 1) : (std::uint16_t) 0;
                    earned[c][k] = earned[c][k] || chosenFor[c][k] >= earnTicks;
                    peakPower[c][k] = std::max (slow[k], peakPower[c][k] * peakFade);
                    continue;
                }
                chosenFor[c][k] = 0;
                if (cut[c][k] <= 0.0f)
                {
                    earned[c][k] = false;
                    peakPower[c][k] = 0.0f;
                    continue;
                }
                quickC[k] = earned[c][k] ? 0.0f : unsettledC;
                if (moduleOfBand[k] < 0)
                {
                    quickC[k] = unsettledC; // its module was switched off or its edge moved: nothing to wait for
                    continue;
                }
                bool near = false;
                for (int j = std::max (lo, k - spacingK[k] + 1); j <= std::min (hi - 1, k + spacingK[k] - 1); ++j)
                    if (chosen[j])
                    {
                        kept[j] = std::max (0.0f, kept[j] - cut[c][k]);
                        near = true;
                        if (slow[j] >= movedShare * peakPower[c][k])
                            quickC[k] = std::max (quickC[k], moveC);
                    }
                if (! near && cut[c][k] >= kNotchOpenDb)
                    ++lingering[moduleOfBand[k]];
            }
            for (int m = 0; m < D.numModules; ++m)
                while (used[m] + lingering[m] > perModule && lingering[m] > 0)
                {
                    int shallowest = -1;
                    for (int k = lo; k < hi; ++k)
                        if (moduleOfBand[k] == m && ! chosen[k] && ! evict[k] && cut[c][k] >= kNotchOpenDb
                            && (shallowest < 0 || cut[c][k] < cut[c][shallowest]))
                        {
                            bool near = false;
                            for (int j = std::max (lo, k - spacingK[k] + 1); j <= std::min (hi - 1, k + spacingK[k] - 1); ++j)
                                near = near || chosen[j];
                            if (! near)
                                shallowest = k;
                        }
                    if (shallowest < 0)
                        break;
                    evict[shallowest] = true;
                    --lingering[m];
                }
        }
        else
        {
            // As it was before the hand-over: a notch that has lost its place gets out of the way
            // quickly, whether a neighbour took it or its module is full.
            for (int k = lo; k < hi; ++k)
            {
                evict[k] = false;
                quickC[k] = 0.0f;
                if (kept[k] > 0.0f || cut[c][k] <= 0.0f || moduleOfBand[k] < 0)
                    continue;
                if (used[moduleOfBand[k]] >= perModule)
                    evict[k] = true;
                for (int j = std::max (lo, k - spacingK[k] + 1); j <= std::min (hi - 1, k + spacingK[k] - 1) && ! evict[k]; ++j)
                    if (kept[j] > 0.0f)
                        evict[k] = true;
            }
        }

        for (int k = lo; k < hi; ++k)
            wasKept[c][k] = chosen[k];
        std::memcpy (wanted + lo, kept + lo, sizeof (float) * (size_t) (hi - lo));
    }

    /** Sets one channel's notches ramping towards its cuts over the next tick period. */
    void setFilterTargets (int c) noexcept
    {
        const float invPeriod = 1.0f / (float) tickPeriod;
        const int first = filtFrom, last = filtTo;
        // Each bell's depth: its band's cut in the detector that holds it, times what is let
        // through of it (1 unless the Threshold, the impact guard or the dialogue is holding
        // some back). A band on its way from one detector to the other has both for a moment.
        float s[kNumFilters];
        {
            const float* state = main.cut[c];
            const float* scale = main.outGain[c];
            const int to = std::min ({ main.hi, kNumFilters, last });
            for (int i = first; i < to; ++i)
                s[i] = state[i] * scale[i];
            for (int i = std::max (first, to); i < last; ++i)
                s[i] = 0.0f;
        }
        if (upperRun || staticOn)
        {
            const float* state = upper.cut[c];
            const float* scale = upper.outGain[c];
            for (int k = std::max (0, first - upper.base); k < upper.n && upper.base + k < last; ++k)
                s[upper.base + k] += state[k] * scale[k];
        }

        for (int i = first; i < last; ++i)
        {
            auto& f = filt[c][i];
            if (! f.active && s[i] < kNotchOpenDb)
                continue;            // closed and staying closed: already flat
            f.a1 = f.a1Target;       // land exactly on the last target before ramping again
            f.m1 = f.m1Target;

            const double gainDb = s[i] < kNotchOpenDb ? 0.0 : -(double) std::clamp (s[i], 0.0f, fCeil[i]);
            if (gainDb == 0.0)
            {
                f.a1Target = fA1Flat[i];
                f.m1Target = 0.0f;
            }
            else if (targetKnown[i] && ! changed (targetCut[i], s[i]))
            {
                // Another channel asked for the same depth this tick (always so when linked).
                f.a1Target = targetA1[i];
                f.m1Target = targetM1[i];
            }
            else
            {
                const double A = std::exp (gainDb * (std::log (10.0) / 40.0));
                const float blend = fQBlend[i];
                const double invQHere = blend <= 0.0f ? fInvQ[i] : (blend >= 1.0f ? invQUpper : fInvQ[i] + (double) blend * (invQUpper - fInvQ[i]));
                const double g = (double) fG[i], k = invQHere / A;
                f.a1Target = (float) (1.0 / (1.0 + g * (g + k)));
                f.m1Target = (float) (k * (A * A - 1.0));
                targetKnown[i] = true;
                targetCut[i] = s[i];
                targetA1[i] = f.a1Target;
                targetM1[i] = f.m1Target;
            }

            const bool wasActive = f.active;
            f.active = (f.m1 != 0.0f || f.m1Target != 0.0f);
            if (! f.active)
            {
                if (wasActive)
                    f.ic1 = f.ic2 = 0.0f;
                f.a1 = f.a1Target;
                f.dA1 = f.dM1 = 0.0f;
            }
            else
            {
                f.dA1 = (f.a1Target - f.a1) * invPeriod;
                f.dM1 = (f.m1Target - f.m1) * invPeriod;
            }
        }
    }

    //============================================================================== dialogue sidechain
    // The user feeds the dialogue stem to the sidechain. Per band, the dialogue's power as it
    // stands in the mix is set against the power the detector is working from. A band the dialogue
    // accounts for (its power within dialogueFullDb of the band's) is the dialogue's: nothing is
    // asked for there, so it is not chosen for a notch and does not use up its range's notches, and
    // a notch already open there is eased off, quickly, and comes back slowly when the dialogue
    // has left, so the gaps between words do not pump. (The easing is the share the detector's own
    // state has not yet let go of: that state gives the band up at the Release, as it gives up
    // anything it is no longer asked for, and dlgTaken follows how far it has, at the same rates.
    // What reaches the filters is the state times what is still to come off, so the two together
    // are the cut that is asked for, times one less Amount times the share that is the dialogue's:
    // at once when the dialogue arrives, and exactly, whatever Release is.) A band that stands
    // dialogueStartDb or more over the dialogue is treated as ever: build-up that is well above the
    // voice is still cut while the voice is in it. Nothing else changes: what a band is compared
    // with, the Threshold and the impact guard see the mix as they always do.
    //
    // The dialogue's power in a channel is the key's power (through the same band bank, so in
    // time with the channel and smoothed the same) times the gain the dialogue has in that channel.
    // That gain is measured: over the last half second or so in which the key was playing, the
    // products of the channel's and the key's band outputs are averaged, with the key's
    // quadrature as well so that a delay of a few milliseconds between the two does not matter.
    // The part of a band the key accounts for moves with the key, whatever else is in the band,
    // so the sum of those products over the bands, less what two unrelated signals share by
    // chance, over the key's own power, is the gain: up or down, and nothing for a channel the
    // dialogue is not in (a surround, with the voice in the centre). Until the key has been found
    // in some channel (the first half second, or a key that is not in the mix or is far out of
    // time with it) it is taken at the level it arrives at.

    /** Every few ticks: the gain that fits each key channel to each analysed channel. */
    void fitKey() noexcept
    {
        // found: the key is in some channel. missing: it is in none, and it is loud enough
        // against the mix that it would have shown at the level it was last found at (so not
        // just covered by a loud passage).
        bool anyHeard = false, found = false, missing = false;
        const int warm = std::max (1, (int) (1.0f / std::max (1.0e-6f, dlgAvgC)));     // an averaging time of key
        for (int l = 0; l < dlgLanes; ++l)
        {
            if (dlgHeard[l] < warm)
                continue;
            float den = 0.0f;
            for (int k = kFitFirst; k <= kFitLast; ++k)
                den += slowK[l][k] * slowK[l][k];
            if (! (den > 1.0e-24f))
                continue;
            if (dlgHearing[l])
                anyHeard = true;
            for (int a = 0; a < numAnalysed; ++a)
            {
                const int c = analysed[a];
                const float* r = crossR[c][l];
                const float* q = crossI[c][l];
                const float* m = slowM[c][l];
                float shared = 0.0f, chance = 0.0f;
                float seen[kBankBands], keySq[kBankBands];
                for (int k = kFitFirst; k <= kFitLast; ++k)
                {
                    const float both = r[k] * r[k] + q[k] * q[k], byChance = dlgChance[k] * slowK[l][k] * m[k];
                    shared += both;
                    chance += byChance;
                    seen[k] = both - byChance;
                    keySq[k] = slowK[l][k] * slowK[l][k];
                }
                if (! std::isfinite (shared) || ! std::isfinite (chance))
                {
                    std::memset (crossR[c][l], 0, sizeof (crossR[c][l]));
                    std::memset (crossI[c][l], 0, sizeof (crossI[c][l]));
                    std::memset (slowM[c][l], 0, sizeof (slowM[c][l]));
                    continue;
                }
                if (! dlgHearing[l])
                    continue;           // nothing new: what was found stands

                // The gain, and with it the delay of those tried that leaves the least unexplained.
                float est = 0.0f, least = 0.0f;
                for (int t = 0; t < kNumKeyDelays; ++t)
                {
                    const float* kept = dlgKept[t];
                    float num = 0.0f, d2 = 0.0f;
                    for (int k = kFitFirst; k <= kFitLast; ++k)
                    {
                        num += seen[k] * kept[k];
                        d2 += keySq[k] * kept[k] * kept[k];
                    }
                    const float g = std::max (0.0f, num) / (d2 + 1.0e-30f);
                    float left = 0.0f;
                    for (int k = kFitFirst; k <= kFitLast; ++k)
                    {
                        const float e = seen[k] - g * keySq[k] * kept[k];
                        left += e * e;
                    }
                    if (t == 0 || left < least)
                    {
                        least = left;
                        est = g;
                    }
                }
                est = std::clamp (est, dlgGsqMin, dlgGsqMax);

                const bool matched = shared - chance > dlgMatchRatio * chance;
                dlgMatched[c][l] = matched;
                // The gain follows what is measured (in dB, so that 24 dB down takes no longer
                // than 6) while the key shows in the channel, or would show at the gain it is
                // held at and does not: then it is not there at that gain. Otherwise it cannot
                // be told, and the gain stays.
                if (matched || dlgGsq[c][l] * den > 2.0f * chance)
                    dlgGsq[c][l] *= std::exp (dlgGainC * std::log (est / dlgGsq[c][l]));
                if (matched)
                {
                    found = true;
                    dlgGood[c][l] = dlgGsq[c][l];
                }
                else if (dlgGood[c][l] * den > (1.0f + dlgMatchRatio) * chance)
                    missing = true;
            }
        }
        if (anyHeard && found)
            dlgFit += dlgFitUpC * (1.0f - dlgFit);
        else if (anyHeard && missing)
            dlgFit -= dlgFitDownC * dlgFit;
        if (! (dlgFit >= 1.0e-3f) && ! found)
            dlgFit = 0.0f;
        if (dlgFit > 0.999f)
            dlgFit = 1.0f;

        // What Snap listens to is the channels folded to one, and the key's channels likewise.
        float snapGain = 0.0f, most = 0.0f, least = 1.0e30f;
        bool pinned = false;
        for (int a = 0; a < numAnalysed; ++a)
        {
            const int c = analysed[a];
            float g = 0.0f;
            for (int l = 0; l < dlgLanes; ++l)
            {
                dlgGeff[c][l] = dlgFit * dlgGsq[c][l] + (1.0f - dlgFit);
                g = std::max (g, dlgGeff[c][l]);
                if (dlgMatched[c][l])
                    least = std::min (least, dlgGsq[c][l]);
            }
            most = std::max (most, g);
            const float w = activeChannels > 2 ? foldMono[c] : (numAnalysed > 1 ? 0.5f : 1.0f);
            snapGain += w * std::sqrt (g);
        }
        dlgSnapGainSq = snapGain * snapGain;
        dlgGainMost = most;
        pinned = dlgFit > 0.5f && (most >= 0.95f * dlgGsqMax || least <= 1.05f * dlgGsqMin);
        dlgPinned = pinned;
    }

    /** Once per tick, before the detectors: the averages the gain is fitted from, and the
        dialogue's band powers as they stand in the mix. */
    void dialoguePowers (bool perChannel) noexcept
    {
        dlgOnNow = dlgRunning && ! staticOn;
        dlgAmount = std::clamp (params.dialogueAmount, 0.0f, 1.0f);
        dlgPerChannel = perChannel;
        if (dlgOnNow)
        {
            for (int l = 0; l < dlgLanes; ++l)
                if (! std::isfinite (keyPow[l][kNumBands / 2]))
                    clearKeyAnalysis();

            if (accCount > 0)
            {
                const float inv = 1.0f / (float) accCount;
                for (int l = 0; l < dlgLanes; ++l)
                {
                    // Only while this key channel is playing: the averages are over the time the
                    // key was there to be compared, and wait as they are through its pauses.
                    float now = 0.0f;
                    for (int k = kFitFirst; k <= kFitLast; ++k)
                        now += accK[l][k];
                    now *= inv;
                    dlgKeyTop[l] = std::max (now, dlgKeyTop[l] * (1.0f - 0.03f * dlgAvgC));
                    const bool hearing = now > 1.0e-9f && now > 0.003f * dlgKeyTop[l];
                    dlgHearing[l] = hearing;
                    if (hearing)
                    {
                        dlgHeard[l] = std::min (dlgHeard[l] + 1, 1 << 28);
                        float* __restrict sk = slowK[l];
                        const float* __restrict ak = accK[l];
                        for (int k = 0; k < kBankBands; ++k)
                            sk[k] += dlgAvgC * (ak[k] * inv - sk[k]);
                        for (int a = 0; a < numAnalysed; ++a)
                        {
                            const int c = analysed[a];
                            float* __restrict r = crossR[c][l];
                            float* __restrict q = crossI[c][l];
                            float* __restrict m = slowM[c][l];
                            const float* __restrict ar = accR[c][l];
                            const float* __restrict aq = accI[c][l];
                            const float* __restrict am = accM[c];
                            for (int k = 0; k < kBankBands; ++k)
                            {
                                r[k] += dlgAvgC * (ar[k] * inv - r[k]);
                                q[k] += dlgAvgC * (aq[k] * inv - q[k]);
                                m[k] += dlgAvgC * (am[k] * inv - m[k]);
                            }
                        }
                    }
                    std::memset (accK[l], 0, sizeof (accK[l]));
                }
                for (int a = 0; a < numAnalysed; ++a)
                {
                    const int c = analysed[a];
                    std::memset (accM[c], 0, sizeof (accM[c]));
                    std::memset (accR[c], 0, sizeof (accR[c]));
                    std::memset (accI[c], 0, sizeof (accI[c]));
                }
                accCount = 0;
            }
            if (++dlgCalCount >= kDialogueTrimEvery)
            {
                dlgCalCount = 0;
                fitKey();
            }

            std::fill (dlgD, dlgD + kNumBands, 0.0f);
            float one[kNumBands];
            for (int a = 0; a < numAnalysed; ++a)
            {
                const int c = analysed[a];
                float* dc = perChannel ? dlgDc[c] : one;
                const float g0 = dlgGeff[c][0], g1 = dlgLanes > 1 ? dlgGeff[c][1] : 0.0f;
                const float* k1 = keyPow[dlgLanes > 1 ? 1 : 0];
                for (int k = 0; k < kNumBands; ++k)
                {
                    dc[k] = std::max (g0 * keyPow[0][k], g1 * k1[k]);
                    dlgD[k] = std::max (dlgD[k], dc[k]);
                }
            }
        }
        // The same in the upper bank's bands, at the gain found above: the dialogue's level in
        // the mix is one gain for the whole of it.
        if (dlgOnNow && upperRun)
        {
            std::fill (dlgDU, dlgDU + kUpperBankPad, 0.0f);
            for (int a = 0; a < numAnalysed; ++a)
            {
                const int c = analysed[a];
                float* dc = dlgDcU[c];
                const float g0 = dlgGeff[c][0], g1 = dlgLanes > 1 ? dlgGeff[c][1] : 0.0f;
                const float* k0 = keyUpSt[0].power;
                const float* k1 = keyUpSt[dlgLanes > 1 ? 1 : 0].power;
                for (int k = 0; k < kUpperBankBands; ++k)
                {
                    dc[k] = upComp[k] * std::max (g0 * k0[k], g1 * k1[k]);
                    dlgDU[k] = std::max (dlgDU[k], dc[k]);
                }
            }
        }
        bool any = dlgOnNow;
        for (int a = 0; a < numAnalysed; ++a)
            any = any || main.dlgActive[analysed[a]] || (upperRun && upper.dlgActive[analysed[a]]);
        dlgAny = any;       // (dlgTaken runs itself out in smoothCuts, with or without this)
    }

    /** After the detectors: has the key been most of the mix for a while. */
    void dialogueOver (const float* shared) noexcept
    {
        if (! dlgOnNow)
        {
            dlgOverTime = 0.0f;
            dlgOver = false;
            return;
        }
        float top = 0.0f;
        for (int k = kFitFirst; k <= kFitLast; ++k)
            top = std::max (top, dlgD[k]);
        int in = 0, all = 0;
        if (top > 1.0e-9f)
            for (int k = kFitFirst; k <= kFitLast; ++k)
                if (dlgD[k] > 0.03f * top)
                {
                    ++in;
                    all += dlgD[k] > 0.8f * shared[k] ? 1 : 0;
                }
        if (in >= 6 && dlgFit >= 0.5f)
            dlgOverTime = (float) all >= dlgOverShare * (float) in ? std::min (dlgOverTime + dlgTickSeconds, dlgOverSeconds + 0.5f)
                                                                 : std::max (0.0f, dlgOverTime - 2.0f * dlgTickSeconds);
        dlgOver = dlgOverTime >= dlgOverSeconds || dlgPinned;
    }

    /** Detector c, on the band powers p it works from and the dialogue's powers d there: how far
        each band is the dialogue's, and that share taken off what the detector asks for. */
    void dialogueTick (Det& D, int c, const float* p, const float* d, float* wanted) noexcept
    {
        const int lo = D.lo, hi = D.hi;
        float raw[kDetBands];
        if (dlgOnNow)
        {
            for (int k = lo; k < hi; ++k)
            {
                const float t = std::clamp ((d[k] - dlgLo * p[k]) * dlgInvSpan / (p[k] + 1.0e-20f), 0.0f, 1.0f);
                raw[k] = d[k] > 1.0e-10f ? t * t * (3.0f - 2.0f * t) : 0.0f;
            }
        }
        else
            std::fill (raw + lo, raw + hi, 0.0f);

        float* env = D.dlgEnv[c];
        bool any = false;
        for (int k = lo; k < hi; ++k)
        {
            const float beside = std::max (k > lo ? raw[k - 1] : 0.0f, k + 1 < hi ? raw[k + 1] : 0.0f);
            const float target = std::max (raw[k], dlgSpread * beside);
            float& e = env[k];
            e += (target > e ? dlgAttackC : dlgReleaseC) * (target - e);
            if (! (e >= 1.0e-3f) && target <= 0.0f)
                e = 0.0f;                   // also catches NaN
            any = any || e > 0.0f;
            wanted[k] *= 1.0f - dlgAmount * e;
        }
        D.dlgActive[c] = any;
    }

    /** Steady detection: detector c's steady level, from the band powers p it works from. Kept
        going under the Threshold too, so that it is ready when the programme comes up. A slot that
        was not run at the last tick (Steady just chosen, the link mode changed, after reset())
        starts from the band's slow average when keepPeaks brought it up to date at the last tick
        (the slot's detector ran). Otherwise (a channel that was not its own detector while Linked,
        whose slow average is as old as the last time it was) it starts from the band powers now,
        and the 50 ms smoothing and the rise and fall take it from there. */
    void steadyTick (Det& D, int c, const float* p) noexcept
    {
        const int lo = D.lo, hi = D.hi;
        const float steadySmooth = D.smoothC, steadyRise = D.riseC, steadyFall = D.fallC;
        float* sp = D.steadyPow[c];
        float* sd = D.steadyDb[c];
        float level[kDetBands];
        float loudest = -200.0f;
        if (D.warm > 0)
        {
            // The bank has just been started: the steady level is the mean of what has been read
            // since it settled, so that the detector starts from where the sound is.
            const int count = D.warm - upperWarmSkip;
            const float coef = count <= 1 || D.steadyStamp[c] + 1u != tickCount ? 1.0f : 1.0f / (float) count;
            for (int k = lo; k < hi; ++k)
            {
                sp[k] += coef * (p[k] - sp[k]);
                if (! (sp[k] >= 0.0f))
                    sp[k] = 0.0f;
                level[k] = 10.0f * std::log10 (sp[k] + 1.0e-14f) + kFullScaleSineOffsetDb;
                loudest = std::max (loudest, level[k]);
            }
            for (int k = lo; k < hi; ++k)
                sd[k] = std::max (level[k], loudest - 70.0f);
        }
        else if (D.steadyStamp[c] + 1u != tickCount)
        {
            const bool slowFresh = D.slowStamp[c] + 1u == tickCount;
            for (int k = lo; k < hi; ++k)
                sp[k] = slowFresh && D.slowPower[c][k] > 0.0f ? D.slowPower[c][k] : p[k];
            for (int k = lo; k < hi; ++k)
            {
                level[k] = 10.0f * std::log10 (sp[k] + 1.0e-14f) + kFullScaleSineOffsetDb;
                loudest = std::max (loudest, level[k]);
            }
            for (int k = lo; k < hi; ++k)
                sd[k] = std::max (level[k], loudest - 70.0f);
        }
        else
        {
            // (Bands that have just come into use, the low ones as their bank has warmed up, start
            // from what the bank reads now.)
            for (int k = D.seedLo; k < D.seedHi; ++k)
                sp[k] = p[k];
            for (int k = lo; k < hi; ++k)
            {
                sp[k] += steadySmooth * (p[k] - sp[k]);
                if (! (sp[k] >= 0.0f))
                    sp[k] = 0.0f;           // also catches NaN
                level[k] = 10.0f * std::log10 (sp[k] + 1.0e-14f) + kFullScaleSineOffsetDb;
                loudest = std::max (loudest, level[k]);
            }
            const float floorDb = loudest - 70.0f;
            for (int k = D.seedLo; k < D.seedHi; ++k)
                sd[k] = std::max (level[k], floorDb);
            for (int k = lo; k < hi; ++k)
            {
                const float l = std::max (level[k], floorDb);
                sd[k] += (l > sd[k] ? steadyRise : steadyFall) * (l - sd[k]);
                if (! std::isfinite (sd[k]))
                    sd[k] = l;
            }
        }
        D.steadyStamp[c] = tickCount;
    }

    /** The impact guard under 58.3 Hz, and band by band in the upper ranges.

        Under 58.3 Hz: the guard proper listens from guardLowHz up, where an impact shows at
        once, and a hit that is all sub-bass never reaches it. Two things are watched instead.
        The whole of the bottom (subNow: the power of 20 to 80 Hz, followed over about 10 ms) is
        set against where it was 50 to 250 ms back, as the guard proper does band by band: when it
        stands guardOverStartDb or more over that, a hit has landed, and every notch under 80 Hz
        (the low bands' own, and Woof's lowest six from 58.3 Hz) is eased off, fully from
        guardOverFullDb over, until the level is back to what was there
        before it or guardHoldMs have gone by since its loudest moment (then it was not a hit but something that has come
        to stay). And each band on its own: where what is in it stands that far over its steady
        level, the notch that is open there is eased the same way. The narrow bands take a tenth
        of a second to show a rise, which is why they are not enough by themselves.

        In the upper ranges: each band (followed over upperOnsetMs) against its own followed
        level, the same way. A note that is struck again while its notch is still open from the
        last time keeps its attack, and the notch comes back as the note dies away or stays.

        Either way the easing comes up over guardLiftMs, goes back over guardEaseFallMs, and is
        scaled by Params::impactGuard. */
    void subTick (Det& D, int c, const float* p, float subNow) noexcept
    {
        const float* sd = D.steadyDb[c];
        float* over = D.subOver[c];
        const float amount = staticOn ? 0.0f : guardAmountNow;
        const float* now = p;
        int from = D.lo, to = kSubGuardTop;
        float wide = 0.0f;
        if (D.upper)
        {
            float* op = D.onsetPow[c];
            for (int k = D.lo; k < D.hi; ++k)
            {
                op[k] += onsetC * (p[k] - op[k]);
                if (! (op[k] >= 0.0f))
                    op[k] = 0.0f;           // also catches NaN
            }
            now = op;
            to = D.hi;
        }
        else
        {
            float level = std::min (subNow, guardCeiling);
            if (! (level >= 0.0f))
                level = 0.0f;
            const float was = std::max (D.subAvg[c], 1.0e-9f);
            int& hold = D.subHold[c];
            if (hold == 0 && amount > 0.0f && level > guardOverLo * was)
            {
                D.subBase[c] = was;
                D.subPeak[c] = level;
                hold = guardHoldTicks;
            }
            float target = 0.0f;
            if (hold > 0)
            {
                const float base = D.subBase[c];
                target = amount * std::clamp ((level - guardOverLo * base) / (guardOverSpan * base), 0.0f, 1.0f);
                // The time runs from the loudest moment, so that a hit that swells is covered to its top.
                if (level > D.subPeak[c])
                {
                    D.subPeak[c] = level;
                    hold = guardHoldTicks;
                }
                hold = level > guardOverLo * base ? hold - 1 : 0;
            }
            if (++D.subSince[c] >= guardSnapEvery)
            {
                D.subSince[c] = 0;
                float& oldest = D.subPast[c][D.subPos[c]];
                D.subAvg[c] += guardAvgC * (oldest - D.subAvg[c]);
                oldest = level;
                D.subPos[c] = (D.subPos[c] + 1) % kGuardLagSteps;
            }
            float& w = D.subWide[c];
            w += (target > w ? guardLiftC : guardEaseFallC) * (target - w);
            if (! (w >= 1.0e-3f) && target <= 0.0f)
                w = 0.0f;
            wide = target;
        }
        bool any = false;
        for (int k = from; k < to; ++k)
        {
            float target = 0.0f;
            if (amount > 0.0f && D.cut[c][k] > 0.0f)
            {
                // (From 58.3 Hz to 80 Hz, Woof's bells as they always were: only the whole bottom is watched.)
                if (D.upper || k < kLegacyFirstFilter)
                {
                    const float standing = std::exp (kLn10Over10 * (sd[k] - kFullScaleSineOffsetDb));
                    target = amount * std::clamp ((std::min (now[k], guardCeiling) - guardOverLo * standing) / (guardOverSpan * standing + 1.0e-20f), 0.0f, 1.0f);
                }
                target = std::max (target, wide);
            }
            float& e = over[k];
            e += (target > e ? guardLiftC : guardEaseFallC) * (target - e);
            if (! (e >= 1.0e-3f) && target <= 0.0f)
                e = 0.0f;                   // also catches NaN
            any = any || e > 0.0f;
        }
        D.subEasing[c] = any;
    }

    /** One detector: the impact guard, what each band should come down by, the dialogue, where the
        notches go, and the smoothing. `c` is the slot its state is kept in, `p` the band powers and
        `dialogue` the dialogue's (read only while the key is listened to), both by D's own bands. */
    void detect (Det& D, int c, const float* p, float activity, float* wanted, const float* dialogue, float subNow) noexcept
    {
        guardTick (D, c, p, activity > 0.0f);
        const bool steady = D.upper || params.detection == Detection::steady;
        const bool lowSteady = ! steady && ! D.upper && D.lo < kLowBands;     // Woof reaches under 58.3 Hz: see wantedCuts
        if (steady || lowSteady)
            steadyTick (D, c, p);
        if (D.upper || D.lo < kLowBands || D.subEasing[c])
            subTick (D, c, p, subNow);
        if (activity > 0.0f && D.upper)
        {
            float proud[kDetBands];
            float* held = D.persist[c];
            wantedCuts (D, p, wanted, D.steadyDb[c], nullptr, held, proud);
            // (Whether a band is proud is read off the mix, with or without the dialogue key. Leaving
            // out the bands the dialogue is in was tried: on dialogue-led mixes hardly any band then
            // earned a notch at all, and the ranges did nothing to the music under the voice.)
            for (int k = D.lo; k < D.hi; ++k)
            {
                held[k] += D.persistCk[k] * (proud[k] - held[k]);
                if (! (held[k] >= 1.0e-4f))
                    held[k] = 0.0f;         // also catches NaN
            }
        }
        else if (activity > 0.0f) wantedCuts (D, p, wanted, steady ? D.steadyDb[c] : nullptr, lowSteady ? D.steadyDb[c] : nullptr); else std::fill (wanted + D.lo, wanted + D.hi, 0.0f);
        if (! tune.handOver)
            for (int k = D.lo; k < D.hi; ++k) wanted[k] *= activity;
        if (dlgAny)
            dialogueTick (D, c, p, dialogue, wanted);
        keepPeaks (D, c, wanted, p);
        smoothCuts (D, c, wanted);
    }

    /** Channel `to` gets what detector `from` decided. */
    void shareDetector (Det& D, int from, int to) noexcept
    {
        std::memcpy (D.cut[to], D.cut[from], sizeof (float) * (size_t) D.n);
        D.guards[to].held = D.guards[from].held;
        D.guards[to].easing = D.guards[from].easing;
        if (D.guards[from].easing)
            std::memcpy (D.guards[to].over, D.guards[from].over, sizeof (float) * (size_t) D.n);
        D.dlgActive[to] = D.dlgActive[from];
        if (D.dlgActive[from])
            std::memcpy (D.dlgEnv[to], D.dlgEnv[from], sizeof (float) * (size_t) D.n);
        D.dlgTaking[to] = D.dlgTaking[from];
        if (D.dlgTaking[from] || D.dlgActive[from])
            std::memcpy (D.dlgTaken[to], D.dlgTaken[from], sizeof (float) * (size_t) D.n);
        if (D.subEasing[from] || D.subEasing[to])
            std::memcpy (D.subOver[to], D.subOver[from], sizeof (float) * (size_t) D.n);
        D.subEasing[to] = D.subEasing[from];
        D.subWide[to] = D.subWide[from];
    }

    /** Channel c's band powers, by D's own bands (the ones in use). */
    void gatherPower (const Det& D, int c, float* out) const noexcept
    {
        if (! D.upper)
        {
            if (D.lo < kLowBands)
                for (int k = 0; k < kLowBands; ++k)
                    out[k] = lowSt[c].power[k] * lowComp[k];
            std::memcpy (out + kLowBands, power[c], sizeof (float) * kNumBands);
            return;
        }
        // The upper detector: the main bank up to B6, the upper bank from C7.
        const int fromMain = kUpperBankFirst - kUpperFirst;
        std::memcpy (out, power[c] + (kUpperFirst - kLowBands), sizeof (float) * (size_t) fromMain);
        const float* up = upSt[c].power;
        for (int j = 0; j < kUpperBankBands; ++j)
            out[fromMain + j] = up[j] * upComp[j];
    }

    /** The dialogue's power as it stands in channel c (or, with c < 0, the most of any channel), the same way. */
    void gatherDialogue (const Det& D, int c, float* out) const noexcept
    {
        const float* mainD = c < 0 ? dlgD : dlgDc[c];
        if (! D.upper)
        {
            if (D.lo < kLowBands)
                std::fill (out, out + kLowBands, 0.0f);     // the key is not analysed down there: speech has nothing under 41 Hz
            std::memcpy (out + kLowBands, mainD, sizeof (float) * kNumBands);
            return;
        }
        const int fromMain = kUpperBankFirst - kUpperFirst;
        std::memcpy (out, mainD + (kUpperFirst - kLowBands), sizeof (float) * (size_t) fromMain);
        std::memcpy (out + fromMain, c < 0 ? dlgDU : dlgDcU[c], sizeof (float) * kUpperBankBands);
    }

    /** One detector's turn at a tick: linked, grouped or each channel on its own. */
    void runDetector (Det& D, float activity, float link, bool grouped, const float* mainShared) noexcept
    {
        const int na = numAnalysed;
        const int* an = analysed;
        const int lo = D.lo, hi = D.hi;
        float chP[kMaxChannels][kDetBands];
        float shared[kDetBands], wanted[kDetBands], sharedDlg[kDetBands];

        if (dlgOnNow)
            gatherDialogue (D, -1, sharedDlg);

        // The level of the whole bottom, for the sub guard (the main detector, while the low bands run).
        float chSub[kMaxChannels] {}, sharedSub = 0.0f;
        if (! D.upper && lowRun)
            for (int a = 0; a < na; ++a)
            {
                chSub[an[a]] = subPow[an[a]];
                sharedSub = std::max (sharedSub, chSub[an[a]]);
            }

        if (! grouped && (link >= 0.999f || na == 1))
        {
            // Linked: one detector, on the louder channel per band, and every channel gets its notches.
            // (The main bank's share of that is already worked out: mainShared.)
            float one[kDetBands];
            if (D.upper)
            {
                const int fromMain = kUpperBankFirst - kUpperFirst;
                std::memcpy (shared, mainShared + (kUpperFirst - kLowBands), sizeof (float) * (size_t) fromMain);
                for (int a = 0; a < na; ++a)
                {
                    const float* up = upSt[an[a]].power;
                    for (int j = 0; j < kUpperBankBands; ++j)
                        one[j] = up[j] * upComp[j];
                    for (int j = 0; j < kUpperBankBands; ++j)
                        shared[fromMain + j] = a == 0 ? one[j] : std::max (shared[fromMain + j], one[j]);
                }
            }
            else
            {
                std::memcpy (shared + kLowBands, mainShared, sizeof (float) * kNumBands);
                if (lo < kLowBands)
                    for (int k = 0; k < kLowBands; ++k)
                    {
                        float m = lowSt[lead].power[k];
                        for (int a = 1; a < na; ++a)
                            m = std::max (m, lowSt[an[a]].power[k]);
                        shared[k] = m * lowComp[k];
                    }
            }
            detect (D, lead, shared, activity, wanted, sharedDlg, sharedSub);
            for (int a = 1; a < na; ++a)
                shareDetector (D, lead, an[a]);
            return;
        }

        for (int a = 0; a < na; ++a)
            gatherPower (D, an[a], chP[an[a]]);
        for (int k = lo; k < hi; ++k)
        {
            float m = chP[lead][k];
            for (int a = 1; a < na; ++a)
                m = std::max (m, chP[an[a]][k]);
            shared[k] = m;
        }

        if (grouped)
        {
            // Grouped: as linked, within each group. The front pair, the centre, the surrounds and
            // the heights each get one detector, on the louder of the group's channels per band,
            // kept in the slot of the group's first channel.
            float groupPower[kDetBands], mixed[kDetBands], groupDlg[kDetBands], chDlg[kDetBands];
            for (int g = 0; g < kNumGroups; ++g)
            {
                int members[kMaxChannels], nm = 0;
                for (int a = 0; a < na; ++a)
                    if (groupOf[an[a]] == g)
                        members[nm++] = an[a];
                if (nm == 0)
                    continue;
                for (int k = lo; k < hi; ++k)
                {
                    float m = chP[members[0]][k];
                    for (int i = 1; i < nm; ++i)
                        m = std::max (m, chP[members[i]][k]);
                    groupPower[k] = m;
                }
                float groupSub = 0.0f;
                for (int i = 0; i < nm; ++i)
                    groupSub = std::max (groupSub, chSub[members[i]]);
                // The dialogue as it stands in this group's channels: a group it is not in keeps its cuts.
                if (dlgOnNow)
                {
                    gatherDialogue (D, members[0], groupDlg);
                    for (int i = 1; i < nm; ++i)
                    {
                        gatherDialogue (D, members[i], chDlg);
                        for (int k = lo; k < hi; ++k)
                            groupDlg[k] = std::max (groupDlg[k], chDlg[k]);
                    }
                }
                if (link >= 0.999f || nm == 1)
                {
                    detect (D, members[0], groupPower, activity, wanted, groupDlg, groupSub);
                    for (int i = 1; i < nm; ++i)
                        shareDetector (D, members[0], members[i]);
                }
                else
                {
                    for (int i = 0; i < nm; ++i)
                    {
                        const int c = members[i];
                        for (int k = lo; k < hi; ++k)
                            mixed[k] = link * groupPower[k] + (1.0f - link) * chP[c][k];
                        const float mixedSub = link * groupSub + (1.0f - link) * chSub[c];
                        if (dlgOnNow)
                        {
                            float own[kDetBands];
                            gatherDialogue (D, c, chDlg);
                            for (int k = lo; k < hi; ++k)
                                own[k] = link * groupDlg[k] + (1.0f - link) * chDlg[k];
                            detect (D, c, mixed, activity, wanted, own, mixedSub);
                        }
                        else
                            detect (D, c, mixed, activity, wanted, sharedDlg, mixedSub);
                    }
                }
            }
        }
        else
        {
            float mixed[kDetBands], chDlg[kDetBands];
            for (int a = 0; a < na; ++a)
            {
                const int c = an[a];
                for (int k = lo; k < hi; ++k)
                    mixed[k] = link * shared[k] + (1.0f - link) * chP[c][k];
                const float mixedSub = link * sharedSub + (1.0f - link) * chSub[c];
                if (dlgOnNow)
                {
                    float own[kDetBands];
                    gatherDialogue (D, c, chDlg);
                    for (int k = lo; k < hi; ++k)
                        own[k] = link * sharedDlg[k] + (1.0f - link) * chDlg[k];
                    detect (D, c, mixed, activity, wanted, own, mixedSub);
                }
                else
                    detect (D, c, mixed, activity, wanted, sharedDlg, mixedSub);
            }
        }
    }

    /** After the detectors: what reaches the notches of each channel's cuts (see Det::outGain).
        Returns how far the detector's impact guard is up. */
    float letThrough (Det& D) noexcept
    {
        const int from = staticOn ? 0 : D.lo, to = staticOn ? D.n : D.hi;
        float heldMost = 0.0f;
        for (int a = 0; a < numAnalysed; ++a)
        {
            const int c = analysed[a];
            auto& g = D.guards[c];
            if (staticOn)
            {
                g.held = 0.0f;
                g.easing = false;
            }
            heldMost = std::max (heldMost, g.held);
            float* og = D.outGain[c];
            if (g.easing)
                for (int k = from; k < to; ++k)
                    og[k] = actGain * (1.0f - guardEaseShare * g.over[k]);
            else
                std::fill (og + from, og + to, actGain);
            // A band that is the dialogue's: the notch that is open there is eased off by what
            // the detector's state has not let go of yet (see dialogueTick).
            if (D.dlgActive[c] && ! staticOn)
            {
                const float* e = D.dlgEnv[c];
                const float* h = D.dlgTaken[c];
                for (int k = from; k < to; ++k)
                    og[k] *= std::min (1.0f, (1.0f - dlgAmount * e[k]) / (1.0f - dlgAmount * h[k] + 1.0e-6f));
            }
            // Under 58.3 Hz, and in the upper ranges: a hit in the band itself (see subTick).
            if (D.subEasing[c] && ! staticOn)
                for (int k = std::max (from, 0); k < (D.upper ? to : kSubGuardTop); ++k)
                    og[k] *= 1.0f - guardEaseShare * D.subOver[c][k];
        }
        return heldMost;
    }

    /** Whether the low bands and the upper bank are needed from this tick on. Each is run while
        its range asks for it, and after that until the notches it left open have let go. */
    void decideRuns() noexcept
    {
        const float lowest = std::clamp (params.edgeHz[0], kEdgeLowestHz, kEdgeMaxHz[0]);
        lowWanted = params.moduleOn[Woof] && lowest < kEdgeMinHz[0];
        const bool low = lowWanted || lowOpen;
        main.seedLo = main.seedHi = 0;
        if (low && ! lowRun)
        {
            // The low bands start from nothing: they are run for a while before they are used.
            clearLowBank();
            main.clearBands (0, kLowBands);
            for (int c = 0; c < kMaxChannels; ++c)
            {
                for (auto& v : main.subPast[c])
                    v = 0.0f;
                main.subAvg[c] = main.subBase[c] = main.subPeak[c] = main.subWide[c] = 0.0f;
                main.subPos[c] = main.subSince[c] = main.subHold[c] = 0;
            }
            lowWarmLeft = lowWarmTicks;
        }
        else if (low && lowWarmLeft > 0 && --lowWarmLeft == 0)
            main.seedHi = kLowBands;        // they join the detector at this tick: see steadyTick()
        if (! low)
            lowWarmLeft = 0;
        lowRun = low;
        lowIn = lowRun && lowWarmLeft == 0;

        upperWanted = params.upperOn[0] || params.upperOn[1];
        const bool up = upperWanted || upperOpen;
        if (up && ! upperRun)
        {
            clearUpperBank();
            upper.clear();
            upPhase = 0;
            upper.warm = 1;
        }
        else if (up && upper.warm > 0 && ++upper.warm > upperWarmTicks)
            upper.warm = 0;
        if (! up)
            upper.warm = 0;
        upperRun = up;

        if (lowRun || staticOn) filtWideLow = 3; else if (filtWideLow > 0) --filtWideLow;
        if (upperRun || staticOn) filtWideHigh = 3; else if (filtWideHigh > 0) --filtWideHigh;
        filtFrom = filtWideLow > 0 ? 0 : kLegacyFirstFilter;
        filtTo = filtWideHigh > 0 ? kNumFilters : kLegacyLastFilter + 1;
    }

    /** With one or two channels, and none of the low bands, the upper ranges and one range's Delta
        in use, a sample that is not a number is played as it comes, as it always has been, and it
        gets into the state of every notch that is open and of Snap's band, which then put out
        nothing but NaN until reset(). That is left as it is (the golden outputs hold it). But once
        any of the three is in use the bad sample is kept out (see process()), and at each tick
        any state that is already bad is cleared here, so that what is new cannot be stuck. */
    void repairStates() noexcept
    {
        for (int a = 0; a < numAnalysed; ++a)
        {
            const int c = analysed[a];
            for (int j = filtFrom; j < filtTo; ++j)
            {
                auto& f = filt[c][j];
                if (f.active && ! (std::abs (f.ic1) < 1.0e30f && std::abs (f.ic2) < 1.0e30f))
                    f.ic1 = f.ic2 = 0.0f;
            }
            auto& cp = clickPath[c];
            if (! (std::abs (cp.hp.y1) < 1.0e30f && std::abs (cp.hp.y2) < 1.0e30f && std::abs (cp.lp.y1) < 1.0e30f && std::abs (cp.lp.y2) < 1.0e30f
                   && std::abs (cp.hp.x1) < 1.0e30f && std::abs (cp.hp.x2) < 1.0e30f && std::abs (cp.lp.x1) < 1.0e30f && std::abs (cp.lp.x2) < 1.0e30f))
                cp = {};
            for (auto& slot : solo)
            {
                if (slot.range == kSoloAll)
                    continue;
                for (int j = filtFrom; j < filtTo; ++j)
                    if (! (std::abs (slot.ic1[c][j]) < 1.0e30f && std::abs (slot.ic2[c][j]) < 1.0e30f))
                        slot.ic1[c][j] = slot.ic2[c][j] = 0.0f;
                auto& sp = slot.click[c];
                if (! (std::abs (sp.hp.y1) < 1.0e30f && std::abs (sp.hp.y2) < 1.0e30f && std::abs (sp.lp.y1) < 1.0e30f && std::abs (sp.lp.y2) < 1.0e30f
                       && std::abs (sp.hp.x1) < 1.0e30f && std::abs (sp.hp.x2) < 1.0e30f && std::abs (sp.lp.x1) < 1.0e30f && std::abs (sp.lp.x2) < 1.0e30f))
                    sp = {};
            }
        }
    }

    void noteGuardStates() noexcept
    {
        guardStates = lowRun || upperRun || filtWideLow > 0 || filtWideHigh > 0
                   || (params.moduleOn[Woof] && params.edgeHz[0] < kEdgeMinHz[0]) || params.upperOn[0] || params.upperOn[1]
                   || (params.soloHonk && params.soloRange != kSoloAll) || soloTo >= 0 || soloFadeLeft > 0;
    }

    void tick() noexcept
    {
        decideRuns();
        noteGuardStates();
        if (guardStates && activeChannels <= 2)
            repairStates();
        updateDerived();
        ++tickCount;

        float shared[kNumBands];        // the main bank's bands, the louder channel of each
        // Unlinked is a link of nothing. Grouped needs more than two channels to differ from linked.
        const float link = params.linkMode == LinkMode::unlinked ? 0.0f : std::clamp (params.link, 0.0f, 1.0f);
        const bool grouped = params.linkMode == LinkMode::grouped && activeChannels > 2;
        // Only the channels this call is processing, and of those not an LFE. `lead` is the
        // first of them; with no LFE it is channel 0.
        const int na = numAnalysed;
        const int* an = analysed;

        // Backstop: if anything non-finite got into a channel's analysis, clear it.
        for (int a = 0; a < na; ++a)
        {
            const int c = an[a];
            if (! std::isfinite (programPower[c]) || ! std::isfinite (power[c][kNumBands / 2]))
            {
                for (auto& section : aaZ[c / kLanes])
                    for (auto& value : section)
                        value[c % kLanes] = 0.0f;
                programPower[c] = 0.0f;
                for (int k = 0; k < kBankBands; ++k)
                    s1a[c][k] = s2a[c][k] = s1b[c][k] = s2b[c][k] = power[c][k] = 0.0f;
                for (int k = 0; k < main.n; ++k)
                    main.slowPower[c][k] = 0.0f;
            }
            if (lowRun && (! std::isfinite (lowSt[c].power[kLowBands / 2]) || ! std::isfinite (subPow[c])))
            {
                lowSt[c] = {};
                subBandSt[c] = {};
                subPow[c] = 0.0f;
            }
            if (upperRun && ! std::isfinite (upSt[c].power[kUpperBankBands / 2]))
            {
                upSt[c] = {};
                for (auto& z : aaUZ[c])
                    z = {};
                for (int k = 0; k < upper.n; ++k)
                    upper.slowPower[c][k] = 0.0f;
            }
        }
        if (! std::isfinite (foldPowerL) || ! std::isfinite (foldPowerR))
            foldPowerL = foldPowerR = 0.0f;

        for (int k = 0; k < kNumBands; ++k)
        {
            float m = power[lead][k];
            for (int a = 1; a < na; ++a)
                m = std::max (m, power[an[a]][k]);
            shared[k] = m;
            frame.levelDb[kLowBands + k] = std::max (-120.0f, 10.0f * std::log10 (m + 1.0e-14f) + kFullScaleSineOffsetDb);
        }
        for (int k = 0; k < kLowBands; ++k)
        {
            float m = 0.0f;
            if (lowRun)
                for (int a = 0; a < na; ++a)
                    m = std::max (m, lowSt[an[a]].power[k] * lowComp[k]);
            frame.levelDb[k] = lowRun ? std::max (-120.0f, 10.0f * std::log10 (m + 1.0e-14f) + kFullScaleSineOffsetDb) : -120.0f;
        }
        for (int k = kMainBands; k < kAllBands; ++k)
        {
            const int j = k - kUpperBankFirst;
            float m = 0.0f;
            if (upperRun)
                for (int a = 0; a < na; ++a)
                    m = std::max (m, upSt[an[a]].power[j] * upComp[j]);
            frame.levelDb[k] = upperRun ? std::max (-120.0f, 10.0f * std::log10 (m + 1.0e-14f) + kFullScaleSineOffsetDb) : -120.0f;
        }
        frame.lowAnalysed = lowRun;
        frame.upperAnalysed = upperRun;

        // How busy the programme is. De-Honk is for the loud, dense moments. With one or two
        // channels: the louder channel. With more: the louder side of the stereo fold-down (see
        // setLayout), so that the Threshold means the same on a surround master as on its stereo
        // version. Taking the loudest single channel would read several dB low on a surround mix
        // spread over many speakers; adding every channel's power would read high.
        float prog;
        if (activeChannels <= 2)
        {
            prog = programPower[lead];
            for (int a = 1; a < na; ++a)
                prog = std::max (prog, programPower[an[a]]);
        }
        else
        {
            prog = std::max (foldPowerL, foldPowerR);
        }

        // With a sidechain switched in, the threshold listens to that instead.
        const bool keyed = params.keyOn && keyPresent;
        dialoguePowers (! staticOn && na > 1 && (grouped || link < 0.999f));
        frame.keyed = keyed || dlgOnNow;
        frame.keyDb = keyPresent ? std::max (-120.0f, 10.0f * std::log10 (keyPower + 1.0e-14f)) : -120.0f;
        if (keyed)
            prog = keyPower;
        const float progNow = std::max (-120.0f, 10.0f * std::log10 (prog + 1.0e-14f));
        programDb += (progNow > programDb ? levelAttackC : levelReleaseC) * (progNow - programDb);
        const bool always = params.thresholdDb <= kAlwaysBelowDb;
        if (! always)   // do not sink far below the threshold in a quiet stretch: the climb back is the delay
            programDb = std::max (programDb, params.thresholdDb - 12.0f);
        const float activity = always ? 1.0f
                             : smoothstep ((programDb - params.thresholdDb) / std::max (0.1f, tune.thresholdKneeDb));
        frame.programDb = programDb;
        frame.activity = activity;

        // Max Cut moves over a few milliseconds when it is changed, and every cut moves under it.
        // So does the amount of the impact guard. A range whose amount is unlocked has a Max Cut
        // of its own, which moves the same way.
        {
            const float target = std::clamp (params.maxCutDb, 0.0f, kCeilingMaxDb);
            if (ceilingSnap || std::abs (target - ceilingNow) < 1.0e-3f)
                ceilingNow = target;
            else
                ceilingNow += ceilingC * (target - ceilingNow);
            const float amount = std::clamp (params.impactGuard, 0.0f, 1.0f);
            if (ceilingSnap || std::abs (amount - guardAmountNow) < 1.0e-3f)
                guardAmountNow = amount;
            else
                guardAmountNow += ceilingC * (amount - guardAmountNow);
            const float upperShare = std::clamp (tune.upperMaxCutScale, 0.0f, 1.0f);
            for (int r = 0; r < kNumRanges; ++r)
            {
                if (params.rangeAmountLocked[r])
                {
                    // Locked: Max Cut, and for an upper range its set share of it.
                    ceilR[r] = r < kNumModules ? ceilingNow : upperShare * ceilingNow;
                    continue;
                }
                const float own = std::clamp (params.rangeMaxCutDb[r], 0.0f, kCeilingMaxDb);
                if (ceilingSnap || std::abs (own - ceilR[r]) < 1.0e-3f)
                    ceilR[r] = own;
                else
                    ceilR[r] += ceilingC * (own - ceilR[r]);
            }
            ceilingSnap = false;
            bool moved = ceilDirty || main.ceilLagging || upper.ceilLagging || changed (ceilSeen[kNumRanges], ceilingNow);
            for (int r = 0; r < kNumRanges; ++r)
                moved = moved || changed (ceilSeen[r], ceilR[r]);
            if (moved)
            {
                ceilDirty = false;
                ceilSeen[kNumRanges] = ceilingNow;
                for (int r = 0; r < kNumRanges; ++r)
                    ceilSeen[r] = ceilR[r];
                for (Det* dp : { &main, &upper })
                {
                    bool lagging = false;
                    for (int k = 0; k < dp->n; ++k)
                    {
                        float limit = dp->moduleOfBand[k] >= 0 ? ceilR[dp->firstRange + dp->moduleOfBand[k]] : ceilingNow;
                        // Under 58.3 Hz no notch goes deeper than Tuning::lowMaxCutDb.
                        if (! dp->upper && k < kLegacyFirstFilter && ! staticOn)
                            limit = std::min (limit, lowCeil);
                        // A band that has just come from a range with a higher Max Cut comes down to
                        // this one's over a few milliseconds, as Max Cut itself moves.
                        if (dp->ceilFrom[k] > 0.0f)
                        {
                            dp->ceilLag[k] = std::max (0.0f, dp->ceilFrom[k] - limit);
                            dp->ceilFrom[k] = 0.0f;
                        }
                        if (dp->ceilLag[k] > 0.0f)
                        {
                            float& lag = dp->ceilLag[k];
                            lag -= ceilingC * lag;
                            if (! (lag >= 1.0e-3f))
                                lag = 0.0f;
                            lagging = lagging || lag > 0.0f;
                            limit += lag;
                        }
                        dp->ceilK[k] = limit;
                    }
                    dp->ceilLagging = lagging;
                }
                for (int j = 0; j < kNumFilters; ++j)
                {
                    fCeil[j] = j < main.n ? main.ceilK[j] : ceilingNow;
                    if (j >= upper.base && upper.moduleOfBand[j - upper.base] >= 0)
                        fCeil[j] = j < main.n && main.moduleOfBand[j] >= 0 ? std::max (fCeil[j], upper.ceilK[j - upper.base]) : upper.ceilK[j - upper.base];
                }
            }
        }

        if (staticOn)
        {
            // Every band that has a bell, whichever detector holds it.
            for (int a = 0; a < na; ++a)
            {
                for (int k = 0; k < main.n; ++k)
                    main.cut[an[a]][k] = k < kNumFilters ? std::clamp (staticCut[k], 0.0f, ceilingNow) : 0.0f;
                for (int k = 0; k < upper.n; ++k)
                {
                    const int j = upper.base + k;
                    upper.cut[an[a]][k] = j >= main.n && j < kNumFilters ? std::clamp (staticCut[j], 0.0f, ceilingNow) : 0.0f;
                }
            }
        }
        else
        {
            runDetector (main, activity, link, grouped, shared);
            if (upperRun)
                runDetector (upper, upper.warm > 0 ? 0.0f : activity, link, grouped, shared);     // (its bank is warming up: nothing is asked for yet)
        }

        // The Threshold. Before the hand-over it scaled what the detector asked for, so a notch
        // closed under the Threshold at the release. Now it is a gain of its own on what reaches
        // the notches: it closes them as the programme falls, whatever Release is, and the
        // detector keeps what it had for when the programme comes back. It opens at the attack
        // and closes over thresholdCloseMs.
        if (tune.handOver && ! staticOn)
        {
            actGain += (activity > actGain ? attackC : closeC) * (activity - actGain);
            if (! (actGain >= 1.0e-3f) && activity <= 0.0f)
                actGain = 0.0f;         // a one-pole never quite arrives (also catches NaN)
        }
        else
            actGain = 1.0f;

        float total = 0.0f;
        frame.guard = letThrough (main);
        frame.upperGuard = upperRun || staticOn ? letThrough (upper) : 0.0f;
        const bool upperShown = upperRun || staticOn;
        if (dlgAny)
        {
            for (int k = 0; k < kAllBands; ++k)
            {
                float m = 0.0f;
                for (int a = 0; a < na; ++a)
                {
                    if (k >= main.lo && k < main.hi && main.dlgActive[an[a]])
                        m = std::max (m, dlgAmount * main.dlgEnv[an[a]][k]);
                    if (upperRun && k >= upper.base && upper.moduleOfBand[k - upper.base] >= 0 && upper.dlgActive[an[a]])
                        m = std::max (m, dlgAmount * upper.dlgEnv[an[a]][k - upper.base]);
                }
                frame.dialogue[k] = m;
            }
            dlgShown = true;
        }
        else if (dlgShown)
        {
            for (int k = 0; k < kAllBands; ++k)
                frame.dialogue[k] = 0.0f;
            dlgShown = false;
        }
        dialogueOver (shared);
        frame.dialogueTrimDb = dlgOnNow ? 10.0f * std::log10 (std::max (1.0e-8f, dlgGainMost)) : 0.0f;
        frame.keyMatch = dlgOnNow ? dlgFit : 0.0f;
        frame.keyOver = dlgOver;
        frame.snapDialogue = snapDlgPeak;
        snapDlgPeak = 0.0f;
        {
            const int from = staticOn ? 0 : main.lo;
            for (int k = 0; k < from; ++k)
                frame.cutDb[k] = 0.0f;
            for (int k = from; k < main.hi; ++k)
            {
                float m = main.cut[lead][k] * main.outGain[lead][k];
                for (int a = 1; a < na; ++a)
                    m = std::max (m, main.cut[an[a]][k] * main.outGain[an[a]][k]);
                frame.cutDb[k] = m;
                total = std::max (total, m);
            }
            for (int k = main.hi; k < kAllBands; ++k)
                frame.cutDb[k] = 0.0f;
        }
        // The low bands go on being run while any bell that exists only with them is open: the
        // twelve low bands' own, and the six from 41 to 55 Hz, which have always been analysed but
        // have a bell only while Woof reaches under kEdgeMinHz[0].
        bool lowStillOpen = false, upperStillOpen = false;
        float lowGuard = 0.0f;
        if (lowRun)
            for (int c = 0; c < channels; ++c)
            {
                for (int k = 0; k < kLegacyFirstFilter; ++k)
                    lowStillOpen = lowStillOpen || main.cut[c][k] > 0.0f;
                lowGuard = std::max (lowGuard, main.subWide[c]);
            }
        lowOpen = lowStillOpen && ! staticOn;
        frame.lowGuard = staticOn ? 0.0f : lowGuard;
        if (upperShown)
        {
            for (int k = 0; k < upper.n; ++k)
            {
                float m = upper.cut[lead][k] * upper.outGain[lead][k];
                for (int a = 1; a < na; ++a)
                    m = std::max (m, upper.cut[an[a]][k] * upper.outGain[an[a]][k]);
                if (m > 0.0f)
                {
                    float& shown = frame.cutDb[upper.base + k];
                    shown += m;
                    total = std::max (total, shown);
                }
            }
            for (int c = 0; c < channels; ++c)
                for (int k = 0; k < upper.n; ++k)
                    upperStillOpen = upperStillOpen || upper.cut[c][k] > 0.0f;
        }
        upperOpen = upperStillOpen && ! staticOn;
        frame.totalCutDb = total;
        frame.snapCutDb = clickPeakCutDb;
        frame.diffOffsetDb = diffGainTo == 1.0f ? 0.0f : std::clamp (8.6858896f * std::log (diffGainTo), -9.0f, 0.0f);

        // Wash: of the energy in the range, how much is not in peaks. A band counts as a peak when
        // it has stood above the bands a sixth to a third of an octave either side for a while (the
        // same test that earns a notch). The rest is wash.
        {
            const float* slow = main.slowPower[lead];
            const int nearB = std::max (1, kBandsPerOctave / 6), farB = std::max (nearB, kBandsPerOctave / 3);
            float inRange = 0.0f, peaks = 0.0f;
            for (int k = main.gLo + farB; k + farB < main.gHi; ++k)
            {
                if (main.focusW[k] <= 0.0f)
                    continue;
                float around = 0.0f;
                for (int d = nearB; d <= farB; ++d)
                    around += slow[k - d] + slow[k + d];
                around /= (float) (2 * (farB - nearB + 1));
                inRange += slow[k];
                if (slow[k] > around * std::exp (kLn10Over10 * tune.peakMinDb))
                    peaks += slow[k] - around;          // what stands above its surroundings
            }
            const float now = inRange > 1.0e-12f ? std::clamp (1.0f - peaks / inRange, 0.0f, 1.0f) : 0.0f;
            washSlow += onePoleCoef (2.0, fs / tickPeriod) * (now - washSlow);
            frame.wash = washSlow;
        }

        // The note profile: band power by note, across octaves, over several seconds.
        {
            const float coef = onePoleCoef ((double) std::max (0.5f, tune.keySeconds), fs / tickPeriod);
            float now[12] {};
            for (int k = 0; k < kNumBands; ++k)
                now[(k + 4) % 12] += shared[k];          // the main bank's band 0 is E, four semitones above C
            for (int n = 0; n < 12; ++n)
            {
                pitchClass[n] += coef * (now[n] - pitchClass[n]);
                frame.pitchClass[n] = pitchClass[n];
            }
        }
        clickPeakCutDb = 0.0f;
        for (int m = 0; m < kNumModules; ++m)
            frame.moduleCutDb[m] = 0.0f;
        for (int k = main.lo; k < main.hi; ++k)
            if (main.moduleOfBand[k] >= 0)
                frame.moduleCutDb[main.moduleOfBand[k]] = std::max (frame.moduleCutDb[main.moduleOfBand[k]], frame.cutDb[k]);
        for (int u = 0; u < kNumUpper; ++u)
            frame.upperCutDb[u] = 0.0f;
        if (upperRun)
            for (int k = 0; k < upper.n; ++k)
                if (upper.moduleOfBand[k] >= 0)
                    frame.upperCutDb[upper.moduleOfBand[k]] = std::max (frame.upperCutDb[upper.moduleOfBand[k]], frame.cutDb[upper.base + k]);
        ++frameCount;

        // A bell that has changed hands between the modules and the upper ranges moves to its new
        // Q over 50 ms if it is open, and at once if it is shut.
        if (fQMoving)
        {
            bool moving = false;
            for (int j = 0; j < kNumFilters; ++j)
            {
                const float target = fUpper[j] ? 1.0f : 0.0f;
                float& blend = fQBlend[j];
                if (blend == target)
                    continue;
                bool open = false;
                for (int a = 0; a < na; ++a)
                    open = open || filt[an[a]][j].active;
                blend = open ? blend + std::clamp (target - blend, -fQStep, fQStep) : target;
                moving = moving || blend != target;
            }
            fQMoving = moving;
        }

        std::fill (std::begin (targetKnown), std::end (targetKnown), false);
        for (int a = 0; a < na; ++a)
            setFilterTargets (an[a]);

        // Which notches are the same on every treated channel until the next tick: the same
        // coefficients and the same ramps, so they stay the same sample by sample.
        if (activeChannels > 2)
        {
            for (int j = filtFrom; j < filtTo; ++j)
            {
                const auto& f0 = filt[lead][j];
                bool same = true;
                for (int a = 1; a < na && same; ++a)
                {
                    const auto& f = filt[an[a]][j];
                    same = f.active == f0.active && ! changed (f.a1, f0.a1) && ! changed (f.m1, f0.m1)
                        && ! changed (f.dA1, f0.dA1) && ! changed (f.dM1, f0.dM1);
                }
                filterShared[j] = same;
            }
            sharedFlagsChannels = activeChannels;
        }
    }

    //============================================================================== click module
    void resetClick() noexcept
    {
        clickDet = {};
        for (auto& d : lowerDet) d = {};
        for (auto& d : upperDet) d = {};
        for (auto& c : clickPath) c = {};
        clickSpike = lowerSpike = upperSpike = {};
        clickGain = 0.0f;
        clickPeakCutDb = 0.0f;
        // The running levels start from nothing, so at first everything looks like a spike.
        clickWarmUp = (int) (0.003 * (double) std::max (1.0f, tune.clickBodyMs) * fs);
    }

    /** `mono` is the signal the listener is about to hear (sum of the channels). Writes, per
        sample, how much of the click band to take out (0..1). With `listening` false no new cut
        starts and whatever is open is let go, which is how the module switches off without a jump. */
    void detectClicks (const float* mono, float* amount, int n, bool listening) noexcept
    {
        const float margin = tune.clickMarginDb, neighbour = tune.clickNeighbourDb;
        const float slope = std::clamp (params.depth, 0.0f, 1.0f) * tune.clickSlope;
        const float ceiling = std::max (0.0f, tune.clickMaxCutDb);
        float deepest = clickPeakCutDb;

        for (int i = 0; i < n; ++i)
        {
            float x = mono[i];
            if (! (std::abs (x) < 1.0e8f))
                x = 0.0f;
            const float c = clickSpike.tick (clickDet.tick (clickBand, x), clickFastRel, clickSlowC);
            const float l = lowerSpike.tick (lowerDet[1].tick (lowerBand, lowerDet[0].tick (lowerBand, x)), clickFastRel, clickSlowC);
            const float u = upperSpike.tick (upperDet[1].tick (upperBand, upperDet[0].tick (upperBand, x)), clickFastRel, clickSlowC);

            float target = 0.0f;
            // Cheap test first: only take logs when the band is spiking at all.
            if (listening && c > 2.0f && clickSpike.fast > 1.0e-4f)
            {
                const float spike = 20.0f * std::log10 (c);
                const float around = 20.0f * std::log10 (std::max (l, u)) + neighbour;
                const float cutDb = std::min (ceiling, slope * std::max (0.0f, spike - std::max (margin, around)));
                if (cutDb > 0.0f)
                {
                    target = 1.0f - std::exp (-0.11512925f * cutDb);      // 1 - 10^(-dB/20)
                    deepest = std::max (deepest, cutDb);
                }
            }
            clickGain += (target > clickGain ? clickAttackC : clickReleaseC) * (target - clickGain);
            if (! (clickGain >= 1.0e-5f))
                clickGain = 0.0f;
            amount[i] = clickGain;
        }
        clickPeakCutDb = deepest;
    }

    /** detectClicks() with the dialogue stem to hand: `keyMono` is the key folded to one channel,
        in time with `mono`. The key goes through Snap's own band, and where its power there (at
        the gain the dialogue has in the mix) accounts for the mix's, the click is the dialogue's
        (a consonant) and is left alone by Dialogue Amount times that share. */
    void detectClicksKeyed (const float* mono, const float* keyMono, float* amount, int n, bool listening) noexcept
    {
        const float margin = tune.clickMarginDb, neighbour = tune.clickNeighbourDb;
        const float slope = std::clamp (params.depth, 0.0f, 1.0f) * tune.clickSlope;
        const float ceiling = std::max (0.0f, tune.clickMaxCutDb);
        const float keyGain = dlgSnapGainSq, amt = dlgAmount;
        float deepest = clickPeakCutDb, held = snapDlgPeak;

        for (int i = 0; i < n; ++i)
        {
            float x = mono[i];
            if (! (std::abs (x) < 1.0e8f))
                x = 0.0f;
            const float band = clickDet.tick (clickBand, x);
            const float c = clickSpike.tick (band, clickFastRel, clickSlowC);
            const float l = lowerSpike.tick (lowerDet[1].tick (lowerBand, lowerDet[0].tick (lowerBand, x)), clickFastRel, clickSlowC);
            const float u = upperSpike.tick (upperDet[1].tick (upperBand, upperDet[0].tick (upperBand, x)), clickFastRel, clickSlowC);

            const float kb = keyClickDet.tick (clickBand, keyMono[i]);
            const float mp = band * band, kp = kb * kb;
            snapMixPow += (mp > snapMixPow ? snapDlgAtkC : snapDlgRelC) * (mp - snapMixPow);
            snapKeyPow += (kp > snapKeyPow ? snapDlgAtkC : snapDlgRelC) * (kp - snapKeyPow);
            float share = 0.0f;
            const float d = keyGain * snapKeyPow;
            if (d > 1.0e-12f)
            {
                const float t = std::clamp ((d - dlgLo * snapMixPow) * dlgInvSpan / (snapMixPow + 1.0e-20f), 0.0f, 1.0f);
                share = amt * t * t * (3.0f - 2.0f * t);
            }

            float target = 0.0f;
            if (listening && c > 2.0f && clickSpike.fast > 1.0e-4f)
            {
                const float spike = 20.0f * std::log10 (c);
                const float around = 20.0f * std::log10 (std::max (l, u)) + neighbour;
                const float cutDb = std::min (ceiling, slope * std::max (0.0f, spike - std::max (margin, around)));
                if (cutDb > 0.0f)
                {
                    target = 1.0f - std::exp (-0.11512925f * cutDb);      // 1 - 10^(-dB/20)
                    if (share > 0.0f)
                    {
                        held = std::max (held, share);
                        deepest = std::max (deepest, -8.6858896f * std::log (std::max (1.0e-6f, 1.0f - target * (1.0f - share))));
                    }
                    else
                        deepest = std::max (deepest, cutDb);
                }
            }
            clickGain += (target > clickGain ? clickAttackC : clickReleaseC) * (target - clickGain);
            if (! (clickGain >= 1.0e-5f))
                clickGain = 0.0f;
            amount[i] = clickGain * (1.0f - share);
        }
        if (! std::isfinite (snapMixPow) || ! std::isfinite (snapKeyPow))
        {
            snapMixPow = snapKeyPow = 0.0f;
            keyClickDet = {};
        }
        clickPeakCutDb = deepest;
        snapDlgPeak = held;
    }

    //============================================================================== surround output
    // With more than two channels the treated signal is worked out for every channel first, so
    // that Snap's cut can run on four channels side by side, then each channel's output is
    // written in a loop of its own (it vectorises) and the level match's sums are taken four at a
    // time (which changes only the rounding of Diff's offset). Each channel otherwise gets the
    // same arithmetic as in the one- and two-channel loop in process().

    /** The notches and Snap's cut of every treated channel into wetBuf. */
    void treatSurround (int n, bool click, const float* clickAmount) noexcept
    {
        for (int a = 0; a < numAnalysed; ++a)
        {
            const int c = analysed[a];
            std::memcpy (wetBuf[c], dry[c], sizeof (float) * (size_t) n);
        }

        // Each notch in turn, on every channel. When the channels' notch is the same (always so
        // when linked), it runs on four channels side by side; otherwise channel by channel.
        // Either way each channel's notches run in the same order as in runFilters().
        const bool flagsValid = sharedFlagsChannels == activeChannels;
        const int groups = (numAnalysed + kLanes - 1) / kLanes;
        for (int j = filtFrom; j < filtTo; ++j)
        {
            if (flagsValid && filterShared[j])
            {
                if (! filt[lead][j].active)
                    continue;
                switch (groups)
                {
                    case 1:  runFilterLanes<1> (j, n); break;
                    case 2:  runFilterLanes<2> (j, n); break;
                    default: runFilterLanes<3> (j, n); break;
                }
            }
            else
            {
                for (int a = 0; a < numAnalysed; ++a)
                    runFilter (analysed[a], j, wetBuf[analysed[a]], n);
            }
        }

        if (click)
        {
            switch ((numAnalysed + kLanes - 1) / kLanes)
            {
                case 1:  clickCut<1> (n, clickAmount); break;
                case 2:  clickCut<2> (n, clickAmount); break;
                default: clickCut<3> (n, clickAmount); break;
            }
        }
    }

    /** Channel c's output from wetBuf and the delayed input, and its share of the level match. */
    void outputSurround (int c, float* x, int n, const float* gw, const float* gd, float& wetSq, float& drySq) noexcept
    {
        const float* wet = wetBuf[c];
        const float* d = dry[c];
        for (int i = 0; i < n; ++i)
            x[i] = gw[i] * wet[i] + gd[i] * d[i];

        float sw[4] {}, sd[4] {};
        int i = 0;
        for (; i + 4 <= n; i += 4)
            for (int j = 0; j < 4; ++j)
            {
                sw[j] += wet[i + j] * wet[i + j];
                sd[j] += d[i + j] * d[i + j];
            }
        for (; i < n; ++i)
        {
            sw[0] += wet[i] * wet[i];
            sd[0] += d[i] * d[i];
        }
        wetSq += (sw[0] + sw[1]) + (sw[2] + sw[3]);
        drySq += (sd[0] + sd[1]) + (sd[2] + sd[3]);
    }

    /** Snap's cut on G groups of kLanes treated channels at once (the same band filter on each,
        state per channel). Lanes past the last channel work on silence in a buffer of their own. */
    template <int G>
    void clickCut (int n, const float* clickAmount) noexcept
    {
        constexpr int W = G * kLanes;
        BandState st[W];
        float* w[W];
        for (int l = 0; l < W; ++l)
        {
            if (l < numAnalysed)
            {
                st[l] = clickPath[analysed[l]];
                w[l] = wetBuf[analysed[l]];
            }
            else
            {
                st[l] = {};
                w[l] = spareLane[l];
                std::fill (w[l], w[l] + n, 0.0f);
            }
        }
        for (int i = 0; i < n; ++i)
            for (int l = 0; l < W; ++l)
            {
                float& v = w[l][i];
                v -= clickAmount[i] * st[l].tick (clickBand, v);
            }
        for (int l = 0; l < numAnalysed && l < W; ++l)
            clickPath[analysed[l]] = st[l];
    }

    //============================================================================== dialogue sidechain, analysis
    /** The key's first channels through the low-pass, the decimator (in step with the channels')
        and the band bank, exactly as a channel goes. */
    void keyAnalysis (const float* const* key, int done, int n, int phase) noexcept
    {
        for (int l = 0; l < dlgLanes; ++l)
        {
            const float* in = key[l] + done;
            BiquadState z[4] = { keyAa[l][0], keyAa[l][1], keyAa[l][2], keyAa[l][3] };
            float* out = keyDecimated[l];
            int ph = phase, m = 0;
            for (int i = 0; i < n; ++i)
            {
                float x = in[i];
                if (! (std::abs (x) < 1.0e8f))
                    x = 0.0f;
                if (useAa)
                    for (int st = 0; st < 4; ++st)
                        x = tickBiquad (aa[st], z[st], x);
                if (ph == 0)
                    out[m++] = x;
                if (++ph >= decim)
                    ph = 0;
            }
            for (int st = 0; st < 4; ++st)
                keyAa[l][st] = z[st];
            bandBankKeep (keyS1a[l], keyS2a[l], keyS1b[l], keyS2b[l], keyPow[l], out, std::min (m, kDetectEvery), keyY[l], keyQ[l]);
        }
        keyProducts (std::min (numDecimated, kDetectEvery));
    }

    /** Diff's share of a channel's output: x is what the channel would play, d its untreated signal. */
    static void diffOutput (float* x, const float* d, int n, const float* df, const float* dg, bool full) noexcept
    {
        if (full)
            for (int i = 0; i < n; ++i)
                x[i] = dg[i] * d[i];
        else
            for (int i = 0; i < n; ++i)
                x[i] += df[i] * (dg[i] * d[i] - x[i]);
    }

    //============================================================================== audio path
    int latencyFor (float lookaheadMs) const noexcept
    {
        const float ms = std::isfinite (lookaheadMs) ? std::clamp (lookaheadMs, 0.0f, kMaxLookaheadMs) : 0.0f;
        return std::max (0, (int) std::lround ((double) ms * 0.001 * fs));
    }

    /** Any value that is not a number is replaced by its default, so that one bad value from
        the host cannot leave the core stuck. */
    void setParams (const Params& in) noexcept
    {
        const Params d;
        Params q = in;
        auto fix = [] (float& v, float fallback) { if (! std::isfinite (v)) v = fallback; };
        fix (q.depth, d.depth); fix (q.sharpness, d.sharpness); fix (q.speed, d.speed);
        fix (q.thresholdDb, d.thresholdDb); fix (q.link, d.link); fix (q.lookaheadMs, d.lookaheadMs);
        fix (q.mix, d.mix); fix (q.trimDb, d.trimDb);
        fix (q.releaseMs, d.releaseMs); fix (q.maxCutDb, d.maxCutDb); fix (q.impactGuard, d.impactGuard);
        for (int e = 0; e < kNumEdges; ++e)
            fix (q.edgeHz[e], d.edgeHz[e]);
        fix (q.dialogueAmount, d.dialogueAmount);
        for (int r = 0; r < kNumRanges; ++r)
        {
            fix (q.rangeAttackMs[r], d.rangeAttackMs[r]);
            fix (q.rangeReleaseMs[r], d.rangeReleaseMs[r]);
            fix (q.rangeDepth[r], d.rangeDepth[r]);
            fix (q.rangeSharpness[r], d.rangeSharpness[r]);
            fix (q.rangeMaxCutDb[r], d.rangeMaxCutDb[r]);
        }
        for (int u = 0; u < kNumUpper; ++u)
            fix (q.upperEdgeHz[u], d.upperEdgeHz[u]);
        if (q.soloRange < 0 || q.soloRange > kSoloSnap)
            q.soloRange = kSoloAll;
        if (q.linkMode != LinkMode::grouped && q.linkMode != LinkMode::unlinked)
            q.linkMode = LinkMode::linked;
        if (q.detection != Detection::steady)
            q.detection = Detection::fast;
        params = q;
    }

    /** Notch j of channel c, as in runFilters(). */
    void runFilter (int c, int j, float* x, int n) noexcept
    {
        auto& f = filt[c][j];
        if (! f.active)
            return;

        const float g = fG[j], dA1 = f.dA1, dM1 = f.dM1;
        float a1 = f.a1, m1 = f.m1, ic1 = f.ic1, ic2 = f.ic2;
        for (int i = 0; i < n; ++i)
        {
            a1 += dA1;
            m1 += dM1;
            const float a2 = g * a1, a3 = g * a2;
            const float v3 = x[i] - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            x[i] += m1 * v1;
        }
        f.a1 = a1; f.m1 = m1; f.ic1 = ic1; f.ic2 = ic2;
    }

    /** Notch j on every treated channel at once, G groups of kLanes, for when its coefficients
        and their ramps are the same on all of them (filterShared). The coefficients are stepped
        once and used by every lane; each lane's own arithmetic is that of runFilter(). */
    template <int G>
    void runFilterLanes (int j, int n) noexcept
    {
        constexpr int W = G * kLanes;
        const auto& f0 = filt[lead][j];
        const float g = fG[j], dA1 = f0.dA1, dM1 = f0.dM1;
        float a1 = f0.a1, m1 = f0.m1;
        float ic1[W], ic2[W];
        float* x[W];
        for (int l = 0; l < W; ++l)
        {
            if (l < numAnalysed)
            {
                const auto& f = filt[analysed[l]][j];
                ic1[l] = f.ic1;
                ic2[l] = f.ic2;
                x[l] = wetBuf[analysed[l]];
            }
            else
            {
                ic1[l] = ic2[l] = 0.0f;
                x[l] = spareLane[l];
                std::fill (x[l], x[l] + n, 0.0f);
            }
        }
        for (int i = 0; i < n; ++i)
        {
            a1 += dA1;
            m1 += dM1;
            const float a2 = g * a1, a3 = g * a2;
            for (int l = 0; l < W; ++l)
            {
                const float v3 = x[l][i] - ic2[l];
                const float v1 = a1 * ic1[l] + a2 * v3;
                const float v2 = ic2[l] + a2 * ic1[l] + a3 * v3;
                ic1[l] = 2.0f * v1 - ic1[l];
                ic2[l] = 2.0f * v2 - ic2[l];
                x[l][i] += m1 * v1;
            }
        }
        for (int l = 0; l < numAnalysed && l < W; ++l)
        {
            auto& f = filt[analysed[l]][j];
            f.a1 = a1; f.m1 = m1; f.ic1 = ic1[l]; f.ic2 = ic2[l];
        }
    }

    void runFilters (int c, float* x, int n) noexcept
    {
        for (int j = filtFrom; j < filtTo; ++j)
        {
            auto& f = filt[c][j];
            if (! f.active)
                continue;

            const float g = fG[j], dA1 = f.dA1, dM1 = f.dM1;
            float a1 = f.a1, m1 = f.m1, ic1 = f.ic1, ic2 = f.ic2;
            for (int i = 0; i < n; ++i)
            {
                a1 += dA1;
                m1 += dM1;
                const float a2 = g * a1, a3 = g * a2;
                const float v3 = x[i] - ic2;
                const float v1 = a1 * ic1 + a2 * v3;
                const float v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.0f * v1 - ic1;
                ic2 = 2.0f * v2 - ic2;
                x[i] += m1 * v1;
            }
            f.a1 = a1; f.m1 = m1; f.ic1 = ic1; f.ic2 = ic2;
        }
    }

    //============================================================================== low bands, upper bank
    /** The upper bank's share of the analysis for this chunk: each treated channel through a
        low-pass and a decimator of its own (to about 24 kHz) and the bands from C7 up; and the
        dialogue stem the same way while it is listened to. */
    void upperAnalysis (float* const* io, const float* const* key, int done, int n) noexcept
    {
        float dec[kMaxChunk];
        auto decimate = [&] (const float* in, BiquadState* state) -> int
        {
            BiquadState z0 = state[0], z1 = state[1], z2 = state[2], z3 = state[3];
            int ph = upPhase, m = 0;
            if (aaUSections == 4)
            {
                for (int i = 0; i < n; ++i)
                {
                    float x = in[i];
                    if (! (std::abs (x) < 1.0e8f))
                        x = 0.0f;
                    x = tickBiquad (aaU[3], z3, tickBiquad (aaU[2], z2, tickBiquad (aaU[1], z1, tickBiquad (aaU[0], z0, x))));
                    if (ph == 0)
                        dec[m++] = x;
                    if (++ph >= decimU)
                        ph = 0;
                }
            }
            else
            {
                for (int i = 0; i < n; ++i)
                {
                    float x = in[i];
                    if (! (std::abs (x) < 1.0e8f))
                        x = 0.0f;
                    if (useAaU)
                        x = tickBiquad (aaU[1], z1, tickBiquad (aaU[0], z0, x));
                    if (ph == 0)
                        dec[m++] = x;
                    if (++ph >= decimU)
                        ph = 0;
                }
            }
            state[0] = z0;
            state[1] = z1;
            state[2] = z2;
            state[3] = z3;
            return m;
        };
        for (int a = 0; a < numAnalysed; ++a)
        {
            const int c = analysed[a];
            const int m = decimate (io[c] + done, aaUZ[c]);
            runBank (upCo, upSt[c], dec, m, kUpperBankPad);
        }
        if (dlgRunning)
            for (int l = 0; l < dlgLanes; ++l)
            {
                const int m = decimate (key[l] + done, keyAaU[l]);
                runBank (upCo, keyUpSt[l], dec, m, kUpperBankPad);
            }
        upPhase = (upPhase + n) % decimU;
    }

    //============================================================================== Delta of one range
    /** Works out how much of each slot is played over the next n samples (w0, w1), starting a
        cross-fade if the range that is asked for has changed. False if neither slot is heard. */
    bool soloStep (int n, float* w0, float* w1) noexcept
    {
        const int asked = params.soloHonk && ! params.bypass ? params.soloRange : kSoloAll;
        const int playing = soloTo < 0 ? kSoloAll : solo[soloTo].range;
        if (soloSnap)
        {
            // The first samples after reset(): what is asked for is played from the start.
            soloSnap = false;
            for (auto& slot : solo)
                clearSolo (slot);
            soloTo = asked == kSoloAll ? -1 : 0;
            if (soloTo == 0)
            {
                solo[0].range = asked;
                solo[0].w = 1.0f;
            }
            soloFadeLeft = 0;
        }
        else if (soloFadeLeft == 0 && asked != playing)
        {
            if (asked == kSoloAll)
                soloTo = -1;
            else
            {
                const int s = soloTo == 0 ? 1 : 0;      // the one that is not being heard
                clearSolo (solo[s]);
                solo[s].range = asked;
                soloTo = s;
            }
            soloFadeLeft = soloFadeLength;
        }
        if (soloFadeLeft == 0 && solo[0].w <= 0.0f && solo[1].w <= 0.0f)
            return false;

        // Each slot's share moves in a straight line and is played along a curve with no corner
        // in it (the two slots' curves still add up to one).
        const float step = 1.0f / (float) soloFadeLength;
        float* out[kNumSoloSlots] = { w0, w1 };
        for (int s = 0; s < kNumSoloSlots; ++s)
        {
            const float target = s == soloTo ? 1.0f : 0.0f;
            float w = solo[s].w;
            for (int i = 0; i < n; ++i)
            {
                w += std::clamp (target - w, -step, step);
                out[s][i] = w * w * (3.0f - 2.0f * w);
            }
            solo[s].w = w;
        }
        soloFadeLeft = std::max (0, soloFadeLeft - n);
        if (soloFadeLeft == 0)
            for (int s = 0; s < kNumSoloSlots; ++s)
                solo[s].w = s == soloTo ? 1.0f : 0.0f;
        return true;
    }

    /** One slot's signal for channel c over this chunk: the untreated signal through the bells of
        the slot's range alone (or Snap's cut alone), each with the coefficients it has in the
        chain at this moment, so it must run before the chain moves them on. */
    void soloRender (SoloSlot& slot, int c, int n, bool click, const float* clickAmount) noexcept
    {
        float* y = slot.out[c];
        std::memcpy (y, dry[c], sizeof (float) * (size_t) n);
        if (slot.range == kSoloSnap)
        {
            auto& st = slot.click[c];
            if (click)
                for (int i = 0; i < n; ++i)
                    y[i] -= clickAmount[i] * st.tick (clickBand, y[i]);
            else
                st = {};
            return;
        }
        for (int j = filtFrom; j < filtTo; ++j)
        {
            if (filtRange[j] != slot.range)
                continue;
            const auto& f = filt[c][j];
            float& s1 = slot.ic1[c][j];
            float& s2 = slot.ic2[c][j];
            if (! f.active)
            {
                s1 = s2 = 0.0f;
                continue;
            }
            const float g = fG[j], dA1 = f.dA1, dM1 = f.dM1;
            float a1 = f.a1, m1 = f.m1, ic1 = s1, ic2 = s2;
            for (int i = 0; i < n; ++i)
            {
                a1 += dA1;
                m1 += dM1;
                const float a2 = g * a1, a3 = g * a2;
                const float v3 = y[i] - ic2;
                const float v1 = a1 * ic1 + a2 * v3;
                const float v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2.0f * v1 - ic1;
                ic2 = 2.0f * v2 - ic2;
                y[i] += m1 * v1;
            }
            s1 = ic1;
            s2 = ic2;
        }
    }

    /** Channel c's output with the slots in it: what is played in place of the treated signal is
        the treated signal cross-faded to the slots' signals by w0 and w1. */
    void soloOutput (int c, float* x, const float* wet, const float* d, int n, const float* gw, const float* gd,
                     const float* w0, const float* w1) noexcept
    {
        const float* y0 = solo[0].out[c];
        const float* y1 = solo[1].out[c];
        for (int i = 0; i < n; ++i)
        {
            const float played = wet[i] + w0[i] * (y0[i] - wet[i]) + w1[i] * (y1[i] - wet[i]);
            x[i] = gw[i] * played + gd[i] * d[i];
        }
    }

    void process (float* const* io, int numChannels, int numSamples, const float* const* key = nullptr, int numKeyChannels = 0) noexcept
    {
        if (! prepared || numSamples <= 0)
            return;

        const DenormalGuard guard;
        const int nch = std::min (numChannels, channels);
        if (nch <= 0)
            return;
        keyPresent = key != nullptr && numKeyChannels > 0;
        if (! keyPresent)
            keyPower = 0.0f;
        activeChannels = nch;
        numAnalysed = 0;
        lfeIn = false;
        for (int c = 0; c < nch; ++c)
        {
            lfeNow[c] = isLfe[c];
            if (isLfe[c])
                lfeIn = true;
            else
                analysed[numAnalysed++] = c;
        }
        if (numAnalysed == 0)
        {
            // setLayout() makes sure not every prepared channel is an LFE, but a call may pass
            // fewer channels than were prepared, and those few may all be LFEs. Then, as for an
            // all-LFE layout, treat them as ordinary channels: something must be analysed.
            for (int c = 0; c < nch; ++c)
            {
                lfeNow[c] = false;
                analysed[numAnalysed++] = c;
            }
            lfeIn = false;
        }
        lead = analysed[0];
        const bool surround = nch > 2;
        noteGuardStates();

        // Output mode. wet is the filtered signal, dry the delayed input.
        float targetWet, targetDry, targetLfe;
        {
            const float trim = std::pow (10.0f, std::clamp (params.trimDb, -24.0f, 24.0f) / 20.0f);   // Diff and Bypass win over Solo Honk
            const float mix = std::clamp (params.mix, 0.0f, 1.0f);
            if (params.bypass)                  { targetWet = 0.0f;         targetDry = 1.0f; }
            else if (params.soloHonk)           { targetWet = -trim * mix;  targetDry = trim * mix; }
            else                                { targetWet = trim * mix;   targetDry = trim * (1.0f - mix); }
            // An LFE's wet is its dry, so Mix makes no difference to it and Solo Honk silences it.
            targetLfe = params.bypass ? 1.0f : (params.soloHonk ? 0.0f : trim);
        }
        // Diff is a cross-fade of its own, from whatever the output is to the untreated signal
        // turned down to the treated one's loudness (an LFE: to the untreated signal as it is,
        // since it was not treated). Treated and untreated are the same signal but for the
        // notches, so the two are faded with gains that add up to one; gains that kept the power
        // constant would lift the level by 3 dB half-way. Bypass wins.
        const bool diffWanted = params.diff && ! params.bypass;
        const bool dlgWant = params.dialogueOn && keyPresent;
        if (dlgWant)
        {
            const int lanes = std::min (numKeyChannels, kKeyLanes);
            if (! dlgRunning || lanes != dlgLanes)
                clearKeyAnalysis();
            dlgLanes = lanes;
        }
        dlgRunning = dlgWant;
        const int wantedDelay = std::min (latencyFor (params.lookaheadMs), ringMask + 1 - kMaxChunk);
        if (snapGains)
        {
            gainWet = targetWet;
            gainDry = targetDry;
            gainLfe = targetLfe;
            delayNow = delayNext = wantedDelay;
            fadeLeft = 0;
            diffFade = diffFadeGoal = diffWanted ? 1.0f : 0.0f;
            diffFadeSlope = 0.0f;
            diffFadeAt = diffFadeLength;
            snapGains = false;
        }
        if (fadeLeft == 0 && wantedDelay != delayNow)
        {
            delayNext = wantedDelay;     // a change of lookahead cross-fades between the two delays
            fadeLeft = fadeLength;
        }

        float wet[kMaxChunk], gw[kMaxChunk], gd[kMaxChunk], gl[kMaxChunk], fade[kMaxChunk], clickAmount[kMaxChunk];
        float df[kMaxChunk], dg[kMaxChunk];     // Diff: how far in, and the gain on the untreated signal
        float keyMono[kMaxChunk];               // the dialogue stem folded to one channel, delayed as the channels are
        float soloW0[kMaxChunk], soloW1[kMaxChunk];   // Delta of one range: how much of each slot is played

        int done = 0;
        while (done < numSamples)
        {
            const int n = std::min ({ numSamples - done, samplesToTick, kMaxChunk });

            for (int i = 0; i < n; ++i)
            {
                gainWet += modeC * (targetWet - gainWet);
                gainDry += modeC * (targetDry - gainDry);
                gw[i] = gainWet;
                gd[i] = gainDry;
            }
            // A one-pole never quite arrives. Land on the target once it is inaudibly close, so
            // that Diff and Bypass give back the input exactly.
            if (std::abs (targetWet - gainWet) < 1.0e-5f) gainWet = targetWet;
            if (std::abs (targetDry - gainDry) < 1.0e-5f) gainDry = targetDry;
            if (lfeIn)
            {
                for (int i = 0; i < n; ++i)
                {
                    gainLfe += modeC * (targetLfe - gainLfe);
                    gl[i] = gainLfe;
                }
                if (std::abs (targetLfe - gainLfe) < 1.0e-5f) gainLfe = targetLfe;
            }

            if (fadeLeft > 0)
                for (int i = 0; i < n; ++i)
                    fade[i] = std::min (1.0f, 1.0f - (float) (fadeLeft - 1 - i) / (float) fadeLength);

            if (changed (diffWanted ? 1.0f : 0.0f, diffFadeGoal))
            {
                diffFadeGoal = diffWanted ? 1.0f : 0.0f;
                diffFadeStart = diffFade;
                diffFadeStartSlope = diffFadeSlope * (float) diffFadeLength;
                diffFadeAt = 0;
            }
            const bool diffMoving = diffFadeAt < diffFadeLength;
            const bool diffing = diffMoving || diffFade > 0.0f;
            const bool diffFull = ! diffMoving && diffFade >= 1.0f;
            if (diffing)
            {
                if (diffMoving)
                {
                    // A cubic from (start, its slope) to (goal, at rest).
                    const float p0 = diffFadeStart, m0 = diffFadeStartSlope, p1 = diffFadeGoal, inv = 1.0f / (float) diffFadeLength;
                    const float c2 = 3.0f * (p1 - p0) - 2.0f * m0, c3 = 2.0f * (p0 - p1) + m0;
                    int at = diffFadeAt;
                    for (int i = 0; i < n; ++i)
                    {
                        at = std::min (at + 1, diffFadeLength);
                        const float u = (float) at * inv;
                        df[i] = p0 + u * (m0 + u * (c2 + u * c3));
                    }
                    diffFadeAt = at;
                    const float u = (float) at * inv;
                    diffFade = at >= diffFadeLength ? p1 : df[n - 1];
                    diffFadeSlope = at >= diffFadeLength ? 0.0f : (m0 + u * (2.0f * c2 + 3.0f * u * c3)) * inv;
                }
                else
                    std::fill (df, df + n, diffFade);
                const float slope = (diffGainTo - diffGainFrom) / (float) n;
                for (int i = 0; i < n; ++i)
                    dg[i] = diffGainFrom + slope * (float) (i + 1);
            }

            antiAlias (io, done, n, nch, decimPhase);
            if (dlgRunning)
            {
                // The same bank, keeping each band's output for the chunk to set against the key's.
                for (int a = 0; a < numAnalysed; ++a)
                {
                    const int c = analysed[a];
                    bandBankKeep (s1a[c], s2a[c], s1b[c], s2b[c], power[c], decimated[c], std::min (numDecimated, kDetectEvery), bankY[c], nullptr);
                }
                keyAnalysis (key, done, n, decimPhase);
            }
            else
                for (int a = 0; a < numAnalysed; ++a)
                    bandBank (analysed[a], numDecimated);
            if (lowRun)
                for (int a = 0; a < numAnalysed; ++a)
                {
                    const int c = analysed[a];
                    runBank (lowCo, lowSt[c], decimated[c], numDecimated, kLowBands);
                    // The whole of the bottom, for the sub guard.
                    BandState st = subBandSt[c];
                    float pw = subPow[c];
                    for (int i = 0; i < numDecimated; ++i)
                    {
                        const float v = st.tick (subBand, decimated[c][i]);
                        pw += subPowC * (v * v - pw);
                    }
                    subBandSt[c] = st;
                    subPow[c] = pw;
                }
            if (upperRun)
                upperAnalysis (io, key, done, n);

            for (int c = 0; c < nch; ++c)
            {
                float* x = io[c] + done;
                if (c == 0 && keyPresent)
                {
                    // The sidechain's level: its loudest channel, the whole spectrum.
                    for (int i = 0; i < n; ++i)
                    {
                        float loudest = 0.0f;
                        for (int kc = 0; kc < numKeyChannels; ++kc)
                        {
                            const float v = key[kc][done + i];
                            loudest = std::max (loudest, std::abs (v) < 1.0e8f ? v * v : 0.0f);
                        }
                        keyPower += keyC * (loudest - keyPower);
                    }
                }

                float* d = dry[c];
                float* r = ring[c].data();
                int w = ringWrite;
                if (fadeLeft == 0)
                {
                    // The usual case: copy in and out in at most two pieces each, around the end
                    // of the ring. The ring is longer than the longest delay plus a chunk, so
                    // writing the whole chunk first cannot overwrite anything still to be read.
                    const int size = ringMask + 1;
                    const int in1 = std::min (n, size - w);
                    std::memcpy (r + w, x, sizeof (float) * (size_t) in1);
                    std::memcpy (r, x + in1, sizeof (float) * (size_t) (n - in1));
                    const int from = (w - delayNow) & ringMask;
                    const int out1 = std::min (n, size - from);
                    std::memcpy (d, r + from, sizeof (float) * (size_t) out1);
                    std::memcpy (d + out1, r, sizeof (float) * (size_t) (n - out1));
                }
                else
                {
                    for (int i = 0; i < n; ++i)
                    {
                        r[w] = x[i];
                        const float a = r[(w - delayNow) & ringMask], b = r[(w - delayNext) & ringMask];
                        d[i] = a + fade[i] * (b - a);
                        w = (w + 1) & ringMask;
                    }
                }
                if ((surround || guardStates) && ! lfeNow[c])
                {
                    // A NaN, an infinity or an absurd value in a treated channel becomes silence
                    // here, as the analysis already treats it, so that it cannot get into the
                    // notches' state (which would leave the channel NaN for good) or into
                    // Diff's level match. A sample that is a number is copied as it is. With one or
                    // two channels this is done only while the low bands, an upper range or one
                    // range's Delta is in use (guardStates): without them mono and stereo must
                    // give, bit for bit, what they always have, bad samples included. An LFE is
                    // played as it comes and holds no state.
                    for (int i = 0; i < n; ++i)
                        d[i] = std::abs (d[i]) < 1.0e8f ? d[i] : 0.0f;
                }
            }
            if (surround)
                foldDown();

            if (dlgRunning)
            {
                // The key for Snap: folded to one channel and through the same delay as the channels.
                float* r = keyRing.data();
                const float* k0 = key[0] + done;
                const float* k1 = dlgLanes > 1 ? key[1] + done : nullptr;
                int w = ringWrite;
                for (int i = 0; i < n; ++i)
                {
                    float v = k1 != nullptr ? 0.5f * (k0[i] + k1[i]) : k0[i];
                    if (! (std::abs (v) < 1.0e8f))
                        v = 0.0f;
                    r[w] = v;
                    keyMono[i] = r[(w - delayNow) & ringMask];
                    w = (w + 1) & ringMask;
                }
            }

            // Switched off in the middle of a cut, the module finishes letting go before it stops.
            const bool click = params.snapOn || clickGain > 0.0f;
            if (click)
            {
                if (! clickWasOn)
                    resetClick();
                // The detector listens to the channels folded down to one (the LFE left out).
                if (surround)
                {
                    for (int i = 0; i < n; ++i)
                        wet[i] = 0.0f;
                    for (int a = 0; a < numAnalysed; ++a)
                    {
                        const int c = analysed[a];
                        const float g = foldMono[c];
                        for (int i = 0; i < n; ++i)
                            wet[i] += g * dry[c][i];
                    }
                }
                else if (numAnalysed > 1)
                {
                    for (int i = 0; i < n; ++i)
                        wet[i] = 0.5f * (dry[0][i] + dry[1][i]);
                }
                else
                {
                    for (int i = 0; i < n; ++i)
                        wet[i] = dry[lead][i];
                }
                if (dlgRunning && ! staticOn)
                    detectClicksKeyed (wet, keyMono, clickAmount, n, params.snapOn && clickWarmUp <= 0);
                else
                    detectClicks (wet, clickAmount, n, params.snapOn && clickWarmUp <= 0);
                clickWarmUp = std::max (0, clickWarmUp - n);
            }
            clickWasOn = click;

            // Delta of one range: its bells alone on the untreated signal, before the chain moves them on.
            const bool soloing = soloStep (n, soloW0, soloW1);
            if (soloing)
                for (auto& slot : solo)
                    if (slot.range != kSoloAll)
                        for (int a = 0; a < numAnalysed; ++a)
                            soloRender (slot, analysed[a], n, click, clickAmount);

            if (surround)
                treatSurround (n, click, clickAmount);

            float wetSq = 0.0f, drySq = 0.0f;
            for (int c = 0; c < nch; ++c)
            {
                float* x = io[c] + done;
                const float* d = dry[c];
                if (lfeNow[c])
                {
                    for (int i = 0; i < n; ++i)
                        x[i] = gl[i] * d[i];
                    if (diffFull)
                        std::memcpy (x, d, sizeof (float) * (size_t) n);
                    else if (diffing)
                        for (int i = 0; i < n; ++i)
                            x[i] += df[i] * (d[i] - x[i]);
                    continue;
                }
                if (surround)
                {
                    outputSurround (c, x, n, gw, gd, wetSq, drySq);
                    if (soloing)
                        soloOutput (c, x, wetBuf[c], d, n, gw, gd, soloW0, soloW1);
                    if (diffing)
                        diffOutput (x, d, n, df, dg, diffFull);
                    continue;
                }
                std::memcpy (wet, d, sizeof (float) * (size_t) n);
                runFilters (c, wet, n);

                if (click)
                {
                    auto& st = clickPath[c];
                    for (int i = 0; i < n; ++i)
                        wet[i] -= clickAmount[i] * st.tick (clickBand, wet[i]);
                }

                // One loop and one running sum each, exactly as it always was. Rearranging this
                // (or the code around it) can change how the compiler vectorises the sums, and
                // with that their rounding, and mono and stereo must not change by a bit.
                for (int i = 0; i < n; ++i)
                {
                    wetSq += wet[i] * wet[i];
                    drySq += d[i] * d[i];
                    x[i] = gw[i] * wet[i] + gd[i] * d[i];
                }
                if (soloing)
                    soloOutput (c, x, wet, d, n, gw, gd, soloW0, soloW1);
                if (diffing)
                    diffOutput (x, d, n, df, dg, diffFull);
            }

            // How much quieter the treated signal is than the untreated one, over a few seconds: Diff
            // plays the untreated signal turned down by that much, so the comparison is fair.
            {
                // How much quieter: the power of each, averaged over diffMatchSeconds, and the
                // ratio of the two. Power, not decibels, so a loud moment counts for as much as it
                // weighs in what is heard; and all the time, so that where nothing is cut (under
                // the Threshold) the two come together and Diff is not turned down there. Both
                // averages start from nothing with the same coefficient, so their ratio is right
                // from the first moment.
                const float scale = 1.0f / (float) (n * numAnalysed);   // an LFE is the same both ways and is left out
                const float coef = onePoleCoef ((double) std::max (0.2f, tune.diffMatchSeconds), fs / (double) n);
                loudWet += coef * (wetSq * scale - loudWet);
                loudDry += coef * (drySq * scale - loudDry);
                if (! std::isfinite (loudWet) || ! std::isfinite (loudDry))
                    loudWet = loudDry = 0.0f;
                diffMatchDb = loudDry > 1.0e-9f ? std::clamp (10.0f * std::log10 ((loudWet + 1.0e-12f) / loudDry), -9.0f, 0.0f) : 0.0f;
                // The gain itself moves smoothly towards what that calls for, and in a straight
                // line through each chunk, whether Diff is on or not, so it is there when Diff is.
                const float target = diffMatchDb == 0.0f ? 1.0f : std::exp (0.11512925f * diffMatchDb);
                diffGainFrom = diffGainTo;
                diffGainTo += onePoleCoef (0.001 * (double) std::max (1.0f, tune.diffGainMs), fs / (double) n) * (target - diffGainTo);
                if (std::abs (target - diffGainTo) < 1.0e-6f)
                    diffGainTo = target;
            }

            if (fadeLeft > 0)
            {
                fadeLeft = std::max (0, fadeLeft - n);
                if (fadeLeft == 0)
                    delayNow = delayNext;
            }

            ringWrite = (ringWrite + n) & ringMask;
            decimPhase = (decimPhase + n) % decim;
            samplesToTick -= n;
            done += n;

            if (samplesToTick <= 0)
            {
                tick();
                samplesToTick = tickPeriod;
            }
        }
    }
};

//==================================================================================================
Core::Core() : impl (std::make_unique<Impl>()) {}
Core::~Core() = default;

void Core::prepare (double sampleRate, int, int numChannels)   { impl->prepare (sampleRate, numChannels, ChannelLayout {}); }
void Core::prepare (double sampleRate, int, int numChannels, const ChannelLayout& layout)
{
    impl->prepare (sampleRate, numChannels, layout);
}
void Core::reset()                                             { if (impl->prepared) impl->reset(); }
void Core::setParams (const Params& p) noexcept                { impl->setParams (p); }
void Core::setTuning (const Tuning& t) noexcept                { impl->tune = t; impl->dirtyAll = true; }
const Tuning& Core::tuning() const noexcept                    { return impl->tune; }

void Core::process (float* const* channels, int numChannels, int numSamples) noexcept
{
    impl->process (channels, numChannels, numSamples);
}

void Core::processWithKey (float* const* channels, int numChannels, const float* const* key, int numKeyChannels, int numSamples) noexcept
{
    impl->process (channels, numChannels, numSamples, key, key != nullptr ? numKeyChannels : 0);
}

int Core::latencySamples() const noexcept                      { return latencySamplesFor (impl->params.lookaheadMs); }
int Core::latencySamplesFor (float lookaheadMs) const noexcept { return impl->latencyFor (lookaheadMs); }

int Core::numBands() const noexcept                            { return kAllBands; }
float Core::bandHz (int band) const noexcept
{
    return kLegacyLowHz * std::pow (2.0f, (float) (std::clamp (band, 0, kAllBands - 1) - kLowBands) / (float) kBandsPerOctave);
}

const DisplayFrame& Core::displayFrame() const noexcept        { return impl->frame; }
std::uint32_t Core::frameCounter() const noexcept              { return impl->frameCount; }

void Core::debugSetStaticCuts (const float* cutDbPerBand) noexcept
{
    impl->staticOn = cutDbPerBand != nullptr;   // bands without a filter and depths over the ceiling are dropped in tick()
    impl->ceilDirty = true;
    if (cutDbPerBand != nullptr)
        for (int k = 0; k < kAllBands; ++k)
            impl->staticCut[k] = std::max (0.0f, cutDbPerBand[k]);
}

} // namespace dehonk
