#pragma once
// De-crackle: takes out the spikes that hard clipping leaves, and nothing else.
//
// The sound is cut into overlapping frames. In each, a linear predictor is fitted to the frame; samples the predictor
// cannot explain (its error far outside the frame's usual spread) are marked, short runs of them are redrawn so that
// the predictor's error over the frame is as small as it can be, and long runs are left alone because a long run is
// the sound itself (a hit), not a spike. Everything not marked passes bit for bit. This is the published method that
// de-click and de-crackle tools are built on (Godsill and Rayner's least-squares autoregressive interpolation); the
// settings were found by an automatic search against what the plug-in's own clip produces, scored on spike energy
// removed with the hits and the body left as they were.
//
// Latency is latencySamples() and never changes. One instance per channel. No allocation after prepare().
#include <vector>
#include <array>
#include <cmath>
#include <algorithm>
#include <cstring>

namespace fr2 {

class DeCrackle {
public:
    static constexpr int N = 1024, H = N / 2, ORDER = 48, MAXBLOCK = 96, NEAR = 16;
    static int latencySamples() { return N; }   // 1024

    float threshold = 3.9f;   // how many spreads off the prediction counts as a spike: lower takes more
    int   passes    = 4;      // look again this many times; each finds what the last one uncovered
    int   maxRun    = 68;     // a marked run longer than this is left alone
    float maxShare  = 0.59f;  // a frame with more than this share marked is left alone
    bool  clickAnywhere = false;   // the lone-spike look covers the whole of a frame that holds a clipped sample, not only the samples beside one
    int   clickPasses = 1;      // how many times the lone-spike look runs: each removal uncovers smaller spikes that stood in a bigger one's shadow
    float clickZ    = 0.0f;   // 0 = off. A last look for the lone spike: a sample this many times further from the middle of its nine
                              // neighbours than is usual around it (and a good share of the frame's height) is bridged with a straight
                              // line. In smooth surroundings a spike stands out and is heard as a click; in rough ones it does not.
    float clickFloor = 0.15f; // ... and at least this share of the frame's peak
    bool  lineFill  = false;  // redraw each marked run as a straight line between its neighbours, not from the predictor: blunter, and what
                              // a heavy de-click does. A marked run can then be as long as maxRun allows without the cost growing.
    int   widen     = 1;      // marked samples spread this many to each side
    float dipDepth  = 0.5f;   // the dip must fall this share of the way from the top to zero
    float dipFlat   = 2.0f;   // and each top must run flat for this many times the dip's length, and two more
    int   dipMax    = 0;      // 0 = off. A dip this many samples long or shorter, between two long flat clipped tops of the
                              // same side, is a spike whatever the predictor thinks: in a wave that is mostly flat tops
                              // the predictor's error is large everywhere and a notch does not stand out from it.

    void prepare() {
        in.assign(N, 0.0f); hotIn.assign(N, 0); near.assign(N, 0); hotF.assign(N, 0); out.assign(H, 0.0f); prev.assign(H, 0.0); fade.resize(H);
        for (int i = 0; i < H; ++i) fade[(size_t) i] = 0.5 - 0.5 * std::cos(3.14159265358979323846 * (i + 0.5) / H); f.resize(N); e.resize(N); tmp.resize(N); bad.resize(N); win.resize(N);
        for (int i = 0; i < N; ++i) win[(size_t) i] = 0.5 - 0.5 * std::cos(2.0 * 3.14159265358979323846 * i / (N - 1));
        u.reserve(N); M.reserve((size_t) 400 * 400); rhs.reserve(N);
        pos = 0; fill = 0; outPos = 0;
    }
    void reset() { std::fill(prev.begin(), prev.end(), 0.0); std::fill(hotIn.begin(), hotIn.end(), 0); std::fill(in.begin(), in.end(), 0.0f); std::fill(out.begin(), out.end(), 0.0f); pos = 0; fill = 0; outPos = 0; }

    // one sample in, one out, late by latencySamples()
    // hot: this sample was clipped (or all true if that is not known). Only samples within NEAR of a clipped one can be
    // redrawn, so sound that never clipped passes bit for bit.
    float process(float x, bool on, bool hot = true) {
        in[(size_t) pos] = x; hotIn[(size_t) pos] = hot; pos = (pos + 1) % N;
        const float y = out[(size_t) outPos]; outPos = (outPos + 1) % H;
        if (++fill >= H) { fill = 0; frame(on); outPos = 0; }
        return y;
    }

private:
    std::vector<float> in, out; std::vector<double> f, e, tmp, win, M, rhs, prev, fade; std::vector<char> bad, hotIn, near, hotF; std::vector<int> u;
    int pos = 0, fill = 0, outPos = 0;

    void frame(bool on) {
        double peak = 0.0;
        for (int i = 0; i < N; ++i) { f[(size_t) i] = in[(size_t) ((pos + i) % N)]; peak = std::max(peak, std::fabs(f[(size_t) i])); }
        bool any = false;
        if (on) { for (int i = 0; i < N; ++i) hotF[(size_t) i] = hotIn[(size_t) ((pos + i) % N)];
                  int last = -N; for (int i = 0; i < N; ++i) { if (hotIn[(size_t) ((pos + i) % N)]) last = i; near[(size_t) i] = i - last <= NEAR; }
                  last = 2 * N; for (int i = N - 1; i >= 0; --i) { if (hotIn[(size_t) ((pos + i) % N)]) last = i; if (last - i <= NEAR) near[(size_t) i] = 1; any = any || near[(size_t) i]; } }
        if (on && any && peak > 1e-5) { for (int p = 0; p < passes; ++p) if (!clean()) break; if (clickZ > 0.0f) for (int p = 0; p < clickPasses; ++p) if (!lone(peak)) break; }
        // Each stretch of sound is seen by two frames, as the second half of one and the first half of the next. Their
        // answers are cross-faded, so where they redrew a spike differently there is no step at a join. Where neither
        // changed anything the two are the same number and the sound passes exactly.
        for (int i = 0; i < H; ++i) { const double a = prev[(size_t) i], b = f[(size_t) i]; out[(size_t) i] = (float) (a + fade[(size_t) i] * (b - a)); prev[(size_t) i] = f[(size_t) (H + i)]; }
    }

    static double median(std::vector<double>& v, int n) { std::nth_element(v.begin(), v.begin() + n / 2, v.begin() + n); return v[(size_t) (n / 2)]; }

    // the lone spike (see clickZ)
    bool lone(double peak) {   // false once it finds nothing
        const int W = 128;   // "around it" is this many samples each side
        for (int n = 4; n < N - 4; ++n) { double v[9]; for (int q = 0; q < 9; ++q) v[q] = f[(size_t) (n - 4 + q)]; std::nth_element(v, v + 4, v + 9); e[(size_t) n] = f[(size_t) n] - v[4]; }
        for (int n = 0; n < 4; ++n) e[(size_t) n] = e[(size_t) (N - 1 - n)] = 0.0;
        double acc = 0.0; for (int n = 0; n < N; ++n) { acc += e[(size_t) n] * e[(size_t) n]; tmp[(size_t) n] = acc; }   // running sum of squares
        bool anyBad = false;
        for (int n = 8; n < N - 8; ++n) {
            const int a = std::max(0, n - W), b = std::min(N - 1, n + W); const double loc = std::sqrt((tmp[(size_t) b] - (a > 0 ? tmp[(size_t) (a - 1)] : 0.0)) / (double) (b - a + 1)) + 1e-9;
            bad[(size_t) n] = (clickAnywhere || near[(size_t) n]) && std::fabs(e[(size_t) n]) > clickZ * loc && std::fabs(e[(size_t) n]) > clickFloor * peak; anyBad = anyBad || bad[(size_t) n];
        }
        if (!anyBad) return false;
        for (int n = 0; n < 8; ++n) bad[(size_t) n] = bad[(size_t) (N - 1 - n)] = 0;
        for (int w = 0; w < 2; ++w) { char prev = 0; for (int n = 0; n < N; ++n) { const char cur = bad[(size_t) n], next = n + 1 < N ? bad[(size_t) (n + 1)] : 0; const char wd = cur | prev | next; prev = cur; hotF[(size_t) n] = wd; } for (int n = 0; n < N; ++n) bad[(size_t) n] = hotF[(size_t) n]; }
        for (int n = 1; n < N - 1;) {
            if (!bad[(size_t) n]) { ++n; continue; }
            int m = n; while (m < N - 1 && bad[(size_t) m]) ++m;
            const double y0 = f[(size_t) (n - 1)], y1 = f[(size_t) m];
            if (m - n <= 24) for (int q = n; q < m; ++q) f[(size_t) q] = y0 + (y1 - y0) * (double) (q - n + 1) / (double) (m - n + 1);
            n = m;
        }
        return true;
    }

    // A short dip between two long flat tops: the wave leaves a clipped top at i, comes back to it at j no more than
    // dipMax samples later having fallen dipDepth of the way to zero, and the top runs flat for dipFlat times the dip's
    // length (and two more) on each side. A clipped high tone has tops no longer than its dips, so it is not taken.
    void markDips() {
        for (int i = ORDER + 8; i < N - ORDER; ++i) {
            // the top's level is the middle value of the eight samples up to here, so one sample of the converter's
            // ringing does not set it
            double v[8]; for (int q = 0; q < 8; ++q) v[q] = f[(size_t) (i - q)];
            std::nth_element(v, v + 4, v + 8); const double lvl = v[4], sg = lvl < 0.0 ? -1.0 : 1.0, top = 0.7 * sg * lvl;
            if (top <= 1e-6 || sg * f[(size_t) i] < top || sg * f[(size_t) (i + 1)] >= top) continue;
            int j = i + 1; double low = sg * f[(size_t) j];
            while (j < N - ORDER && j - i <= dipMax && sg * f[(size_t) j] < top) { low = std::min(low, sg * f[(size_t) j]); ++j; }
            if (j >= N - ORDER || j - i > dipMax + 1 || sg * f[(size_t) j] < top || low > (1.0 - dipDepth) * sg * lvl) continue;
            const int need = (int) (dipFlat * (float) (j - i - 1)) + 3; if (i - need < 0 || j + need >= N) continue;
            bool flat = true, hotL = hotF[(size_t) i] != 0, hotR = hotF[(size_t) j] != 0;
            for (int q = 1; q < need && flat; ++q) { flat = sg * f[(size_t) (i - q)] >= top && sg * f[(size_t) (j + q)] >= top; hotL = hotL || hotF[(size_t) (i - q)]; hotR = hotR || hotF[(size_t) (j + q)]; }
            if (!flat || !hotL || !hotR) continue;
            for (int q = i; q <= j; ++q) bad[(size_t) q] = 1;
            i = j;
        }
    }

    // one look at the frame; false when there was nothing to do
    bool clean() {
        // the predictor
        double r[ORDER + 1], a[ORDER + 1], c[ORDER + 1], t[ORDER + 1];
        for (int i = 0; i < N; ++i) tmp[(size_t) i] = f[(size_t) i] * win[(size_t) i];
        for (int k = 0; k <= ORDER; ++k) { double s = 0.0; for (int i = k; i < N; ++i) s += tmp[(size_t) i] * tmp[(size_t) (i - k)]; r[k] = s; }
        r[0] *= 1.0001; if (r[0] <= 0.0) return false;
        double err = r[0]; std::fill(a, a + ORDER + 1, 0.0);
        for (int i = 1; i <= ORDER; ++i) {   // Levinson
            double acc = r[i]; for (int j = 1; j < i; ++j) acc -= a[j] * r[i - j];
            const double k = acc / err; std::memcpy(t, a, sizeof a);
            a[i] = k; for (int j = 1; j < i; ++j) a[j] = t[j] - k * t[i - j];
            err *= 1.0 - k * k; if (err <= 0.0) return false;
        }
        c[0] = 1.0; for (int j = 1; j <= ORDER; ++j) c[j] = -a[j];
        // its error, and the error's usual spread
        for (int n = 0; n < N; ++n) { double s = 0.0; const int jm = std::min(n, ORDER); for (int j = 0; j <= jm; ++j) s += c[j] * f[(size_t) (n - j)]; e[(size_t) n] = s; }
        std::copy(e.begin(), e.end(), tmp.begin()); const double med = median(tmp, N);
        for (int n = 0; n < N; ++n) tmp[(size_t) n] = std::fabs(e[(size_t) n] - med);
        const double lim = threshold * (1.4826 * median(tmp, N) + 1e-9);
        // mark, widen by one each side, drop the long runs
        for (int n = 0; n < N; ++n) bad[(size_t) n] = near[(size_t) n] && std::fabs(e[(size_t) n]) > lim;
        for (int w = 0; w < widen; ++w) { char prev = 0; for (int n = 0; n < N; ++n) { const char cur = bad[(size_t) n], next = n + 1 < N ? bad[(size_t) (n + 1)] : 0; const char wd = cur | prev | next; prev = cur; tmp[(size_t) n] = wd; } for (int n = 0; n < N; ++n) bad[(size_t) n] = tmp[(size_t) n] != 0.0; }
        for (int n = 0; n < N;) { if (!bad[(size_t) n]) { ++n; continue; } int m = n; while (m < N && bad[(size_t) m]) ++m; if (m - n > maxRun) for (int q = n; q < m; ++q) bad[(size_t) q] = 0; n = m; }
        if (dipMax > 0) markDips();
        u.clear(); for (int n = ORDER; n < N - ORDER; ++n) if (bad[(size_t) n]) u.push_back(n);
        if (u.empty() || (float) u.size() > maxShare * (float) N) return false;
        if (lineFill) {
            for (size_t b0 = 0; b0 < u.size();) {
                size_t b1 = b0 + 1; while (b1 < u.size() && u[b1] == u[b1 - 1] + 1) ++b1;
                const int n0 = u[b0] - 1, n1 = u[b1 - 1] + 1; const double y0 = f[(size_t) n0], y1 = f[(size_t) n1];
                for (int n = n0 + 1; n < n1; ++n) f[(size_t) n] = y0 + (y1 - y0) * (double) (n - n0) / (double) (n1 - n0);
                b0 = b1;
            }
            return true;
        }
        // redraw. With every marked sample at least ORDER in from the frame's ends, the normal equations are the
        // predictor's own autocorrelation, so marked samples further apart than ORDER do not touch each other and
        // the frame falls into small separate problems.
        double rc[ORDER + 1];
        for (int k = 0; k <= ORDER; ++k) { double s = 0.0; for (int j = 0; j + k <= ORDER; ++j) s += c[j] * c[j + k]; rc[k] = s; }
        for (size_t b0 = 0; b0 < u.size();) {
            size_t b1 = b0 + 1; while (b1 < u.size() && b1 - b0 < MAXBLOCK && u[b1] - u[b1 - 1] <= ORDER) ++b1;   // capped so one frame can never take long; past the cap the next problem takes this one's answer as given
            const int m = (int) (b1 - b0); M.assign((size_t) m * (size_t) m, 0.0); rhs.assign((size_t) m, 0.0);
            for (int i = 0; i < m; ++i) {
                const int ui = u[b0 + (size_t) i];
                for (int j = i; j < m; ++j) { const int d = u[b0 + (size_t) j] - ui; if (d > ORDER) break; M[(size_t) i * m + j] = M[(size_t) j * m + i] = rc[d]; }
                M[(size_t) i * m + i] += 1e-9;
                double s = 0.0; for (int n = ui - ORDER; n <= ui + ORDER; ++n) if (!bad[(size_t) n] || n < u[b0] || n > u[b1 - 1]) s += rc[std::abs(n - ui)] * f[(size_t) n];
                rhs[(size_t) i] = -s;
            }
            bool ok = true;   // Cholesky, in place
            for (int i = 0; i < m && ok; ++i) {
                for (int j = 0; j <= i; ++j) { double s = M[(size_t) i * m + j]; for (int k = 0; k < j; ++k) s -= M[(size_t) i * m + k] * M[(size_t) j * m + k];
                    if (i == j) { if (s <= 0.0) { ok = false; break; } M[(size_t) i * m + i] = std::sqrt(s); } else M[(size_t) i * m + j] = s / M[(size_t) j * m + j]; }
            }
            if (ok) {
                for (int i = 0; i < m; ++i) { double s = rhs[(size_t) i]; for (int k = 0; k < i; ++k) s -= M[(size_t) i * m + k] * rhs[(size_t) k]; rhs[(size_t) i] = s / M[(size_t) i * m + i]; }
                for (int i = m - 1; i >= 0; --i) { double s = rhs[(size_t) i]; for (int k = i + 1; k < m; ++k) s -= M[(size_t) k * m + i] * rhs[(size_t) k]; rhs[(size_t) i] = s / M[(size_t) i * m + i]; }
                for (int i = 0; i < m; ++i) f[(size_t) u[b0 + (size_t) i]] = rhs[(size_t) i];
            }
            b0 = b1;
        }
        return true;
    }
};

} // namespace fr2
