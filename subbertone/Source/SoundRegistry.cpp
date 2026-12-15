#include "SoundRegistry.h"

#include <algorithm>

namespace subbertone::learn
{
    SoundRegistry& SoundRegistry::instance()
    {
        static SoundRegistry registry;
        return registry;
    }

    void SoundRegistry::pruneLocked(std::vector<std::shared_ptr<const SoundAnchor>>& expired)
    {
        const auto now = std::chrono::steady_clock::now();

        while (! m_kept.empty() && (m_kept.size() > c_keep || m_kept.back().until < now))
        {
            expired.push_back(std::move(m_kept.back().anchor));
            m_kept.pop_back();
        }

        for (auto it = m_anchors.begin(); it != m_anchors.end();)
        {
            if (it->second.expired())
                it = m_anchors.erase(it);
            else
                ++it;
        }
    }

    std::shared_ptr<const SoundAnchor> SoundRegistry::intern(std::shared_ptr<const SoundAnchor> anchor)
    {
        if (anchor == nullptr || anchor->soundId == 0)
            return anchor;

        std::vector<std::shared_ptr<const SoundAnchor>> expired;   // freed outside the lock
        std::shared_ptr<const SoundAnchor> existing;

        {
            const std::lock_guard<std::mutex> lock(m_lock);
            pruneLocked(expired);
            auto& entry = m_anchors[anchor->soundId];
            existing = entry.lock();

            const auto same = [](float a, float b) { return ! (a < b) && ! (b < a); };

            if (existing != nullptr && existing->codes == anchor->codes && same(existing->scale, anchor->scale)
                && same(existing->soundStartSeconds, anchor->soundStartSeconds) && existing->startRule == anchor->startRule
                && existing->learnedAt == anchor->learnedAt)
                return existing;

            entry = anchor;
        }

        return anchor;
    }

    void SoundRegistry::letGo(const std::shared_ptr<const SoundAnchor>& anchor)
    {
        if (anchor == nullptr || anchor->soundId == 0)
            return;

        std::vector<std::shared_ptr<const SoundAnchor>> expired;

        {
            const std::lock_guard<std::mutex> lock(m_lock);

            for (auto it = m_kept.begin(); it != m_kept.end(); ++it)
            {
                if (it->anchor == anchor)
                {
                    expired.push_back(std::move(it->anchor));
                    m_kept.erase(it);
                    break;
                }
            }

            const auto until = std::chrono::steady_clock::now()
                             + std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(c_keepSeconds));
            m_kept.push_front({ anchor, until });
            pruneLocked(expired);
        }
    }

    void SoundRegistry::hint(std::uint64_t soundId)
    {
        if (soundId == 0)
            return;

        const std::lock_guard<std::mutex> lock(m_lock);
        m_hints[soundId] = ++m_hintCounter;
    }

    void SoundRegistry::clearHint(std::uint64_t soundId)
    {
        const std::lock_guard<std::mutex> lock(m_lock);
        m_hints.erase(soundId);
    }

    std::uint64_t SoundRegistry::newestHinted(const std::vector<std::uint64_t>& soundIds)
    {
        const std::lock_guard<std::mutex> lock(m_lock);
        std::uint64_t best = 0;
        std::uint64_t when = 0;

        for (const auto id : soundIds)
        {
            const auto it = m_hints.find(id);

            if (it != m_hints.end() && it->second > when)
            {
                when = it->second;
                best = id;
            }
        }

        return best;
    }

    void SoundRegistry::holdAudioSuite(std::shared_ptr<const Region> region)
    {
        if (region == nullptr || region->anchor == nullptr)
            return;

        std::vector<std::shared_ptr<const Region>> dropped;

        {
            const std::lock_guard<std::mutex> lock(m_lock);
            const auto id = region->anchor->soundId;

            for (auto it = m_audioSuite.begin(); it != m_audioSuite.end();)
            {
                if ((*it)->anchor->soundId == id)
                {
                    dropped.push_back(std::move(*it));
                    it = m_audioSuite.erase(it);
                }
                else
                {
                    ++it;
                }
            }

            m_audioSuite.push_front(std::move(region));

            // Within what one instance may hold: the oldest go first.
            double seconds = 0.0;
            std::size_t keep = 0;

            for (; keep < m_audioSuite.size(); ++keep)
            {
                seconds += m_audioSuite[keep]->durationSeconds();

                if (keep >= static_cast<std::size_t>(c_maxRegions) || seconds > c_maxLearnedSeconds)
                    break;
            }

            while (m_audioSuite.size() > keep)
            {
                dropped.push_back(std::move(m_audioSuite.back()));
                m_audioSuite.pop_back();
            }
        }
    }

    void SoundRegistry::releaseAudioSuite(const std::vector<std::uint64_t>& soundIds)
    {
        std::vector<std::shared_ptr<const Region>> dropped;   // freed outside the lock

        {
            const std::lock_guard<std::mutex> lock(m_lock);

            for (auto it = m_audioSuite.begin(); it != m_audioSuite.end();)
            {
                if (std::find(soundIds.begin(), soundIds.end(), (*it)->anchor->soundId) != soundIds.end())
                {
                    dropped.push_back(std::move(*it));
                    it = m_audioSuite.erase(it);
                }
                else
                {
                    ++it;
                }
            }
        }
    }

    std::vector<std::shared_ptr<const Region>> SoundRegistry::audioSuiteSounds()
    {
        const std::lock_guard<std::mutex> lock(m_lock);
        return { m_audioSuite.begin(), m_audioSuite.end() };
    }

    void SoundRegistry::clearForTesting()
    {
        std::deque<Kept> kept;
        std::deque<std::shared_ptr<const Region>> audioSuite;

        {
            const std::lock_guard<std::mutex> lock(m_lock);
            kept.swap(m_kept);
            audioSuite.swap(m_audioSuite);
            m_anchors.clear();
            m_hints.clear();
        }
    }
} // namespace subbertone::learn
