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
        // Six workers is the default: one game/main thread plus room for OS work.
        // Set to seven for an eight-core benchmark (main + seven workers).
        std::size_t maxWorkerThreads{6};
        bool reserveOneCoreForSystem{true};
    };

    explicit WorkerPool(Options options = {});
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
