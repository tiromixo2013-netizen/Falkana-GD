#pragma once

#include <algorithm>
#include <condition_variable>
#include <cstddef>
#include <exception>
#include <functional>
#include <future>
#include <memory>
#include <mutex>
#include <queue>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace falkana::core {

// Persistent bounded worker pool. The calling thread participates, so the
// total number of active workers never exceeds min(hardware_concurrency, 8).
// Work is partitioned into disjoint index ranges; callers must not share writes.
class CoreWorkDistributor final {
    class Pool final {
    public:
        Pool() {
            const unsigned int reported =
                std::max(1u, std::thread::hardware_concurrency());
            const unsigned int total = std::min(reported, 8u);
            workers_.reserve(total > 0 ? total - 1 : 0);
            for (unsigned int i = 1; i < total; ++i)
                workers_.emplace_back([this] { workerLoop(); });
        }

        ~Pool() {
            {
                std::lock_guard<std::mutex> lock(mutex_);
                stopping_ = true;
            }
            ready_.notify_all();
            for (auto& worker : workers_)
                if (worker.joinable()) worker.join();
        }

        std::size_t totalThreads() const noexcept {
            return workers_.size() + 1;
        }

        template<class Function>
        std::future<void> submit(Function&& function) {
            auto task = std::make_shared<std::packaged_task<void()>>(
                std::forward<Function>(function));
            auto future = task->get_future();
            {
                std::lock_guard<std::mutex> lock(mutex_);
                queue_.emplace([task] { (*task)(); });
            }
            ready_.notify_one();
            return future;
        }

    private:
        void workerLoop() {
            for (;;) {
                std::function<void()> task;
                {
                    std::unique_lock<std::mutex> lock(mutex_);
                    ready_.wait(lock, [this] {
                        return stopping_ || !queue_.empty();
                    });
                    if (stopping_ && queue_.empty())
                        return;
                    task = std::move(queue_.front());
                    queue_.pop();
                }
                task();
            }
        }

        std::mutex mutex_;
        std::condition_variable ready_;
        std::queue<std::function<void()>> queue_;
        std::vector<std::thread> workers_;
        bool stopping_{false};
    };

    static Pool& pool() {
        static Pool instance;
        return instance;
    }

    inline static thread_local bool insideParallelWork_{false};

public:
    template<class Function>
    static void parallelFor(std::size_t count, Function&& function,
                            std::size_t minimumParallelCount = 1024,
                            std::size_t grainSize = 256) {
        if (count == 0)
            return;
        if (grainSize == 0)
            grainSize = 1;

        if (insideParallelWork_ || count < minimumParallelCount) {
            for (std::size_t i = 0; i < count; ++i)
                function(i);
            return;
        }

        Pool& executor = pool();
        const std::size_t totalThreads = executor.totalThreads();
        if (totalThreads < 2) {
            for (std::size_t i = 0; i < count; ++i)
                function(i);
            return;
        }

        const std::size_t chunksByGrain =
            (count + grainSize - 1) / grainSize;
        const std::size_t chunks =
            std::min(totalThreads, chunksByGrain);
        if (chunks < 2) {
            for (std::size_t i = 0; i < count; ++i)
                function(i);
            return;
        }

        auto sharedFunction =
            std::make_shared<std::decay_t<Function>>(
                std::forward<Function>(function));
        const std::size_t base = count / chunks;
        const std::size_t remainder = count % chunks;
        std::vector<std::future<void>> pending;
        pending.reserve(chunks - 1);
        std::vector<std::pair<std::size_t, std::size_t>> ranges;
        ranges.reserve(chunks);
        std::size_t begin = 0;
        for (std::size_t chunk = 0; chunk < chunks; ++chunk) {
            const std::size_t length = base + (chunk < remainder ? 1 : 0);
            ranges.emplace_back(begin, begin + length);
            begin += length;
        }

        // Queue worker ranges before the caller starts its own range.
        for (std::size_t chunk = 1; chunk < chunks; ++chunk) {
            const auto [rangeBegin, rangeEnd] = ranges[chunk];
            pending.emplace_back(executor.submit(
                [sharedFunction, rangeBegin, rangeEnd] {
                    const bool previous = insideParallelWork_;
                    insideParallelWork_ = true;
                    try {
                        for (std::size_t i = rangeBegin; i < rangeEnd; ++i)
                            (*sharedFunction)(i);
                    } catch (...) {
                        insideParallelWork_ = previous;
                        throw;
                    }
                    insideParallelWork_ = previous;
                }));
        }

        const bool previous = insideParallelWork_;
        insideParallelWork_ = true;
        try {
            for (std::size_t i = ranges[0].first; i < ranges[0].second; ++i)
                (*sharedFunction)(i);
        } catch (...) {
            insideParallelWork_ = previous;
            for (auto& future : pending) {
                try { future.get(); } catch (...) {}
            }
            throw;
        }
        insideParallelWork_ = previous;

        std::exception_ptr failure;
        for (auto& future : pending) {
            try {
                future.get();
            } catch (...) {
                if (!failure) failure = std::current_exception();
            }
        }
        if (failure)
            std::rethrow_exception(failure);
    }
};

} // namespace falkana::core
