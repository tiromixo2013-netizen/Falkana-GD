#pragma once
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <thread>
#include <vector>
namespace falkana::core {
// Bounded work sharing for independent preprocessing; callback writes disjoint indices.
class CoreWorkDistributor final {
public:
    template<class Function>
    static void parallelFor(std::size_t count, Function&& function,
                            std::size_t minimumParallelCount = 1024) {
        if (!count) return;
        const auto hw = std::max(1u, std::thread::hardware_concurrency());
        const auto workers = std::min<std::size_t>(hw, count);
        if (count < minimumParallelCount || workers < 2) {
            for (std::size_t i=0; i<count; ++i) function(i);
            return;
        }
        std::atomic<std::size_t> next{0};
        auto run = [&] {
            for (;;) {
                auto i = next.fetch_add(1, std::memory_order_relaxed);
                if (i >= count) break;
                function(i);
            }
        };
        std::vector<std::thread> pool;
        pool.reserve(workers-1);
        for (std::size_t i=1; i<workers; ++i) pool.emplace_back(run);
        run();
        for (auto& worker : pool) worker.join();
    }
};
} // namespace falkana::core
