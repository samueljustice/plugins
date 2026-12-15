#include "LearnSound.h"

#include "LearnLog.h"
#include "SoundMatcher.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <thread>

namespace subbertone::learn
{
    namespace
    {
        constexpr double c_pi = 3.14159265358979323846;
        constexpr double c_newRunGapSeconds = 0.25;     // no block for this long: a new run
        constexpr double c_stoppedCallingSeconds = 0.5; // ... and for this long: the host stopped calling (the worker's
                                                        // c_stallMs, which ends a capture as an audition's end)
        constexpr double c_earlyResetSeconds = 0.25;    // resets this soon after a run's first block belong to its start
        constexpr double c_onsetQuietSeconds = 0.25;    // silence before an audible sample that makes it a sound's start
        constexpr double c_silenceEndsSeconds = 2.0;    // a capture ends after this much silence
        constexpr double c_paceAudioSeconds = 0.1;      // the pace is judged over at least this much audio ...
        constexpr int c_paceBlocks = 4;                 // ... and this many blocks
        constexpr double c_fastRatio = 10.0;            // faster than real time by this: a render
        constexpr double c_slowRatio = 3.0;             // ... until it drops under this
        constexpr double c_realtimeProofSeconds = 0.5;  // this much audio at real time: the instance runs in real time
        constexpr float c_quietRatio = 0.001f;          // guided, the input's last 100 ms 30 dB under the learned sound
                                                        // there as it is being played (at the level it matched at) ...
        constexpr float c_learnedLoudRatio = 0.01f;     // ... where the learned sound is within 20 dB of its loudest
        constexpr double c_analysisWaitSeconds = 10.0;
        constexpr float c_plainAudibleAmp = 3.1622777e-4f;   // -70 dBFS: audible before a run's floor is known
        constexpr float c_steadyFloorDb = -40.0f;       // armed and waiting: a floor this loud is a sound going on
        constexpr double c_keepEarlyTrack = 750;        // keep checks: every 0.25 s for the first 2 s, then every 0.5 s
        constexpr double c_keepLateTrack = 1500;
        constexpr std::int64_t c_earlyTrack = 6000;     // 2 s of track
        constexpr int c_settleTrack = 30;               // 10 ms: filters settle after an abrupt start
        constexpr std::array<int, 6> c_confirmOffsets { 0, 60, 120, 180, 300, 450 };   // 0, 20, 40, 60, 100, 150 ms
        constexpr std::int64_t c_maxConfirmDelay = c_ringSize - 2048;   // a probe older than this may be overwritten

        double defaultClock() noexcept
        {
            return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
        }

        double realNow() noexcept
        {
            return defaultClock();
        }

        double toDb(double energyRatio) noexcept
        {
            return 10.0 * std::log10(std::max(energyRatio, 1.0e-12));
        }

        // RBJ biquads, normalised by a0.
        template <typename B>
        void lowPass(B& b, double rate, double hz, double q) noexcept
        {
            const double w = 2.0 * c_pi * hz / rate;
            const double c = std::cos(w);
            const double alpha = std::sin(w) / (2.0 * q);
            const double a0 = 1.0 + alpha;
            b.b0 = (1.0 - c) * 0.5 / a0;
            b.b1 = (1.0 - c) / a0;
            b.b2 = (1.0 - c) * 0.5 / a0;
            b.a1 = -2.0 * c / a0;
            b.a2 = (1.0 - alpha) / a0;
            b.z1 = b.z2 = 0.0;
        }

        template <typename B>
        void highPass(B& b, double rate, double hz, double q) noexcept
        {
            const double w = 2.0 * c_pi * hz / rate;
            const double c = std::cos(w);
            const double alpha = std::sin(w) / (2.0 * q);
            const double a0 = 1.0 + alpha;
            b.b0 = (1.0 + c) * 0.5 / a0;
            b.b1 = -(1.0 + c) / a0;
            b.b2 = (1.0 + c) * 0.5 / a0;
            b.a1 = -2.0 * c / a0;
            b.a2 = (1.0 - alpha) / a0;
            b.z1 = b.z2 = 0.0;
        }

        // Solves the symmetric 3x3 system A h = b (Cramer). False if singular.
        bool solve3(const double a[3][3], const double b[3], double h[3]) noexcept
        {
            const double det = a[0][0] * (a[1][1] * a[2][2] - a[1][2] * a[2][1])
                             - a[0][1] * (a[1][0] * a[2][2] - a[1][2] * a[2][0])
                             + a[0][2] * (a[1][0] * a[2][1] - a[1][1] * a[2][0]);

            if (! (std::abs(det) > 1.0e-300))
                return false;

            for (int k = 0; k < 3; ++k)
            {
                double m[3][3];

                for (int i = 0; i < 3; ++i)
                    for (int j = 0; j < 3; ++j)
                        m[i][j] = j == k ? b[i] : a[i][j];

                h[k] = (m[0][0] * (m[1][1] * m[2][2] - m[1][2] * m[2][1])
                      - m[0][1] * (m[1][0] * m[2][2] - m[1][2] * m[2][0])
                      + m[0][2] * (m[1][0] * m[2][1] - m[1][1] * m[2][0])) / det;
            }

            return true;
        }
    } // namespace

    //==============================================================================
    std::uint8_t mulawEncode(float x) noexcept
    {
        constexpr double mu = 255.0;
        const double v = std::clamp(static_cast<double>(x), -1.0, 1.0);
        const double y = std::copysign(std::log1p(mu * std::abs(v)) / std::log1p(mu), v);   // -1 .. 1
        return static_cast<std::uint8_t>(std::clamp(std::lround((y + 1.0) * 127.5), 0L, 255L));
    }

    float mulawDecode(std::uint8_t code) noexcept
    {
        constexpr double mu = 255.0;
        const double y = static_cast<double>(code) / 127.5 - 1.0;
        return static_cast<float>(std::copysign((std::pow(1.0 + mu, std::abs(y)) - 1.0) / mu, y));
    }

    int trackLengthFor(double seconds) noexcept
    {
        return std::max(0, static_cast<int>(std::ceil(seconds * c_trackRate - 1.0e-6)));
    }

    float energyOf(const float* x, int n) noexcept
    {
        double sum = 0.0;

        for (int i = 0; i < n; ++i)
            sum += static_cast<double>(x[i]) * static_cast<double>(x[i]);

        return static_cast<float>(sum);
    }

    //==============================================================================
    void TrackMaker::prepare(double hostRate, int decimation) noexcept
    {
        const double rate = hostRate / std::max(1, decimation);
        lowPass(m_sections[0], rate, 600.0, 0.54119610);
        lowPass(m_sections[1], rate, 600.0, 1.30656296);
        highPass(m_sections[2], rate, 25.0, 0.70710678);
        m_samplesPerTrack = hostRate / c_trackRate;
        reset();
    }

    void TrackMaker::reset() noexcept
    {
        for (auto& section : m_sections)
            section.z1 = section.z2 = 0.0;

        m_next = 0;
        m_previous = 0.0;
        m_previousPosition = 0;
        m_havePrevious = false;
    }

    //==============================================================================
    Fit fit3(const float* x, int n, const float* y, int yLength, int centre, int maxLag) noexcept
    {
        Fit best;
        double xx = 0.0;

        for (int t = 0; t < n; ++t)
            xx += static_cast<double>(x[t]) * static_cast<double>(x[t]);

        if (! (xx > 1.0e-20) || n <= 0)
            return best;

        // y outside [0, yLength) counts as silence (an anchor starts and ends there).
        const auto at = [y, yLength](int i) noexcept { return i >= 0 && i < yLength ? static_cast<double>(y[i]) : 0.0; };

        constexpr int c_maxLags = 64;
        std::array<Fit, c_maxLags> fits {};
        int count = 0;
        float lowest = 2.0f;

        for (int p = centre - maxLag; p <= centre + maxLag && count < c_maxLags; ++p)
        {
            if (p + n <= 0 || p >= yLength)
                continue;

            double a[3][3] {};
            double b[3] {};

            for (int t = 0; t < n; ++t)
            {
                const double ym = at(p + t - 1);
                const double y0 = at(p + t);
                const double yp = at(p + t + 1);
                const double xt = static_cast<double>(x[t]);
                a[0][0] += ym * ym; a[0][1] += ym * y0; a[0][2] += ym * yp;
                a[1][1] += y0 * y0; a[1][2] += y0 * yp;
                a[2][2] += yp * yp;
                b[0] += xt * ym; b[1] += xt * y0; b[2] += xt * yp;
            }

            a[1][0] = a[0][1]; a[2][0] = a[0][2]; a[2][1] = a[1][2];
            const double diagonal = (a[0][0] + a[1][1] + a[2][2]) / 3.0;

            // The residual from the fit with a small ridge (the figures the accept levels were measured with) ...
            double plain[3][3];
            std::copy(&a[0][0], &a[0][0] + 9, &plain[0][0]);

            for (int i = 0; i < 3; ++i)
                plain[i][i] += 1.0e-6 * diagonal + 1.0e-30;

            double h[3] {};

            if (! solve3(plain, b, h))
                continue;

            // ... but the gain and the fractional position from one with a ridge of 1 %. The track is band-limited far
            // below its Nyquist rate, so neighbouring samples are nearly alike, and the plain fit can trade huge taps
            // of opposite sign for a hair less residual: its taps say little about where the probe lies.
            for (int i = 0; i < 3; ++i)
                a[i][i] += 1.0e-2 * diagonal + 1.0e-30;

            double g[3] {};

            if (! solve3(a, b, g))
                continue;

            const double explained = h[0] * b[0] + h[1] * b[1] + h[2] * b[2];
            const double gain = g[0] + g[1] + g[2];
            Fit& fit = fits[static_cast<std::size_t>(count++)];
            fit.valid = true;
            fit.lag = p;
            fit.residual = static_cast<float>(std::clamp(1.0 - explained / xx, 0.0, 1.0));
            fit.gain = static_cast<float>(gain);
            fit.fraction = std::abs(gain) > 1.0e-12 ? static_cast<float>((g[2] - g[0]) / gain) : 0.0f;
            lowest = std::min(lowest, fit.residual);
        }

        // Neighbouring lags fit nearly as well (each shifted by its taps): of those within 1 dB of the best, the one
        // the probe lies closest to.
        for (int k = 0; k < count; ++k)
        {
            const Fit& fit = fits[static_cast<std::size_t>(k)];

            if (fit.residual <= lowest * 1.2589f + 1.0e-9f
                && (! best.valid || std::abs(fit.fraction) < std::abs(best.fraction)))
                best = fit;
        }

        if (best.valid)
            best.residual = std::min(best.residual, std::max(lowest, best.residual));

        return best;
    }

    //==============================================================================
    std::shared_ptr<SoundAnchor> makeAnchor(const std::vector<float>& audio, std::int64_t firstPosition, int decimation,
                                            double hostRate, std::int64_t regionStart, int numTrack)
    {
        auto anchor = std::make_shared<SoundAnchor>();
        std::vector<float> track(static_cast<std::size_t>(std::max(0, numTrack)), 0.0f);
        TrackMaker maker;
        maker.prepare(hostRate, decimation);

        for (std::size_t i = 0; i < audio.size(); ++i)
        {
            const std::int64_t position = firstPosition + static_cast<std::int64_t>(i) * decimation - regionStart;
            maker.push(audio[i], position, [&track](std::int64_t index, float value)
            {
                if (index >= 0 && index < static_cast<std::int64_t>(track.size()))
                    track[static_cast<std::size_t>(index)] = value;
            });
        }

        float peak = 0.0f;

        for (const float v : track)
            peak = std::max(peak, std::abs(v));

        anchor->scale = peak > 1.0e-9f ? peak : 1.0f;
        anchor->codes.resize(track.size());

        for (std::size_t i = 0; i < track.size(); ++i)
            anchor->codes[i] = mulawEncode(track[i] / anchor->scale);

        decodeAnchor(*anchor);
        return anchor;
    }

    void decodeAnchor(SoundAnchor& anchor)
    {
        const auto n = anchor.codes.size();
        anchor.track.assign(n + static_cast<std::size_t>(SoundAnchor::c_anchorPadding), 0.0f);

        for (std::size_t i = 0; i < n; ++i)
            anchor.track[i] = mulawDecode(anchor.codes[i]) * anchor.scale;

        double sum = 0.0;
        double loudest = 0.0;

        for (std::size_t i = 0; i < n; ++i)
        {
            sum += static_cast<double>(anchor.track[i]) * anchor.track[i];

            if (i >= static_cast<std::size_t>(c_searchProbe))
                sum -= static_cast<double>(anchor.track[i - c_searchProbe]) * anchor.track[i - c_searchProbe];

            loudest = std::max(loudest, sum);
        }

        anchor.loudestProbeEnergy = static_cast<float>(loudest);
    }

    //==============================================================================
    void TrackSearch::fft(std::vector<double>& re, std::vector<double>& im, bool inverse)
    {
        const int n = static_cast<int>(re.size());

        for (int i = 1, j = 0; i < n; ++i)
        {
            int bit = n >> 1;

            for (; (j & bit) != 0; bit >>= 1)
                j ^= bit;

            j ^= bit;

            if (i < j)
            {
                std::swap(re[static_cast<std::size_t>(i)], re[static_cast<std::size_t>(j)]);
                std::swap(im[static_cast<std::size_t>(i)], im[static_cast<std::size_t>(j)]);
            }
        }

        for (int length = 2; length <= n; length <<= 1)
        {
            const double angle = 2.0 * c_pi / length * (inverse ? 1.0 : -1.0);
            const double wr = std::cos(angle);
            const double wi = std::sin(angle);

            for (int i = 0; i < n; i += length)
            {
                double cr = 1.0;
                double ci = 0.0;

                for (int k = 0; k < length / 2; ++k)
                {
                    const auto a = static_cast<std::size_t>(i + k);
                    const auto b = static_cast<std::size_t>(i + k + length / 2);
                    const double tr = re[b] * cr - im[b] * ci;
                    const double ti = re[b] * ci + im[b] * cr;
                    re[b] = re[a] - tr;
                    im[b] = im[a] - ti;
                    re[a] += tr;
                    im[a] += ti;
                    const double next = cr * wr - ci * wi;
                    ci = cr * wi + ci * wr;
                    cr = next;
                }
            }
        }

        if (inverse)
            for (int i = 0; i < n; ++i)
            {
                re[static_cast<std::size_t>(i)] /= n;
                im[static_cast<std::size_t>(i)] /= n;
            }
    }

    void TrackSearch::correlate(const float* x, int n, const float* y, int yLength)
    {
        const int positions = yLength - n + 1;
        m_correlation.assign(static_cast<std::size_t>(std::max(0, positions)), 0.0f);

        if (positions <= 0)
            return;

        int size = 1;

        while (size < std::max(4 * n, 2048))
            size <<= 1;

        m_size = size;
        const int step = size - n + 1;

        m_xr.assign(static_cast<std::size_t>(size), 0.0);
        m_xi.assign(static_cast<std::size_t>(size), 0.0);
        double xx = 0.0;

        for (int t = 0; t < n; ++t)
        {
            m_xr[static_cast<std::size_t>(t)] = x[t];
            xx += static_cast<double>(x[t]) * x[t];
        }

        fft(m_xr, m_xi, false);

        m_prefix.assign(static_cast<std::size_t>(yLength) + 1, 0.0);

        for (int i = 0; i < yLength; ++i)
            m_prefix[static_cast<std::size_t>(i) + 1] = m_prefix[static_cast<std::size_t>(i)] + static_cast<double>(y[i]) * y[i];

        // Two blocks of y per transform: one as the real part, the next as the imaginary part. The correlation is
        // linear and x is real, so the inverse gives the first block's correlation as its real part and the second's
        // as its imaginary part.
        m_yr.resize(static_cast<std::size_t>(size));
        m_yi.resize(static_cast<std::size_t>(size));

        for (int q = 0; q < positions; q += 2 * step)
        {
            const int q2 = q + step;
            std::fill(m_yr.begin(), m_yr.end(), 0.0);
            std::fill(m_yi.begin(), m_yi.end(), 0.0);

            for (int i = 0; i < size && q + i < yLength; ++i)
                m_yr[static_cast<std::size_t>(i)] = y[q + i];

            for (int i = 0; i < size && q2 + i < yLength; ++i)
                m_yi[static_cast<std::size_t>(i)] = y[q2 + i];

            fft(m_yr, m_yi, false);

            // conj(X) * Y: the correlation r[p] = sum x[t] y[q + p + t]
            for (int k = 0; k < size; ++k)
            {
                const auto s = static_cast<std::size_t>(k);
                const double ar = m_xr[s], ai = -m_xi[s];
                const double br = m_yr[s], bi = m_yi[s];
                m_yr[s] = ar * br - ai * bi;
                m_yi[s] = ar * bi + ai * br;
            }

            fft(m_yr, m_yi, true);

            const auto store = [&](int origin, const std::vector<double>& r)
            {
                for (int p = 0; p < step && origin + p < positions; ++p)
                {
                    const auto at = static_cast<std::size_t>(origin + p);
                    const double yy = m_prefix[at + static_cast<std::size_t>(n)] - m_prefix[at];
                    const double norm = std::sqrt(xx * yy);
                    m_correlation[at] = norm > 1.0e-20 ? static_cast<float>(r[static_cast<std::size_t>(p)] / norm) : 0.0f;
                }
            };

            store(q, m_yr);

            if (q2 < positions)
                store(q2, m_yi);
        }
    }

    TrackSearch::Result TrackSearch::search(const float* x, int n, const float* y, int yLength, float limit, float loudest)
    {
        Result result;
        const float energy = energyOf(x, n);

        if (energy / static_cast<float>(std::max(1, n)) < 1.0e-12f
            || (loudest > 0.0f && energy < loudest * 1.0e-4f * static_cast<float>(n) / static_cast<float>(c_searchProbe)))
        {
            result.verdict = Result::Verdict::quiet;
            return result;
        }

        if (yLength < n + 2)
            return result;

        correlate(x, n, y, yLength);

        // The 12 highest local maxima.
        constexpr int peaks = 12;
        std::array<int, peaks> at {};
        std::array<float, peaks> value {};
        int count = 0;
        const int positions = static_cast<int>(m_correlation.size());

        for (int p = 0; p < positions; ++p)
        {
            const float c = m_correlation[static_cast<std::size_t>(p)];

            if (c <= 0.0f || (p > 0 && m_correlation[static_cast<std::size_t>(p - 1)] > c)
                || (p + 1 < positions && m_correlation[static_cast<std::size_t>(p + 1)] >= c))
                continue;

            if (count < peaks)
            {
                at[static_cast<std::size_t>(count)] = p;
                value[static_cast<std::size_t>(count)] = c;
                ++count;
                continue;
            }

            int weakest = 0;

            for (int k = 1; k < peaks; ++k)
                if (value[static_cast<std::size_t>(k)] < value[static_cast<std::size_t>(weakest)])
                    weakest = k;

            if (c > value[static_cast<std::size_t>(weakest)])
            {
                at[static_cast<std::size_t>(weakest)] = p;
                value[static_cast<std::size_t>(weakest)] = c;
            }
        }

        if (count == 0)
            return result;

        std::array<Fit, peaks> fits {};
        int best = -1;

        for (int k = 0; k < count; ++k)
        {
            fits[static_cast<std::size_t>(k)] = fit3(x, n, y, yLength, at[static_cast<std::size_t>(k)], 1);

            if (fits[static_cast<std::size_t>(k)].valid
                && (best < 0 || fits[static_cast<std::size_t>(k)].residual < fits[static_cast<std::size_t>(best)].residual))
                best = k;
        }

        if (best < 0)
            return result;

        const Fit& winner = fits[static_cast<std::size_t>(best)];
        float second = 1.0f;

        for (int k = 0; k < count; ++k)
            if (fits[static_cast<std::size_t>(k)].valid && std::abs(fits[static_cast<std::size_t>(k)].position() - winner.position()) > 12.0)
                second = std::min(second, fits[static_cast<std::size_t>(k)].residual);

        result.position = winner.position();
        result.residual = winner.residual;
        result.second = second;
        result.gain = winner.gain;
        result.fraction = winner.fraction;

        if (! winner.accepted(limit))
            return result;

        result.verdict = winner.residual * 3.1622777f <= second ? Result::Verdict::matched : Result::Verdict::ambiguous;
        return result;
    }

    //==============================================================================
    namespace
    {
        std::atomic<std::uint64_t> portSerials { 0 };
    }

    MatchPort::MatchPort(double rate)
        : hostRate(rate),
          serial(portSerials.fetch_add(1, std::memory_order_relaxed) + 1),
          ring(new std::atomic<float>[static_cast<std::size_t>(c_ringSize)])
    {
        for (int i = 0; i < c_ringSize; ++i)
            ring[static_cast<std::size_t>(i)].store(0.0f, std::memory_order_relaxed);
    }

    void MatchPort::setSnapshot(std::shared_ptr<const Snapshot> snapshot)
    {
        std::shared_ptr<const Snapshot> old;
        const std::lock_guard<std::mutex> lock(m_snapshotLock);
        old = std::move(m_snapshot);
        m_snapshot = std::move(snapshot);
    }

    std::shared_ptr<const Snapshot> MatchPort::getSnapshot() const
    {
        const std::lock_guard<std::mutex> lock(m_snapshotLock);
        return m_snapshot;
    }

    //==============================================================================
    SoundListener::SoundListener()
        : m_clock(defaultClock)
    {
    }

    SoundListener::~SoundListener()
    {
        release();
    }

    void SoundListener::prepare(double sampleRate, int maxBlock)
    {
        (void) maxBlock;
        const bool usable = sampleRate >= c_minSampleRate && sampleRate <= c_maxSampleRate;
        m_rate = usable ? sampleRate : 0.0;

        if (usable)
        {
            m_filters.prepare(m_rate);
            m_decimation = m_filters.getDecimation();
            m_track.prepare(m_rate, m_decimation);
            m_windowLength = std::max(1, static_cast<int>(std::lround(0.025 * m_rate)));
        }

        // Positions in the ring count from the stream's first sample: a fresh stream needs a fresh port.
        {
            const std::lock_guard<std::mutex> lock(m_portLock);

            if (m_portOwner != nullptr)
            {
                SoundMatcher::instance().remove(m_portOwner);
                auto snapshot = m_portOwner->getSnapshot();
                m_portOwner = usable ? std::make_shared<MatchPort>(m_rate) : nullptr;

                if (m_portOwner != nullptr)
                {
                    m_portOwner->setSnapshot(std::move(snapshot));
                    SoundMatcher::instance().add(m_portOwner);
                }
            }

            m_port.store(m_portOwner.get(), std::memory_order_release);
        }

        if (m_inRun)
            endRun("prepare");

        m_stream = 0;
        m_newRunPending = true;
        m_inRun = false;
        m_lastWall = -1.0;
        m_haveSeen = false;
        m_trackStarted = false;
        m_state = Clock::idle;
        m_capturing = false;
        m_endCapture = false;
        m_windowFill = 0;
        m_windowSum = 0.0;
        m_windowCount = 0;
        m_windowWrite = 0;
        m_floorDb = -90.0f;
        m_audibleAmp = 3.1622777e-4f;
        m_quietSamples = 0;
        m_onsetArmed = true;
        m_local = {};
        m_idle = {};
        m_startProbeHeld = m_priorProbeHeld = false;
        m_retryAtRunStart = m_provisional = m_awaitingPass = m_predictBeside = false;
        m_prepared = usable;
    }

    void SoundListener::ensurePort()
    {
        const std::lock_guard<std::mutex> lock(m_portLock);

        if (m_portOwner != nullptr || ! (m_rate > 0.0))
            return;

        m_portOwner = std::make_shared<MatchPort>(m_rate);
        SoundMatcher::instance().add(m_portOwner);
        m_port.store(m_portOwner.get(), std::memory_order_release);
    }

    void SoundListener::release()
    {
        if (m_inRun)
            endRun("release");

        m_inRun = false;
        m_newRunPending = true;
        m_idle = {};
        std::shared_ptr<MatchPort> port;

        {
            const std::lock_guard<std::mutex> lock(m_portLock);
            port = std::move(m_portOwner);
            m_port.store(nullptr, std::memory_order_release);
        }

        if (port != nullptr)
            SoundMatcher::instance().remove(port);
    }

    std::shared_ptr<MatchPort> SoundListener::getPort() const
    {
        const std::lock_guard<std::mutex> lock(m_portLock);
        return m_portOwner;
    }

    void SoundListener::setSnapshot(std::shared_ptr<const Snapshot> snapshot)
    {
        if (auto port = getPort())
            port->setSnapshot(std::move(snapshot));
    }

    void SoundListener::setExpectation(const Expectation& expectation) noexcept
    {
        const auto seq = m_expectSeq.load(std::memory_order_relaxed);
        m_expectSeq.store(seq + 1, std::memory_order_release);
        std::atomic_thread_fence(std::memory_order_release);
        m_expectValid.store(expectation.valid, std::memory_order_relaxed);
        m_expectRule.store(expectation.rule, std::memory_order_relaxed);
        m_expectStartV.store(expectation.startV, std::memory_order_relaxed);
        m_expectSound.store(expectation.soundId, std::memory_order_relaxed);
        m_expectSeq.store(seq + 2, std::memory_order_release);
    }

    bool SoundListener::readExpectation(Expectation& out) noexcept
    {
        for (int attempt = 0; attempt < 3; ++attempt)
        {
            const auto s1 = m_expectSeq.load(std::memory_order_acquire);

            if ((s1 & 1u) != 0)
                continue;

            Expectation e;
            e.valid = m_expectValid.load(std::memory_order_relaxed);
            e.rule = static_cast<std::uint8_t>(m_expectRule.load(std::memory_order_relaxed));
            e.startV = m_expectStartV.load(std::memory_order_relaxed);
            e.soundId = m_expectSound.load(std::memory_order_relaxed);
            std::atomic_thread_fence(std::memory_order_acquire);

            if (m_expectSeq.load(std::memory_order_relaxed) == s1)
            {
                // The worker's word, once it has spoken since the latest capture; until then, what that capture
                // expects (it is being analysed).
                if (s1 != m_workerExpectSeq)
                {
                    m_workerExpectSeq = s1;
                    m_worker = e;
                    m_local = {};
                    post(log::expectation, e.valid ? 1 : 0, e.rule, static_cast<std::int64_t>(e.soundId), e.startV);
                }

                out = m_local.valid ? m_local : m_worker;
                return out.valid;
            }
        }

        out = m_local.valid ? m_local : m_worker;
        return out.valid;
    }

    SoundListener::Status SoundListener::getStatus() const noexcept
    {
        Status status;
        status.soundWay = m_soundWay.load(std::memory_order_relaxed);
        status.capturing = m_statusCapturing.load(std::memory_order_relaxed);
        status.captureSeconds = m_statusCaptureSeconds.load(std::memory_order_relaxed);
        status.selectionSeconds = m_statusSelection.load(std::memory_order_relaxed);
        status.waitingForStart = m_statusWaiting.load(std::memory_order_relaxed);
        status.audioSounding = m_statusSounding.load(std::memory_order_relaxed);
        status.tooShort = m_statusTooShort.load(std::memory_order_relaxed);
        status.interrupted = m_statusInterrupted.load(std::memory_order_relaxed);
        status.guidedSound = m_statusGuided.load(std::memory_order_relaxed);
        status.searching = m_statusSearching.load(std::memory_order_relaxed);
        status.renderedBeforeLearn = m_statusRenderedEarly.load(std::memory_order_relaxed);
        status.lastLearnedSeconds = m_statusLearned.load(std::memory_order_relaxed);
        return status;
    }

    SoundListener::CaptureInfo SoundListener::getLastCapture() const noexcept
    {
        CaptureInfo info;
        (void) m_captureInfoSeq.load(std::memory_order_acquire);
        info.rule = static_cast<std::uint8_t>(m_infoRule.load(std::memory_order_relaxed));
        info.startV = m_infoStartV.load(std::memory_order_relaxed);
        info.soundStartV = m_infoSoundStartV.load(std::memory_order_relaxed);
        info.selectionSeconds = m_infoSelection.load(std::memory_order_relaxed);
        info.audioSuite = m_infoAudioSuite.load(std::memory_order_relaxed);
        info.endedBySilence = m_infoEndedBySilence.load(std::memory_order_relaxed);
        info.floorDb = m_infoFloor.load(std::memory_order_relaxed);
        info.endV = m_infoEndV.load(std::memory_order_relaxed);
        return info;
    }

    void SoundListener::getRunOutcome(std::uint32_t& serial, std::uint64_t& top, std::uint64_t& unmatched) const noexcept
    {
        serial = m_outcomeSerial.load(std::memory_order_acquire);
        top = m_outcomeTop.load(std::memory_order_relaxed);
        unmatched = m_outcomeUnmatched.load(std::memory_order_relaxed);
    }

    //==============================================================================
    void SoundListener::post(int kind, std::int64_t a, std::int64_t b, std::int64_t c, double x, double y, double z) noexcept
    {
        auto& logFile = DiagnosticLog::instance();

        // Only runs in the sound way write to the log: an instance on a timeline writes nothing (its resets and
        // bounces are posted before its run's way is known, from the way of the run before).
        if (! m_way || ! logFile.isActive())
            return;

        LogEvent event;
        event.instance = m_instance;
        event.thread = ThreadKind::Audio;
        event.format = log::formatLearnEvent;
        event.flags = static_cast<std::uint32_t>(kind);
        event.i[0] = m_runIndex;
        event.i[1] = a;
        event.i[2] = b;
        event.i[3] = c;
        event.d[0] = x;
        event.d[1] = y;
        event.d[2] = z;
        event.d[3] = m_rate;
        logFile.postEvent(event);
    }

    //==============================================================================
    const Transport& SoundListener::beginBlock(const Block& block) noexcept
    {
        m_out = Transport {};
        m_p = m_port.load(std::memory_order_acquire);
        m_snap = block.snapshot;
        const int n = block.numSamples;
        m_blockSamples = m_prepared && m_p != nullptr && n > 0 ? n : 0;

        if (! m_prepared || m_p == nullptr || n <= 0 || block.host == nullptr)
        {
            // Learn is in use but its port has not arrived yet (LEARN is being armed right now): the run goes on being
            // noted, as while Learn was unused.
            if (m_p == nullptr)
                noteIdleBlock(block.channels, block.numChannels, n, block.resets, block.offlineEdges);

            return block.host != nullptr ? *block.host : m_out;
        }

        const double now = m_clock();
        m_blockCount.fetch_add(1, std::memory_order_release);

        // A new port (prepareToPlay, or releaseResources and prepareToPlay) counts its requests from 0: what this side
        // remembers of the old one's would make it wait for a search never posted, or ignore the new one's first answer.
        if (m_p->serial != m_seenPort)
        {
            m_seenPort = m_p->serial;
            m_posted = 0;
            m_appliedRequest = 0;
            m_unwaited = 0;
        }

        // The run: a fresh one after prepare, a change of the offline flag, a gap in the blocks, or the host's first play.
        bool newRun = m_newRunPending || ! m_inRun;
        bool firstPlay = false;
        const bool sameRunSoFar = ! newRun;

        const bool edgesChanged = m_haveSeen && block.offlineEdges != m_seenEdges;

        if (edgesChanged)
        {
            newRun = true;
            post(log::offlineEdge, block.offlineEdges);
        }

        // A gap in the blocks of a run that was going on, and nothing else, shorter than the half second after which
        // the host counts as having stopped calling (an audition's end: what was heard is learned, here as where the
        // worker ends the capture): the audio dropped out, or playback was stopped and started again at once.
        const bool gap = m_lastWall >= 0.0 && now - m_lastWall >= c_newRunGapSeconds;
        const bool afterGap = gap && now - m_lastWall < c_stoppedCallingSeconds && sameRunSoFar && ! newRun;

        if (gap)
            newRun = true;

        if (m_inRun && m_way && ! (block.audioSuite || block.standalone) && block.hostHasPlayed)
            newRun = firstPlay = true;

        const bool resetsCame = m_haveSeen && block.resets != m_seenResets;
        m_seenEdges = block.offlineEdges;
        m_seenResets = block.resets;
        m_haveSeen = true;

        // The listener's first block (LEARN just armed on an instance that had not used it, or sounds just given to
        // one) while blocks were already arriving without a gap: it joins that run rather than starting one.
        const bool joins = newRun && m_idle.inRun && ! gap && ! edgesChanged && ! firstPlay;

        if (newRun)
        {
            startRun(block, now, firstPlay, afterGap && ! firstPlay);

            if (joins)
                joinRun(block);
        }
        else if (resetsCame)
        {
            restartPoint(now);
        }

        m_idle.inRun = false;

        if (! m_way)
            return *block.host;

        // The pace (audio per wall second, the time spent waiting left out), judged once enough has come.
        ++m_runBlocks;
        const double audioBefore = static_cast<double>(m_stream - m_runStart) / m_rate;
        const double wall = std::max(1.0e-9, now - m_runWall - m_waited);
        m_hostOffline = block.nonRealtime;

        if (block.audioSuite)
        {
            m_judged = true;
            m_offline = block.nonRealtime;
        }
        else
        {
            // The pace alone can be fooled: a real-time host that hands over a large I/O buffer as many blocks at once,
            // or catches up after a stall, looks like a render for a moment. So it only ever decides how searches are
            // timed (never a capture's end, never a long wait: see waitIfOffline()), and an instance that has once run
            // at real time (the rack) is never taken for a render by its pace again. A sound library makes a new
            // instance for each transfer.
            const double ratio = audioBefore / wall;
            const bool paceMayRender = ! m_realtimeSeen;

            if (! m_judged && m_runBlocks > c_paceBlocks && audioBefore >= c_paceAudioSeconds)
            {
                m_judged = true;
                m_fast = paceMayRender && ratio > c_fastRatio;
                post(log::pace, m_fast ? 1 : 0, m_stream, 0, ratio);
            }
            else if (m_judged && ! m_fast && paceMayRender && ratio > c_fastRatio)
            {
                m_fast = true;
                post(log::pace, 1, m_stream, 0, ratio);
            }
            else if (m_judged && m_fast && ratio < c_slowRatio)
            {
                m_fast = false;
                post(log::pace, 0, m_stream, 0, ratio);
            }

            if (block.nonRealtime)
                m_judged = true;

            // Real time, by the pace over half a second of audio and by the host's word.
            if (m_judged && ! m_fast && ! block.nonRealtime && audioBefore >= c_realtimeProofSeconds)
                m_realtimeSeen = true;

            m_offline = block.nonRealtime || m_fast;
        }

        waitIfOffline(block);
        readAnswer();

        if (m_stalled.exchange(false, std::memory_order_acq_rel) && m_capturing)
        {
            // The worker ended the capture while the host had stopped calling: LearnAudio has it already.
            m_capturing = false;
            m_endCapture = false;
            m_provisional = false;
            m_tooShort = m_stalledTooShort.load(std::memory_order_relaxed);
            m_statusLearned.store(static_cast<float>(static_cast<double>(m_stream - m_captureStream) / m_rate), std::memory_order_relaxed);
            post(log::captureEnded, log::stall, m_stream, 0, static_cast<double>(m_stream - m_captureStream) / m_rate);

            if (! m_tooShort)
                expectCaptured();
        }

        // LEARN armed again or stopped since (after any stall the worker ended before that).
        if (m_clearTooShort.exchange(false, std::memory_order_acq_rel))
            m_tooShort = m_interrupted = false;

        // Where a guided clock is now; past its sound's end it stops.
        if (m_state == Clock::guided)
        {
            const double vNow = m_V + (static_cast<double>(m_stream) - m_N) / m_rate;
            const Region* region = regionAt(vNow);

            if (region == nullptr || region->anchor == nullptr || region->anchor->soundId != m_guidedSound)
                letGo(log::regionEnd);
        }

        // A sound's start in this block: the first audible sample after a run start, a restart point, or silence.
        m_onsetThisBlock = -1;

        for (int i = 0; i < n; ++i)
        {
            float sum = 0.0f;

            for (int ch = 0; ch < block.numChannels; ++ch)
                sum += block.channels[ch][i];

            const float x = block.numChannels > 0 ? sum / static_cast<float>(block.numChannels) : 0.0f;

            if (std::abs(x) > m_audibleAmp)
            {
                if (m_onsetArmed && m_onsetThisBlock < 0)
                    m_onsetThisBlock = m_stream + i;

                m_onsetArmed = false;
                m_quietSamples = 0;
                m_sounding = true;

                if (m_runFirstAudible < 0)
                    m_runFirstAudible = m_stream + i;
            }
            else if (++m_quietSamples >= static_cast<std::int64_t>(c_onsetQuietSeconds * m_rate))
            {
                m_onsetArmed = true;
                m_sounding = false;
            }
        }

        const bool armed = block.captureArmed && m_captureSlot.load(std::memory_order_acquire) >= 0;

        // Learn listens to auditions and Previews, never to a render: by the host's word (a render judged by its pace
        // alone may be a real-time host delivering in bursts).
        if (m_capturing && m_hostOffline && ! m_endCapture)
            endCapture(log::offline);

        m_awaitingPass = false;
        bool retry = false;

        if (m_capturing)
        {
            const std::int64_t position = m_captureSlotSample + (m_stream - m_captureStream);
            m_out.hasTime = true;
            m_out.timeInSamples = position;

            if (m_endCapture)
            {
                // Stopped: LearnAudio completes the capture, or, if the sound was too short, drops it and waits for the
                // sound again. The length is the sound's own: from its first audible sample to the last before the
                // silence that ended it.
                const double heard = static_cast<double>(m_stream - m_captureStream) / m_rate;
                std::int64_t sound = m_stream - (m_captureRule == 0 ? m_captureOnset : m_captureStream);

                if (m_endWhy == log::silence)
                    sound -= m_captureSilent;

                // A capture the audio dropped out of is not learned at all: what was heard is only part of the sound,
                // and what follows the gap may be the rest of it or another audition (never joined to it). LEARN
                // stays armed and says so.
                m_capturing = false;
                m_endCapture = false;
                m_provisional = false;
                m_interrupted = m_endWhy == log::dropout;
                m_tooShort = ! m_interrupted && static_cast<double>(sound) < c_minCaptureSeconds * m_rate;
                m_discardCapture = m_tooShort || m_interrupted;
                m_statusLearned.store(static_cast<float>(heard), std::memory_order_relaxed);
                m_p->roundProbe.store(-1, std::memory_order_relaxed);
                post(log::captureEnded, m_endWhy, m_stream, 0, heard);

                m_infoEndedBySilence.store(m_endWhy == log::silence, std::memory_order_relaxed);
                m_captureInfoSeq.fetch_add(1, std::memory_order_release);

                if (! m_discardCapture)
                {
                    expectCaptured();
                    m_analysisPending.store(true, std::memory_order_release);   // a render waits for it

                    if (m_captureRule == 1 && m_captureSelection > 0.0)
                        m_nextLoopStart = m_captureStream + static_cast<std::int64_t>(std::llround(m_captureSelection));
                }
                else if (m_interrupted && m_retryAtRunStart && m_startProbeHeld)
                {
                    // The gap that cut it is this block's run start. If audio starts again right here it may be the
                    // same sound played again from its start (stop and play, with under half a second between):
                    // a capture begins at once, to be proven against the start of the one just dropped.
                    m_priorProbe = m_startProbe;
                    m_priorProbeHeld = true;
                    retry = true;
                }
            }
            else
            {
                m_out.isPlaying = true;
            }
        }
        else if (armed && ! m_hostOffline)
        {
            if (m_state != Clock::idle)
                letGo(log::armed);

            m_awaitingPass = beginArmedCapture(block, false);
        }
        else if (m_state == Clock::guided && ! armed)
        {
            m_out.hasTime = true;
            m_out.isPlaying = true;
            m_out.timeInSamples = static_cast<std::int64_t>(std::llround(m_V * m_rate + (static_cast<double>(m_stream) - m_N)));
        }

        if (retry && armed && ! m_hostOffline)
        {
            // LearnAudio drops what it held of the capture the gap cut (takeDiscardCapture()) and, given this block
            // as playing at the slot's start, begins again in it.
            beginArmedCapture(block, true);
            m_provisional = m_capturing;
        }

        m_retryAtRunStart = false;

        // Waiting, and audio is sounding: by the samples since the last quarter second of quiet, or, where the floor
        // has risen to a steady sound's own level (nothing then stands 12 dB over it), by that floor. Not while a
        // looping Preview's next pass is awaited: that needs no stop.
        const bool sounding = (m_sounding && ! m_onsetArmed) || (m_windowCount >= 4 && m_floorDb > c_steadyFloorDb);

        m_statusWaiting.store(armed && ! m_capturing, std::memory_order_relaxed);
        m_statusSounding.store(armed && ! m_capturing && ! m_awaitingPass && sounding, std::memory_order_relaxed);

        listen(block);
        afterListening(block);

        // No position of its own (neither capturing nor guided): a plug-in host's own transport goes to LearnAudio
        // untouched, so a session's timeline passages are still followed where the host renders offline without ever
        // saying it plays. The learned sounds lie far beyond any time a host reports. Not in AudioSuite or the
        // standalone app (no timeline there), and not while LEARN is armed (it learns sounds here).
        if (! m_out.hasTime && ! block.audioSuite && ! block.standalone && ! armed)
            return *block.host;

        return m_out;
    }

    void SoundListener::endBlock(bool guided) noexcept
    {
        if (! m_prepared || m_p == nullptr)
            return;

        (void) guided;
        m_snap = nullptr;
        m_stream += m_blockSamples;
        m_blockSamples = 0;

        m_statusCapturing.store(m_capturing, std::memory_order_release);
        m_statusCaptureSeconds.store(m_capturing ? static_cast<float>(static_cast<double>(m_stream - m_captureStream) / m_rate) : 0.0f,
                                     std::memory_order_relaxed);
        m_statusSelection.store(m_capturing ? static_cast<float>(m_captureSelection / m_rate) : 0.0f, std::memory_order_relaxed);
        m_statusTooShort.store(m_tooShort, std::memory_order_relaxed);
        m_statusInterrupted.store(m_interrupted, std::memory_order_relaxed);
        m_statusGuided.store(m_state == Clock::guided ? m_guidedSound : 0, std::memory_order_relaxed);
        m_lastWall = m_clock();
    }

    //==============================================================================
    void SoundListener::startRun(const Block& block, double now, bool firstPlay, bool afterGap) noexcept
    {
        if (m_inRun)
            endRun(firstPlay ? "first play" : "new run");

        m_newRunPending = false;
        m_inRun = true;
        ++m_runIndex;
        m_runStart = m_stream;
        m_runWall = now;
        m_waited = 0.0;
        m_runBlocks = 0;
        m_runResets = 0;
        m_judged = false;
        m_fast = false;
        m_offline = false;
        m_searchStopped = false;
        m_runWaitedSearch = 0.0;
        m_runSearches = 0;
        m_runWaits = 0;
        m_runGaveUp = false;
        m_runGuidedSamples = 0;
        m_runLiveAudible = 0;
        m_runFirstAudible = -1;
        m_runFirstMatch = -1;
        m_runMatches = 0;
        m_runLetGos = 0;
        m_runPredicted = false;
        m_runPredictVerdict = 0;
        m_runPredictedSound = 0;
        m_runMatchedPredicted = false;
        m_runTopSound = 0;
        m_waitedForAnalysis = false;
        m_statusRenderedEarly.store(false, std::memory_order_relaxed);
        m_runNoMatchSince = m_p != nullptr ? m_p->written.load(std::memory_order_relaxed) : 0;
        m_lastProbeEnd = m_runNoMatchSince;

        // An AudioSuite Render's selection starts after its 2 s handle: frequent searches from there.
        m_cadenceFrom = m_runNoMatchSince + (block.audioSuite && block.nonRealtime ? static_cast<std::int64_t>(2.0 * c_trackRate) : 0);
        m_nextLoopStart = -1;

        m_way = block.audioSuite || block.standalone || ! block.hostHasPlayed;
        m_audioSuite = block.audioSuite;
        m_soundWay.store(m_way, std::memory_order_relaxed);

        m_state = Clock::idle;
        m_guidedSound = 0;
        m_onsetArmed = true;
        m_quietSamples = 0;

        // The track's filters start from silence, as the capture's did: what played before a gap is not this audio's
        // past. Levels too are measured within the run.
        m_filters.reset();
        m_track.restartFilters();
        m_windowCount = 0;
        m_windowFill = 0;
        m_windowSum = 0.0;
        m_floorDb = -90.0f;
        m_audibleAmp = 3.1622777e-4f;

        m_predictBeside = false;
        m_retryAtRunStart = false;

        if (m_capturing)
        {
            if (m_way)
            {
                endCapture(afterGap ? log::dropout : log::newRunEnd);
                m_retryAtRunStart = afterGap;
            }
            else
                m_capturing = m_endCapture = false;   // a DAW's first play: the capture starts with playback as today
        }

        if (m_p != nullptr)
        {
            m_p->epoch.fetch_add(1, std::memory_order_acq_rel);
            m_p->fence.store(m_p->written.load(std::memory_order_relaxed), std::memory_order_release);
        }

        const Transport& host = *block.host;

        if (m_way)
            post(log::runStart, (m_way ? 1 : 0) | (block.audioSuite ? 2 : 0) | (block.nonRealtime ? 4 : 0) | (firstPlay ? 8 : 0)
                                | (host.hasTime ? 16 : 0) | (host.isPlaying ? 32 : 0) | (host.hasBpm ? 64 : 0)
                                | (host.hasPpq ? 128 : 0) | (host.hasLoopPoints ? 256 : 0),
             host.timeInSamples, m_stream, host.bpm, host.loopStartPpq, host.loopEndPpq);
    }

    void SoundListener::joinRun(const Block& block) noexcept
    {
        // startRun() has just set this block up as a run's first. It is not: blocks were arriving before the listener
        // was (noteIdleBlock()). The run started when they did, so a looping Preview's passes are counted from its
        // real start, a render's handle from its real first sample, and the pace over all of it; and a sound in the
        // middle of playing is not taken for one that starts here: LEARN waits for it to stop, as on an instance that
        // was listening all along. Only what the listener did not hear is missing: the ring starts here (the fence
        // startRun() set), and the levels are measured from here.
        m_runStart = m_stream - m_idle.samples;
        m_runWall = m_idle.wall;
        m_runBlocks = m_idle.blocks;
        m_runFirstAudible = m_idle.firstAudible >= 0 ? m_runStart + m_idle.firstAudible : -1;
        m_onsetArmed = m_idle.onsetArmed;
        m_quietSamples = m_idle.quiet;
        m_sounding = m_idle.sounding;

        if (block.audioSuite && block.nonRealtime)
            m_cadenceFrom = m_runNoMatchSince + std::max<std::int64_t>(0, static_cast<std::int64_t>(2.0 * c_trackRate)
                                                                              - trackFromStream(static_cast<double>(m_idle.samples)));

        post(log::joined, m_idle.blocks, m_stream, m_idle.sounding && ! m_idle.onsetArmed ? 1 : 0,
             static_cast<double>(m_idle.samples) / m_rate);
    }

    void SoundListener::noteIdleBlock(const float* const* channels, int numChannels, int numSamples, std::uint32_t resets,
                                      std::uint32_t offlineEdges) noexcept
    {
        if (! m_prepared || numSamples <= 0)
            return;

        const double now = m_clock();
        const bool edgesChanged = m_haveSeen && offlineEdges != m_seenEdges;
        const bool resetsCame = m_haveSeen && resets != m_seenResets;
        m_seenEdges = offlineEdges;
        m_seenResets = resets;
        m_haveSeen = true;

        if (m_inRun)
            m_newRunPending = true;   // the listener's own run is not being fed: its next block starts another

        // A run, as beginBlock() counts them: a fresh one after prepare, a change of the offline flag or a gap.
        if (! m_idle.inRun || edgesChanged || m_lastWall < 0.0 || now - m_lastWall >= c_newRunGapSeconds)
        {
            m_idle = {};
            m_idle.inRun = true;
            m_idle.wall = now;
        }
        else if (resetsCame && now - m_idle.wall >= c_earlyResetSeconds)
        {
            m_idle.onsetArmed = true;   // a restart point (restartPoint())
        }

        // Whether audio sounds, as beginBlock() tells it sample by sample, from the block's first audible sample (only
        // looked for while none is expected to have come) and its last. In silence that is one pass over the block;
        // while a sound plays, a look at its last sample or two.
        const float limit = c_plainAudibleAmp * static_cast<float>(std::max(1, numChannels));
        const auto audible = [channels, numChannels, limit](int i) noexcept
        {
            float sum = 0.0f;

            for (int ch = 0; ch < numChannels; ++ch)
                sum += channels[ch][i];

            return std::abs(sum) > limit;
        };

        int first = -1;
        int last = -1;

        if (channels != nullptr && numChannels > 0)
        {
            if (m_idle.onsetArmed)
            {
                for (int i = 0; i < numSamples && first < 0; ++i)
                    if (audible(i))
                        first = i;
            }

            if (! m_idle.onsetArmed || first >= 0)
            {
                for (int i = numSamples - 1; i >= std::max(first, 0) && last < 0; --i)
                    if (audible(i))
                        last = i;
            }
        }

        if (last >= 0)
        {
            if (m_idle.firstAudible < 0)
                m_idle.firstAudible = m_idle.samples + std::max(first, 0);

            m_idle.onsetArmed = false;
            m_idle.sounding = true;
            m_idle.quiet = numSamples - 1 - last;
        }
        else
        {
            m_idle.quiet += numSamples;
        }

        if (m_idle.quiet >= static_cast<std::int64_t>(c_onsetQuietSeconds * m_rate))
        {
            m_idle.onsetArmed = true;
            m_idle.sounding = false;
        }

        m_idle.samples += numSamples;
        m_idle.blocks = std::min(m_idle.blocks + 1, 1 << 30);
        m_lastWall = now;
    }

    bool SoundListener::beginArmedCapture(const Block& block, bool atRunStartOnly) noexcept
    {
        // LEARN is armed and nothing is being captured: does the stretch to learn start in this block? True while a
        // looping Preview's next pass is awaited.
        const Transport& host = *block.host;
        const int n = block.numSamples;
        const bool selection = block.audioSuite && host.hasLoopPoints && host.hasBpm && host.bpm > 0.0
                            && std::isfinite(host.bpm) && host.loopEndPpq > host.loopStartPpq;
        const double selectionSamples = selection ? (host.loopEndPpq - host.loopStartPpq) * 60.0 / host.bpm * m_rate : 0.0;
        bool awaiting = false;

        if (selection && m_runBlocks == 1)
        {
            beginCapture(m_stream, m_runFirstAudible >= 0 ? m_runFirstAudible : m_stream, 1, selectionSamples);
        }
        else if (selection && selectionSamples >= c_minCaptureSeconds * m_rate)
        {
            // A looping Preview already running: from the next pass (it keeps counting, never jumps back).
            const double into = static_cast<double>(m_stream - m_runStart);
            const double k = std::ceil(into / selectionSamples - 1.0e-9);
            const auto boundary = m_runStart + static_cast<std::int64_t>(std::llround(k * selectionSamples));
            awaiting = true;

            if (! atRunStartOnly && boundary >= m_stream && boundary < m_stream + n)
                beginCapture(boundary, boundary, 1, selectionSamples);
        }
        else if (m_onsetThisBlock >= 0)
        {
            beginCapture(m_stream, m_onsetThisBlock, 0, 0.0);
        }

        if (m_capturing)
        {
            m_out.hasTime = true;
            m_out.isPlaying = true;
            m_out.timeInSamples = m_captureSlotSample + (m_stream - m_captureStream);
        }

        return awaiting && ! m_capturing;
    }

    void SoundListener::endRun(const char* why) noexcept
    {
        (void) why;

        if (! m_inRun)
            return;

        m_inRun = false;

        if (m_way)
        {
            const double wall = std::max(0.0, m_lastWall - m_runWall);
            LogEvent event;
            event.instance = m_instance;
            event.thread = ThreadKind::Audio;
            event.format = log::formatLearnEvent;
            event.flags = log::runSummary;
            event.i[0] = m_runIndex;
            event.i[1] = (m_audioSuite ? 1 : 0) | (m_hostOffline ? 2 : 0) | (m_fast ? 4 : 0) | (m_runGaveUp ? 8 : 0)
                       | (m_runPredicted ? 16 : 0) | (m_waitedForAnalysis ? 32 : 0);
            event.i[2] = m_runBlocks;
            event.i[3] = m_stream - m_runStart;
            event.i[4] = m_runResets;
            event.i[5] = m_runFirstAudible >= 0 ? m_runFirstAudible - m_runStart : -1;
            event.i[6] = m_runPredictVerdict;
            event.i[7] = m_runSearches;
            event.i[8] = m_runFirstMatch >= 0 ? m_runFirstMatch - m_runStart : -1;
            event.i[9] = m_runMatches;
            event.i[10] = m_runLetGos;
            event.i[11] = m_runGuidedSamples;
            event.i[12] = m_runWaits;
            event.d[0] = wall;
            event.d[1] = m_runWaitedSearch * 1000.0;
            event.d[3] = m_rate;

            if (DiagnosticLog::instance().isActive())
                DiagnosticLog::instance().postEvent(event);

            // Hints for the worker: a sound recognised from its top; one predicted and never matched.
            m_outcomeTop.store(m_runTopSound, std::memory_order_relaxed);
            m_outcomeUnmatched.store(m_runPredicted && ! m_runMatchedPredicted ? m_runPredictedSound : 0,
                                     std::memory_order_relaxed);
            m_outcomeSerial.fetch_add(1, std::memory_order_release);
        }
    }

    void SoundListener::restartPoint(double now) noexcept
    {
        ++m_runResets;
        post(log::reset, m_runBlocks, m_stream, m_runResets, (now - m_runWall) * 1000.0);

        // Resets just after a run's first block are part of its start (a library browser resets three times as an
        // audition begins, and its audio carries on): only those later are restart points.
        if (now - m_runWall < c_earlyResetSeconds)
            return;

        if (m_p != nullptr)
            m_p->fence.store(m_p->written.load(std::memory_order_relaxed), std::memory_order_release);

        if (m_capturing && ! m_endCapture)
            endCapture(log::restart);

        if (m_state == Clock::guided && m_p != nullptr)
            m_nextKeep = m_p->written.load(std::memory_order_relaxed) + c_searchProbe + c_settleTrack;
        else if (m_state == Clock::predicted)
            m_state = Clock::idle;

        m_onsetArmed = true;
    }

    void SoundListener::beginCapture(std::int64_t streamStart, std::int64_t onsetStream, std::uint8_t rule, double selection) noexcept
    {
        const auto slot = m_captureSlot.load(std::memory_order_acquire);
        m_capturing = true;
        m_endCapture = false;
        m_captureRule = rule;
        m_captureStream = streamStart;
        m_captureSlotSample = slot * hopSamplesFor(m_rate);
        m_captureOnset = onsetStream;
        m_captureSelection = selection;
        m_captureQuiet = 1.0e9f;
        m_captureLoud = 0.0f;
        m_captureSilent = 0;
        m_captureWall = m_clock();
        m_roundWatch = false;
        m_tooShort = false;
        m_interrupted = false;
        m_startProbeHeld = false;
        m_provisional = false;
        m_predictBeside = false;
        m_p->roundProbe.store(-1, std::memory_order_relaxed);
        m_p->roundFound.store(-1, std::memory_order_relaxed);

        // What the worker needs to analyse it: published now, as the host may stop calling before it ends.
        const double startV = static_cast<double>(m_captureSlotSample) / m_rate;
        m_infoRule.store(rule, std::memory_order_relaxed);
        m_infoStartV.store(startV, std::memory_order_relaxed);
        m_infoSoundStartV.store(startV + static_cast<double>(onsetStream - streamStart) / m_rate, std::memory_order_relaxed);
        m_infoSelection.store(selection / m_rate, std::memory_order_relaxed);
        m_infoAudioSuite.store(m_audioSuite, std::memory_order_relaxed);
        m_infoEndedBySilence.store(false, std::memory_order_relaxed);
        m_infoFloor.store(m_floorDb, std::memory_order_relaxed);
        m_infoEndV.store(0.0, std::memory_order_relaxed);
        m_captureInfoSeq.fetch_add(1, std::memory_order_release);

        post(log::captureStarted, rule, streamStart, slot, selection / m_rate, m_floorDb);
    }

    void SoundListener::expectCaptured() noexcept
    {
        // Until the worker has analysed it, this instance expects what it just heard.
        const double startV = static_cast<double>(m_captureSlotSample) / m_rate;
        m_local.valid = true;
        m_local.rule = m_captureRule;
        m_local.startV = m_captureRule == 0 ? startV + static_cast<double>(m_captureOnset - m_captureStream) / m_rate : startV;
        m_local.soundId = 0;
    }

    void SoundListener::endCapture(int why) noexcept
    {
        m_endCapture = true;
        m_endWhy = why;
    }

    //==============================================================================
    void SoundListener::listen(const Block& block) noexcept
    {
        const int n = block.numSamples;
        MatchPort& port = *m_p;
        std::int64_t written = port.written.load(std::memory_order_relaxed);

        if (! m_trackStarted)
        {
            m_track.reset();
            m_track.startAt(trackFromStream(static_cast<double>(m_stream)));
            m_filters.reset();
            m_trackStarted = true;
        }

        const auto emit = [&port, &written](std::int64_t index, float value) noexcept
        {
            port.ring[static_cast<std::size_t>(index & (c_ringSize - 1))].store(value, std::memory_order_relaxed);
            written = index + 1;
        };

        const auto maxCapture = static_cast<std::int64_t>(c_maxRegionSeconds * m_rate);

        for (int i = 0; i < n; ++i)
        {
            float sum = 0.0f;

            for (int ch = 0; ch < block.numChannels; ++ch)
                sum += block.channels[ch][i];

            float x = block.numChannels > 0 ? sum / static_cast<float>(block.numChannels) : 0.0f;

            if (! (std::abs(x) < 1.0e6f))
                x = 0.0f;

            const std::int64_t position = m_stream + i;
            const float y = m_filters.antiAlias(x);

            if (position % m_decimation == 0)
                m_track.push(y, position, emit);

            // Levels, in 25 ms windows.
            m_windowSum += static_cast<double>(x) * x;

            if (++m_windowFill == m_windowLength)
            {
                const auto energy = static_cast<float>(m_windowSum / m_windowLength);
                m_windows[static_cast<std::size_t>(m_windowWrite)] = energy;
                m_windowWrite = (m_windowWrite + 1) % static_cast<int>(m_windows.size());
                m_windowCount = std::min(m_windowCount + 1, static_cast<int>(m_windows.size()));
                m_windowFill = 0;
                m_windowSum = 0.0;

                // The floor: the quietest 100 ms of the last 2 s.
                float floor = 1.0e9f;
                float last100 = 0.0f;
                const int size = static_cast<int>(m_windows.size());

                for (int k = 0; k + 4 <= m_windowCount; ++k)
                {
                    float e = 0.0f;

                    for (int j = 0; j < 4; ++j)
                        e += m_windows[static_cast<std::size_t>((m_windowWrite - 1 - k - j + 2 * size) % size)];

                    e *= 0.25f;
                    floor = std::min(floor, e);

                    if (k == 0)
                        last100 = e;
                }

                m_floorDb = m_windowCount >= 4 ? static_cast<float>(toDb(floor)) : -90.0f;
                const double audibleDb = std::max(-70.0, static_cast<double>(m_floorDb) + 12.0);
                m_audibleAmp = static_cast<float>(std::pow(10.0, audibleDb / 20.0));

                if (m_capturing && ! m_endCapture && m_windowCount >= 4)
                {
                    m_captureQuiet = std::min(m_captureQuiet, last100);
                    m_captureLoud = std::max(m_captureLoud, last100);
                    const double silentDb = std::max(-70.0, std::min(toDb(m_captureQuiet) + 6.0, toDb(m_captureLoud) - 20.0));

                    if (toDb(last100) < silentDb)
                        m_captureSilent += m_windowLength;
                    else
                        m_captureSilent = 0;

                    if (m_captureRule == 0 && m_captureSilent >= static_cast<std::int64_t>(c_silenceEndsSeconds * m_rate))
                        endCapture(log::silence);
                }
            }

            if (m_capturing && ! m_endCapture)
            {
                const std::int64_t heard = position + 1 - m_captureStream;

                if (m_captureRule == 1 && m_captureSelection > 0.0 && static_cast<double>(heard) >= m_captureSelection)
                    endCapture(log::selection);
                else if (heard >= maxCapture)
                    endCapture(log::maximum);
            }

            if (m_state != Clock::guided && std::abs(x) > m_audibleAmp)
                ++m_runLiveAudible;
            else if (m_state == Clock::guided)
                ++m_runGuidedSamples;
        }

        port.written.store(written, std::memory_order_release);
    }

    const Region* SoundListener::regionAt(double v) const noexcept
    {
        if (m_snap == nullptr)
            return nullptr;

        for (const auto& region : m_snap->regions)
            if (region->anchor != nullptr && v >= region->startSeconds() && v < region->endSeconds())
                return region.get();

        return nullptr;
    }

    //==============================================================================
    void SoundListener::afterListening(const Block& block) noexcept
    {
        MatchPort& port = *m_p;
        const std::int64_t written = port.written.load(std::memory_order_relaxed);
        const std::int64_t fence = port.fence.load(std::memory_order_relaxed);
        const bool armed = block.captureArmed && m_captureSlot.load(std::memory_order_acquire) >= 0;
        const int n = block.numSamples;

        // The capture's own start, kept in case a gap cuts it; and a capture begun in the block after such a gap,
        // proven or dropped: its 20 to 120 ms must fit the start of the one the gap cut, within +-3 ms, as a search's
        // probe must fit. If it does, this is that sound again from its start and the capture stands. If not it is
        // the rest of the sound, or something else: dropped as the first was, and LEARN says it was interrupted.
        if (m_capturing && ! m_endCapture)
        {
            const std::int64_t origin = trackFromStream(static_cast<double>(m_captureRule == 0 ? m_captureOnset : m_captureStream))
                                      + c_startProbeFrom;

            if (m_provisional && written >= origin + c_startProbeFrom + c_searchProbe)
            {
                std::array<float, c_searchProbe> probe {};

                for (int t = 0; t < c_searchProbe; ++t)
                    probe[static_cast<std::size_t>(t)] = port.trackAt(origin + c_startProbeFrom + t);

                const Fit fit = m_priorProbeHeld ? fit3(probe.data(), c_searchProbe, m_priorProbe.data(), c_startProbeLength,
                                                        c_startProbeFrom, c_fitLags)
                                                 : Fit {};
                const bool proven = fit.accepted(c_acceptResidual);
                m_provisional = false;
                post(log::captureProved, proven ? 1 : 0, m_stream, 0, toDb(fit.residual));

                if (! proven)
                    endCapture(log::dropout);
            }

            if (! m_startProbeHeld && written >= origin + c_startProbeLength)
            {
                for (int t = 0; t < c_startProbeLength; ++t)
                    m_startProbe[static_cast<std::size_t>(t)] = port.trackAt(origin + t);

                m_startProbeHeld = true;
            }
        }

        // The capture: the sound came round again (a looping Preview or audition without usable loop points).
        if (m_capturing && ! m_endCapture)
        {
            const std::int64_t heard = m_stream + n - m_captureStream;

            if (! m_roundWatch && heard >= static_cast<std::int64_t>(m_rate) && ! (m_captureRule == 1 && m_captureSelection > 0.0))
            {
                m_roundWatch = true;
                port.roundFound.store(-1, std::memory_order_relaxed);
                // The capture's 100 ms from 0.1 s in, where the filters have settled.
                port.roundProbe.store(trackFromStream(static_cast<double>(m_captureOnset)) + c_searchProbe, std::memory_order_release);
            }

            if (const auto found = port.roundFound.load(std::memory_order_acquire); m_roundWatch && found >= 0)
            {
                // It came round where its probe (100 ms in) was found, less those 100 ms: learned up to there.
                const double repeat = streamFromTrack(found - c_searchProbe);
                m_infoEndV.store(static_cast<double>(m_captureSlotSample) / m_rate
                                     + (repeat - static_cast<double>(m_captureStream)) / m_rate,
                                 std::memory_order_relaxed);
                endCapture(log::cameRound);
            }
        }

        // Predictions: at a sound's start, of the sound this instance expects there.
        Expectation expected;
        const bool expecting = readExpectation(expected);

        if (expecting && ! m_capturing && ! armed)
        {
            if (m_nextLoopStart >= 0 && m_nextLoopStart < m_stream + n && ! m_offline && expected.rule == 1)
            {
                // A looping Preview comes back to the selection's start without a gap (a boundary the capture's last
                // block crossed counts too: its audio is in the ring).
                if (m_nextLoopStart >= m_stream - static_cast<std::int64_t>(0.15 * m_rate) && m_state != Clock::predicted)
                {
                    if (m_state == Clock::guided)
                        letGo(log::loopBoundary);

                    predict(m_nextLoopStart, expected.startV, 1, expected.soundId);
                }

                m_nextLoopStart = m_selectionKnown ? m_nextLoopStart + static_cast<std::int64_t>(std::llround(m_selectionSamples)) : -1;
            }
            else if (m_state == Clock::idle)
            {
                if (expected.rule == 0 && m_onsetThisBlock >= 0)
                {
                    predict(m_onsetThisBlock, expected.startV, 0, expected.soundId);
                }
                else if (expected.rule == 1)
                {
                    // An AudioSuite Render: the selection starts after its 2 s handle. A Preview: at its first sample.
                    const std::int64_t at = m_offline && m_audioSuite ? m_runStart + static_cast<std::int64_t>(std::llround(2.0 * m_rate))
                                                                      : m_runStart;

                    if (at >= m_stream && at < m_stream + n && (m_offline || m_runBlocks == 1))
                        predict(at, expected.startV, 1, expected.soundId);
                }
            }
            else if (m_state == Clock::guided && expected.rule == 1 && m_offline && m_audioSuite && ! m_predictBeside)
            {
                // An AudioSuite Render that reaches its selection while a position found inside the handle is still
                // followed (the handle's audio lay in another learned sound, or was taken for one): the selection's
                // start is predicted all the same, beside what is followed, unless that already is the selection's
                // start. Confirmed, it takes over (tryConfirm()); refused, what is followed stays.
                const std::int64_t at = m_runStart + static_cast<std::int64_t>(std::llround(2.0 * m_rate));

                if (at >= m_stream && at < m_stream + n)
                {
                    const double vAt = m_V + (static_cast<double>(at) - m_N) / m_rate;

                    if (std::abs(vAt - expected.startV) > static_cast<double>(c_fitLags) / c_trackRate)
                        predict(at, expected.startV, 1, expected.soundId, true);
                }
            }
        }

        if (armed || m_capturing)
            m_predictBeside = false;

        // A looping Preview of a selection learned in an earlier run.
        if (m_audioSuite && ! m_offline && block.host->hasLoopPoints && block.host->hasBpm && block.host->bpm > 0.0
            && block.host->loopEndPpq > block.host->loopStartPpq && expecting && expected.rule == 1)
        {
            const double selection = (block.host->loopEndPpq - block.host->loopStartPpq) * 60.0 / block.host->bpm * m_rate;
            m_selectionKnown = true;
            m_selectionSamples = selection;

            if (m_nextLoopStart < 0 && selection >= c_minCaptureSeconds * m_rate)
            {
                const double into = static_cast<double>(m_stream + n - m_runStart);
                m_nextLoopStart = m_runStart + static_cast<std::int64_t>(std::llround(std::ceil(into / selection) * selection));
            }
        }

        if (m_state == Clock::predicted || m_predictBeside)
            tryConfirm();

        // Guided, and the audio has stopped where the learned sound goes on (an audition stopped part way, then silence
        // or a host that sends nothing): let go at once. Followed on, the silence would only count as audio that no
        // longer matches what was learned. Its last 100 ms against the learned sound's there, where that is within
        // 20 dB of its loudest: 30 dB under the level this playback has had against the learned sound wherever the
        // match was last good (m_playedLevel), so a sound played quieter than it was learned, or faded, is followed as
        // at full level. With no such level known, nothing is let go here.
        if (m_state == Clock::guided && m_playedLevel > 0.0f && written - c_searchProbe >= fence + c_settleTrack)
        {
            const std::int64_t start = written - c_searchProbe;
            const double v = m_V + (streamFromTrack(start) - m_N) / m_rate;

            if (const Region* region = regionAt(v); region != nullptr && region->anchor != nullptr)
            {
                const auto& anchor = *region->anchor;
                const auto at = static_cast<int>(std::lround((v - region->startSeconds()) * c_trackRate));

                if (at >= 0 && at + c_searchProbe <= anchor.numSamples())
                {
                    const float learned = energyOf(anchor.track.data() + at, c_searchProbe);

                    if (learned >= anchor.loudestProbeEnergy * c_learnedLoudRatio)
                    {
                        float heard = 0.0f;

                        for (int t = 0; t < c_searchProbe; ++t)
                        {
                            const float x = port.trackAt(start + t);
                            heard += x * x;
                        }

                        if (heard < learned * m_playedLevel * c_quietRatio)
                            letGo(log::wentQuiet);
                    }
                }
            }
        }

        if (m_state == Clock::guided && written >= m_nextKeep)
            keepCheck();

        // Searches: by the cadence, only once the pace is judged (a render's searches are then all waited for).
        const bool searchable = (m_state == Clock::idle || (m_state == Clock::predicted && m_attempt > 0))
                             && ! m_capturing && ! armed && m_judged && ! m_searchStopped
                             && m_snap != nullptr && m_snap->hasSounds() && m_snap->follow;

        if (searchable)
        {
            const bool early = written - m_cadenceFrom < c_earlyTrack;
            const std::int64_t cadence = m_offline ? (early ? 300 : 1500) : (early ? 150 : 750);
            const std::int64_t settled = std::max(fence + c_settleTrack, m_runNoMatchSince);

            if (written - settled >= c_searchProbe && written - m_lastProbeEnd >= cadence)
                requestSearch(written);
        }

        m_statusSearching.store(searchable, std::memory_order_relaxed);
    }

    void SoundListener::requestSearch(std::int64_t end) noexcept
    {
        MatchPort& port = *m_p;
        port.requestEnd.store(end, std::memory_order_relaxed);
        port.requestEpoch.store(port.epoch.load(std::memory_order_relaxed), std::memory_order_relaxed);
        port.requestHint.store(m_worker.soundId, std::memory_order_relaxed);
        port.realtime.store(! m_offline, std::memory_order_relaxed);
        m_posted = port.requestSeq.load(std::memory_order_relaxed) + 1;
        port.requestSeq.store(m_posted, std::memory_order_release);
        m_lastProbeEnd = end;
        ++m_runSearches;
    }

    void SoundListener::readAnswer() noexcept
    {
        MatchPort& port = *m_p;

        for (int attempt = 0; attempt < 3; ++attempt)
        {
            const auto s1 = port.answerSeq.load(std::memory_order_acquire);

            if ((s1 & 1u) != 0)
                continue;

            const auto request = port.answerRequest.load(std::memory_order_relaxed);
            const auto epoch = port.answerEpoch.load(std::memory_order_relaxed);
            const int verdict = port.answerVerdict.load(std::memory_order_relaxed);
            const auto track = port.answerTrack.load(std::memory_order_relaxed);
            const double v = port.answerV.load(std::memory_order_relaxed);
            const auto sound = port.answerSound.load(std::memory_order_relaxed);
            const float residual = port.answerResidual.load(std::memory_order_relaxed);
            const float second = port.answerSecond.load(std::memory_order_relaxed);
            const float ms = port.answerMs.load(std::memory_order_relaxed);
            std::atomic_thread_fence(std::memory_order_acquire);

            if (port.answerSeq.load(std::memory_order_relaxed) != s1)
                continue;

            if (request == m_appliedRequest)
                return;

            m_appliedRequest = request;

            if (m_runSearches <= 5 || verdict == 1 || (request % 20) == 0)
                post(log::searched, request, verdict, track, toDb(residual), toDb(second), ms);

            // After a wait gave up, nothing more is applied: the rest of the run stays as it was decided.
            if (m_searchStopped || epoch != port.epoch.load(std::memory_order_relaxed) || verdict != 1)
                return;

            if (m_state == Clock::guided || m_capturing)
                return;

            becomeGuided(streamFromTrack(track), v, sound, residual, c_searchProbe);
            post(log::matched, static_cast<std::int64_t>(std::llround(m_N)), static_cast<std::int64_t>(sound), request, v,
                 toDb(residual), ms);
            return;
        }
    }

    float SoundListener::levelAgainstLearned(std::int64_t start, int length, double v) const noexcept
    {
        // The energy of `length` track samples of the stream from `start`, over the learned sound's at virtual time v.
        // 0 where it cannot be told (outside the sound, or the learned sound is silent there).
        const Region* region = regionAt(v);

        if (region == nullptr || region->anchor == nullptr || m_p == nullptr)
            return 0.0f;

        const auto& anchor = *region->anchor;
        const auto at = static_cast<int>(std::lround((v - region->startSeconds()) * c_trackRate));

        if (at < 0 || at + length > anchor.numSamples())
            return 0.0f;

        const float learned = energyOf(anchor.track.data() + at, length);

        if (! (learned > anchor.loudestProbeEnergy * 1.0e-6f) || ! (learned > 0.0f))
            return 0.0f;

        float heard = 0.0f;

        for (int t = 0; t < length; ++t)
        {
            const float x = m_p->trackAt(start + t);
            heard += x * x;
        }

        return heard / learned;
    }

    void SoundListener::becomeGuided(double n, double v, std::uint64_t sound, float residual, int probeLength) noexcept
    {
        (void) residual;
        m_state = Clock::guided;
        m_N = n;
        m_V = v;
        m_guidedSound = sound;

        // The level this playback has against the learned sound, from the probe that matched (the stream's track at
        // n, the learned sound's at v).
        m_playedLevel = levelAgainstLearned(trackFromStream(n), probeLength, v);
        const std::int64_t written = m_p->written.load(std::memory_order_relaxed);
        m_guidedSince = written;
        m_nextKeep = written + static_cast<std::int64_t>(c_keepEarlyTrack);
        ++m_runMatches;

        if (m_runFirstMatch < 0)
            m_runFirstMatch = static_cast<std::int64_t>(std::llround(n));

        if (sound == m_runPredictedSound && sound != 0)
            m_runMatchedPredicted = true;

        // Recognised from its top: within 0.15 s of the run's first sound and of the sound's own start. Not inside an
        // AudioSuite Render's 2 s handle: what starts there is not the selection being rendered, and expecting it next
        // would refuse the selection's own start in the next Render of the same clip.
        const bool inHandle = m_audioSuite && m_hostOffline && n < static_cast<double>(m_runStart) + (2.0 - 0.15) * m_rate;

        if (const Region* region = regionAt(v); ! inHandle && region != nullptr && region->anchor != nullptr && m_runFirstAudible >= 0)
        {
            const double intoSound = v - region->startSeconds() - region->anchor->soundStartSeconds;
            const double intoRun = (n - static_cast<double>(m_runFirstAudible)) / m_rate;

            if (std::abs(intoSound) <= 0.15 && intoRun <= 0.15 + 0.03)
                m_runTopSound = sound;
        }
    }

    void SoundListener::letGo(int why) noexcept
    {
        if (m_state == Clock::guided)
            post(log::letGo, m_stream, why, static_cast<std::int64_t>(m_guidedSound));

        m_state = Clock::idle;
        m_guidedSound = 0;
        ++m_runLetGos;

        if (m_p != nullptr)
        {
            m_p->epoch.fetch_add(1, std::memory_order_acq_rel);
            m_runNoMatchSince = m_p->written.load(std::memory_order_relaxed);
            m_cadenceFrom = m_runNoMatchSince;
            m_lastProbeEnd = std::min(m_lastProbeEnd, m_runNoMatchSince);
        }
    }

    void SoundListener::predict(std::int64_t onsetStream, double startV, std::uint8_t rule, std::uint64_t soundId, bool beside) noexcept
    {
        // beside: what is followed now stays followed until this prediction is confirmed.
        if (! beside)
            m_state = Clock::predicted;

        m_predictBeside = beside;
        m_onsetTrack = trackFromStream(static_cast<double>(onsetStream));
        m_onsetV = startV;
        m_onsetStreamExact = static_cast<double>(onsetStream);
        m_predictRule = rule;
        m_predictSound = soundId;

        // A selection learned from a Preview begins where its filters started from silence; where the stream runs on
        // into that start (a Render's handle, a looping Preview's next pass) its first 20 ms cannot fit: start at 20 ms.
        m_attempt = rule == 1 && onsetStream != m_runStart ? 1 : 0;
        m_runPredicted = true;
        m_runPredictedSound = soundId;
        post(log::predicted, onsetStream, rule, static_cast<std::int64_t>(soundId));
    }

    bool SoundListener::tryConfirm() noexcept
    {
        MatchPort& port = *m_p;
        const std::int64_t written = port.written.load(std::memory_order_relaxed);

        const auto refuse = [this](int detail) noexcept
        {
            if (m_predictBeside)
                m_predictBeside = false;   // what was followed (if it still is) stays
            else
                m_state = Clock::idle;

            m_runPredictVerdict = 2;
            post(log::refused, m_stream, detail, 0, 0.0);
        };

        while ((m_state == Clock::predicted || m_predictBeside) && m_attempt < static_cast<int>(c_confirmOffsets.size()))
        {
            const std::int64_t start = m_onsetTrack + c_confirmOffsets[static_cast<std::size_t>(m_attempt)];

            if (written < start + c_confirmProbe)
                return false;   // not heard yet

            // The probe's place in the learned sound: the onset's virtual time, plus how far after it the probe lies.
            const double probeStream = streamFromTrack(start);
            const double v = m_onsetV + (probeStream - m_onsetStreamExact) / m_rate;
            const Region* region = regionAt(v);

            if (region == nullptr)
            {
                // Its analysis has not finished: wait while the probe is still in the ring.
                if (m_predictSound == 0 && written - m_onsetTrack < c_maxConfirmDelay)
                    return false;

                refuse(-1);
                return false;
            }

            std::array<float, c_confirmProbe> probe {};

            for (int t = 0; t < c_confirmProbe; ++t)
                probe[static_cast<std::size_t>(t)] = port.trackAt(start + t);

            const auto& anchor = *region->anchor;
            const double centreExact = (v - region->startSeconds()) * c_trackRate;
            const int centre = static_cast<int>(std::lround(centreExact));
            const Fit fit = fit3(probe.data(), c_confirmProbe, anchor.track.data(), anchor.numSamples(), centre, c_fitLags);

            if (fit.accepted(c_acceptResidual))
            {
                const double vProbe = region->startSeconds() + fit.position() / c_trackRate;

                if (m_predictBeside && m_state == Clock::guided)
                {
                    post(log::letGo, m_stream, log::selectionStart, static_cast<std::int64_t>(m_guidedSound));
                    ++m_runLetGos;
                }

                m_predictBeside = false;
                becomeGuided(probeStream, vProbe, anchor.soundId, fit.residual, c_confirmProbe);
                m_runPredictVerdict = 1;
                post(log::confirmed, static_cast<std::int64_t>(std::llround(probeStream)), m_attempt,
                     static_cast<std::int64_t>(anchor.soundId), toDb(fit.residual),
                     (fit.position() - centreExact) / c_trackRate * 1000.0, fit.gain);
                return true;
            }

            post(log::retried, static_cast<std::int64_t>(std::llround(probeStream)), m_attempt, 0, toDb(fit.residual), fit.gain, fit.fraction);
            ++m_attempt;   // from the first failure the search runs too (afterListening())
        }

        if (m_state == Clock::predicted || m_predictBeside)
            refuse(0);

        return false;
    }

    void SoundListener::keepCheck() noexcept
    {
        MatchPort& port = *m_p;
        const std::int64_t written = port.written.load(std::memory_order_relaxed);
        const std::int64_t fence = port.fence.load(std::memory_order_relaxed);
        const std::int64_t start = written - c_searchProbe;
        const bool early = written - m_guidedSince < c_earlyTrack;
        m_nextKeep = written + static_cast<std::int64_t>(early ? c_keepEarlyTrack : c_keepLateTrack);

        if (start < fence + c_settleTrack)
        {
            m_nextKeep = fence + c_settleTrack + c_searchProbe;
            return;
        }

        const double probeStream = streamFromTrack(start);
        const double v = m_V + (probeStream - m_N) / m_rate;
        const Region* region = regionAt(v);

        if (region == nullptr || region->anchor == nullptr)
            return;   // at the sound's very end: the next block lets go

        std::array<float, c_searchProbe> probe {};

        for (int t = 0; t < c_searchProbe; ++t)
            probe[static_cast<std::size_t>(t)] = port.trackAt(start + t);

        const auto& anchor = *region->anchor;
        const float energy = energyOf(probe.data(), c_searchProbe);

        // A quiet stretch of the sound proves nothing either way.
        if (energy < anchor.loudestProbeEnergy * 1.0e-4f || energy / c_searchProbe < 1.0e-12f)
            return;

        const double centreExact = (v - region->startSeconds()) * c_trackRate;
        const Fit fit = fit3(probe.data(), c_searchProbe, anchor.track.data(), anchor.numSamples(),
                             static_cast<int>(std::lround(centreExact)), c_fitLags);

        if (! fit.valid || fit.residual > c_keepResidual || fit.gain <= 0.0f)
        {
            post(log::letGo, m_stream, log::keepMiss, static_cast<std::int64_t>(m_guidedSound), toDb(fit.residual),
                 static_cast<double>(written - m_guidedSince) / c_trackRate);
            const auto held = m_state;
            m_state = Clock::idle;   // letGo() logs only a guided clock: logged above with the residual
            (void) held;
            m_guidedSound = 0;
            ++m_runLetGos;
            port.epoch.fetch_add(1, std::memory_order_acq_rel);
            m_runNoMatchSince = written;
            m_cadenceFrom = written;
            m_lastProbeEnd = std::min(m_lastProbeEnd, written);
            return;
        }

        // Good, but off by more than a quarter of a millisecond: follow where it really is.
        if (std::abs(fit.position() - centreExact) > 0.75)
        {
            m_V = region->startSeconds() + fit.position() / c_trackRate;
            m_N = probeStream;
        }

        // The match is good here: the level this playback has against the learned sound now (a fade is followed down).
        if (const float level = levelAgainstLearned(start, c_searchProbe, m_V + (probeStream - m_N) / m_rate); level > 0.0f)
            m_playedLevel = level;
    }

    void SoundListener::waitIfOffline(const Block& block) noexcept
    {
        if (! m_offline || m_p == nullptr)
            return;

        MatchPort& port = *m_p;
        const double blockSeconds = static_cast<double>(block.numSamples) / m_rate;
        const double audioSoFar = static_cast<double>(m_stream - m_runStart) / m_rate;

        const auto waitFor = [this](auto&& done, double bound) noexcept
        {
            const double start = realNow();
            int spins = 0;

            while (! done())
            {
                const double elapsed = realNow() - start;

                if (elapsed >= bound)
                {
                    m_waited += elapsed;
                    return false;
                }

                SoundMatcher::instance().wake();

                if (++spins < 64)
                    std::this_thread::yield();
                else
                    std::this_thread::sleep_for(std::chrono::microseconds(250));
            }

            m_waited += realNow() - start;
            return true;
        };

        // An analysis still running: a render waits for it once (stage 2), so it follows the sound just learned. Only a
        // render the host itself declares: a pace can be a real-time host catching up (and a transfer is a new instance,
        // with no analysis of its own running).
        if (! m_waitedForAnalysis && m_analysisPending.load(std::memory_order_acquire) && m_hostOffline
            && (! m_audioSuite || audioSoFar < 2.0))
        {
            m_waitedForAnalysis = true;
            const double start = realNow();
            const bool done = waitFor([this] { return ! m_analysisPending.load(std::memory_order_acquire); }, c_analysisWaitSeconds);
            ++m_runWaits;
            post(log::wait, 1, done ? 0 : 1, 0, (realNow() - start) * 1000.0);

            if (! done)
                m_statusRenderedEarly.store(true, std::memory_order_relaxed);
        }

        // A search posted before this block: its answer is applied at this block, the same in every render. (The audio
        // thread alone posts requests: the port's own counters say whether one is still open.)
        const auto posted = port.requestSeq.load(std::memory_order_relaxed);

        if (m_searchStopped || posted == m_unwaited || port.decided.load(std::memory_order_acquire) == posted)
            return;

        // By the pace alone (no word from the host), a wait is short: a fraction of a block, and in all no more than
        // 1 % of the audio. If it runs out, that search's answer is applied whenever it comes, and searching goes on.
        const bool paceOnly = ! m_hostOffline;
        const double perBlock = paceOnly ? std::clamp(0.25 * blockSeconds, 0.0005, 0.005) : 0.1;
        const double perRun = (paceOnly ? 0.01 + 0.01 * audioSoFar : 0.5 + 0.05 * audioSoFar) - m_runWaitedSearch;
        const double bound = std::max(0.0, std::min(perBlock, perRun));
        const double start = realNow();
        const bool done = waitFor([&port, posted]() noexcept { return port.decided.load(std::memory_order_acquire) == posted; }, bound);
        const double waited = realNow() - start;
        m_runWaitedSearch += waited;
        ++m_runWaits;

        if (! done)
        {
            post(log::wait, 0, 1, 0, waited * 1000.0);

            if (paceOnly)
            {
                m_unwaited = posted;
            }
            else
            {
                m_searchStopped = true;
                m_runGaveUp = true;
            }
        }
    }

    //==============================================================================
    namespace log
    {
        void formatLearnEvent(const LogEvent& e, char* out, std::size_t size)
        {
            const auto run = static_cast<long long>(e.i[0]);
            const double rate = e.d[3] > 0.0 ? e.d[3] : 48000.0;
            const auto secs = [rate](std::int64_t samples) { return static_cast<double>(samples) / rate; };

            switch (e.flags)
            {
                case runStart:
                {
                    const auto f = e.i[1];
                    std::snprintf(out, size,
                                  "run %lld start: way %s%s%s%s; play head time %s playing %s bpm %s ppq %s loop %s; "
                                  "time %lld, bpm %.3f, loop %.3f..%.3f ppq; stream %.3f s",
                                  run, (f & 1) ? "sound" : "timeline", (f & 2) ? ", AudioSuite" : "", (f & 4) ? ", host offline" : "",
                                  (f & 8) ? ", first play" : "", (f & 16) ? "yes" : "no", (f & 32) ? "yes" : "no",
                                  (f & 64) ? "yes" : "no", (f & 128) ? "yes" : "no", (f & 256) ? "yes" : "no",
                                  static_cast<long long>(e.i[2]), e.d[0], e.d[1], e.d[2], secs(e.i[3]));
                    return;
                }

                case runSummary:
                {
                    const auto f = e.i[1];
                    std::snprintf(out, size,
                                  "run %lld summary: %s%s%s; blocks %lld, %.3f s of audio in %.3f s wall; resets %lld; "
                                  "first audible %.3f s; predicted %s (%s); searches %lld; first match %.3f s; matches %lld, "
                                  "let go %lld; guided %.3f s; waits %lld (%.1f ms)%s%s",
                                  run, (f & 1) ? "AudioSuite" : "rack/host", (f & 2) ? ", host offline" : "",
                                  (f & 4) ? ", fast (render)" : ", real time", static_cast<long long>(e.i[2]), secs(e.i[3]), e.d[0],
                                  static_cast<long long>(e.i[4]), e.i[5] >= 0 ? secs(e.i[5]) : -1.0, (f & 16) ? "yes" : "no",
                                  e.i[6] == 1 ? "confirmed" : (e.i[6] == 2 ? "refused" : "-"), static_cast<long long>(e.i[7]),
                                  e.i[8] >= 0 ? secs(e.i[8]) : -1.0, static_cast<long long>(e.i[9]), static_cast<long long>(e.i[10]),
                                  secs(e.i[11]), static_cast<long long>(e.i[12]), e.d[1], (f & 8) ? "; a wait gave up" : "",
                                  (f & 32) ? "; waited for an analysis" : "");
                    return;
                }

                case reset:
                    std::snprintf(out, size, "run %lld reset %lld: block %lld of the run, %.2f ms after its first block, stream %.3f s",
                                  run, static_cast<long long>(e.i[3]), static_cast<long long>(e.i[1]), e.d[0], secs(e.i[2]));
                    return;

                case pace:
                    std::snprintf(out, size, "run %lld pace: %s (%.1fx real time) at stream %.3f s", run,
                                  e.i[1] != 0 ? "faster than real time: offline" : "real time", e.d[0], secs(e.i[2]));
                    return;

                case predicted:
                    std::snprintf(out, size, "run %lld predicted sound %08llx at stream %.3f s (rule %s)", run,
                                  static_cast<unsigned long long>(e.i[3]) >> 32, secs(e.i[1]), e.i[2] == 0 ? "onset" : "run start");
                    return;

                case confirmed:
                    std::snprintf(out, size, "run %lld confirmed sound %08llx at stream %.3f s (attempt %lld): residual %.1f dB, "
                                  "correction %.3f ms, gain %.3f", run, static_cast<unsigned long long>(e.i[3]) >> 32, secs(e.i[1]),
                                  static_cast<long long>(e.i[2]), e.d[0], e.d[1], e.d[2]);
                    return;

                case retried:
                    std::snprintf(out, size, "run %lld confirm failed at stream %.3f s (attempt %lld): residual %.1f dB, gain %.3f, "
                                  "fraction %.2f", run, secs(e.i[1]), static_cast<long long>(e.i[2]), e.d[0], e.d[1], e.d[2]);
                    return;

                case refused:
                    std::snprintf(out, size, "run %lld prediction refused at stream %.3f s%s", run, secs(e.i[1]),
                                  e.i[2] < 0 ? " (the sound was not analysed in time)" : "");
                    return;

                case matched:
                    std::snprintf(out, size, "run %lld matched sound %08llx (search %lld) at stream %.3f s, %.3f s into the "
                                  "virtual timeline, residual %.1f dB, search %.2f ms", run,
                                  static_cast<unsigned long long>(e.i[2]) >> 32, static_cast<long long>(e.i[3]), secs(e.i[1]),
                                  e.d[0], e.d[1], e.d[2]);
                    return;

                case searched:
                {
                    static constexpr const char* verdicts[] { "nothing like it", "matched", "ambiguous", "too quiet", "skipped" };
                    const auto v = static_cast<std::size_t>(std::clamp<std::int64_t>(e.i[2], 0, 4));
                    std::snprintf(out, size, "run %lld search %lld: %s, probe at track %lld, best %.1f dB, second %.1f dB, %.2f ms",
                                  run, static_cast<long long>(e.i[1]), verdicts[v], static_cast<long long>(e.i[3]), e.d[0], e.d[1], e.d[2]);
                    return;
                }

                case letGo:
                {
                    static constexpr const char* whys[] { "keep check missed", "past the sound's end", "new run", "LEARN armed",
                                                          "loop boundary", "the audio went quiet",
                                                          "the selection's start was confirmed" };
                    const auto w = static_cast<std::size_t>(std::clamp<std::int64_t>(e.i[2], 0, 6));
                    std::snprintf(out, size, "run %lld let go of sound %08llx at stream %.3f s: %s (residual %.1f dB, held %.2f s)",
                                  run, static_cast<unsigned long long>(e.i[3]) >> 32, secs(e.i[1]), whys[w], e.d[0], e.d[1]);
                    return;
                }

                case wait:
                    std::snprintf(out, size, "run %lld waited %.2f ms for %s%s", run, e.d[0], e.i[1] == 1 ? "an analysis" : "a search",
                                  e.i[2] != 0 ? ": gave up" : "");
                    return;

                case captureStarted:
                    std::snprintf(out, size, "run %lld capture started (%s) at stream %.3f s, slot hop %lld, selection %.3f s, "
                                  "floor %.1f dBFS", run, e.i[1] == 1 ? "selection" : "onset", secs(e.i[2]),
                                  static_cast<long long>(e.i[3]), e.d[0], e.d[1]);
                    return;

                case captureEnded:
                {
                    static constexpr const char* whys[] { "selection length", "silence", "the sound came round again",
                                                          "the host stopped calling", "restart point", "new run", "60 s",
                                                          "render", "the audio dropped out (not learned)" };
                    const auto w = static_cast<std::size_t>(std::clamp<std::int64_t>(e.i[1], 0, 8));
                    std::snprintf(out, size, "run %lld capture ended at stream %.3f s: %s; %.3f s heard", run, secs(e.i[2]),
                                  whys[w], e.d[0]);
                    return;
                }

                case expectation:
                    std::snprintf(out, size, "run %lld expects %s sound %08llx (rule %s) at %.3f s of the virtual timeline", run,
                                  e.i[1] != 0 ? "the" : "no", static_cast<unsigned long long>(e.i[3]) >> 32,
                                  e.i[2] == 0 ? "onset" : "run start", e.d[0]);
                    return;

                case joined:
                    std::snprintf(out, size, "run %lld joined at stream %.3f s: blocks had been arriving for %.3f s (%lld of them) "
                                  "before the listener ran; %s", run, secs(e.i[2]), e.d[0], static_cast<long long>(e.i[1]),
                                  e.i[3] != 0 ? "a sound is playing (not heard from its start)" : "no sound is playing");
                    return;

                case captureProved:
                    std::snprintf(out, size, "run %lld capture begun right after a gap, at stream %.3f s: %s (residual %.1f dB "
                                  "against the start of the capture the gap cut)", run, secs(e.i[2]),
                                  e.i[1] != 0 ? "the same sound from its start, kept" : "not that sound's start, dropped", e.d[0]);
                    return;

                case offlineEdge:
                    std::snprintf(out, size, "run %lld offline flag changed (%lld changes so far)", run,
                                  static_cast<long long>(e.i[1]));
                    return;

                default:
                    std::snprintf(out, size, "event %u", static_cast<unsigned>(e.flags));
                    return;
            }
        }
    } // namespace log
} // namespace subbertone::learn
