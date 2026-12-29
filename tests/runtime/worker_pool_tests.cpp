#include "falkana/runtime/worker_pool.hpp"
#include "falkana/gameplay/enter_easing_batch.hpp"

#include <array>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

int main() {
    using falkana::runtime::WorkerPool;

    WorkerPool::Options sixWorkers;
    sixWorkers.maxWorkerThreads = 6;
    sixWorkers.reserveOneCoreForSystem = true;
    assert(WorkerPool::recommendedWorkerCount(8, sixWorkers) == 6);
    assert(WorkerPool::recommendedWorkerCount(6, sixWorkers) == 4);
    assert(WorkerPool::recommendedWorkerCount(1, sixWorkers) == 0);
    assert(WorkerPool::recommendedWorkerCount(0, sixWorkers) == 2);

    WorkerPool::Options fullEightCore;
    fullEightCore.maxWorkerThreads = 7;
    fullEightCore.reserveOneCoreForSystem = false;
    assert(WorkerPool::recommendedWorkerCount(8, fullEightCore) == 7);
    assert(WorkerPool::recommendedWorkerCount(6, fullEightCore) == 5);

    WorkerPool pool(sixWorkers);
    assert(pool.workerCount() <= 6U);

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
    } catch (const std::runtime_error&) { exceptionObserved = true; }
    assert(exceptionObserved);
    pool.parallelFor(0U, 1U, [](std::size_t, std::size_t) {});

    // Verify deterministic equality between serial and worker execution for
    // the recovered easing-table interpolation using explicit binary constants.
    std::vector<float> table(512U);
    for (std::size_t i = 0; i < table.size(); ++i)
        table[i] = static_cast<float>(i) / 511.0F;
    std::vector<falkana::gameplay::EnterEasingSample> samples;
    samples.reserve(2048U);
    for (std::size_t i = 0; i < 2048U; ++i) {
        const float progress = static_cast<float>(i % 1000U) / 1000.0F;
        samples.push_back({progress, 0, (i % 17U == 0U) ? -1 : 0});
    }
    samples.push_back({0.5F, 0, -2}); // GameToolbox path must remain off workers.
    const auto serial = falkana::gameplay::evaluateEnterEasingSnapshotBatch(
        samples, table, 255.0F, 1.0F / 255.0F);
    const auto parallel = falkana::gameplay::evaluateEnterEasingSnapshotBatch(
        samples, table, 255.0F, 1.0F / 255.0F, &pool, 64U);
    assert(serial.valid == parallel.valid);
    assert(serial.values.size() == parallel.values.size());
    for (std::size_t i = 0; i < serial.values.size(); ++i) {
        assert(serial.valid[i] == parallel.valid[i]);
        if (serial.valid[i]) assert(serial.values[i] == parallel.values[i]);
    }
    assert(parallel.valid.back() == 0U);
    return 0;
}
