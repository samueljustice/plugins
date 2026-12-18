// Fr2Limiter.h: a model of the input limiter and converter of a Fostex FR-2 field recorder.
//
// Plain C++17, no JUCE, header only. One engine for every toy that wants this limiter.
// Every figure here was measured from a real unit (gear-captures/limiters/fostex-fr2, runs R01 to R15):
//   signal path:  input gain (line or mic, TRIM, LEVEL) -> input coupling -> 100 Hz high-pass -> uneven input stage
//                 -> limiter -> converter clip -> output coupling
//   detector:     the louder of the two channels, peak, both polarities
//   static curve: nothing until the threshold, then about 0.82 dB of reduction per dB, hard knee, bending over to a
//                 maximum of about 14 dB of reduction. The figures in use are the fitted ones in Fr2Fit.inc.
//   release:      with the sound gone, a straight line in dB (about 138 dB a second from any depth), no hold. While the
//                 sound is still close to the level the limiter is holding for, it holds: see releaseKnee.
//   converter:    clips hard at full scale, band-limited, so it is done here at eight times the rate (driven
//                 flat-out, the stray tones this leaves are at about the level of the unit's own)
//   output:       what is heard from the unit's phono sockets has been through its output coupling, which leans
//                 the flat tops of a clipped wave over (39 degrees of lead at 20 Hz, 4.5 dB down at 5 Hz; measured
//                 18 Dec from tones played through the unit). Six first-order high-passes at 2.23 Hz give that:
//                 inputCouplingOrder of them at the input, ahead of the limiter, and outputPoles after the converter.
//                 outputStage turns off only the ones after the converter.
// The time constants and curve constants are in Fr2Fit below; tools/fit_limiter.py writes them.
//
// Use: prepare(sampleRate), set the public settings whenever they change, process(left, right, n).
// Latency is latencySamples() and never changes.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace fr2 {

// The fitted constants. mode 0: two followers side by side; 1: the second follows the first; 2: the detector
// reads the signal after the gain element. 3: an averaging detector. 4: two stores in volts that drain back into the signal.
struct Fit {
    int   mode        = 0;
    float thresholdDb = -1.75f;  // dBFS at the converter
    float slope       = 0.82f;   // dB of reduction per dB over (mode 2: loop gain)
    float maxDb       = 14.0f;   // the reduction it bends over to
    float bend        = 6.0f;    // how sharply it bends (higher is sharper)
    float attack1     = 0.003f;  // seconds
    float attack2     = 0.025f;  // seconds
    float fastShare   = 0.5f;    // share of the reduction carried by the fast follower
    float releaseDbPerSec = 134.0f;   // placeholder: FIT below overrides every field
};
#include "Fr2Fit.inc"

// Gain of the front end in dB, measured. LEVEL 7, TRIM at noon, MIC is 0 dB here: at those settings a full-scale
// signal coming in is a full-scale signal at the converter.
inline float levelDb(float level0to10) {           // LEVEL 4, 7 and 10 were measured: -8.8, 0, +9.9 dB
    const float l = std::clamp(level0to10, 0.0f, 10.0f);
    if (l >= 7.0f) return (l - 7.0f) * (9.9f / 3.0f);
    if (l >= 1.0f) return (l - 7.0f) * (8.83f / 3.0f);
    if (l <= 0.001f) return -120.0f;
    return -17.66f + 40.0f * std::log10(l);        // below 1 it fades to silence (not measured)
}
inline float trimDb(float trim0to1, bool mic) {    // mic: min -8.0, noon 0, max +26 (34 dB in all); line: noon -30.4, max -5.3
    const float t = std::clamp(trim0to1, 0.0f, 1.0f);
    if (mic) return t < 0.5f ? -8.0f + 16.0f * t : 52.0f * (t - 0.5f);
    return -30.4f + (t < 0.5f ? -8.0f + 16.0f * t : 50.2f * (t - 0.5f));   // line below noon not measured: taken as on mic
}

class Limiter {
public:
    // Settings. Plain values; set them from the audio thread before process(), or from anywhere if a torn
    // read for one block does not matter.
    float inputGainDb[2] = { 0.0f, 0.0f };  // front-end gain for each channel (use levelDb + trimDb)
    bool  highPass[2]    = { false, false };
    bool  limiterOn      = true;
    bool  linked         = true;            // the unit is always linked; false gives each channel its own detector
    float attackScale    = 1.0f;            // 1 = as the unit
    float releaseScale   = 1.0f;            // 1 = as the unit
    bool  converterClip  = true;
    // Not the unit: de-crackle. A hard clip is a limiter that lets go at once, and the crackle is that letting go:
    // every ripple on a wave that is over the top chops between the ceiling and just under it. With de-crackle the
    // clip holds its gain down for a moment instead (it looks a third of a millisecond ahead, so it is down in
    // time and nothing passes the ceiling), then lets go smoothly. The wave keeps its squashed shape and its
    // weight, the ripple rides through whole instead of being chopped, and nothing is filtered.
    // Under 0 is off; 0 to 10 is how long it holds on: 0 is all but a plain clip, 10 holds for some milliseconds.
    float cornerRound    = -1.0f;
    // Starved supply, 0 (fresh batteries, the unit as measured) to 1. NOT measured: the real unit holds its supplies
    // steady until it switches off. This is what its analogue side would do if it did not: the stage ahead of the
    // converter runs out of room early and unevenly, loud hits pull the supply down and it creeps back, and the
    // limiter's control side gets slow. (A dead band that made quiet tails spit was tried and left out.)
    float starve         = 0.0f;
    bool  outputStage    = true;            // the phono output's coupling, after the converter
    float* clipOut[2]    = { nullptr, nullptr };   // if set: filled with how much of that output sample the converter spent clipping, 0 to 1

    // Meters, written once a block.
    std::atomic<float> reductionDb { 0.0f };          // deepest reduction in the block, dB (positive)
    std::atomic<float> peakIn[2]  { {0.0f}, {0.0f} }; // peak at the limiter's detector, linear (1 = converter full scale)
    std::atomic<float> peakOut[2] { {0.0f}, {0.0f} }; // peak after the converter, linear
    std::atomic<bool>  clipped[2] { {false}, {false} };

    static constexpr int OS = 8, TAPS = 257, HALF = (TAPS - 1) / 2;
    static constexpr int CR = 256, CRN = 512;                 // the corner stage's delay at the high rate, and its ring
    static int latencySamples() { return (2 * HALF + CR) / OS; }   // 64

    void prepare(double sampleRate) {
        sr = sampleRate; osr = sampleRate * OS;
        // low-pass for going up and coming down: windowed sinc, cut at 0.45 of the base rate's Nyquist band edge
        const double fc = 0.5 / OS * 0.94;
        double sum = 0.0;
        for (int i = 0; i < TAPS; ++i) {
            const double m = i - HALF, x = 2.0 * M_PI * fc * m;
            const double s = m == 0.0 ? 2.0 * fc : std::sin(x) / (M_PI * m);
            const double a = 2.0 * M_PI * i / (TAPS - 1);
            const double w = 0.35875 - 0.48829 * std::cos(a) + 0.14128 * std::cos(2 * a) - 0.01168 * std::cos(3 * a);
            fir[i] = (float)(s * w); sum += s * w;
        }
        for (auto& v : fir) v = (float)(v / sum);
        // high-pass: 12 dB per octave, 3.3 dB down at 100 Hz as measured (Butterworth at 103 Hz), at the base rate
        const double w0 = 2.0 * M_PI * 103.0 / sr, cs = std::cos(w0), al = std::sin(w0) / (2.0 * 0.70710678);
        const double a0 = 1.0 + al;
        ocSr = sr; oc = (float) std::exp(-2.0 * M_PI * outputHz / sr);
        hb0 = (1.0 + cs) / 2.0 / a0; hb1 = -(1.0 + cs) / a0; hb2 = hb0;
        ha1 = -2.0 * cs / a0; ha2 = (1.0 - al) / a0;
        reset();
    }
    void reset() {
        for (int c = 0; c < 2; ++c) {
            upHist[c].fill(0.0f); dnHist[c].fill(0.0f); upPos[c] = dnPos[c] = 0;
            z1[c] = z2[c] = 0.0; c1[c] = c2[c] = cOut[c] = 0.0f; gainSm[c] = 0.0f; gainInit = false; flagHist[c].fill(0.0f);
            for (int k = 0; k < 8; ++k) { ox[c][k] = oy[c][k] = 0.0f; icX[c][k] = icY[c][k] = 0.0; }
            crV[c].fill(0.0f); crH[c].fill(1.0f); crG[c].fill(1.0f); qN[c] = qHead[c] = 0; crHold[c] = 1.0f;
            leanEnv[c] = leanFrac[c] = 0.0f; sag[c] = 0.0f; detS[c] = 0.0f; detExtra[c] = 0.0f; for (int k = 0; k < 8; ++k) dtX[c][k] = dtY[c][k] = 0.0; env3[c] = env3s[c] = 0.0f; relWait1[c] = relWait2[c] = 0;   // these were left holding the last sound
        }
        crPos = 0; crCount = 0; flagPos = 0;
    }

    // NOT YET REVIEWED BY EAR (18 Dec, uncommitted). On (1) since it scored closer to the unit. The unit's clip is even up to about 12 dB past full scale, then leans to one side:
    // second harmonic -33 dB at 15 dB past, rising to -25 dB at 36 dB past (stepped-tone recording, 17 Dec, limiter on and off alike).
    // 1 = as measured. Done as an offset in the input stage, ahead of the limiter's gain, in proportion to how hard that stage is being driven
    // (with the limiter on the unit leans at the same input levels as with it off, so it is not at the converter).
    float detDecayMs = 0.0f; float detS[2] = { 0, 0 };   // UNDER TEST, off (0): the detector's own smoothing, a peak that falls back with this time constant
    float env3[2] = { 0, 0 }, env3s[2] = { 0, 0 };
    float relHoldMs = 0.0f; int relWait1[2] = { 0, 0 }, relWait2[2] = { 0, 0 };   // UNDER TEST, off (0): each follower waits this long after it last rose before it starts to let go
    // How the limiter lets go (mode 4, measured 18 Dec from the 17 Dec recording; NOT YET REVIEWED BY EAR). After a held tone stops the unit
    // comes back in a straight line at about 138 dB a second from any depth (132 to 141 over eight cases). But while a low thump is still
    // dying away it holds at each swing's crest and lets go only between them, and so comes back at about 80 dB a second: no one rate does
    // both. A detector whose stores drain back into the signal does. releaseKnee is how near the store the sound has to be to hold it:
    // 1 would be in proportion; the fit wants 2 (1.99 when left free), and at 2 the tones and the thumps agree on one rate, 145 dB a second.
    float releaseKnee = 2.0f;
    // Where the detector takes its feed. After a burst that sat on a step, the unit's limiter dips again 200 ms later (3.5 dB) and is not back
    // until 325 ms, with nothing but a quiet tone playing: the slow swing the step leaves behind is holding it, and that swing is bigger and
    // longer at the detector than in the sound that comes out. The detector reading the input through four low cuts at 0.83 Hz of its own
    // follows that trace to 0.2 dB (through the sound path's three at 2.23 Hz: 1.3 dB, and back by 122 ms). 0 Hz: the detector reads the sound
    // path, as it did before. Not applied when the 100 Hz high-pass is on (where that filter sits against the detector is not measured).
    float detectorHz = 0.826f; int detectorOrder = 4;
    double dtX[2][8] = {}, dtY[2][8] = {}; float detExtra[2] = { 0, 0 };
    Fit fit = FIT;   // the limiter's fitted constants; the fitting tool sets these to try others
    float clipLean = 1.0f;
    int outputPoles = 3;   // how many of the low cuts sit after the converter; the other inputCouplingOrder sit at the input, ahead of the limiter
    // NOT YET REVIEWED BY EAR (18 Dec, uncommitted). One of the three 5.2 Hz high-passes moved from after the converter to here: same response
    // for sound that does not clip, but hot-channel bursts 7 -> 15.5 dB, noise 18 -> 21, thumps 19.5 -> 23.4, and clipped peaks nearer the unit's.
    // The unit's input does not pass DC: a burst riding on a step comes out of the unit with the step
    // gone and a slow swing after it, where the model clipped the whole lot. A high-pass at the input, ahead of the limiter. order 1 or 2.
    // The low end, measured on 18 Dec 2026 from the unit playing thirteen tones from 5 Hz to 1 kHz (level and phase, limiter
    // on, TRIM centred, both channels the same): six first-order high-passes at 2.23 Hz fit it within 1.3%. Three at
    // 5.2 Hz, as this was before, cut twice as deep (9.5 dB at 5 Hz against the unit's 4.5) and missed by 9%.
    // Three before the limiter and three after the converter is the split the 17 Dec recording wants: against it the hot
    // channel's error fell 7 dB on noise and bursts and 3 dB on thumps, with nothing else worse.
    // Known and not modelled: with the limiter off the unit has about one filter fewer, and with TRIM full up they sit
    // near 2.7 Hz.
    float inputCouplingHz[2] = { 2.23f, 2.23f }; int inputCouplingOrder = 3;
    double icX[2][8] = {}, icY[2][8] = {};
    float outputHz = 2.23f;   // the corner of the low cuts after the converter
    float leanEnv[2] = { 0, 0 }, leanFrac[2] = { 0, 0 };

    // In place. left and right must be different buffers (for mono, copy the channel first).
    void process(float* left, float* right, int n) {
        const Fit& f = fit;
        const float thrLin = std::pow(10.0f, f.thresholdDb / 20.0f);
        const float bend = std::min(f.bend, 24.0f);   // above this it is a hard corner and the powers overflow
        const float sv = std::clamp(starve, 0.0f, 1.0f), lazy = 1.0f + 5.0f * sv;
        const float k1 = 1.0f - std::exp(-1.0f / (float)(std::max(1e-5f, f.attack1 * attackScale * lazy) * osr));
        const float k2 = 1.0f - std::exp(-1.0f / (float)(std::max(1e-5f, f.attack2 * attackScale * lazy) * osr));
        const float rel = f.releaseDbPerSec * releaseScale / (1.0f + 2.0f * sv) / (float)osr;
        const float detK = detDecayMs > 0.0f ? std::exp(-1.0f / (detDecayMs * 0.001f * (float) osr)) : 0.0f;
        const float k3r = 1.0f - std::exp(-1.0f / (float) (std::max(1e-5f, f.slope * 8.6858896f / std::max(1.0f, f.releaseDbPerSec * releaseScale)) * osr));   // mode 3: the fall time that gives this many dB a second
        const int holdN = (int) (relHoldMs * 0.001f * (float) osr);
        const float topLin = thrLin * std::pow(10.0f, f.maxDb / (20.0f * std::max(0.05f, f.slope)));   // mode 4: the level at which the detector's feed stops rising
        const float k4r = 1.0f - std::exp(-1.0f / (float) (std::max(1e-5f, f.slope * 8.6858896f * (1.0f + 2.0f * sv) / std::max(1.0f, f.releaseDbPerSec * releaseScale)) * osr));   // mode 4: the drain that gives this many dB a second
        const float leanUp = 1.0f - std::exp(-1.0f / (float) (0.0005 * osr)), leanDn = 1.0f - std::exp(-1.0f / (float) (0.060 * osr));
        const float sagUp = 1.0f - std::exp(-1.0f / (float) (0.004 * osr)), sagDown = 1.0f - std::exp(-1.0f / (float) (0.28 * osr));
        const float target[2] = { std::pow(10.0f, inputGainDb[0] / 20.0f), std::pow(10.0f, inputGainDb[1] / 20.0f) };
        if (!gainInit) { gainSm[0] = target[0]; gainSm[1] = target[1]; gainInit = true; }
        const float gs = 1.0f - std::exp(-1.0f / (0.005f * (float)sr));   // 5 ms glide on the knobs, no zipper
        float* io[2] = { left, right };
        const float amt = std::clamp(cornerRound, 0.0f, 10.0f);
        const int L = cornerRound < 0.0f ? 1 : 8 + (int) std::lround(12.0f * amt);                    // look-ahead and smoothing, 8..128 high-rate samples
        const float relK = 1.0f - std::exp(-1.0f / (float) (0.0001 * std::pow(40.0, amt / 10.0) * osr));   // letting go: 0.1 ms .. 4 ms
        double gs2[2];   // the smoothing's running sum, taken afresh each block so it cannot drift
        for (int c = 0; c < 2; ++c) { gs2[c] = 0.0; for (int k = 1; k <= L; ++k) gs2[c] += crH[c][(crPos - k) & (CRN - 1)]; }
        const double dtR = std::exp(-6.283185307179586 * (double) std::max(detectorHz, 0.0f) / sr);
        const double icR[2] = { std::exp(-6.283185307179586 * inputCouplingHz[0] / sr), std::exp(-6.283185307179586 * inputCouplingHz[1] / sr) };
        float maxRed = 0.0f, pin[2] = { 0, 0 }, pout[2] = { 0, 0 }; bool clip[2] = { false, false };
        for (int i = 0; i < n; ++i) {
            float in[2];
            for (int c = 0; c < 2; ++c) {
                gainSm[c] += (target[c] - gainSm[c]) * gs;
                float x = io[c][i] * gainSm[c];
                const float xRaw = x;
                if (inputCouplingHz[c] > 0.0f) {
                    const double r = icR[c];
                    double y1 = x; const int nIn = std::min(inputCouplingOrder, 8);
                    for (int k = 0; k < nIn; ++k) { double y = r * (icY[c][k] + y1 - icX[c][k]); if (std::fabs(y) < 1e-30) y = 0.0; icX[c][k] = y1; icY[c][k] = y; y1 = y; }
                    x = (float) y1;
                }
                if (detectorHz > 0.0f && !highPass[c]) {   // what the detector sees over and above the sound: a slow swing only, so it is added at the high rate as it is
                    double y1 = xRaw; const int nD = std::clamp(detectorOrder, 0, 8);
                    for (int k = 0; k < nD; ++k) { double y = dtR * (dtY[c][k] + y1 - dtX[c][k]); if (std::fabs(y) < 1e-30) y = 0.0; dtX[c][k] = y1; dtY[c][k] = y; y1 = y; }
                    detExtra[c] = (float) (y1 - (double) x);
                } else detExtra[c] = 0.0f;
                // the filter always runs so switching it is click-free enough; its output is only used when on
                double y = hb0 * (double) x + z1[c]; if (std::fabs(y) < 1e-30) y = 0.0; z1[c] = hb1 * (double) x - ha1 * y + z2[c]; z2[c] = hb2 * (double) x - ha2 * y;
                in[c] = highPass[c] ? (float) y : x;
                // up: push one sample, read OS phases
                upHist[c][upPos[c]] = in[c]; upPos[c] = (upPos[c] + 1) % UPLEN;
            }
            float up[2][OS];
            for (int c = 0; c < 2; ++c)
                for (int p = 0; p < OS; ++p) {
                    float acc = 0.0f; int idx = upPos[c] - 1; if (idx < 0) idx += UPLEN;
                    for (int t = p; t < TAPS; t += OS) { acc += fir[t] * upHist[c][idx]; if (--idx < 0) idx += UPLEN; }
                    up[c][p] = acc * OS;
                }
            int hit[2] = { 0, 0 };
            for (int p = 0; p < OS; ++p) {
                const float aL = std::fabs(up[0][p]), aR = std::fabs(up[1][p]);
                pin[0] = std::max(pin[0], aL); pin[1] = std::max(pin[1], aR);
                const float dL = std::fabs(up[0][p] + detExtra[0]), dR = std::fabs(up[1][p] + detExtra[1]);
                float det[2] = { linked ? std::max(dL, dR) : dL, linked ? std::max(dL, dR) : dR };
                const int nd = linked ? 1 : 2;
                for (int d = 0; d < nd; ++d) {
                    if (f.mode == 3) {   // UNDER TEST: an averaging detector. The rectified signal is smoothed in volts (its own rise and fall times,
                        // then one more small smoothing), and the curve reads that level. A fall that is exponential in volts is a
                        // straight line in dB, and a rise in volts is quicker in dB for a bigger jump: both as measured on the unit.
                        env3[d] += (det[d] - env3[d]) * (det[d] > env3[d] ? k1 : k3r);
                        env3s[d] += (env3[d] - env3s[d]) * k2;
                        float t3 = 0.0f;
                        if (limiterOn && env3s[d] > thrLin) { const float o = (20.0f * std::log10(env3s[d]) - f.thresholdDb) * f.slope; t3 = o * std::pow(1.0f + std::pow(o / f.maxDb, bend), -1.0f / bend); }
                        c1[d] = c2[d] = cOut[d] = t3;
                        continue;
                    }
                    if (f.mode == 4) {   // the detector's two stores hold volts, not dB. Each is charged by the rectified signal through its
                        // own resistor (attack1, attack2) and drains back INTO the signal through another (the release), so it holds at the crests of
                        // a sound that is dying slowly and lets go at full speed only once the sound has gone: a straight line in dB, releaseDbPerSec.
                        // The feed to the stores cannot go above topLin, which is what stops the reduction at maxDb: at the top the unit creeps up
                        // (13.2 dB at 18 dB over full scale, 14.06 at 45 over) as a clipped wave grows squarer and holds the stores nearer the ceiling.
                        const float v = det[d] > 0.3f * topLin ? det[d] * std::pow(1.0f + std::pow(det[d] / topLin, bend), -1.0f / bend) : det[d];   // bend: how squarely the feed stops
                        // letting go: the whole drain when the sound is well under what the store holds, none when it is level with it; releaseKnee
                        // is how sharply the one turns into the other (1: in proportion; higher: only a sound close to the store holds it up)
                        const auto drain = [&](float e) { const float q = v / e; return e * k4r * (1.0f - (releaseKnee == 1.0f ? q : releaseKnee == 2.0f ? q * q : std::pow(q, releaseKnee))); };
                        if (v > env3[d])  env3[d]  += (v - env3[d])  * k1; else if (env3[d]  > 1e-20f) env3[d]  -= drain(env3[d]);  else env3[d]  = 0.0f;
                        if (v > env3s[d]) env3s[d] += (v - env3s[d]) * k2; else if (env3s[d] > 1e-20f) env3s[d] -= drain(env3s[d]); else env3s[d] = 0.0f;
                        c1[d] = limiterOn && env3[d]  > thrLin ? (20.0f * std::log10(env3[d])  - f.thresholdDb) * f.slope : 0.0f;
                        c2[d] = limiterOn && env3s[d] > thrLin ? (20.0f * std::log10(env3s[d]) - f.thresholdDb) * f.slope : 0.0f;
                        cOut[d] = f.fastShare * c1[d] + (1.0f - f.fastShare) * c2[d];
                        continue;
                    }
                    float tg = 0.0f;
                    if (detDecayMs > 0.0f) { detS[d] = std::max(det[d], detS[d] * detK); det[d] = detS[d]; }
                    if (limiterOn) {
                        const float lev = f.mode == 2 ? det[d] * std::pow(10.0f, -cOut[d] / 20.0f) : det[d];
                        if (lev > thrLin) {
                            const float o = (20.0f * std::log10(lev) - f.thresholdDb) * f.slope;
                            tg = o * std::pow(1.0f + std::pow(o / f.maxDb, bend), -1.0f / bend);   // o, bending over to maxDb
                        }
                    }
                    if (tg > c1[d]) { c1[d] += (tg - c1[d]) * k1; relWait1[d] = holdN; } else if (relWait1[d] > 0) --relWait1[d]; else c1[d] = std::max(c1[d] - rel, 0.0f);
                    const float src = f.mode == 1 ? c1[d] : tg;
                    if (src > c2[d]) { c2[d] += (src - c2[d]) * k2; relWait2[d] = holdN; } else if (relWait2[d] > 0) --relWait2[d]; else c2[d] = std::max(c2[d] - rel, 0.0f);
                    cOut[d] = f.fastShare * c1[d] + (1.0f - f.fastShare) * c2[d];
                }
                if (linked) cOut[1] = cOut[0];
                for (int c = 0; c < 2; ++c) {
                    maxRed = std::max(maxRed, cOut[c]);
                    float u = up[c][p];
                    if (clipLean > 0.0f && converterClip) {   // the input stage, overloaded: it leans, by how hard it is hit, ahead of the limiter's gain
                        const float a2 = std::fabs(u);
                        leanEnv[c] += (a2 - leanEnv[c]) * (a2 > leanEnv[c] ? leanUp : leanDn); if (leanEnv[c] < 1e-20f) leanEnv[c] = 0.0f;
                        if (p == 0) {
                            const float over = 20.0f * std::log10(std::max(leanEnv[c], 1e-6f));
                            leanFrac[c] = over <= 12.0f ? 0.0f : over < 15.0f ? 0.022f * (over - 12.0f) / 3.0f : std::min(0.022f + 0.0016f * (over - 15.0f), 0.060f);
                        }
                        u += clipLean * leanFrac[c] * leanEnv[c];
                    }
                    float v = cOut[c] > 1e-4f ? u * std::exp(-0.115129255f * cOut[c]) : u;
                    if (sv > 0.0f) {   // the starved analogue stage ahead of the converter
                        const float a = std::min(std::fabs(v), 2.0f);
                        sag[c] += (a - sag[c]) * (a > sag[c] ? sagUp : sagDown); if (sag[c] < 1e-20f) sag[c] = 0.0f;                       // the supply, pulled down by what it has to deliver
                        const float top = 1.0f - sv * (0.30f + 0.30f * std::min(sag[c], 1.0f));        // room left above
                        const float bot = top * (1.0f - 0.30f * sv);                                   // less of it below: lopsided
                        const float w = v;
                        v = w >= 0.0f ? top * std::tanh(w / top) : bot * std::tanh(w / bot);           // a rail, so it bends before it stops
                    }
                    {   // the converter's clip, with de-crackle if it is on. The sound is late by CR samples here either way.
                        const int P = crPos, M = CRN - 1; const float av = std::fabs(v);
                        if (converterClip && av > 1.0f) { clip[c] = true; ++hit[c]; }
                        crV[c][P] = v; const float dry = crV[c][(P - CR) & M];
                        if (cornerRound >= 0.0f && converterClip) {
                            const float need = av > 1.0f ? 1.0f / av : 1.0f;   // the gain that just keeps this sample at the ceiling
                            // the lowest need over the last L samples (a queue of candidates, lowest at the front)
                            while (qN[c] > 0 && qVal[c][(qHead[c] + qN[c] - 1) & M] >= need) --qN[c];
                            qVal[c][(qHead[c] + qN[c]) & M] = need; qAt[c][(qHead[c] + qN[c]) & M] = crCount; ++qN[c];
                            while (crCount - qAt[c][qHead[c]] >= L) { qHead[c] = (qHead[c] + 1) & M; --qN[c]; }
                            const float low = qVal[c][qHead[c]];
                            crHold[c] = std::min(low, crHold[c] + (1.0f - crHold[c]) * relK);   // down at once, back up slowly
                            gs2[c] += crHold[c] - (crPosValid(L) ? crH[c][(P - L) & M] : 0.0f); crH[c][P] = crHold[c];
                            crG[c][P] = (float) (gs2[c] / L);   // smoothed: never above what any sample in its span needs
                            v = dry * crG[c][(P - (CR - L + 1)) & M];
                        } else { crH[c][P] = 1.0f; crG[c][P] = 1.0f; crHold[c] = 1.0f; qN[c] = 0; v = dry; }
                        if (converterClip) v = std::clamp(v, -1.0f, 1.0f);
                    }
                    dnHist[c][dnPos[c]] = v; dnPos[c] = (dnPos[c] + 1) % TAPS;
                    if (p == 0) {   // come down on the first phase, so the whole delay is a whole number of samples
                        float acc = 0.0f; int idx = dnPos[c];
                        for (int t = 0; t < TAPS; ++t) { acc += fir[t] * dnHist[c][idx]; if (++idx == TAPS) idx = 0; }
                        pout[c] = std::max(pout[c], std::fabs(acc));
                        for (int k = 0; k < std::max(3, std::min(outputPoles, 8)); ++k) { float y = oc * (oy[c][k] + acc - ox[c][k]); if (std::fabs(y) < 1e-20f) y = 0.0f; ox[c][k] = acc; oy[c][k] = y; if (outputStage && k < outputPoles) acc = y; }
                        io[c][i] = acc;
                    }
                }
                crPos = (crPos + 1) & (CRN - 1); ++crCount;
            }
            for (int c = 0; c < 2; ++c) {   // the clip flag, late by the same delay as the sound
                const int rd = (flagPos + 1) % FLAGLEN; flagHist[c][flagPos] = (float) hit[c] / (float) OS;
                if (clipOut[c] != nullptr) clipOut[c][i] = flagHist[c][rd];
            }
            flagPos = (flagPos + 1) % FLAGLEN;
        }
        reductionDb.store(maxRed, std::memory_order_relaxed);
        for (int c = 0; c < 2; ++c) { peakIn[c].store(pin[c], std::memory_order_relaxed); peakOut[c].store(pout[c], std::memory_order_relaxed); clipped[c].store(clip[c], std::memory_order_relaxed); }
    }

private:
    static constexpr int UPLEN = (TAPS + OS - 1) / OS + 1;   // base-rate history the up-sampler reads
    double sr = 48000.0, osr = 192000.0;
    std::array<float, TAPS> fir {};
    std::array<float, UPLEN> upHist[2]; std::array<float, TAPS> dnHist[2]; int upPos[2] = { 0, 0 }, dnPos[2] = { 0, 0 };
    double hb0 = 1, hb1 = 0, hb2 = 0, ha1 = 0, ha2 = 0, z1[2] = { 0, 0 }, z2[2] = { 0, 0 };
    float c1[2] = { 0, 0 }, c2[2] = { 0, 0 }, cOut[2] = { 0, 0 }, gainSm[2] = { 1, 1 };
    bool gainInit = false;
    float oc = 0.999f, ox[2][8] = {}, oy[2][8] = {}; double ocSr = 48000.0;
    static bool crPosValid(int) { return true; }
    std::array<float, CRN> crV[2] {}, crH[2] {}, crG[2] {}, qVal[2] {}; std::array<long long, CRN> qAt[2] {}; int qHead[2] = { 0, 0 }, qN[2] = { 0, 0 }, crPos = 0; long long crCount = 0; float sag[2] = { 0.0f, 0.0f }; float crHold[2] = { 1.0f, 1.0f };
    static constexpr int FLAGLEN = (HALF + CR) / OS + 1;   // a ring read one behind the write is HALF / OS samples late
    std::array<float, FLAGLEN> flagHist[2] {}; int flagPos = 0;
};

}  // namespace fr2
