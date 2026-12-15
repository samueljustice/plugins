#pragma once

#include "LearnAudio.h"
#include "LearnTypes.h"

#include <array>
#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

/**
 * Learn by sound: LEARN where the host has no usable timeline (a sound library's plug-in rack, Pro Tools' AudioSuite,
 * the standalone app).
 *
 * Everything LEARN does hangs off timeline positions. Here the SoundListener, on the audio thread, gives LearnAudio a
 * Transport on a private virtual timeline instead of the host's:
 *   - while LEARN is armed it "plays" a free virtual slot for exactly the stretch to learn (from a sound's first
 *     audible sample until it goes quiet, or one AudioSuite selection), so the existing capture and analysis learn
 *     it as a region there;
 *   - afterwards it finds where the incoming audio lies in a learned sound and reports that position, so LearnAudio
 *     follows the learned line there and checks it hop by hop as on a timeline.
 *
 * To find the place, each sound keeps its anchor track (SoundAnchor, 3000 Hz, 8-bit). The listener makes the same
 * track of the incoming audio, continuously, into a ring. A position is
 *   - predicted at a sound's start when this instance expects that sound there, and confirmed on the audio thread
 *     with a 20 ms fit before anything follows it (so a wrong prediction is never followed), or
 *   - found by the SoundMatcher thread, which searches the learned tracks for the latest 100 ms of the ring.
 * While a position is followed, the audio thread checks it again every 0.25 s (later 0.5 s) and lets go after one
 * miss. All checks that decide what is followed run at fixed stream positions, so a render decides the same as an
 * audition did, whatever its block sizes.
 *
 * The audio thread never allocates, locks, frees or logs to a file here; it waits only while the run is offline (a
 * render), for a search answer or an analysis still running, within bounds. Everything it shares with other threads
 * is in a MatchPort, held by shared_ptr so the matcher may outlive the instance.
 *
 * Plain C++20, no JUCE.
 */
namespace subbertone::learn
{
    //==============================================================================
    // The test (see the design notes): probes, the fit and the accept figures.
    inline constexpr int c_searchProbe = 300;         // track samples: 100 ms, for searches and keep checks
    inline constexpr int c_confirmProbe = 60;         // 20 ms, to confirm a predicted start
    inline constexpr int c_fitLags = 9;               // +-3 ms around an expected place
    inline constexpr float c_acceptResidual = 0.02f;  // -17 dB
    inline constexpr float c_keepResidual = 0.0398f;  // -14 dB: a keep check worse than this lets go
    inline constexpr float c_roundResidual = 0.00316f;// -25 dB: the sound came round again
    inline constexpr float c_maxFraction = 0.75f;     // the fit's fractional offset, in track samples
    inline constexpr int c_ringSize = 16384;          // track samples (5.4 s)

    std::uint8_t mulawEncode(float x) noexcept;       // x in [-1, 1]
    float mulawDecode(std::uint8_t code) noexcept;

    /** ceil(seconds * c_trackRate): a region's track length. */
    int trackLengthFor(double seconds) noexcept;

    //==============================================================================
    /** The anchor track's signal path at the decimated rate: a 4th-order Butterworth low-pass at 600 Hz and a 2nd-order
        high-pass at 25 Hz, then linear interpolation onto the exact c_trackRate grid. The decimated signal itself is
        LearnAudio's (PrintFilters::antiAlias(), kept every decimation-th sample), so the track is the same at every
        host rate. The listener and the analysis run the same code, so their delays cancel. */
    class TrackMaker
    {
    public:
        void prepare(double hostRate, int decimation) noexcept;
        void reset() noexcept;

        /** One decimated sample `y`, taken at host position `position` (relative to the track's origin). Calls
            emit(index, value) for every track sample up to that position. */
        template <typename Emit>
        void push(float y, std::int64_t position, Emit&& emit) noexcept
        {
            double z = static_cast<double>(y);

            for (auto& section : m_sections)
                z = section.process(z);

            const auto value = static_cast<float>(z);

            for (;;)
            {
                const double t = static_cast<double>(m_next) * m_samplesPerTrack;

                if (t > static_cast<double>(position))
                    break;

                float out = value;

                if (m_havePrevious && t > static_cast<double>(m_previousPosition) && position > m_previousPosition)
                {
                    const double w = (t - static_cast<double>(m_previousPosition))
                                   / static_cast<double>(position - m_previousPosition);
                    out = static_cast<float>(m_previous + w * (static_cast<double>(value) - m_previous));
                }

                emit(m_next, out);
                ++m_next;
            }

            m_previous = value;
            m_previousPosition = position;
            m_havePrevious = true;
        }

        /** The filters start again from silence (a new run: what played before a gap is not this audio's past); the
            track's index runs on. */
        void restartFilters() noexcept
        {
            for (auto& section : m_sections)
                section.z1 = section.z2 = 0.0;

            m_havePrevious = false;
        }

        /** Skips ahead so that the next sample emitted is `index` (the stream's first, at its first sample). */
        void startAt(std::int64_t index) noexcept { m_next = index; }

    private:
        struct Biquad
        {
            double b0 = 1.0, b1 = 0.0, b2 = 0.0, a1 = 0.0, a2 = 0.0;
            double z1 = 0.0, z2 = 0.0;

            double process(double x) noexcept
            {
                const double y = b0 * x + z1;
                z1 = b1 * x - a1 * y + z2;
                z2 = b2 * x - a2 * y;
                return y;
            }
        };

        std::array<Biquad, 3> m_sections {};
        double m_samplesPerTrack = 16.0;   // host samples per track sample
        std::int64_t m_next = 0;
        double m_previous = 0.0;
        std::int64_t m_previousPosition = 0;
        bool m_havePrevious = false;
    };

    //==============================================================================
    /** The 3-tap least-squares fit x[t] ~ h[-1] y[p+t-1] + h[0] y[p+t] + h[1] y[p+t+1] at each lag p within maxLag of
        centre, the best one kept. Plain arithmetic, no allocation: the audio thread runs it. */
    struct Fit
    {
        bool valid = false;
        int lag = 0;             // p
        float residual = 1.0f;   // 1 - explained / |x|^2
        float gain = 0.0f;       // sum of the taps
        float fraction = 0.0f;   // (h[1] - h[-1]) / gain: where between taps x lies

        double position() const noexcept { return static_cast<double>(lag) + static_cast<double>(fraction); }
        bool accepted(float limit) const noexcept
        {
            return valid && residual <= limit && gain > 0.0f && fraction >= -c_maxFraction && fraction <= c_maxFraction;
        }
    };

    Fit fit3(const float* x, int n, const float* y, int yLength, int centre, int maxLag) noexcept;

    /** Builds an anchor from a capture's decimated audio (audio[i] at host position firstPosition + i * decimation)
        for a region starting at host position regionStart and lasting numTrack track samples. Decoded and measured. */
    std::shared_ptr<SoundAnchor> makeAnchor(const std::vector<float>& audio, std::int64_t firstPosition, int decimation,
                                            double hostRate, std::int64_t regionStart, int numTrack);

    /** Fills an anchor's track and loudest probe from its codes (state load). */
    void decodeAnchor(SoundAnchor& anchor);

    /** Sum of squares of n samples. */
    float energyOf(const float* x, int n) noexcept;

    //==============================================================================
    /** A search of one probe in one learned track: normalised correlation by FFT, then fit3() at the best peaks. Not
        for the audio thread (it allocates scratch). */
    class TrackSearch
    {
    public:
        struct Result
        {
            enum class Verdict { nothing, matched, ambiguous, quiet };

            Verdict verdict = Verdict::nothing;
            double position = 0.0;     // track samples into y where x[0] lies
            float residual = 1.0f;
            float second = 1.0f;       // the best residual more than 4 ms away
            float gain = 0.0f;
            float fraction = 0.0f;
        };

        /** `limit`: the residual to accept at. `loudest`: the learned sound's loudest 100 ms (energy of c_searchProbe
            samples, in the same units as y), for the quiet-probe rule; 0 skips it. */
        Result search(const float* x, int n, const float* y, int yLength, float limit, float loudest);

    private:
        void correlate(const float* x, int n, const float* y, int yLength);
        void fft(std::vector<double>& re, std::vector<double>& im, bool inverse);

        std::vector<double> m_xr, m_xi, m_yr, m_yi;
        std::vector<float> m_correlation;
        std::vector<double> m_prefix;
        int m_size = 0;
    };

    //==============================================================================
    /** What an instance expects to hear: the sound it predicts at a sound's start. */
    struct Expectation
    {
        bool valid = false;
        std::uint8_t rule = 0;       // 0: at an onset, 1: at a run start (an AudioSuite selection)
        double startV = 0.0;         // virtual seconds of that start: the sound's first audible sample (rule 0), or
                                     // the selection's first sample (rule 1)
        std::uint64_t soundId = 0;   // 0 while it is a capture not analysed yet
    };

    //==============================================================================
    /** Everything the matcher touches for one instance. Owned by shared_ptr: the matcher copies it for each job, so an
        instance can go while a search runs; whichever side lets go last frees it (never the audio thread). */
    struct MatchPort
    {
        explicit MatchPort(double hostRate);

        const double hostRate;
        const std::uint64_t serial;   // unique in the process: a new port is never mistaken for one at the same address

        // The listener's track of the stream (audio thread writes, matcher reads)
        std::unique_ptr<std::atomic<float>[]> ring;
        std::atomic<std::int64_t> written { 0 };      // track samples written: the next index
        std::atomic<std::int64_t> fence { 0 };        // nothing before this index is used (a run start, a restart)
        std::atomic<std::uint32_t> epoch { 1 };       // bumped when the clock stops or a run starts: stale answers drop

        // A search the audio thread wants (it writes the fields, then bumps requestSeq with release)
        std::atomic<std::uint32_t> requestSeq { 0 };
        std::atomic<std::int64_t> requestEnd { 0 };   // track index after the probe
        std::atomic<std::uint32_t> requestEpoch { 0 };
        std::atomic<std::uint64_t> requestHint { 0 }; // a sound to try first
        std::atomic<bool> realtime { true };          // polled every 1 ms while a real-time search waits

        // Its answer: a sequence lock (odd while written)
        std::atomic<std::uint32_t> answerSeq { 0 };
        std::atomic<std::uint32_t> answerRequest { 0 };
        std::atomic<std::uint32_t> answerEpoch { 0 };
        std::atomic<int> answerVerdict { 0 };
        std::atomic<std::int64_t> answerTrack { 0 };  // stream track index of the probe's first sample ...
        std::atomic<double> answerV { 0.0 };          // ... and the virtual seconds it lies at
        std::atomic<std::uint64_t> answerSound { 0 };
        std::atomic<float> answerResidual { 1.0f };
        std::atomic<float> answerSecond { 1.0f };
        std::atomic<float> answerGain { 0.0f };
        std::atomic<float> answerFraction { 0.0f };
        std::atomic<float> answerMs { 0.0f };
        std::atomic<std::uint32_t> decided { 0 };     // every request up to this one has been judged

        // The capture's "comes round again" watch: its first 100 ms, searched for in what follows
        std::atomic<std::int64_t> roundProbe { -1 };  // track index of the capture's first sample, -1 none
        std::atomic<std::int64_t> roundFound { -1 };  // where it came round again
        std::int64_t roundCopiedFor = -1;             // matcher only
        std::vector<float> roundProbeCopy;            // matcher only
        std::int64_t roundScanned = 0;                // matcher only

        // What the matcher searches: the instance's regions (kept up to date by the worker)
        void setSnapshot(std::shared_ptr<const Snapshot> snapshot);
        std::shared_ptr<const Snapshot> getSnapshot() const;

        float trackAt(std::int64_t index) const noexcept { return ring[static_cast<std::size_t>(index & (c_ringSize - 1))].load(std::memory_order_relaxed); }

    private:
        mutable std::mutex m_snapshotLock;
        std::shared_ptr<const Snapshot> m_snapshot;
    };

    //==============================================================================
    class SoundListener
    {
    public:
        using WallClock = double (*)() noexcept;   // seconds, monotonic

        SoundListener();
        ~SoundListener();

        SoundListener(const SoundListener&) = delete;
        SoundListener& operator=(const SoundListener&) = delete;

        //==============================================================================
        // Message thread, audio stopped.

        void prepare(double sampleRate, int maxBlock);

        /** Creates the port and registers it with the matcher (once Learn is used). Any thread but the audio thread. */
        void ensurePort();

        /** The run ends (its summary is logged); the port is let go by the matcher. releaseResources(), destructor. */
        void release();

        /** Tests: the clock the pace and run gaps are measured with. */
        void setClockForTesting(WallClock clock) noexcept { m_clock = clock; }
        void setInstanceId(std::uint32_t id) noexcept { m_instance = id; }

        //==============================================================================
        // Any thread but the audio thread.

        /** LEARN armed: the virtual slot to capture into (its first hop), or -1. */
        void setCaptureSlot(std::int64_t firstHop) noexcept { m_captureSlot.store(firstHop, std::memory_order_release); }

        /** What to predict (the worker, after any change to what is learned or hinted). */
        void setExpectation(const Expectation& expectation) noexcept;

        /** The regions the matcher searches. */
        void setSnapshot(std::shared_ptr<const Snapshot> snapshot);

        /** A by-sound analysis runs (a render waits for it). */
        void setAnalysisPending(bool pending) noexcept { m_analysisPending.store(pending, std::memory_order_release); }
        bool isAnalysisPending() const noexcept { return m_analysisPending.load(std::memory_order_acquire); }

        std::shared_ptr<MatchPort> getPort() const;

        //==============================================================================
        // Audio thread

        struct Block
        {
            const Transport* host = nullptr;   // what the host's play head said
            const Snapshot* snapshot = nullptr; // pinned by LearnAudio for this block
            bool hostHasPlayed = false;
            bool nonRealtime = false;
            bool audioSuite = false;
            bool standalone = false;
            const float* const* channels = nullptr;
            int numChannels = 0;
            int numSamples = 0;
            bool captureArmed = false;         // LearnAudio holds a capture buffer
            std::uint32_t resets = 0;          // reset() calls so far
            std::uint32_t offlineEdges = 0;    // setNonRealtime() calls so far
        };

        /** Decides the way, the run and the position for this block, listens to it, and returns the Transport to give
            LearnAudio (the host's own in the timeline way). */
        const Transport& beginBlock(const Block& block) noexcept;

        /** guided: the engine followed a learned line at the block's end. */
        void endBlock(bool guided) noexcept;

        /** While Learn is unused (the processor calls this instead of beginBlock() and endBlock()), and in the moment
            between Learn's first use and the port's arrival: notes only that a block arrived, when, how long the run
            of blocks has been going and whether audio sounds in it. It reads the input and writes nothing but a few
            numbers of its own: no port, no track, no log, nothing the engine sees. When LEARN is then armed, the
            listener knows that its first block joins a run already going, where that run started and whether a sound
            is in the middle of playing (see joinRun()), instead of taking that block for the start of everything. */
        void noteIdleBlock(const float* const* channels, int numChannels, int numSamples, std::uint32_t resets,
                           std::uint32_t offlineEdges) noexcept;

        /** The way latched for the current run: true = learn by sound. Any thread. */
        bool isSoundWay() const noexcept { return m_soundWay.load(std::memory_order_relaxed); }

        //==============================================================================
        // Status, any thread (relaxed: display figures)

        struct Status
        {
            bool soundWay = false;
            bool capturing = false;
            float captureSeconds = 0.0f;
            float selectionSeconds = 0.0f;   // a capture of an AudioSuite selection: its length, else 0
            bool waitingForStart = false;    // armed: waiting for a sound to start
            bool audioSounding = false;      // ... while audio is sounding (it must stop first)
            bool tooShort = false;           // the last capture ended shorter than a second
            bool interrupted = false;        // the last capture was cut by a gap in the audio of under half a second
                                             // (a dropout): nothing was learned
            std::uint64_t guidedSound = 0;   // following this sound now
            bool searching = false;
            bool renderedBeforeLearn = false;
            float lastLearnedSeconds = 0.0f;
        };

        Status getStatus() const noexcept;

        /** For the worker. */
        std::uint64_t getBlockCount() const noexcept { return m_blockCount.load(std::memory_order_acquire); }
        bool isCapturing() const noexcept { return m_statusCapturing.load(std::memory_order_acquire); }
        /** The worker ended the capture the host stopped feeding. tooShort: LearnAudio did not keep it (under a
            second), and LEARN waits for the sound again. */
        void captureStalled(bool tooShort) noexcept
        {
            m_stalledTooShort.store(tooShort, std::memory_order_relaxed);
            if (tooShort)
                m_statusTooShort.store(true, std::memory_order_relaxed);
            m_stalled.store(true, std::memory_order_release);
        }

        /** LEARN armed again or stopped: a sound too short earlier, or a capture the audio dropped out of, is no
            longer news. Any thread but the audio thread. */
        void clearTooShort() noexcept
        {
            m_clearTooShort.store(true, std::memory_order_release);
            m_statusTooShort.store(false, std::memory_order_relaxed);
            m_statusInterrupted.store(false, std::memory_order_relaxed);
        }

        /** Audio thread, after beginBlock(): the capture that ended in this block was too short to learn, or the audio
            dropped out during it, so LearnAudio must drop what it holds of it rather than keep it (it counts the
            silence that ended it). Once per capture. */
        bool takeDiscardCapture() noexcept
        {
            const bool discard = m_discardCapture;
            m_discardCapture = false;
            return discard;
        }

        /** About the capture that ended last (the worker reads it when it analyses that capture). */
        struct CaptureInfo
        {
            std::uint8_t rule = 0;             // 0 onset, 1 selection
            double startV = 0.0;               // virtual seconds of its first sample
            double soundStartV = 0.0;          // ... of its first audible sample
            double selectionSeconds = 0.0;     // 0 unless rule 1 with a known selection
            bool audioSuite = false;
            bool endedBySilence = false;       // its end may be trimmed to the last audible sound
            float floorDb = -90.0f;            // the stream's floor when it began
            double endV = 0.0;                 // where the sound came round again (virtual seconds), 0 if it did not
        };

        CaptureInfo getLastCapture() const noexcept;

        /** Run outcomes for the worker's hints: a sound recognised from its top in a run that ended, and one that was
            predicted in a run that never matched it. Each with a serial that moves when it is set. */
        void getRunOutcome(std::uint32_t& serial, std::uint64_t& recognisedFromTop, std::uint64_t& predictedUnmatched) const noexcept;

    private:
        enum class Clock { idle, predicted, guided };

        void startRun(const Block& block, double now, bool firstPlay, bool afterGap) noexcept;
        void joinRun(const Block& block) noexcept;
        bool beginArmedCapture(const Block& block, bool atRunStartOnly) noexcept;
        void endRun(const char* why) noexcept;
        void restartPoint(double now) noexcept;
        void listen(const Block& block) noexcept;
        void afterListening(const Block& block) noexcept;
        void readAnswer() noexcept;
        void waitIfOffline(const Block& block) noexcept;
        void requestSearch(std::int64_t end) noexcept;
        void letGo(int why) noexcept;
        void becomeGuided(double n, double v, std::uint64_t sound, float residual, int probeLength) noexcept;
        float levelAgainstLearned(std::int64_t start, int length, double v) const noexcept;
        void predict(std::int64_t onsetStream, double startV, std::uint8_t rule, std::uint64_t soundId, bool beside = false) noexcept;
        bool tryConfirm() noexcept;
        void keepCheck() noexcept;
        void beginCapture(std::int64_t streamStart, std::int64_t onsetStream, std::uint8_t rule, double selection) noexcept;
        void endCapture(int why) noexcept;
        void expectCaptured() noexcept;
        const Region* regionAt(double v) const noexcept;
        bool readExpectation(Expectation& out) noexcept;
        double streamFromTrack(std::int64_t index) const noexcept { return static_cast<double>(index) * m_rate / c_trackRate; }
        std::int64_t trackFromStream(double stream) const noexcept { return static_cast<std::int64_t>(std::ceil(stream * c_trackRate / m_rate - 1.0e-9)); }
        void post(int kind, std::int64_t a = 0, std::int64_t b = 0, std::int64_t c = 0, double x = 0.0, double y = 0.0, double z = 0.0) noexcept;

        //==============================================================================
        WallClock m_clock;
        std::uint32_t m_instance = 0;

        // Prepared
        double m_rate = 0.0;
        int m_decimation = 4;
        PrintFilters m_filters;
        TrackMaker m_track;

        // Port: created off the audio thread, read through the raw pointer
        mutable std::mutex m_portLock;   // non-audio threads only
        std::shared_ptr<MatchPort> m_portOwner;
        std::atomic<MatchPort*> m_port { nullptr };
        MatchPort* m_p = nullptr;         // this block's
        const Snapshot* m_snap = nullptr; // this block's, pinned by LearnAudio

        // From other threads
        std::atomic<std::int64_t> m_captureSlot { -1 };
        std::atomic<std::uint32_t> m_expectSeq { 0 };   // sequence lock: odd while written
        std::atomic<bool> m_expectValid { false };
        std::atomic<int> m_expectRule { 0 };
        std::atomic<double> m_expectStartV { 0.0 };
        std::atomic<std::uint64_t> m_expectSound { 0 };
        std::atomic<bool> m_analysisPending { false };
        std::atomic<bool> m_stalled { false };
        std::atomic<bool> m_stalledTooShort { false };
        std::atomic<bool> m_clearTooShort { false };

        // The run
        Transport m_out;
        bool m_prepared = false;
        bool m_newRunPending = true;
        bool m_inRun = false;
        bool m_way = false;                   // latched: sound way
        std::uint32_t m_runIndex = 0;
        std::int64_t m_stream = 0;            // stream samples so far (never resets after prepare)
        int m_blockSamples = 0;               // this block's
        std::int64_t m_runStart = 0;
        double m_runWall = 0.0;
        double m_lastWall = -1.0;
        double m_waited = 0.0;                // seconds this run spent waiting (off the pace clock)
        std::uint32_t m_seenResets = 0;
        std::uint32_t m_seenEdges = 0;
        bool m_haveSeen = false;
        int m_runBlocks = 0;
        int m_runResets = 0;
        // What noteIdleBlock() knows of the run of blocks going on while the listener itself is not running.
        struct IdleRun
        {
            bool inRun = false;
            double wall = 0.0;                // the clock at its first block
            std::int64_t samples = 0;         // so far
            int blocks = 0;
            std::int64_t firstAudible = -1;   // samples into it, -1 none yet
            std::int64_t quiet = 0;           // samples in a row below the audible level
            bool onsetArmed = true;           // as m_onsetArmed
            bool sounding = false;            // as m_sounding
        };

        IdleRun m_idle;
        bool m_judged = false;
        bool m_fast = false;
        bool m_offline = false;
        bool m_hostOffline = false;
        bool m_realtimeSeen = false;          // a run of this instance went at real time: its pace never says render again
        std::uint64_t m_seenPort = 0;         // the serial of the port the request counters below belong to
        std::uint32_t m_unwaited = 0;         // a request not waited for again (real time by the host's word)
        bool m_audioSuite = false;
        bool m_searchStopped = false;
        double m_runWaitedSearch = 0.0;
        int m_runSearches = 0;
        int m_runWaits = 0;
        bool m_runGaveUp = false;
        std::int64_t m_runGuidedSamples = 0;
        std::int64_t m_runLiveAudible = 0;
        std::int64_t m_runFirstAudible = -1;
        std::int64_t m_runFirstMatch = -1;
        int m_runMatches = 0;
        int m_runLetGos = 0;
        bool m_runPredicted = false;
        int m_runPredictVerdict = 0;          // 0 none, 1 confirmed, 2 refused
        std::uint64_t m_runPredictedSound = 0;
        bool m_runMatchedPredicted = false;
        std::uint64_t m_runTopSound = 0;
        bool m_selectionKnown = false;
        double m_selectionSamples = 0.0;
        bool m_waitedForAnalysis = false;

        // Levels: 25 ms windows of the mono sum
        int m_windowLength = 1200;
        int m_windowFill = 0;
        double m_windowSum = 0.0;
        std::array<float, 80> m_windows {};  // energies (mean square) of the last 2 s
        int m_windowWrite = 0;
        int m_windowCount = 0;
        float m_floorDb = -90.0f;
        float m_audibleAmp = 3.1622777e-4f;
        std::int64_t m_quietSamples = 0;      // in a row below the audible level
        bool m_onsetArmed = true;             // the next audible sample is a sound's start
        bool m_sounding = false;
        std::int64_t m_onsetThisBlock = -1;   // stream sample of an onset found in this block

        // Track
        bool m_trackStarted = false;

        // Capture
        bool m_capturing = false;
        bool m_endCapture = false;
        int m_endWhy = 0;
        std::uint8_t m_captureRule = 0;
        std::int64_t m_captureStream = 0;     // stream sample of the virtual slot's start
        std::int64_t m_captureSlotSample = 0; // the slot's first sample, at this rate
        std::int64_t m_captureOnset = 0;
        double m_captureSelection = 0.0;      // samples, 0 if unknown
        float m_captureQuiet = 1.0e9f;        // quietest and loudest 100 ms so far (mean square)
        float m_captureLoud = 0.0f;
        std::int64_t m_captureSilent = 0;     // samples in a row below the capture's silence level
        double m_captureWall = 0.0;
        bool m_roundWatch = false;
        bool m_tooShort = false;
        bool m_interrupted = false;           // the last capture ended at a gap in the audio (a dropout): not learned
        bool m_discardCapture = false;        // see takeDiscardCapture()
        // A capture cut by a gap of under half a second, and audio again in the first block after it: the same sound
        // played again from its start, or the rest of it (or something else). The capture's own start tells them
        // apart: 120 ms of its track from 10 ms in is kept, and the capture begun at that run start stands only once
        // its 20 to 120 ms fit there (see afterListening()).
        static constexpr int c_startProbeFrom = 30;      // track samples after the capture's first (or its onset)
        static constexpr int c_startProbeLength = 360;
        std::array<float, c_startProbeLength> m_startProbe {};   // of the capture under way
        std::array<float, c_startProbeLength> m_priorProbe {};   // of the capture the gap cut
        bool m_startProbeHeld = false;
        bool m_priorProbeHeld = false;
        bool m_retryAtRunStart = false;       // this block's run start cut a capture (startRun())
        bool m_provisional = false;           // the capture under way began at such a run start and is not yet proven
        bool m_awaitingPass = false;          // armed in a looping Preview: the capture starts with its next pass
        Expectation m_local;                  // what the latest capture expects, until the worker says more
        std::uint32_t m_workerExpectSeq = 0;
        Expectation m_worker;

        // The clock
        Clock m_state = Clock::idle;
        double m_V = 0.0;                     // virtual seconds at stream sample m_N
        double m_N = 0.0;
        std::uint64_t m_guidedSound = 0;
        std::int64_t m_guidedSince = 0;       // track index
        std::int64_t m_nextKeep = 0;          // track index the next keep check ends at
        float m_playedLevel = 0.0f;           // energy heard / energy learned where the match was last good; 0 unknown
        // a prediction
        std::int64_t m_onsetTrack = 0;
        double m_onsetStreamExact = 0.0;
        double m_onsetV = 0.0;
        std::uint8_t m_predictRule = 0;
        std::uint64_t m_predictSound = 0;
        int m_attempt = 0;
        bool m_predictBeside = false;         // the prediction is tried while another position is still followed
        // searches
        std::int64_t m_lastProbeEnd = 0;
        std::uint32_t m_posted = 0;
        std::uint32_t m_appliedRequest = 0;
        std::int64_t m_runNoMatchSince = 0;
        std::int64_t m_cadenceFrom = 0;       // searches are frequent for 2 s from here (track index)
        // the AudioSuite selection loop (a looping Preview)
        std::int64_t m_nextLoopStart = -1;

        // Status
        std::atomic<bool> m_soundWay { false };
        std::atomic<bool> m_statusCapturing { false };
        std::atomic<float> m_statusCaptureSeconds { 0.0f };
        std::atomic<float> m_statusSelection { 0.0f };
        std::atomic<bool> m_statusWaiting { false };
        std::atomic<bool> m_statusSounding { false };
        std::atomic<bool> m_statusTooShort { false };
        std::atomic<bool> m_statusInterrupted { false };
        std::atomic<std::uint64_t> m_statusGuided { 0 };
        std::atomic<bool> m_statusSearching { false };
        std::atomic<bool> m_statusRenderedEarly { false };
        std::atomic<float> m_statusLearned { 0.0f };
        std::atomic<std::uint64_t> m_blockCount { 0 };
        std::atomic<std::uint32_t> m_captureInfoSeq { 0 };
        std::atomic<int> m_infoRule { 0 };
        std::atomic<double> m_infoStartV { 0.0 };
        std::atomic<double> m_infoSoundStartV { 0.0 };
        std::atomic<double> m_infoSelection { 0.0 };
        std::atomic<bool> m_infoAudioSuite { false };
        std::atomic<bool> m_infoEndedBySilence { false };
        std::atomic<float> m_infoFloor { -90.0f };
        std::atomic<double> m_infoEndV { 0.0 };
        std::atomic<std::uint32_t> m_outcomeSerial { 0 };
        std::atomic<std::uint64_t> m_outcomeTop { 0 };
        std::atomic<std::uint64_t> m_outcomeUnmatched { 0 };
    };
} // namespace subbertone::learn
