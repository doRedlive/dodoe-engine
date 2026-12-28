// do@Redlive

#pragma once

#include "dopch.h"

#include <mutex>
#include <condition_variable>

namespace dodoe {

    class WaitGroup {
        std::mutex m_mutex{};
        std::condition_variable m_cv{};
        Size_t m_count{0};

    public:
        explicit WaitGroup(const Size_t count) : m_count(count) { }

        void done() {
            // The waiter may destroy this stack object as soon as wait() returns.
            std::lock_guard<std::mutex> lock(m_mutex);
            DO_ASSERT(m_count > 0, "WaitGroup::done called too many times");
            if (--m_count == 0) m_cv.notify_all();
        }

        void wait() {
            std::unique_lock<std::mutex> lock(m_mutex);
            m_cv.wait(lock, [this] { return m_count == 0; });
        }
    };

} // namespace dodoe
