#pragma once

#include "LearnSound.h"

#include <atomic>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <vector>

/**
 * The matcher: one thread per process that answers the listeners' searches (where in a learned sound does this
 * probe lie?) and watches captures for their sound coming round again. It reads each instance only through its
 * MatchPort, copied under the client lock for every job, so an instance may be destroyed while a search of its runs:
 * the matcher finishes on its copy and the answer is thrown away.
 *
 * It polls every 1 ms while a real-time search waits, every 20 ms otherwise, and a render's wait wakes it at once.
 * Allocates and locks freely: never the audio thread.
 */
namespace subbertone::learn
{
    class SoundMatcher
    {
    public:
        static SoundMatcher& instance();

        void add(std::shared_ptr<MatchPort> port);
        void remove(const std::shared_ptr<MatchPort>& port);

        /** A render waits for an answer: look now. Only while the host is not in real time (it may take a lock). */
        void wake() noexcept;

        /** Tests: whether every request of `port` has been judged. */
        static bool isIdle(const MatchPort& port) noexcept;

        /** The search itself, exposed for tests and the worker (looking for a sound learned twice). The probe x lies
            in `region`'s track at the returned position (track samples), if matched. */
        static TrackSearch::Result searchRegion(TrackSearch& search, const float* x, int n, const Region& region);

    private:
        SoundMatcher();
        ~SoundMatcher();

        void run();
        bool serve(MatchPort& port);
        void watchRound(MatchPort& port);

        std::mutex m_lock;
        std::condition_variable m_wake;
        std::vector<std::shared_ptr<MatchPort>> m_clients;
        bool m_stop = false;
        std::atomic<bool> m_poke { false };
        std::thread m_thread;
        TrackSearch m_search;
        std::vector<float> m_probe;
        std::vector<float> m_segment;
    };
} // namespace subbertone::learn
