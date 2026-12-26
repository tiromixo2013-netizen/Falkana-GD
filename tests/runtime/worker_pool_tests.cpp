#include "falkana/runtime/worker_pool.hpp"

#include <atomic>
#include <cassert>
#include <cstddef>
#include <stdexcept>
#include <vector>

int main() {
    using falkana::runtime::WorkerPool;

    WorkerPool::Options allCores;
    assert(WorkerPool::recommendedWorkerCount(8, allCores) == 7);
    assert(WorkerPool::recommendedWorkerCount(6, allCores) == 5);
    assert(WorkerPool::recommendedWorkerCount(4, allCores) == 3);
    assert(WorkerPool::recommendedWorkerCount(2, allCores) == 1);
    assert(WorkerPool::recommendedWorkerCount(1, allCores) == 0);
    assert(WorkerPool::recommendedWorkerCount(0, allCores) == 3);

    WorkerPool::Options reserveSystemCore;
    reserveSystemCore.maxWorkerThreads = 7;
    reserveSystemCore.reserveOneCoreForSystem = true;
    assert(WorkerPool::recommendedWorkerCount(8, reserveSystemCore) == 6);
    assert(WorkerPool::recommendedWorkerCount(6, reserveSystemCore) == 4);

    WorkerPool::Options capped;
    capped.maxWorkerThreads = 2;
    assert(WorkerPool::recommendedWorkerCount(8, capped) == 2);

    WorkerPool pool(allCores);
    assert(pool.workerCount() <= 7U);

    constexpr std::size_t itemCount = 10003;
    std::vector<std::atomic<unsigned>> visits(itemCount);
    for (auto& visit : visits) visit.store(0U);
    pool.parallelFor(itemCount, 64U, [&visits](std::size_t begin, std::size_t end) {
        for (std::size_t i = begin; i < end; ++i)
            visits[i].fetch_add(1U, std::memory_order_relaxed);
    });
    for (const auto& visit : visits) assert(visit.load() == 1U);

    std::atomic<unsigned> nestedCount{0U};
    pool.parallelFor(100U, 8U, [&pool, &nestedCount](std::size_t begin, std::size_t end) {
        pool.parallelFor(end - begin, 1U, [&nestedCount](std::size_t b, std::size_t e) {
            nestedCount.fetch_add(static_cast<unsigned>(e - b), std::memory_order_relaxed);
        });
    });
    assert(nestedCount.load() == 100U);

    bool exceptionObserved = false;
    try {
        pool.parallelFor(64U, 1U, [](std::size_t begin, std::size_t) {
            if (begin == 0U) throw std::runtime_error("expected test exception");
        });
    } catch (const std::runtime_error&) {
        exceptionObserved = true;
    }
    assert(exceptionObserved);

    pool.parallelFor(0U, 1U, [](std::size_t, std::size_t) {});
    return 0;
}
