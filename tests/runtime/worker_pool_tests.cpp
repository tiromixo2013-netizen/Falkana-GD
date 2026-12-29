#include "falkana/runtime/worker_pool.hpp"
#include "falkana/gameplay/enter_easing_batch.hpp"
#include "falkana/gameplay/area_transform_scale_batch.hpp"
#include "falkana/gameplay/position_limit_batch.hpp"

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

    // The recovered Area Transform routine computes per-object scale deltas
    // from already-resolved easing and object snapshots. Compare serial and
    // worker execution; no GameObject writes occur in this kernel.
    std::vector<falkana::gameplay::AreaTransformScaleSample> areaSamples;
    areaSamples.reserve(4096U);
    for (std::size_t i = 0; i < 4096U; ++i) {
        const float p = static_cast<float>(i % 1001U) / 1000.0F;
        const float sx = 0.5F + static_cast<float>(i % 7U) * 0.25F;
        const float sy = 0.75F + static_cast<float>(i % 5U) * 0.2F;
        const float ox = static_cast<float>(static_cast<int>(i % 31U) - 15);
        const float oy = static_cast<float>(static_cast<int>(i % 23U) - 11);
        areaSamples.push_back({p, sx, sy, ox, oy});
    }
    const auto areaSerial =
        falkana::gameplay::evaluateAreaTransformScaleBatch(areaSamples);
    const auto areaParallel =
        falkana::gameplay::evaluateAreaTransformScaleBatch(areaSamples, &pool, 64U);
    assert(areaSerial.size() == areaParallel.size());
    for (std::size_t i = 0; i < areaSerial.size(); ++i) {
        assert(areaSerial[i].x == areaParallel[i].x);
        assert(areaSerial[i].y == areaParallel[i].y);
    }

    // Position-limit getter results are captured before dispatch. The batch
    // mirrors the original lower-X/lower-Y/upper-X/upper-Y clamp sequence.
    std::vector<falkana::gameplay::PositionLimitSample> limitSamples;
    limitSamples.reserve(2048U);
    for (std::size_t i = 0; i < 2048U; ++i) {
        const float x = static_cast<float>(static_cast<int>(i % 101U) - 50);
        const float y = static_cast<float>(static_cast<int>(i % 83U) - 41);
        limitSamples.push_back({x, y, -20.0F, -15.0F, 25.0F, 18.0F,
                                (i % 2U) == 0U, (i % 3U) == 0U,
                                (i % 5U) == 0U, (i % 7U) == 0U});
    }
    const auto limitsSerial =
        falkana::gameplay::applyPositionLimitsSnapshotBatch(limitSamples);
    const auto limitsParallel =
        falkana::gameplay::applyPositionLimitsSnapshotBatch(limitSamples, &pool, 64U);
    assert(limitsSerial.size() == limitsParallel.size());
    for (std::size_t i = 0; i < limitsSerial.size(); ++i) {
        assert(limitsSerial[i].x == limitsParallel[i].x);
        assert(limitsSerial[i].y == limitsParallel[i].y);
    }
    return 0;
}
