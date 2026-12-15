#include "SoundMatcher.h"

#include <algorithm>
#include <chrono>
#include <cmath>

namespace subbertone::learn
{
    namespace
    {
        // Answers are written under a sequence lock: odd while the fields change.
        void writeAnswer(MatchPort& port, std::uint32_t request, std::uint32_t epoch, int verdict, std::int64_t track,
                         double v, std::uint64_t sound, const TrackSearch::Result& result, float ms)
        {
            const auto seq = port.answerSeq.load(std::memory_order_relaxed);
            port.answerSeq.store(seq + 1, std::memory_order_relaxed);
            std::atomic_thread_fence(std::memory_order_release);
            port.answerRequest.store(request, std::memory_order_relaxed);
            port.answerEpoch.store(epoch, std::memory_order_relaxed);
            port.answerVerdict.store(verdict, std::memory_order_relaxed);
            port.answerTrack.store(track, std::memory_order_relaxed);
            port.answerV.store(v, std::memory_order_relaxed);
            port.answerSound.store(sound, std::memory_order_relaxed);
            port.answerResidual.store(result.residual, std::memory_order_relaxed);
            port.answerSecond.store(result.second, std::memory_order_relaxed);
            port.answerGain.store(result.gain, std::memory_order_relaxed);
            port.answerFraction.store(result.fraction, std::memory_order_relaxed);
            port.answerMs.store(ms, std::memory_order_relaxed);
            port.answerSeq.store(seq + 2, std::memory_order_release);
            port.decided.store(request, std::memory_order_release);
        }

        // Copies track samples [start, start + n) out of the ring; false if they may have been overwritten meanwhile.
        bool copyProbe(const MatchPort& port, std::int64_t start, int n, std::vector<float>& out)
        {
            const std::int64_t written = port.written.load(std::memory_order_acquire);

            if (start < 0 || start + n > written || written - start > c_ringSize - 1024)
                return false;

            out.resize(static_cast<std::size_t>(n));

            for (int t = 0; t < n; ++t)
                out[static_cast<std::size_t>(t)] = port.trackAt(start + t);

            return port.written.load(std::memory_order_acquire) - start <= c_ringSize - 1024;
        }

        double msSince(std::chrono::steady_clock::time_point start)
        {
            return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
        }
    } // namespace

    SoundMatcher& SoundMatcher::instance()
    {
        static SoundMatcher matcher;
        return matcher;
    }

    SoundMatcher::SoundMatcher()
    {
        m_thread = std::thread([this] { run(); });
    }

    SoundMatcher::~SoundMatcher()
    {
        {
            const std::lock_guard<std::mutex> lock(m_lock);
            m_stop = true;
        }

        m_wake.notify_all();

        if (m_thread.joinable())
            m_thread.join();
    }

    void SoundMatcher::add(std::shared_ptr<MatchPort> port)
    {
        if (port == nullptr)
            return;

        {
            const std::lock_guard<std::mutex> lock(m_lock);

            if (std::find(m_clients.begin(), m_clients.end(), port) == m_clients.end())
                m_clients.push_back(std::move(port));
        }

        m_wake.notify_all();
    }

    void SoundMatcher::remove(const std::shared_ptr<MatchPort>& port)
    {
        std::shared_ptr<MatchPort> dropped;   // freed outside the lock

        {
            const std::lock_guard<std::mutex> lock(m_lock);
            const auto it = std::find(m_clients.begin(), m_clients.end(), port);

            if (it != m_clients.end())
            {
                dropped = std::move(*it);
                m_clients.erase(it);
            }
        }
    }

    void SoundMatcher::wake() noexcept
    {
        m_poke.store(true, std::memory_order_release);
        m_wake.notify_one();
    }

    bool SoundMatcher::isIdle(const MatchPort& port) noexcept
    {
        return port.decided.load(std::memory_order_acquire) == port.requestSeq.load(std::memory_order_acquire);
    }

    TrackSearch::Result SoundMatcher::searchRegion(TrackSearch& search, const float* x, int n, const Region& region)
    {
        const auto& anchor = *region.anchor;
        return search.search(x, n, anchor.track.data(), anchor.numSamples(), c_acceptResidual, anchor.loudestProbeEnergy);
    }

    void SoundMatcher::run()
    {
        std::vector<std::shared_ptr<MatchPort>> clients;

        for (;;)
        {
            bool urgent = false;

            {
                const std::lock_guard<std::mutex> lock(m_lock);

                if (m_stop)
                    return;

                clients = m_clients;   // each job works on its own copy: an instance may go meanwhile
            }

            for (const auto& port : clients)
            {
                urgent = serve(*port) || urgent;
                watchRound(*port);
            }

            clients.clear();   // the last reference to a port of a destroyed instance may go here (never the audio thread)

            std::unique_lock<std::mutex> lock(m_lock);

            if (m_stop)
                return;

            if (! m_poke.exchange(false, std::memory_order_acq_rel))
                m_wake.wait_for(lock, std::chrono::milliseconds(urgent ? 1 : 20));

            m_poke.store(false, std::memory_order_relaxed);
        }
    }

    bool SoundMatcher::serve(MatchPort& port)
    {
        const auto request = port.requestSeq.load(std::memory_order_acquire);

        if (request == port.decided.load(std::memory_order_acquire))
            return false;

        const auto started = std::chrono::steady_clock::now();
        const auto end = port.requestEnd.load(std::memory_order_relaxed);
        const auto epoch = port.requestEpoch.load(std::memory_order_relaxed);
        const auto hint = port.requestHint.load(std::memory_order_relaxed);
        const auto fence = port.fence.load(std::memory_order_acquire);
        TrackSearch::Result none;

        if (epoch != port.epoch.load(std::memory_order_acquire) || ! copyProbe(port, end - c_searchProbe, c_searchProbe, m_probe))
        {
            none.verdict = TrackSearch::Result::Verdict::nothing;
            writeAnswer(port, request, epoch, 4, end - c_searchProbe, 0.0, 0, none, static_cast<float>(msSince(started)));
            return false;
        }

        const auto snapshot = port.getSnapshot();
        std::vector<const Region*> order;

        if (snapshot != nullptr && snapshot->follow)
        {
            if (const Region* hinted = snapshot->findSound(hint))
                order.push_back(hinted);

            std::vector<const Region*> rest;

            for (const auto& region : snapshot->regions)
                if (region->anchor != nullptr && region.get() != (order.empty() ? nullptr : order.front()))
                    rest.push_back(region.get());

            std::sort(rest.begin(), rest.end(), [](const Region* a, const Region* b) { return b->learnedBefore(*a); });
            order.insert(order.end(), rest.begin(), rest.end());
        }

        int verdict = 0;
        TrackSearch::Result best;
        const Region* found = nullptr;
        std::int64_t probeStart = end - c_searchProbe;
        bool anyLoud = false;

        for (const Region* region : order)
        {
            auto result = searchRegion(m_search, m_probe.data(), c_searchProbe, *region);

            if (result.verdict != TrackSearch::Result::Verdict::quiet)
                anyLoud = true;

            // A steady tone or hum fits in many places: try longer probes first.
            if (result.verdict == TrackSearch::Result::Verdict::ambiguous)
            {
                for (const int length : { 2 * c_searchProbe, 4 * c_searchProbe })
                {
                    std::vector<float> longer;

                    if (end - length < fence || ! copyProbe(port, end - length, length, longer))
                        break;

                    auto again = searchRegion(m_search, longer.data(), length, *region);

                    if (again.verdict == TrackSearch::Result::Verdict::matched
                        || again.verdict == TrackSearch::Result::Verdict::ambiguous)
                    {
                        // Positions refer to this probe's start; move them to the 100 ms probe's.
                        again.position += static_cast<double>(length - c_searchProbe);
                        result = again;
                    }

                    if (result.verdict == TrackSearch::Result::Verdict::matched)
                        break;
                }

                // Still ambiguous: the earliest place, but only for a probe near the sound's loudest (a quiet hum that
                // fits everywhere is evidence of nothing).
                if (result.verdict == TrackSearch::Result::Verdict::ambiguous
                    && energyOf(m_probe.data(), c_searchProbe) * 15.85f >= region->anchor->loudestProbeEnergy)
                    result.verdict = TrackSearch::Result::Verdict::matched;
            }

            if (found == nullptr || result.residual < best.residual)
                best = result;

            if (result.verdict == TrackSearch::Result::Verdict::matched)
            {
                best = result;
                found = region;
                verdict = 1;
                break;
            }

            if (result.verdict == TrackSearch::Result::Verdict::ambiguous)
                verdict = 2;
        }

        if (found == nullptr && ! anyLoud && ! order.empty())
            verdict = 3;

        const double v = found != nullptr ? found->startSeconds() + best.position / c_trackRate : 0.0;
        writeAnswer(port, request, epoch, verdict, probeStart, v, found != nullptr ? found->anchor->soundId : 0, best,
                    static_cast<float>(msSince(started)));
        return port.realtime.load(std::memory_order_relaxed);
    }

    void SoundMatcher::watchRound(MatchPort& port)
    {
        const auto probe = port.roundProbe.load(std::memory_order_acquire);

        if (probe < 0)
        {
            port.roundCopiedFor = -1;
            return;
        }

        if (port.roundFound.load(std::memory_order_relaxed) >= 0)
            return;

        if (port.roundCopiedFor != probe)
        {
            if (! copyProbe(port, probe, c_searchProbe, port.roundProbeCopy))
                return;

            port.roundCopiedFor = probe;
            port.roundScanned = probe + static_cast<std::int64_t>(c_trackRate);   // it can come round 1 s in at the earliest
        }

        const std::int64_t written = port.written.load(std::memory_order_acquire);
        const std::int64_t from = std::max(port.roundScanned, written - (c_ringSize - 2048));

        if (written - from < 2 * c_searchProbe)
            return;

        const int length = static_cast<int>(written - from);

        if (! copyProbe(port, from, length, m_segment))
            return;

        const auto result = m_search.search(port.roundProbeCopy.data(), c_searchProbe, m_segment.data(), length,
                                            c_roundResidual, 0.0f);

        if (result.verdict == TrackSearch::Result::Verdict::matched || result.verdict == TrackSearch::Result::Verdict::ambiguous)
        {
            port.roundFound.store(from + static_cast<std::int64_t>(std::floor(result.position)), std::memory_order_release);
            return;
        }

        port.roundScanned = written - c_searchProbe;   // a repeat that straddles this end is found next time
    }
} // namespace subbertone::learn
