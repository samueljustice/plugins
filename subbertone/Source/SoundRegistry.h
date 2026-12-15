#pragma once

#include "LearnTypes.h"

#include <chrono>
#include <cstdint>
#include <deque>
#include <memory>
#include <mutex>
#include <unordered_map>
#include <vector>

/**
 * Sounds learned without a timeline, findable by id across every Subbertone instance in this process.
 *
 * A sound library's rack makes a new instance for each transfer and gives it the rack instance's state; Pro Tools'
 * AudioSuite may make a new instance when its window opens again. The state carries each sound in full, so this only
 * adds what a state cannot:
 *   - interning: instances given the same sound share one decoded track;
 *   - hints: which sound was heard from its start most recently, so an instance knows what to expect at a sound's
 *     start (a transfer of the sound just auditioned is then followed from its first moments);
 *   - AudioSuite's sounds, held for the life of the process: a new AudioSuite instance with nothing learned by sound
 *     takes them over.
 * Sounds an instance lets go of are kept a while (the last c_keep, for c_keepSeconds), so a transfer instance made
 * just after the instance that learned the sound has gone still finds them.
 *
 * Never used on the audio thread (it locks and may free).
 */
namespace subbertone::learn
{
    class SoundRegistry
    {
    public:
        static constexpr std::size_t c_keep = 8;
        static constexpr double c_keepSeconds = 600.0;

        static SoundRegistry& instance();

        /** The registered anchor with the same id and codes, or this one, registered. */
        std::shared_ptr<const SoundAnchor> intern(std::shared_ptr<const SoundAnchor> anchor);

        /** An instance no longer uses this sound: keep it a while. */
        void letGo(const std::shared_ptr<const SoundAnchor>& anchor);

        /** Expect this sound at a sound's start (it was just learned, or heard from its top). */
        void hint(std::uint64_t soundId);
        /** It was predicted in a run that never matched it: expect it no more. */
        void clearHint(std::uint64_t soundId);
        /** Of these sounds, the one hinted most recently (0: none of them). */
        std::uint64_t newestHinted(const std::vector<std::uint64_t>& soundIds);

        /** AudioSuite: keep this sound's region for the life of the process (bounded as an instance is). */
        void holdAudioSuite(std::shared_ptr<const Region> region);
        /** AudioSuite: these sounds were forgotten, or learned again (replaced): new instances no longer take them over. */
        void releaseAudioSuite(const std::vector<std::uint64_t>& soundIds);
        /** AudioSuite's sounds, newest first. */
        std::vector<std::shared_ptr<const Region>> audioSuiteSounds();

        /** Tests: forget everything, as a fresh process would. */
        void clearForTesting();

    private:
        struct Kept
        {
            std::shared_ptr<const SoundAnchor> anchor;
            std::chrono::steady_clock::time_point until;
        };

        void pruneLocked(std::vector<std::shared_ptr<const SoundAnchor>>& expired);

        std::mutex m_lock;
        std::unordered_map<std::uint64_t, std::weak_ptr<const SoundAnchor>> m_anchors;
        std::deque<Kept> m_kept;                               // newest first
        std::unordered_map<std::uint64_t, std::uint64_t> m_hints;   // id -> when (a counter)
        std::uint64_t m_hintCounter = 0;
        std::deque<std::shared_ptr<const Region>> m_audioSuite;     // newest first
    };
} // namespace subbertone::learn
