#include "falkana/runtime/worker_pool.hpp"

#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <chrono>
#include <cstdint>
#include <deque>
#include <exception>
#include <mutex>
#include <stdexcept>
#include <utility>
#include <vector>

namespace falkana::runtime {
namespace {
thread_local const void* activePool = nullptr;
constexpr std::size_t kMaximumWorkerThreads = 7;
}

struct WorkerPool::Impl {
    struct Batch {
        explicit Batch(std::size_t tasks) : remaining(tasks) {}
        std::atomic<std::size_t> remaining;
        std::mutex mutex;
        std::condition_variable completed;
        std::exception_ptr firstException;
    };

    explicit Impl(std::size_t count) {
        threads.reserve(count);
        for (std::size_t i = 0; i < count; ++i) {
            threads.emplace_back([this] { workerLoop(); });
        }
    }

    ~Impl() {
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            stopping = true;
        }
        queueReady.notify_all();
        for (auto& thread : threads) {
            if (thread.joinable()) thread.join();
        }
    }

    bool tryRunOne() {
        std::function<void()> task;
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            if (queue.empty()) return false;
            task = std::move(queue.front());
            queue.pop_front();
        }
        const void* previous = activePool;
        activePool = this;
        task();
        activePool = previous;
        return true;
    }

    void workerLoop() {
        for (;;) {
            {
                std::unique_lock<std::mutex> lock(queueMutex);
                queueReady.wait(lock, [this] { return stopping || !queue.empty(); });
                if (stopping && queue.empty()) break;
            }
            (void)tryRunOne();
        }
    }

    void enqueue(std::function<void()> task) {
        {
            std::lock_guard<std::mutex> lock(queueMutex);
            if (stopping) throw std::runtime_error("WorkerPool is stopping");
            queue.emplace_back(std::move(task));
        }
        queueReady.notify_one();
    }

    std::vector<std::thread> threads;
    std::mutex queueMutex;
    std::condition_variable queueReady;
    std::deque<std::function<void()>> queue;
    bool stopping{false};
};

std::size_t WorkerPool::recommendedWorkerCount(
    unsigned hardwareThreads, Options options) noexcept {
    const std::size_t available = hardwareThreads == 0U ? 4U : hardwareThreads;
    const std::size_t limit = std::min(options.maxWorkerThreads, kMaximumWorkerThreads);
    if (available <= 1U) return 0U; // caller thread performs work serially
    const std::size_t reserved = options.reserveOneCoreForSystem ? 1U : 0U;
    const std::size_t workerLimit = available - 1U - reserved; // caller is one participant
    return std::min(limit, workerLimit);
}

WorkerPool::WorkerPool(Options options) {
    const auto count = recommendedWorkerCount(std::thread::hardware_concurrency(), options);
    impl_ = std::make_unique<Impl>(count);
}

WorkerPool::~WorkerPool() = default;

std::size_t WorkerPool::workerCount() const noexcept {
    return impl_ ? impl_->threads.size() : 0U;
}

void WorkerPool::parallelFor(
    std::size_t count, std::size_t minimumGrain,
    const std::function<void(std::size_t, std::size_t)>& callback) {
    if (!callback) throw std::invalid_argument("parallelFor requires a callback");
    if (count == 0U) return;
    if (minimumGrain == 0U) minimumGrain = 1U;

    // Nested dispatch from one of this pool's workers executes inline to avoid
    // self-deadlock and worker starvation.
    if (activePool == impl_.get() || impl_->threads.empty()) {
        callback(0U, count);
        return;
    }

    const std::size_t maxTasks = impl_->threads.size() + 1U; // workers plus calling thread
    const std::size_t grainLimitedTasks = (count + minimumGrain - 1U) / minimumGrain;
    const std::size_t taskCount = std::max<std::size_t>(
        1U, std::min(maxTasks, grainLimitedTasks));
    const std::size_t chunkSize = (count + taskCount - 1U) / taskCount;
    auto batch = std::make_shared<Impl::Batch>(taskCount);

    for (std::size_t taskIndex = 0; taskIndex < taskCount; ++taskIndex) {
        const std::size_t begin = taskIndex * chunkSize;
        const std::size_t end = std::min(count, begin + chunkSize);
        if (begin >= end) {
            batch->remaining.fetch_sub(1U, std::memory_order_acq_rel);
            continue;
        }
        try {
            impl_->enqueue([batch, callback, begin, end] {
                try {
                    callback(begin, end);
                } catch (...) {
                    std::lock_guard<std::mutex> lock(batch->mutex);
                    if (!batch->firstException) batch->firstException = std::current_exception();
                }
                if (batch->remaining.fetch_sub(1U, std::memory_order_acq_rel) == 1U) {
                    batch->completed.notify_one();
                }
            });
        } catch (...) {
            {
                std::lock_guard<std::mutex> lock(batch->mutex);
                if (!batch->firstException) batch->firstException = std::current_exception();
            }
            if (batch->remaining.fetch_sub(1U, std::memory_order_acq_rel) == 1U) {
                batch->completed.notify_one();
            }
        }
    }

    // The caller participates in the queue while waiting. This makes N worker
    // threads + the game thread actual compute participants rather than leaving
    // the main thread idle at a barrier.
    while (batch->remaining.load(std::memory_order_acquire) != 0U) {
        if (impl_->tryRunOne()) continue;
        std::unique_lock<std::mutex> lock(batch->mutex);
        batch->completed.wait_for(lock, std::chrono::milliseconds(1), [&batch] {
            return batch->remaining.load(std::memory_order_acquire) == 0U;
        });
    }
    std::lock_guard<std::mutex> lock(batch->mutex);
    if (batch->firstException) std::rethrow_exception(batch->firstException);
}

} // namespace falkana::runtime
