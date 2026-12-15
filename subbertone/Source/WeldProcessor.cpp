#include "WeldProcessor.h"

#include <algorithm>
#include <functional>
#include <limits>

namespace
{
    constexpr double c_pi = 3.14159265358979323846;

    // Exact comparison on purpose (a glide that has arrived, a value that has not moved); std::equal_to keeps
    // -Wfloat-equal quiet.
    bool exactlyEqual(double a, double b) { return std::equal_to<double>()(a, b); }
    constexpr double c_twoPi = 2.0 * c_pi;
    constexpr double c_ln10Over20 = 2.302585092994046 / 20.0;

    // Host values outside this are bugs; they must not reach the filter design or buffer sizes.
    constexpr double c_minSampleRate = 8000.0;
    constexpr double c_maxSampleRate = 768000.0;

    // Halfband stopband target (Kaiser estimate), the same rule as MASTER's. Only the saturated layer's
    // difference from the clean feed goes through the filters. An 80 dB design costs about 10 more samples
    // of delay at 48 kHz and changes the aliasing by nothing measurable: the fold at the inner rate sets
    // the floor, not the filters.
    constexpr double c_halfbandStopbandDb = 60.0;
    constexpr int c_maxHalfbandHalf = 32;

    // Anything this far over full scale is a fault upstream; it is held here so no state can run away.
    constexpr double c_inputLimit = 1024.0;

    constexpr double c_seamQ = 0.464;
    constexpr double c_butterworthK = 1.4142135623730951;   // 1/Q, Q = 0.7071
    constexpr int c_coeffInterval = 16;
    constexpr double c_splitGlideSeconds = 0.020;

    // GLOW. Headroom of the positive side falls with Bias; the negative side sits 1.3 times further out,
    // which is where the even harmonics come from. Q sets how far the gain rides the slow level, and the
    // slow level follows at 11.2 Hz. Knee width is 6 % of each clip level.
    constexpr double c_glowHeadroomAtZero = 16.7;
    constexpr double c_glowHeadroomPerBias = 0.1375;
    constexpr double c_glowFloorRatio = 1.3;
    constexpr double c_glowRideRatio = 2.7;
    constexpr double c_glowKnee = 0.06;
    constexpr double c_glowFollowHz = 11.2;
    constexpr double c_glowMinGain = 0.05;
    constexpr double c_glowMaxGain = 6.0;
    constexpr double c_kneeReach = 20.0;   // beyond this many knee widths the knee is a line or a constant

    // Level match: the stage's state read with a hold (rises at once, falls back over 60 ms) and a slow
    // bounded trim for what the state alone does not know about the signal.
    constexpr double c_heldReleaseSeconds = 0.060;
    constexpr double c_matchSeconds = 0.300;
    constexpr double c_trimMinDb = -3.0;
    constexpr double c_trimMaxDb = 9.0;
    constexpr double c_trimSlewDbPerSecond = 6.0;
    constexpr double c_matchFloor = 1.0e-10;   // (-100 dBFS)^2
    constexpr double c_bandTilt = 0.85;

    // HEAT: the low band's fixed ceiling and its knee (a share of the ceiling). A low band louder than the ceiling is
    // flattened, which adds rasp and holds loud material in: with SQUEEZE it makes Amount 100 a few dB quieter than
    // Amount 0 on loud input (about 6 dB on a steady signal peaking near -2 dBFS, 3 dB of it from here). Fitted on the hot run-ups against
    // the target character's oversampled renders, per 0.5 s frame binned by how dark the input is: clipping the low
    // band brightens the dark, rumble-heavy frames; clipping the high band as well only takes its own top away.
    constexpr double c_heatCeiling = 0.25118864315095801;   // -12 dBFS
    constexpr double c_heatKnee = 0.10;

    // SQUEEZE: dB of output per dB of input, the level where it is unity, the floor below which it stops, and
    // the power follower (both bands together; 20 ms keeps a 12 dB step settling within about 80 ms).
    constexpr double c_squeezeExponent = 0.80;
    constexpr double c_squeezePivotDb = -20.0;
    constexpr double c_squeezeFloorDb = -44.0;
    constexpr double c_squeezeSeconds = 0.020;

    // A gentle lift of the top of the saturated layer (first-order shelf), scaled by Bias above 50 %: at the
    // highest Bias the stage alone is 1 to 2 dB short of the target character's upper harmonics.
    constexpr double c_shelfHz = 3000.0;

    // CHARACTER. Fitted at Push 48 / Bias 100 on the six run-ups as recorded and 12 dB down, each character
    // against the target mode it stands for.
    //   Top lift (the shelf above), dB at the highest Bias: the heavy mode measures about 1 dB brighter than the
    //   soft one at every input level.
    constexpr double c_flareShelfDb = 3.5;
    constexpr double c_warmShelfDb = 2.0;
    //   FLARE: high-band peaks over -9 dBFS (after the level match) are thrown further out, one extra dB per dB
    //   at first, never by more than c_flareReach. The target mode lets hot peaks through and spits on them
    //   until it runs away; here the extra is a bounded function of the sample, with no feedback and no memory.
    //   Nothing reaches the threshold when the input is 12 dB down.
    constexpr double c_flareThreshold = 0.35481338923357547;   // -9 dBFS
    constexpr double c_flareSlope = 1.0;
    constexpr double c_flareReach = 1.0;                        // full scale
    //   WARM: each band is rounded off under -9 dBFS with a wide quadratic knee (it starts bending at half
    //   the ceiling). The small lift makes up the level the rounding takes off, so both characters sit at
    //   the same loudness (within about 0.8 dB on engine run-ups) and the switch changes character only.
    constexpr double c_warmCeiling = 0.35481338923357547;      // -9 dBFS
    constexpr double c_warmKnee = 0.5;
    constexpr double c_warmLiftDb = 0.6;
    constexpr double c_characterSeconds = 0.004;               // two-pole glide: a switch settles in about 25 ms

    // The stage's steady make-up (dB) against its normalised slow state, from c_mapFirstState in steps of
    // c_mapStep (measured on steady tones and stacks with the map tool; see weldtest map).
    constexpr double c_mapFirstState = -8.0;
    constexpr double c_mapStep = 0.5;
    constexpr std::array<double, 27> c_levelMap { 0.11, 0.11, 0.11, 0.11, 0.12, 0.12, 0.12, 0.15, 0.26, 0.37, 0.53,
                                                    0.87, 1.46, 2.29, 3.23, 4.15, 4.93, 5.32, 5.00, 3.77, 1.63, -1.24,
                                                    -2.59, -2.49, -2.40, -2.34, -2.31 };

    // EDGE: a ceiling at 0 dBFS per band. The knee starts at 0.45 and tops out at 1.0.
    constexpr double c_edgeKneeStart = 0.45;
    constexpr double c_edgeKneeSpan = 1.10;
    constexpr double c_edgeMinSeconds = 0.16e-3;
    constexpr double c_edgeAverageSeconds = 0.07e-3;
    constexpr double c_edgeFastSeconds = 0.13e-3;
    constexpr double c_edgeSlowSeconds = 0.51e-3;
    constexpr double c_smoothFallSeconds = 0.50e-3;
    constexpr double c_smoothRiseSeconds = 0.95e-3;

    double besselI0(double x)
    {
        double sum = 1.0;
        double term = 1.0;

        for (int k = 1; k < 64; ++k)
        {
            const double h = x / (2.0 * k);
            term *= h * h;
            sum += term;

            if (term < sum * 1.0e-17)
                break;
        }

        return sum;
    }

    double onePoleCoeff(double seconds, double rate)
    {
        return 1.0 - std::exp(-1.0 / (seconds * rate));
    }

    double sanitise(float v)
    {
        const double x = static_cast<double>(v);

        if (! std::isfinite(x))
            return 0.0;

        return std::clamp(x, -c_inputLimit, c_inputLimit);
    }

    // ~max(v, -H) with a knee of width s
    inline double softFloor(double v, double H, double s)
    {
        const double z = (v + H) / s;

        if (z > c_kneeReach)
            return v;

        if (z < -c_kneeReach)
            return -H;

        return -H + s * std::log1p(std::exp(z));
    }

    // ~min(v, H) with a knee of width s
    inline double softCeil(double v, double H, double s)
    {
        const double z = (H - v) / s;

        if (z > c_kneeReach)
            return v;

        if (z < -c_kneeReach)
            return H;

        return H - s * std::log1p(std::exp(z));
    }

    // EDGE's FIRM curve: unity to the knee start, then a smooth bend that tops out at exactly 1.
    inline double firmCurve(double a)
    {
        const double t = std::clamp((a - c_edgeKneeStart) / c_edgeKneeSpan, 0.0, 1.0);
        const double t3 = t * t * t;
        return std::min(a, c_edgeKneeStart) + c_edgeKneeSpan * (t - t3 + 0.5 * t3 * t);
    }

    inline double smoothCurve(double a, double p)
    {
        return 1.0 - std::pow(1.0 - std::min(a / p, 1.0), p);
    }

    double edgeStatic(double a, double shape, bool firm)
    {
        if (firm)
            return (1.0 - shape) * a + shape * firmCurve(a);

        return smoothCurve(a, 1.0 + 2.0 * shape);
    }
}

//==============================================================================================================
void WeldProcessor::Glide::setTime(double seconds, double rate)
{
    coeff = onePoleCoeff(seconds, rate);
}

void WeldProcessor::Glide::snap(double v)
{
    fast = value = target = v;
    moving = false;
}

void WeldProcessor::Glide::setTarget(double v)
{
    target = v;
    moving = ! exactlyEqual(v, value) || ! exactlyEqual(v, fast);
}

void WeldProcessor::History::prepare(int lengthSamples)
{
    length = std::max(1, lengthSamples);
    buffer.assign(static_cast<size_t>(2 * length), 0.0);
    position = 0;
}

void WeldProcessor::History::reset()
{
    std::fill(buffer.begin(), buffer.end(), 0.0);
    position = 0;
}

//==============================================================================================================
void WeldProcessor::HalfbandDesign::design(double lowRate, double passbandHz)
{
    // Kaiser-windowed sinc halfband, flat to the passband edge. It is symmetric about the lower rate's
    // Nyquist, so the stopband starts at lowRate - passband and products in between alias to above the
    // passband edge, out of the way.
    const double transition = c_twoPi * (lowRate - 2.0 * passbandHz) / (2.0 * lowRate);
    const double minTaps = (c_halfbandStopbandDb - 7.95) / (2.285 * transition) + 1.0;

    int k = static_cast<int>(std::ceil((minTaps + 1.0) / 4.0));
    k = std::clamp(k + (k & 1), 2, c_maxHalfbandHalf);
    half = k;

    const int c = 2 * half - 1;
    const double beta = 0.1102 * (c_halfbandStopbandDb - 8.7);
    const double norm = besselI0(beta);

    taps.assign(static_cast<size_t>(2 * half), 0.0);
    double sum = 0.0;

    for (int m = 0; m < 2 * half; ++m)
    {
        const double t = static_cast<double>(2 * m - c);
        const double ratio = t / static_cast<double>(c);
        const double window = besselI0(beta * std::sqrt(std::max(0.0, 1.0 - ratio * ratio))) / norm;
        const double tap = std::sin(0.5 * c_pi * t) / (c_pi * t) * window;
        taps[static_cast<size_t>(m)] = tap;
        sum += tap;
    }

    // Exactly 0.5 per polyphase branch, so neither phase has a DC error.
    for (auto& tap : taps)
        tap *= 0.5 / sum;
}

void WeldProcessor::Upsampler::process(const HalfbandDesign& d, double x, double& first, double& second)
{
    history.push(x);
    const double* r = history.recent();
    const double* t = d.taps.data();
    const int n = 2 * d.half;
    double acc = 0.0;

    for (int m = 0; m < n; ++m)
        acc += t[m] * r[m];

    first = 2.0 * acc;           // zero-stuffing halves the level
    second = r[d.half - 1];      // the centre tap (0.5, doubled)
}

double WeldProcessor::Downsampler::process(const HalfbandDesign& d, double first, double second)
{
    even.push(first);
    odd.push(second);
    const double* r = even.recent();
    const double* t = d.taps.data();
    const int n = 2 * d.half;
    double acc = 0.0;

    for (int m = 0; m < n; ++m)
        acc += t[m] * r[m];

    return acc + 0.5 * odd.recent()[d.half];
}

//==============================================================================================================
void WeldProcessor::Svf::run(double x, double a1, double a2, double a3, double& low, double& band)
{
    const double v3 = x - ic2;
    const double v1 = a1 * ic1 + a2 * v3;
    const double v2 = ic2 + a2 * ic1 + a3 * v3;
    ic1 = 2.0 * v1 - ic1;
    ic2 = 2.0 * v2 - ic2;
    low = v2;
    band = v1;
}

void WeldProcessor::computeSplit(double hz, double seamDb)
{
    const double fc = std::clamp(hz, 10.0, 0.45 * m_sampleRate);
    const double g = std::tan(c_pi * fc / m_sampleRate);

    m_split.G = g / (1.0 + g);

    m_split.k = c_butterworthK;
    m_split.a1 = 1.0 / (1.0 + g * (g + m_split.k));
    m_split.a2 = g * m_split.a1;
    m_split.a3 = g * m_split.a2;

    // The bell is skipped only at exactly 0 dB, so a Seam of 0 costs nothing and changes nothing.
    m_split.seamOn = (seamDb != 0.0);

    if (m_split.seamOn)
    {
        const double A = std::pow(10.0, seamDb / 40.0);
        const double k = 1.0 / (c_seamQ * A);
        m_split.seamK = k;
        m_split.seamGain = A * A - 1.0;
        m_split.seamA1 = 1.0 / (1.0 + g * (g + k));
        m_split.seamA2 = g * m_split.seamA1;
        m_split.seamA3 = g * m_split.seamA2;
    }
}

void WeldProcessor::split(Splitter& s, double x, double& low, double& high) const
{
    if (m_split.seamOn)
    {
        double l = 0.0, b = 0.0;
        s.seam.run(x, m_split.seamA1, m_split.seamA2, m_split.seamA3, l, b);
        x += m_split.seamK * m_split.seamGain * b;
    }

    const double G = m_split.G;

    switch (m_params.slope)
    {
        case 6:
        {
            // One-pole: low plus high is the input exactly.
            low = s.lp1.lowpass(x, G);
            high = x - low;
            break;
        }

        case 24:
        {
            // Two Butterworth sections per band: the sum is a second-order all-pass, back in phase at the top.
            double l1 = 0.0, b1 = 0.0, l2 = 0.0, b2 = 0.0;
            s.lr1.run(x, m_split.a1, m_split.a2, m_split.a3, l1, b1);
            s.lr2.run(l1, m_split.a1, m_split.a2, m_split.a3, l2, b2);
            low = l2;

            double m1 = 0.0, c1 = 0.0, m2 = 0.0, c2 = 0.0;
            s.hr1.run(x, m_split.a1, m_split.a2, m_split.a3, m1, c1);
            const double h1 = x - m_split.k * c1 - m1;
            s.hr2.run(h1, m_split.a1, m_split.a2, m_split.a3, m2, c2);
            high = h1 - m_split.k * c2 - m2;
            break;
        }

        default:
        {
            // Two one-poles per band, the high band inverted: the sum is a first-order all-pass
            // (+1 at DC, 90 degrees at Split, -1 at Nyquist).
            low = s.lp2.lowpass(s.lp1.lowpass(x, G), G);
            const double h1 = x - s.hp1.lowpass(x, G);
            high = -(h1 - s.hp2.lowpass(h1, G));
            break;
        }
    }
}

//==============================================================================================================
void WeldProcessor::EdgeFirm::prepare(int minWindow, int avgWindow)
{
    window = std::max(1, minWindow);
    capacity = window + 1;
    values.assign(static_cast<size_t>(capacity), 1.0);
    stamps.assign(static_cast<size_t>(capacity), 0);
    boxLength = std::max(1, avgWindow);
    box.assign(static_cast<size_t>(boxLength), 1.0);
    reset();
}

void WeldProcessor::EdgeFirm::reset()
{
    head = 0;
    count = 0;
    now = 0;
    std::fill(box.begin(), box.end(), 1.0);
    boxPosition = 0;
    boxSum = static_cast<double>(boxLength);
    eA = eB = 0.0;
    smooth = 1.0;
}

double WeldProcessor::EdgeFirm::slidingMin(double v)
{
    ++now;

    while (count > 0)
    {
        const int back = (head + count - 1) % capacity;

        if (values[static_cast<size_t>(back)] < v)
            break;

        --count;
    }

    const int slot = (head + count) % capacity;
    values[static_cast<size_t>(slot)] = v;
    stamps[static_cast<size_t>(slot)] = now;
    ++count;

    while (stamps[static_cast<size_t>(head)] <= now - window)
    {
        head = (head + 1) % capacity;
        --count;
    }

    return values[static_cast<size_t>(head)];
}

double WeldProcessor::EdgeFirm::average(double v)
{
    boxSum += v - box[static_cast<size_t>(boxPosition)];
    box[static_cast<size_t>(boxPosition)] = v;

    if (++boxPosition == boxLength)
    {
        // Re-add once per lap so the running sum cannot drift.
        boxPosition = 0;
        boxSum = 0.0;

        for (const double b : box)
            boxSum += b;
    }

    return boxSum / static_cast<double>(boxLength);
}

//==============================================================================================================
void WeldProcessor::prepare(double sampleRate, int maxChannels, int maxBlockSize)
{
    m_sampleRate = std::clamp(sampleRate, c_minSampleRate, c_maxSampleRate);
    m_maxChannels = std::max(1, maxChannels);
    m_maxBlock = std::max(1, maxBlockSize);

    // The stages always run at 176.4 kHz or above, so the sound does not depend on the host rate.
    m_factor = (m_sampleRate <= 50000.0) ? 4 : (m_sampleRate <= 100000.0 ? 2 : 1);
    m_stages = (m_factor == 4) ? 2 : (m_factor == 2 ? 1 : 0);
    m_innerRate = m_sampleRate * m_factor;

    const double passband = std::min(20000.0, 0.4535 * m_sampleRate);
    m_designA.design(m_sampleRate, passband);
    m_designB.design(2.0 * m_sampleRate, passband);

    // Round trip in inner samples: each stage's up and down filters together delay by twice their centre at
    // that stage's higher rate. The second stage's share is half a host sample, so a short pad at the inner
    // rate makes the whole a whole number of host samples and the clean band an exact integer delay.
    if (m_stages == 2)
    {
        const int inner = 4 * m_designA.centre() + 2 * m_designB.centre();
        m_padSamples = (4 - inner % 4) % 4;
        m_latency = (inner + m_padSamples) / 4;
    }
    else if (m_stages == 1)
    {
        m_padSamples = 0;
        m_latency = m_designA.centre();
    }
    else
    {
        m_padSamples = 0;
        m_latency = 0;
    }

    const double P = m_innerRate;
    m_glowFollow = glowFollowCoeff(P);
    {
        const double g = std::tan(c_pi * std::min(c_shelfHz, 0.4 * P) / P);
        m_shelfG = g / (1.0 + g);
    }
    m_heldRelease = onePoleCoeff(c_heldReleaseSeconds, P);
    m_matchPower = onePoleCoeff(c_matchSeconds, P);
    m_matchDc = 1.0 - std::exp(-c_twoPi * c_glowFollowHz / P);
    m_squeezePower = onePoleCoeff(c_squeezeSeconds, P);
    m_trimSlewDb = c_trimSlewDbPerSecond / m_sampleRate;
    m_edgeA = onePoleCoeff(c_edgeFastSeconds, P);
    m_edgeB = onePoleCoeff(c_edgeSlowSeconds, P);
    m_smoothFall = onePoleCoeff(c_smoothFallSeconds, P);
    m_smoothRise = onePoleCoeff(c_smoothRiseSeconds, P);

    m_splitCoeff = 1.0 - std::exp(-static_cast<double>(c_coeffInterval) / (c_splitGlideSeconds * m_sampleRate));

    m_amount.setTime(0.008, m_sampleRate);
    m_subGlue.setTime(0.008, m_sampleRate);
    m_trim.setTime(0.020, m_sampleRate);
    m_heat.setTime(0.020, m_sampleRate);
    m_squeeze.setTime(0.020, m_sampleRate);
    m_character.setTime(c_characterSeconds, m_sampleRate);

    for (int b = 0; b < 2; ++b)
    {
        m_level[static_cast<size_t>(b)].setTime(0.008, m_sampleRate);
        m_glowPush[static_cast<size_t>(b)].setTime(0.020, m_sampleRate);
        m_glowBias[static_cast<size_t>(b)].setTime(0.020, m_sampleRate);
        m_edgePush[static_cast<size_t>(b)].setTime(0.020, m_sampleRate);
        m_edgeShape[static_cast<size_t>(b)].setTime(0.020, m_sampleRate);
    }

    m_channels.assign(static_cast<size_t>(m_maxChannels), Channel());

    for (auto& channel : m_channels)
        for (auto& band : channel.bands)
            prepareBand(band);

    reset();
}

void WeldProcessor::prepareBand(Band& b)
{
    b.upA.prepare(m_designA);
    b.downA.prepare(m_designA);
    b.upB.prepare(m_designB);
    b.downB.prepare(m_designB);
    b.pad.prepare(m_padSamples + 1);
    b.cleanDelay.prepare(m_latency + 1);

    const int minWindow = static_cast<int>(std::lround(c_edgeMinSeconds * m_innerRate));
    const int avgWindow = static_cast<int>(std::lround(c_edgeAverageSeconds * m_innerRate));
    b.edge.prepare(minWindow, avgWindow);
}

void WeldProcessor::resetBand(Band& b, int band)
{
    b.upA.reset();
    b.downA.reset();
    b.upB.reset();
    b.downB.reset();
    b.pad.reset();
    b.cleanDelay.reset();
    b.glow.reset(m_glowK[static_cast<size_t>(band)]);
    b.trim = LevelTrim();
    b.edge.reset();
    b.shelf = OnePole();
}

void WeldProcessor::reset()
{
    for (auto& channel : m_channels)
    {
        channel.splitter.reset();
        channel.squeezeGain = 1.0;

        for (int b = 0; b < 2; ++b)
            resetBand(channel.bands[static_cast<size_t>(b)], b);
    }

    m_subSplitter.reset();
    m_firstBlock = true;
}

void WeldProcessor::setParameters(const Parameters& p)
{
    m_params = p;

    if (m_params.slope != 6 && m_params.slope != 24)
        m_params.slope = 12;
}

double WeldProcessor::getTrimDb(int band) const
{
    if (m_channels.empty())
        return 0.0;

    return m_channels[0].bands[static_cast<size_t>(band)].trim.trimDb;
}

void WeldProcessor::takeShaping(double& low, double& high)
{
    auto ratio = [](double added, double clean) { return clean > 1.0e-20 ? std::sqrt(added / clean) : 0.0; };
    low = ratio(m_meterAdded[0], m_meterClean[0]);
    high = ratio(m_meterAdded[1], m_meterClean[1]);
    m_meterAdded = { 0.0, 0.0 };
    m_meterClean = { 0.0, 0.0 };
}

//==============================================================================================================
WeldProcessor::GlowConstants WeldProcessor::glowConstants(double pushDb, double bias)
{
    GlowConstants k;
    const double push = std::clamp(pushDb, 0.0, 48.0);
    const double b = std::clamp(bias, 0.0, 100.0);

    k.g = std::exp(push * c_ln10Over20);
    k.invG = 1.0 / k.g;
    k.hb = c_glowHeadroomAtZero - c_glowHeadroomPerBias * b;
    k.ha = c_glowFloorRatio * k.hb;
    k.invQ = 1.0 / (c_glowRideRatio * k.hb);
    k.sa = c_glowKnee * k.ha;
    k.sb = c_glowKnee * k.hb;
    k.a0 = softFloor(0.0, k.ha, k.sa);
    k.d0 = softCeil(0.0, k.hb, k.sb);
    return k;
}

double WeldProcessor::glowFollowCoeff(double innerRate)
{
    return 1.0 - std::exp(-c_twoPi * c_glowFollowHz / innerRate);
}

double WeldProcessor::glowStep(const GlowConstants& k, Glow& s, double follow, double x)
{
    // Floor the negative side, ride the gain on the slow level, then ceiling the positive side. q reads only
    // the input side and d only the output side: nothing is fed back, so the stage cannot oscillate.
    const double a = softFloor(k.g * x, k.ha, k.sa);
    const double gain = std::clamp(1.0 + (s.q - k.a0) * k.invQ, c_glowMinGain, c_glowMaxGain);
    const double out = softCeil(gain * (a - s.q), k.hb, k.sb);
    const double y = (out - s.d) * k.invG;
    s.q += follow * (a - s.q);
    s.d += follow * (out - s.d);
    return y;
}

double WeldProcessor::glowState(const GlowConstants& k, const Glow& s)
{
    return std::log(std::max((s.q - k.a0) / k.hb, 1.0e-9));
}

double WeldProcessor::levelMapDb(double state)
{
    const double x = (state - c_mapFirstState) / c_mapStep;

    if (x <= 0.0)
        return c_levelMap.front();

    const auto last = static_cast<double>(c_levelMap.size() - 1);

    if (x >= last)
        return c_levelMap.back();

    const auto i = static_cast<size_t>(x);
    const double f = x - static_cast<double>(i);
    return c_levelMap[i] + f * (c_levelMap[i + 1] - c_levelMap[i]);
}

void WeldProcessor::updateGlowConstants(int band)
{
    const size_t b = static_cast<size_t>(band);
    m_glowK[b] = glowConstants(m_glowPush[b].value, m_glowBias[b].value);
    updateCharacter();
}

void WeldProcessor::updateCharacter()
{
    // Everything the character sets that is not computed per sample: the lift of the layer's top (per band,
    // because it scales with Bias) and WARM's level lift. Both move with the crossfade, so a switch has no step.
    const double warm = m_character.value;
    const double shelfDb = c_flareShelfDb + warm * (c_warmShelfDb - c_flareShelfDb);

    for (size_t b = 0; b < 2; ++b)
    {
        const double lift = shelfDb * std::max(0.0, (m_glowBias[b].value - 50.0) / 50.0);
        m_shelfGain[b] = std::exp(lift * c_ln10Over20) - 1.0;
    }

    m_warmLift = std::exp(warm * c_warmLiftDb * c_ln10Over20);
}

void WeldProcessor::updateTrim(Channel& channel)
{
    // Level match, part two, at the host rate: a slow, bounded, slew-limited trim per band that brings the
    // power coming out to the power that went in. The bands are not matched one by one but on a slightly
    // compressed law (exponent c_bandTilt): a band much quieter than the other ends up a little louder than
    // it went in, and the louder band a little quieter, with the total still matched. That is the balance
    // the target character has between its bands.
    auto& lo = channel.bands[0].trim;
    auto& hi = channel.bands[1].trim;
    const double total = lo.pin + hi.pin + c_matchFloor;
    double targetLo = lo.pin * std::pow((lo.pin + c_matchFloor) / total, c_bandTilt - 1.0);
    double targetHi = hi.pin * std::pow((hi.pin + c_matchFloor) / total, c_bandTilt - 1.0);
    const double norm = (lo.pin + hi.pin) / (targetLo + targetHi + c_matchFloor);
    targetLo *= norm;
    targetHi *= norm;

    for (int b = 0; b < 2; ++b)
    {
        LevelTrim& t = channel.bands[static_cast<size_t>(b)].trim;
        const double target = (b == 0) ? targetLo : targetHi;
        const double want = std::clamp(10.0 * std::log10((target + c_matchFloor) / (t.pout + c_matchFloor)),
                                       c_trimMinDb, c_trimMaxDb);
        t.trimDb += std::clamp(want - t.trimDb, -m_trimSlewDb, m_trimSlewDb);
        t.gain = std::exp(t.trimDb * c_ln10Over20);
    }

    // SQUEEZE: the layer's level follows the input's at c_squeezeExponent dB per dB above the floor, equal to the
    // input's at the pivot (louder under it, quieter over it). Both bands get the same gain, so their balance is
    // kept. A gain per band (each on its own power) matched the dark frames a little better but tilted the
    // balance at 12 dB down and at the low crossovers.
    const double sq = m_squeeze.value;

    if (sq > 0.0)
    {
        const double inDb = 10.0 * std::log10(lo.psq + hi.psq + c_matchFloor);
        const double clamped = std::clamp(inDb, c_squeezeFloorDb, 0.0);
        const double db = sq * (c_squeezeExponent - 1.0) * (clamped - c_squeezePivotDb);
        channel.squeezeGain = std::exp(db * c_ln10Over20);
    }
    else
    {
        channel.squeezeGain = 1.0;
    }
}

namespace
{
    // One sample of the character stage; warm is the crossfade position (0 = FLARE, 1 = WARM). Both sides are
    // memoryless, so the blend between them is continuous and a switch cannot click.
    inline double characterStep(double z, double warm, bool highBand)
    {
        const double a = std::abs(z);

        if (highBand && warm < 1.0 && a > c_flareThreshold)
        {
            const double extra = c_flareReach * (1.0 - std::exp(-c_flareSlope * (a - c_flareThreshold) / c_flareReach));
            z += (1.0 - warm) * std::copysign(extra, z);
        }

        if (warm > 0.0)
        {
            const double s = c_warmKnee * c_warmCeiling;

            if (a > c_warmCeiling - s)
            {
                const double top = std::min(a, c_warmCeiling + s);
                const double over = top - (c_warmCeiling - s);
                z += warm * (std::copysign(top - over * over / (4.0 * s), z) - z);
            }
        }

        return z;
    }
}

double WeldProcessor::saturateOne(Band& b, int band, double x, double squeezeGain)
{
    double z = x;

    if (m_params.glowOn)
    {
        const auto& k = m_glowK[static_cast<size_t>(band)];
        Glow& s = b.glow;
        double y = glowStep(k, s, m_glowFollow, x);

        if (m_shelfGain[static_cast<size_t>(band)] != 0.0)
        {
            const double low = b.shelf.lowpass(y, m_shelfG);
            y += m_shelfGain[static_cast<size_t>(band)] * (y - low);
        }

        if (! std::isfinite(s.q) || ! std::isfinite(s.d))
        {
            s.reset(k);
            b.trim = LevelTrim();
            return 0.0;
        }

        // Level match, part one: the stage's own slow state, held (instant rise, 60 ms fall) so the make-up
        // does not swell in the gaps between slow pulses. A longer hold keeps the layer hot for longer after a
        // drop in level; 60 ms settles a 12 dB fall about as fast as the target character does.
        const double state = glowState(k, s);
        s.held = std::max(state, s.held + m_heldRelease * (state - s.held));
        const double ym = std::exp(levelMapDb(s.held) * c_ln10Over20) * y;

        // Power in (high-passed at the stage's own corner, because the stage passes no DC) and out, for the
        // slow trim (updateTrim).
        LevelTrim& t = b.trim;
        t.dcIn += m_matchDc * (x - t.dcIn);
        const double xin = x - t.dcIn;
        t.pin += m_matchPower * (xin * xin - t.pin);
        t.pout += m_matchPower * (ym * ym - t.pout);
        t.psq += m_squeezePower * (xin * xin - t.psq);

        z = ym * t.gain * squeezeGain;
    }

    if (band == c_low && m_heatNow > 0.0)
    {
        // HEAT: a fixed ceiling under full scale with a short quadratic knee. Below the knee the sample passes
        // exactly, so only a low band whose level-matched peaks reach it is touched; the further over, the
        // squarer and brighter.
        const double a = std::abs(z);
        const double s = c_heatKnee * c_heatCeiling;

        if (a > c_heatCeiling - s)
        {
            const double over = std::min(a, c_heatCeiling + s) - (c_heatCeiling - s);
            const double clipped = std::copysign(std::min(a, c_heatCeiling + s) - over * over / (4.0 * s), z);
            z += m_heatNow * (clipped - z);
        }
    }

    if (m_params.edgeOn)
    {
        const size_t bi = static_cast<size_t>(band);
        const double u = z * m_edgeGain[bi];
        const double a = std::max(std::abs(u), 1.0e-9);
        EdgeFirm& e = b.edge;
        double gc = 1.0;

        if (m_params.edgeFirm)
        {
            const double c = edgeStatic(a, m_shape[bi], true) / a;
            const double mn = e.slidingMin(c);
            const double bx = e.average(mn);
            const double g1 = std::min(c, bx);

            // A short memory of the gain: highs riding on a held low are not chopped by it.
            if (g1 < 1.0 || e.eA != 0.0 || e.eB != 0.0)
            {
                const double l = std::log(std::max(g1, 1.0e-9));
                e.eA += m_edgeA * (l - e.eA);
                e.eB += m_edgeB * (l - e.eB);

                if (std::abs(e.eA) < 1.0e-12 && std::abs(e.eB) < 1.0e-12)
                    e.eA = e.eB = 0.0;

                gc = g1 * std::exp(2.0 * std::min(e.eA - e.eB, 0.0));
            }
        }
        else
        {
            const double c = edgeStatic(a, m_shape[bi], false) / a;
            e.smooth += (c < e.smooth ? m_smoothFall : m_smoothRise) * (c - e.smooth);
            gc = 0.08 * c + 0.92 * e.smooth;
        }

        z = m_edgeMakeup[bi] * u * std::clamp(gc, 0.0, 1.0);
    }

    // CHARACTER, last, so EDGE's ceiling is what FLARE throws peaks out from and what WARM lifts. It belongs to
    // GLOW's layer: with GLOW off there is no level-matched layer to shape, and the module with both stages off
    // stays the clean split.
    if (m_params.glowOn)
        z = m_warmLift * characterStep(z, m_warmNow, band == c_high);

    return z - x;
}

double WeldProcessor::renderBand(Band& b, int band, double feed, double squeezeGain)
{
    if (m_stages == 0)
        return saturateOne(b, band, feed, squeezeGain);

    double a0 = 0.0, a1 = 0.0;
    b.upA.process(m_designA, feed, a0, a1);

    if (m_stages == 1)
    {
        const double d0 = saturateOne(b, band, a0, squeezeGain);
        const double d1 = saturateOne(b, band, a1, squeezeGain);
        return b.downA.process(m_designA, d0, d1);
    }

    double u[4];
    b.upB.process(m_designB, a0, u[0], u[1]);
    b.upB.process(m_designB, a1, u[2], u[3]);

    double d[4];

    for (int i = 0; i < 4; ++i)
    {
        b.pad.push(saturateOne(b, band, u[i], squeezeGain));
        d[i] = b.pad.recent()[m_padSamples];
    }

    const double e0 = b.downB.process(m_designB, d[0], d[1]);
    const double e1 = b.downB.process(m_designB, d[2], d[3]);
    return b.downA.process(m_designA, e0, e1);
}

//==============================================================================================================
void WeldProcessor::process(float* const* channels, int numChannels, const float* sub, int numSamples)
{
    const int nch = std::min(numChannels, m_maxChannels);
    const auto& p = m_params;

    const double amountTarget = std::clamp(p.amount, 0.0, 1.0);
    const double splitTarget = std::log(std::clamp(p.splitHz, 40.0, 8000.0));
    const double seamTarget = std::clamp(p.seamDb, -6.0, 6.0);

    m_amount.setTarget(amountTarget);
    m_subGlue.setTarget(std::clamp(p.subGlue, 0.0, 1.0));
    m_trim.setTarget(std::exp(std::clamp(p.trimDb, -24.0, 12.0) * c_ln10Over20));
    m_heat.setTarget(std::clamp(p.heat, 0.0, 1.0));
    m_squeeze.setTarget(std::clamp(p.squeeze, 0.0, 1.0));
    m_character.setTarget(p.character == Character::warm ? 1.0 : 0.0);
    m_splitLogTarget = splitTarget;
    m_seamDb = seamTarget;

    for (size_t b = 0; b < 2; ++b)
    {
        m_level[b].setTarget(std::exp(std::clamp(p.levelDb[b], -16.0, 16.0) * c_ln10Over20));
        m_glowPush[b].setTarget(p.glowPushDb[b]);
        m_glowBias[b].setTarget(p.glowBias[b]);
        m_edgePush[b].setTarget(std::clamp(p.edgePushDb[b], 0.0, 24.0));
        m_edgeShape[b].setTarget(std::clamp(p.edgeShape[b], 0.0, 1.0));
    }

    if (m_firstBlock)
    {
        // The first block after a reset starts on its values, with no glide in from stale ones.
        m_amount.snap(m_amount.target);
        m_subGlue.snap(m_subGlue.target);
        m_trim.snap(m_trim.target);
        m_heat.snap(m_heat.target);
        m_squeeze.snap(m_squeeze.target);
        m_character.snap(m_character.target);

        for (size_t b = 0; b < 2; ++b)
        {
            m_level[b].snap(m_level[b].target);
            m_glowPush[b].snap(m_glowPush[b].target);
            m_glowBias[b].snap(m_glowBias[b].target);
            m_edgePush[b].snap(m_edgePush[b].target);
            m_edgeShape[b].snap(m_edgeShape[b].target);
        }

        m_splitLog = m_splitLogTarget;
        m_seamDbCurrent = m_seamDb;
        computeSplit(std::exp(m_splitLog), m_seamDbCurrent);
        m_coeffCountdown = c_coeffInterval;

        for (int b = 0; b < 2; ++b)
        {
            updateGlowConstants(b);

            for (auto& channel : m_channels)
                channel.bands[static_cast<size_t>(b)].glow.reset(m_glowK[static_cast<size_t>(b)]);
        }

        m_firstBlock = false;
    }

    bool edgeDirty = true;

    for (int i = 0; i < numSamples; ++i)
    {
        // Controls
        const double amount = m_amount.next();
        const double w = std::sin(0.5 * c_pi * amount) * std::sin(0.5 * c_pi * amount);
        const double glue = m_subGlue.next();
        const double trim = m_trim.next();
        m_heatNow = m_heat.next();
        m_squeeze.next();

        if (m_character.moving)
        {
            m_character.next();
            updateCharacter();
        }

        m_warmNow = m_character.value;
        const double levelLow = m_level[0].next();
        const double levelHigh = m_level[1].next();

        for (int b = 0; b < 2; ++b)
        {
            const size_t bi = static_cast<size_t>(b);

            if (m_glowPush[bi].moving || m_glowBias[bi].moving)
            {
                m_glowPush[bi].next();
                m_glowBias[bi].next();
                updateGlowConstants(b);
            }

            if (m_edgePush[bi].moving || m_edgeShape[bi].moving || edgeDirty)
            {
                m_edgePush[bi].next();
                m_edgeShape[bi].next();
                m_shape[bi] = m_edgeShape[bi].value;
                m_edgeGain[bi] = std::exp(m_edgePush[bi].value * c_ln10Over20);
                m_edgeMakeup[bi] = edgeStatic(1.0, m_shape[bi], p.edgeFirm)
                                 / edgeStatic(m_edgeGain[bi], m_shape[bi], p.edgeFirm);
            }
        }

        edgeDirty = false;

        if (--m_coeffCountdown <= 0)
        {
            m_coeffCountdown = c_coeffInterval;

            if (! exactlyEqual(m_splitLog, m_splitLogTarget) || ! exactlyEqual(m_seamDbCurrent, m_seamDb))
            {
                m_splitLog += m_splitCoeff * (m_splitLogTarget - m_splitLog);
                m_seamDbCurrent += m_splitCoeff * (m_seamDb - m_seamDbCurrent);

                if (std::abs(m_splitLog - m_splitLogTarget) < 1.0e-6)
                    m_splitLog = m_splitLogTarget;

                if (std::abs(m_seamDbCurrent - m_seamDb) < 1.0e-4)
                    m_seamDbCurrent = m_seamDb;

                computeSplit(std::exp(m_splitLog), m_seamDbCurrent);
            }
        }

        // The sub is split once and shared by every channel.
        double subLow = 0.0, subHigh = 0.0;

        if (sub != nullptr)
            split(m_subSplitter, sanitise(sub[i]), subLow, subHigh);

        for (int ch = 0; ch < nch; ++ch)
        {
            Channel& channel = m_channels[static_cast<size_t>(ch)];
            double low = 0.0, high = 0.0;
            split(channel.splitter, sanitise(channels[ch][i]), low, high);

            const double cleanLow = low + subLow;
            const double cleanHigh = high + subHigh;
            const double feedLow = low + glue * subLow;
            const double feedHigh = high + glue * subHigh;

            Band& bl = channel.bands[0];
            Band& bh = channel.bands[1];
            bl.cleanDelay.push(cleanLow);
            bh.cleanDelay.push(cleanHigh);
            const double devLow = renderBand(bl, c_low, feedLow, channel.squeezeGain);
            const double devHigh = renderBand(bh, c_high, feedHigh, channel.squeezeGain);

            const double clean0 = bl.cleanDelay.recent()[m_latency];
            const double clean1 = bh.cleanDelay.recent()[m_latency];
            const double out = levelLow * (clean0 + w * devLow)
                             + levelHigh * (clean1 + w * devHigh);
            channels[ch][i] = static_cast<float>(trim * out);

            m_meterAdded[0] += w * w * devLow * devLow;
            m_meterAdded[1] += w * w * devHigh * devHigh;
            m_meterClean[0] += clean0 * clean0;
            m_meterClean[1] += clean1 * clean1;

            if (p.glowOn)
                updateTrim(channel);
        }
    }
}
