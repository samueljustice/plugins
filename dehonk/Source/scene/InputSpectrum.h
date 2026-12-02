// The spectrum of the mix going in, for the graph: 20 Hz to 20 kHz in sixth-octave bands at
// points spaced evenly along a logarithmic axis. For the picture only, and worked out on the
// message thread from the newest stretch of the input (see DeHonkAudioProcessor::readInputTail).
//
// Two transforms are taken of the same stretch: a long one, which is fine enough for the low end,
// and a short one of its newest quarter, which follows the top end quickly. Each point takes its
// band's power from the long one below about 250 Hz, from the short one above about 500 Hz, and
// from both in between.
#pragma once

#include <complex>
#include <vector>

namespace dehonk::scene
{

class InputSpectrum
{
public:
    static constexpr int numPoints = 241;                   // 24 to the octave, both ends included
    static constexpr float lowHz = 20.0f, highHz = 20000.0f;

    static float pointHz (int point) noexcept;

    /** Sets the transforms up for a sample rate. Allocates. */
    void prepare (double sampleRate);
    double preparedFor() const noexcept { return fs; }

    /** How many of the newest samples analyse() wants. */
    int samplesNeeded() const noexcept { return longSize; }

    /** The level at each point, in dB, where a full-scale sine reads 0. `samples` are the newest
        samplesNeeded() samples, oldest first. */
    void analyse (const float* samples, float* dbPerPoint);

private:
    struct Transform
    {
        int size = 0;
        std::vector<float> window;
        std::vector<int> swap;                  // bit-reversed order
        std::vector<std::complex<float>> twiddle, work;
        std::vector<double> sum;                // sum[k]: the power in the bins below k - 1/2
        double norm = 1.0;
        void prepare (int size);
        void run (const float* samples);
        double power (double fromBin, double toBin) const noexcept;
    };

    Transform longOne, shortOne;
    double fs = 0.0;
    int longSize = 0;
};

} // namespace dehonk::scene
