// What reaches the output where a cut is being made, for the graph. The bells are in series, so
// their responses multiply; Snap's follows them; and Mix adds the untreated sound back, in time
// with the treated. For pictures only: nothing in here is used by the processing.
#pragma once

#include <algorithm>
#include <cmath>

namespace dehonk::scene::output
{

struct Response { float re = 1.0f, im = 0.0f; };

inline Response operator* (Response a, Response b) noexcept
{
    return { a.re * b.re - a.im * b.im, a.re * b.im + a.im * b.re };
}

/** One bell at a frequency `ratio` times its centre's (both as the bells see them: see
    response::warped), with quality `q` and `a` = 10^(-cut / 40):
    (s^2 + s a / q + 1) / (s^2 + s / (q a) + 1) at s = j ratio. */
inline Response bell (double ratio, double a, double q) noexcept
{
    const double d = 1.0 - ratio * ratio, top = ratio * a / q, bottom = ratio / (q * a);
    const double inv = 1.0 / (d * d + bottom * bottom);
    return { (float) ((d * d + top * bottom) * inv), (float) (d * (top - bottom) * inv) };
}

/** Snap, which takes its band out by subtraction: 1 - amount * B, where B is what its two filters
    pass (response::snapBand) and amount = 1 - 10^(-cut / 20). */
inline Response snap (float bandRe, float bandIm, float amount) noexcept
{
    return { 1.0f - amount * bandRe, -amount * bandIm };
}

/** How far down the output is, in dB (0 or more), where the treated sound is `h` times the
    untreated and Mix is `mix` (0 to 1): the size of 1 - mix + mix * h. */
inline float reductionDb (Response h, float mix) noexcept
{
    const float re = 1.0f - mix + mix * h.re, im = mix * h.im;
    return std::max (0.0f, -10.0f * std::log10 (std::max (1.0e-9f, re * re + im * im)));
}

} // namespace dehonk::scene::output
