#include "InputSpectrum.h"

#include <algorithm>
#include <cmath>

namespace dehonk::scene
{

namespace
{
    constexpr double pi = 3.14159265358979323846;
    constexpr double halfBandOctaves = 1.0 / 12.0;      // a sixth of an octave in all
    constexpr double minBandBins = 1.6;                 // never narrower than the window's own main lobe
    constexpr double crossLowHz = 250.0, crossHighHz = 500.0;
}

float InputSpectrum::pointHz (int point) noexcept
{
    return lowHz * std::pow (highHz / lowHz, (float) point / (float) (numPoints - 1));
}

void InputSpectrum::Transform::prepare (int newSize)
{
    size = newSize;
    window.resize ((size_t) size);
    double total = 0.0;
    for (int i = 0; i < size; ++i)
    {
        window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2.0 * pi * (double) i / (double) size));
        total += window[(size_t) i];
    }
    // A full-scale sine comes out as 1 when the bins of its main lobe are added up: the square
    // of the window's sum over two, and the window's own width of a bin and a half.
    norm = 4.0 / (total * total) / 1.5;

    int bits = 0;
    while ((1 << bits) < size)
        ++bits;
    swap.resize ((size_t) size);
    for (int i = 0; i < size; ++i)
    {
        int r = 0;
        for (int b = 0; b < bits; ++b)
            r |= ((i >> b) & 1) << (bits - 1 - b);
        swap[(size_t) i] = r;
    }
    twiddle.resize ((size_t) size / 2);
    for (int i = 0; i < size / 2; ++i)
        twiddle[(size_t) i] = std::polar (1.0f, (float) (-2.0 * pi * (double) i / (double) size));
    work.resize ((size_t) size);
    sum.assign ((size_t) size / 2 + 2, 0.0);
}

void InputSpectrum::Transform::run (const float* samples)
{
    for (int i = 0; i < size; ++i)
        work[(size_t) swap[(size_t) i]] = { samples[i] * window[(size_t) i], 0.0f };

    for (int half = 1; half < size; half *= 2)
    {
        const int step = size / (2 * half);
        for (int start = 0; start < size; start += 2 * half)
            for (int k = 0; k < half; ++k)
            {
                const auto a = work[(size_t) (start + k)];
                const auto t = work[(size_t) (start + k + half)] * twiddle[(size_t) (k * step)];
                work[(size_t) (start + k)] = a + t;
                work[(size_t) (start + k + half)] = a - t;
            }
    }

    // sum[k + 1] - sum[k] is bin k's power, taken to lie between k - 1/2 and k + 1/2.
    sum[0] = 0.0;
    for (int k = 0; k <= size / 2; ++k)
        sum[(size_t) k + 1] = sum[(size_t) k] + (double) std::norm (work[(size_t) k]) * norm;
}

double InputSpectrum::Transform::power (double fromBin, double toBin) const noexcept
{
    // The power between two places along the bins, a bin's power spread evenly over its width.
    const auto upTo = [this] (double bin)
    {
        const double x = std::clamp (bin + 0.5, 0.0, (double) (size / 2 + 1));
        const int i = std::min ((int) x, size / 2);
        return sum[(size_t) i] + (x - (double) i) * (sum[(size_t) i + 1] - sum[(size_t) i]);
    };
    return std::max (0.0, upTo (toBin) - upTo (fromBin));
}

void InputSpectrum::prepare (double sampleRate)
{
    fs = sampleRate;
    // About 170 ms and 43 ms, whatever the rate.
    int size = 8192;
    while ((double) size < 0.15 * sampleRate && size < 32768)
        size *= 2;
    longSize = size;
    longOne.prepare (size);
    shortOne.prepare (size / 4);
}

void InputSpectrum::analyse (const float* samples, float* dbPerPoint)
{
    if (longSize <= 0)
        return;
    longOne.run (samples);
    shortOne.run (samples + (longSize - shortOne.size));

    const double edge = std::pow (2.0, halfBandOctaves);
    const auto bandPower = [&] (const Transform& t, double hz)
    {
        const double perBin = fs / (double) t.size;
        double lo = hz / edge / perBin, hi = hz * edge / perBin;
        if (hi - lo < minBandBins)
        {
            const double mid = 0.5 * (lo + hi);
            lo = mid - 0.5 * minBandBins;
            hi = mid + 0.5 * minBandBins;
        }
        if (lo < 0.5)       // keep clear of the bin at 0 Hz
        {
            hi += 0.5 - lo;
            lo = 0.5;
        }
        return t.power (lo, hi);
    };

    for (int p = 0; p < numPoints; ++p)
    {
        const double hz = std::min ((double) pointHz (p), 0.49 * fs);
        const double mix = std::clamp (std::log (hz / crossLowHz) / std::log (crossHighHz / crossLowHz), 0.0, 1.0);
        double power = 0.0;
        if (mix < 1.0)
            power += (1.0 - mix) * bandPower (longOne, hz);
        if (mix > 0.0)
            power += mix * bandPower (shortOne, hz);
        dbPerPoint[p] = (float) (10.0 * std::log10 (power + 1.0e-14));
    }
}

} // namespace dehonk::scene
