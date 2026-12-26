#pragma once

#include <cstddef>
#include <functional>
#include <memory>
#include <thread>

namespace falkana::runtime {

// Persistent CPU worker pool. Each parallelFor callback owns a disjoint [begin,end)
// range. Callers must not mutate shared gameplay objects from worker callbacks.
class WorkerPool {
public:
    struct Options {
        // Aggressive default: on an 8-logical-core device, use seven workers
        // plus the calling/game thread. The OS may still schedule other work.
        // Lower maxWorkerThreads on thermally constrained or latency-sensitive devices.
        std::size_t maxWorkerThreads{7};
        bool reserveOneCoreForSystem{false};
    };

    explicit WorkerPool(Options options);
    ~WorkerPool();

    WorkerPool(const WorkerPool&) = delete;
    WorkerPool& operator=(const WorkerPool&) = delete;

    [[nodiscard]] std::size_t workerCount() const noexcept;
    [[nodiscard]] static std::size_t recommendedWorkerCount(
        unsigned hardwareThreads, Options options) noexcept;

    // Deterministically partitions [0,count) into contiguous, non-overlapping ranges.
    // Waits for all ranges and rethrows the first callback exception on the caller.
    void parallelFor(std::size_t count, std::size_t minimumGrain,
                     const std::function<void(std::size_t, std::size_t)>& callback);

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

} // namespace falkana::runtime
