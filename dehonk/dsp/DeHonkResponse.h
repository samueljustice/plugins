// The magnitude response of De-Honk's cuts, worked out from a display frame, for pictures of what
// is being done to the sound. Nothing in here is used by the processing: the core only checks, when
// it is compiled, that the constants below are its own.
//
// A band's cut is one bell: a state-variable filter at the band's centre, pre-warped, of quality Q
// (bellQ below: the same for every band from 58.3 Hz up, less under that), with
// H(s) = (s^2 + s A / Q + 1) / (s^2 + s / (Q A) + 1), A = 10^(-cut / 40), s = j tan(pi f / fs) / tan(pi f0 / fs).
// The bells are in series, so their responses in dB add. Snap takes a band out by subtraction:
// 1 - a B(z), B a second-order high-pass followed by a second-order low-pass, a = 1 - 10^(-cut / 20).
#pragma once

#include "DeHonkCore.h"

#include <algorithm>
#include <cmath>
#include <complex>

namespace dehonk::response
{

inline constexpr int kFirstFilterBand = 0;       // the lowest band that can have a bell (E0, 20.6 Hz)
inline constexpr int kLastFilterBand = 100;      // the highest (G#8, 6645 Hz)
inline constexpr int kFirstFullQBand = 18;       // from this band up (58.3 Hz) every bell has the full Q; below
                                                 //   it the Q falls with the frequency (see bellQ)
inline constexpr float kNotchOpenDb = 0.1f;      // a cut shallower than this is not applied

inline constexpr double kPi = 3.14159265358979323846;

/** A frequency as the bells see it. */
inline double warped (double hz, double sampleRate) noexcept
{
    return std::tan (kPi * std::min (hz, 0.499 * sampleRate) / sampleRate);
}

/** The gain in dB (0 or below) of one bell of `cutDb` (positive = reduction) and quality `q`,
    centred at the warped frequency `centre`, at the warped frequency `at`. */
inline double bellDb (double at, double centre, double cutDb, double q) noexcept
{
    const double a = std::exp (-cutDb * (std::log (10.0) / 40.0));
    const double w = at / centre, d = 1.0 - w * w, n = w * a / q, m = w / (q * a);
    return 10.0 * std::log10 ((d * d + n * n) / (d * d + m * m));
}

/** The quality of the bell at `band`. From kFirstFullQBand up it is Tuning::bellQ (in an upper
    range, `upperRange` true: Tuning::upperBellQ). Below, the bell is as wide in Hz as the one at
    kFirstFullQBand: the Q falls in proportion to the frequency, down to Tuning::lowBellMinQ. */
inline double bellQ (int band, const Tuning& tuning, bool upperRange = false) noexcept
{
    const double q = std::max (0.5, (double) (upperRange ? tuning.upperBellQ : tuning.bellQ));
    if (band >= kFirstFullQBand)
        return q;
    return std::max (std::max (0.5, (double) tuning.lowBellMinQ), q * std::pow (2.0, (double) (band - kFirstFullQBand) / kBandsPerOctave));
}

/** Whether the core applies a bell at this band for this cut. (Which bands can be cut at all
    depends on the ranges: the core reports no cut for one that cannot.) */
inline bool bellOpen (int band, float cutDb) noexcept
{
    return band >= kFirstFilterBand && band <= kLastFilterBand && cutDb >= kNotchOpenDb;
}

/** The band Snap takes from, B(z), at one frequency: what the core's two filters pass. */
inline std::complex<double> snapBand (double hz, double sampleRate, double lowHz, double highHz) noexcept
{
    const double lo = std::max (200.0, lowHz), hi = std::max (lo * 1.2, highHz);
    const std::complex<double> z1 = std::polar (1.0, -2.0 * kPi * std::min (hz, 0.5 * sampleRate) / sampleRate), z2 = z1 * z1;

    auto section = [&] (double b0, double b1, double b2, double a0, double a1, double a2)
    {
        return (b0 + b1 * z1 + b2 * z2) / (a0 + a1 * z1 + a2 * z2);
    };
    // High-pass at lo, low-pass at hi, each with a quality of 0.7071.
    const double wh = 2.0 * kPi * std::min (lo, 0.45 * sampleRate) / sampleRate, ch = std::cos (wh), ah = std::sin (wh) / std::sqrt (2.0);
    const double wl = 2.0 * kPi * std::min (hi, 0.45 * sampleRate) / sampleRate, cl = std::cos (wl), al = std::sin (wl) / (2.0 * std::sqrt (0.5));
    return section ((1.0 + ch) * 0.5, -(1.0 + ch), (1.0 + ch) * 0.5, 1.0 + ah, -2.0 * ch, 1.0 - ah)
         * section ((1.0 - cl) * 0.5, 1.0 - cl, (1.0 - cl) * 0.5, 1.0 + al, -2.0 * cl, 1.0 - al);
}

/** Snap's gain in dB (0 or below) where its band passes `band`, for a cut of `cutDb` at the middle. */
inline double snapDb (std::complex<double> band, double cutDb) noexcept
{
    const double a = 1.0 - std::exp (-cutDb * (std::log (10.0) / 20.0));
    return 20.0 * std::log10 (std::max (1.0e-6, std::abs (1.0 - a * band)));
}

} // namespace dehonk::response
