// do@Redlive

#pragma once

#include "dopch.h"

#include "runtime/core/memory/memory.h"
#include "runtime/core/memory/thread_allocator.h"
#include "runtime/core/thread/wait_group.h"

#include <thread>
#include <mutex>
#include <condition_variable>
#include <functional>
#include <queue>

namespace dodoe {

    class ThreadPool {
        std::vector<std::thread> threads_;
        std::queue<std::function<void()>> tasks_;
        std::mutex queue_mutex_;
        std::condition_variable condition_;
        bool stop_;
    public:
        ThreadPool(size_t thread_size) : stop_(false) {
            for (size_t i = 0; i < thread_size; i++) {
                threads_.emplace_back([this, i]{
                    Memory::InitThread();
                    const String thread_name("Worker" + std::to_string(i));
                    DO_PROFILE_THREAD_NAME(thread_name);
                    while (true) {
                        UInt64 cur = Memory::CurrentFrameEpoch();
                        ThreadAllocator* ta = threadAllocatorPtr();
                        if (ta && ta->last_reset_epoch.exchange(cur) != cur) {
                            ta->frame.reset();
                        }

                        std::function<void()> task;
                        {
                            std::unique_lock<std::mutex> lock(queue_mutex_);
                            condition_.wait(lock, [this] { return stop_ || !tasks_.empty(); });
                            if (stop_ && tasks_.empty()) {
                                Memory::ShutdownThread();
                                return;
                            }
                            task = std::move(tasks_.front());
                            tasks_.pop();
                        }
                        {
                            DO_PROFILE_SCOPE_CATEGORY("ThreadPool::task", "task");
                            task();
                        }
                    }
                });
            }
        }

        ~ThreadPool() {
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                stop_ = true;
            }
            condition_.notify_all();
            for (std::thread& thread : threads_) {
                thread.join();
            }
        }

        template<typename F, typename... Args>
        void enqueue(F&& f, Args&&... args) {
            {
                std::unique_lock<std::mutex> lock(queue_mutex_);
                tasks_.emplace([f, args...] { f(args...); });
            }
            condition_.notify_one();
        }

        template <typename F>
        void parallelFor(const Size_t count, F&& function) {
            if (count == 0) {
                return;
            }
            WaitGroup group(count);
            for (Size_t index = 0; index < count; ++index) {
                enqueue([&, index]() {
                    function(index);
                    group.done();
                });
            }
            group.wait();
        }
    };

} // dodoe
